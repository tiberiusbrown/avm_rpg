#ifndef LOGIC_SLIDING_BLOCKS_H
#define LOGIC_SLIDING_BLOCKS_H

#include "npc.h"
#include "chunk.h"

struct SlidingBlock {
    TilePos initial; // West or north end.
    bool vertical;
    uint8_t length;
    uint8_t minimum, maximum;        // Inclusive coordinates of that end along its axis.
    uint8_t first_tile, first_frame; // Consecutive west/north, middle, east/south artwork.

    constexpr uint8_t initial_axis() const {
        return vertical ? initial.y : initial.x;
    }

    constexpr TilePos cell(uint8_t axis, uint8_t segment = 0) const {
        TilePos pos = initial;
        (vertical ? pos.y : pos.x) = (uint8_t)(axis + segment);
        return pos;
    }

    constexpr uint8_t piece(uint8_t segment) const {
        return !segment ? 0 : segment == length - 1 ? 2 : 1;
    }
};

// The cell that the traveler faces, one past the cell of their foot.
TilePos faced_cell();

struct SlidingBlocks {
    static constexpr uint8_t NO_BLOCK = UINT8_MAX;

    SlidingBlock const PROGMEM* definitions;
    uint16_t first_bit;
    uint8_t count, position_bits, move_bits;

    static constexpr uint8_t bits_for(unsigned value) {
        uint8_t bits = 0;
        while(value) {
            ++bits;
            value >>= 1;
        }
        return bits;
    }

    static constexpr uint8_t PROGRESS_BITS = TILE_SHIFT;
    static constexpr uint8_t GROUP_BITS = 5;
    static_assert(NPC_MANUAL_END - NPC_MANUAL_FIRST == 1u << GROUP_BITS);

    constexpr uint16_t move_bit() const {
        return first_bit + count * position_bits;
    }

    constexpr uint16_t progress_bit() const {
        return move_bit() + move_bits;
    }

    constexpr uint16_t group_bit() const {
        return progress_bit() + PROGRESS_BITS;
    }

    constexpr uint16_t end_bit() const {
        return group_bit() + GROUP_BITS;
    }

    uint8_t axis(uint8_t index, SlidingBlock const& block) const;
    // Dialog stage. Off-cache pushes can enter fixed_floor, where the owner guarantees
    // that the base terrain is always walkable. Queues the move for gameplay.
    void interact(TileRegion fixed_floor = {}) const;
    uint8_t tick() const; // Gameplay stage. Returns the committed index.

    uint8_t moving() const;
    uint8_t progress() const;
};

constexpr SlidingBlocks sliding_blocks(uint16_t first_bit, SlidingBlock const PROGMEM* definitions,
                                       uint8_t count) {
    uint8_t position_bits = 0;
    for(uint8_t i = 0; i < count; ++i) {
        auto const& block = definitions[i];
        uint8_t width = SlidingBlocks::bits_for(block.maximum - block.minimum);
        if(width > position_bits)
            position_bits = width;
    }
    return {definitions, first_bit, count, position_bits, SlidingBlocks::bits_for(2 * count)};
}

constexpr bool sliding_blocks_valid(SlidingBlocks layout) {
    if(!layout.count || layout.first_bit >= RPG_TRANSIENT_BITS ||
       layout.end_bit() > RPG_TRANSIENT_BITS)
        return false;
    for(uint8_t i = 0; i < layout.count; ++i) {
        auto const& block = layout.definitions[i];
        uint8_t initial_axis = block.vertical ? block.initial.y : block.initial.x;
        if(block.initial.area != layout.definitions[0].initial.area || block.length < 2 ||
           block.length > NPC_CAPACITY || block.minimum > initial_axis ||
           initial_axis > block.maximum ||
           block.maximum + block.length > (block.vertical ? MAX_MAP_HEIGHT : MAX_MAP_WIDTH))
            return false;
    }
    return true;
}

namespace sliding_block_detail {

template <SlidingBlocks const& BOARD, uint8_t INDEX>
bool show_block(uint8_t moving, int8_t const PROGMEM* fixed_offsets) {
    if(INDEX == moving)
        return false;
    constexpr auto const& stored = BOARD.definitions[INDEX];
    constexpr SlidingBlock block{{stored.initial.area, stored.initial.x, stored.initial.y},
                                 stored.vertical,
                                 stored.length,
                                 stored.minimum,
                                 stored.maximum,
                                 stored.first_tile,
                                 stored.first_frame};
    constexpr uint8_t SPAN = block.vertical ? CACHE_HEIGHT : CACHE_WIDTH;
    constexpr uint8_t STRIDE = block.vertical ? CACHE_WIDTH : 1;
    uint8_t cross = block.vertical ? (uint8_t)(block.initial.x - cache.origin_tx)
                                   : (uint8_t)(block.initial.y - cache.origin_ty);
    if(cross >= (block.vertical ? CACHE_WIDTH : CACHE_HEIGHT))
        return false;
    uint8_t start = fixed_offsets ? (uint8_t)(block.initial_axis() + fixed_offsets[INDEX])
                                  : BOARD.axis(INDEX, block);
    uint8_t along = (uint8_t)(start - (block.vertical ? cache.origin_ty : cache.origin_tx));
    uint8_t dest = block.vertical ? (uint8_t)(cross + along * CACHE_WIDTH)
                                  : (uint8_t)(cross * CACHE_WIDTH + along);
    bool edited = false;
    for(uint8_t segment = 0; segment < block.length; ++segment) {
        if(along < SPAN) {
            cache.tiles[dest] = (uint8_t)(block.first_tile + block.piece(segment));
            edited = true;
        }
        // A strip starting just before the cache wraps to zero when it enters the window.
        ++along;
        dest += STRIDE;
    }
    return edited;
}

template <SlidingBlocks const& BOARD, size_t... INDEX>
void show(int8_t const PROGMEM* fixed_offsets, std::index_sequence<INDEX...>) {
    uint8_t moving = BOARD.moving();
    bool edited = (show_block<BOARD, INDEX>(moving, fixed_offsets) | ...);
    if(edited)
        note_tile_edit();
}

} // namespace sliding_block_detail

// Tiles stage. Draw aligned strips over the reloaded terrain and invalidate collision once.
template <SlidingBlocks const& BOARD>
void show_sliding_blocks(int8_t const PROGMEM* fixed_offsets = nullptr) {
    static_assert(sliding_blocks_valid(BOARD));
    sliding_block_detail::show<BOARD>(fixed_offsets, std::make_index_sequence<BOARD.count>{});
}

#endif
