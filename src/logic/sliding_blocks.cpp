#include "logic/sliding_blocks.h"

#include "hazard.h"
#include "sfx.h"

#include <string.h>

namespace {

// These fields span at most two bytes. Read and write their masks in one operation per byte.
uint16_t read_state(uint16_t first, uint8_t width) {
    uint16_t byte = first / 8;
    uint8_t shift = first % 8;
    uint16_t value = game.transient_bits.read_byte(byte);
    if(shift + width > 8)
        value |= (uint16_t)game.transient_bits.read_byte(byte + 1) << 8;
    return (value >> shift) & ((1u << width) - 1);
}

void write_state(uint16_t first, uint8_t width, uint16_t value) {
    if(!width)
        return;
    auto& state = game.transient_bits;
    uint16_t byte = first / 8;
    uint8_t shift = first % 8;
    uint16_t mask = (uint16_t)(((1u << width) - 1) << shift);
    value = (uint16_t)(value << shift);
    state.write_byte(byte, (uint8_t)((state.read_byte(byte) & ~mask) | (value & mask)));
    if(shift + width > 8) {
        mask >>= 8;
        state.write_byte(byte + 1,
                         (uint8_t)((state.read_byte(byte + 1) & ~mask) | ((value >> 8) & mask)));
    }
}

SlidingBlock definition(SlidingBlocks const& board, uint8_t index) {
    SlidingBlock block;
    memcpy_P(&block, &board.definitions[index], sizeof(block));
    return block;
}

PixelPos pixels(TilePos cell) {
    return {(uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE)};
}

uint8_t position(uint16_t bit, uint8_t width, uint8_t initial, uint8_t minimum) {
    // XOR with the initial coordinate in the range so untouched bits mean the authored start.
    return (uint8_t)(minimum + (read_state(bit, width) ^ (initial - minimum)));
}

bool in_cache(TilePos cell) {
    return (uint8_t)(cell.x - cache.origin_tx) < CACHE_WIDTH &&
           (uint8_t)(cell.y - cache.origin_ty) < CACHE_HEIGHT;
}

RPG_NOINLINE bool off_cache_destination_clear(SlidingBlocks const& board, TilePos entering,
                                              TileRegion fixed_floor) {
    if(!fixed_floor.contains(entering) || entering.x >= game.dimensions.width_tiles ||
       entering.y >= game.dimensions.height_tiles || in_cache(entering))
        return false;

    // The owner knows the underlying terrain here. Check other blocks from their positions
    // since the cached solid tile substitutions do not reach this cell.
    for(uint8_t i = 0; i < board.count; ++i) {
        auto const& block = board.definitions[i];
        bool vertical = block.vertical;
        if(vertical ? entering.x != block.initial.x : entering.y != block.initial.y)
            continue;
        uint8_t along = vertical ? entering.y : entering.x;
        uint8_t first = position(board.first_bit + i * board.position_bits, board.position_bits,
                                 vertical ? block.initial.y : block.initial.x, block.minimum);
        if((uint8_t)(along - first) < block.length)
            return false;
    }
    return true;
}

NPC_ID begin_move(SlidingBlock const& block, uint8_t start, int8_t direction, bool floor_checked) {
    uint8_t destination = (uint8_t)(start + direction);
    if(destination < block.minimum || destination > block.maximum)
        return NPC_NONE;

    uint8_t lead = direction < 0 ? 0 : block.length - 1;
    TilePos entering = block.cell(destination, lead);
    PixelPos reserved = pixels(entering);
    TileRegion footprint{block.cell(destination), block.vertical ? (uint8_t)1 : block.length,
                         block.vertical ? block.length : (uint8_t)1};
    // The overlap with the old footprint is already occupied by this block. Only the entering
    // cell can introduce new terrain or another actor; stationary blocks are solid terrain.
    uint8_t tile = cached_tile(entering);
    bool clear = tile == TILE_OUTSIDE ? floor_checked && !in_cache(entering)
                                      : !tile_solid(tile) && !tile_portal(tile);
    if(!clear || player_foot_overlaps(footprint) || npc_square_occupied(reserved))
        return NPC_NONE;

    StaticNpcSpawn spawns[NPC_CAPACITY];
    for(uint8_t i = 0; i < block.length; ++i)
        spawns[i] = {pixels(block.cell(start, i)), (uint8_t)(block.first_frame + block.piece(i))};
    NPC_ID first = npc_static_spawn(spawns, block.length);
    if(first)
        npc_static_reserve((NPC_ID)(first + lead), reserved);
    return first;
}

} // namespace

TilePos faced_cell() {
    TilePos cell{game.area, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                 (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)};
    switch(game.player.facing) {
        case NORTH:
            --cell.y;
            break;
        case EAST:
            ++cell.x;
            break;
        case SOUTH:
            ++cell.y;
            break;
        case WEST:
            --cell.x;
            break;
        default:
            return {};
    }
    return cell;
}

uint8_t SlidingBlocks::axis(uint8_t index, SlidingBlock const& block) const {
    return position(first_bit + index * position_bits, position_bits, block.initial_axis(),
                    block.minimum);
}

uint8_t SlidingBlocks::progress() const {
    return (uint8_t)read_state(progress_bit(), PROGRESS_BITS);
}

uint8_t SlidingBlocks::moving() const {
    uint16_t move = read_state(move_bit(), move_bits);
    return move && progress() ? (uint8_t)((move - 1) / 2) : NO_BLOCK;
}

void SlidingBlocks::interact(TileRegion fixed_floor) const {
    TilePos faced = faced_cell();
    uint8_t tile = cached_tile(faced);
    if(!tile_solid(tile))
        return;
    for(uint8_t i = 0; i < count; ++i) {
        uint8_t first = definitions[i].first_tile;
        if(tile != first && tile != first + 2)
            continue;
        SlidingBlock block = definition(*this, i);
        uint8_t start = axis(i, block);
        bool positive_end = tile != first;
        if(faced != block.cell(start, positive_end ? block.length - 1 : 0))
            continue;
        game.can_interact = true;
        if(!(frame_pressed & BTN_A))
            return;
        frame_pressed &= (uint8_t)~BTN_A;
        if(read_state(move_bit(), move_bits)) {
            sfx_play(SFX_ERROR);
            return;
        }

        // An in-line approach pushes away from the selected end. A side approach
        // slides toward the selected end.
        bool facing_vertical = game.player.facing == NORTH || game.player.facing == SOUTH;
        bool positive = positive_end != (facing_vertical == block.vertical);
        uint8_t destination = (uint8_t)(start + (positive ? 1 : -1));
        if(destination < block.minimum || destination > block.maximum) {
            sfx_play(SFX_ERROR);
            return;
        }
        TilePos entering = block.cell(destination, positive ? block.length - 1 : 0);
        if(cached_tile(entering) == TILE_OUTSIDE) {
            if(!off_cache_destination_clear(*this, entering, fixed_floor)) {
                sfx_play(SFX_ERROR);
                return;
            }
            // While queued, the group field records the off-cache floor check. No block
            // can move until gameplay consumes the queue.
            game.transient_bits.set_flag(group_bit());
        }
        write_state(move_bit(), move_bits, 1 + 2 * i + positive);
        return;
    }
}

uint8_t SlidingBlocks::tick() const {
    uint16_t move = read_state(move_bit(), move_bits);
    if(!move)
        return NO_BLOCK;
    --move;
    uint8_t index = (uint8_t)(move / 2);
    int8_t direction = move & 1 ? 1 : -1;
    SlidingBlock block = definition(*this, index);
    uint8_t start = axis(index, block);
    uint8_t elapsed = progress();
    NPC_ID first;
    if(!elapsed) {
        first = begin_move(block, start, direction, game.transient_bits.get_flag(group_bit()));
        if(!first) {
            write_state(move_bit(), move_bits, 0);
            game.transient_bits.clear_flag(group_bit());
            sfx_play(SFX_ERROR);
            return NO_BLOCK;
        }
        write_state(group_bit(), GROUP_BITS, first - NPC_MANUAL_FIRST);
        sfx_play(SFX_BOULDER_ROLL);
    } else {
        first = (NPC_ID)(NPC_MANUAL_FIRST + read_state(group_bit(), GROUP_BITS));
    }

    ++elapsed;
    if(elapsed == TILE) {
        uint8_t encoded =
            (uint8_t)((start + direction - block.minimum) ^ (block.initial_axis() - block.minimum));
        write_state(first_bit + index * position_bits, position_bits, encoded);
        write_state(move_bit(), move_bits, 0);
        write_state(progress_bit(), PROGRESS_BITS, 0);
        write_state(group_bit(), GROUP_BITS, 0);
        for(uint8_t i = 0; i < block.length; ++i)
            npc_static_retire((NPC_ID)(first + i));
        return index;
    }

    write_state(progress_bit(), PROGRESS_BITS, elapsed);
    PixelPos pos = pixels(block.cell(start));
    uint16_t& along = block.vertical ? pos.y : pos.x;
    along += elapsed * direction;
    for(uint8_t i = 0; i < block.length; ++i) {
        npc_static_place((NPC_ID)(first + i), pos);
        along += TILE;
    }
    return NO_BLOCK;
}
