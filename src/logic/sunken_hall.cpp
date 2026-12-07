#include "logic/sunken_hall.h"

#include "chunk.h"
#include "hazard.h"
#include "logic/sliding_blocks.h"
#include "npc.h"
#include "overlay.h"
#include "sfx.h"

#include <string.h>

// Declared and never defined. A map that reaches one of these calls while the beams are worked out
// at compile time fails to compile: a beam that leaves its region, one that meets a mirror or the
// splitter twice or runs along itself, one that never ends, more branches than are kept, or more
// distinct rows in the pictures than a byte can number.
void sunken_beam_leaves_its_region();
void sunken_beam_overlaps_itself();
void sunken_beam_does_not_end();
void sunken_beam_has_too_many_branches();
void sunken_beam_has_too_many_rows();

namespace sunken_hall {

namespace {

constexpr TileRegion FLOOR = positions::SunkenLightFloorRegion;
constexpr uint16_t BEAM_CELLS = BEAM.width * BEAM.height;
constexpr TilePos CRYSTALS[] = {positions::SunkenCrystalNorth, positions::SunkenCrystalSouth};
constexpr TilePos FIXED_MIRRORS[] = {positions::SunkenFixedWest, positions::SunkenFixedEast};

// "/" swaps north with east and south with west; "\" swaps north with west and east with south.
constexpr DIRECTION reflect(DIRECTION dir, bool backslash) {
    return (DIRECTION)(backslash ? (uint8_t)(WEST - dir) : (uint8_t)(dir ^ 1));
}

static_assert(reflect(EAST, false) == NORTH && reflect(EAST, true) == SOUTH);

constexpr uint8_t corner_frame(uint8_t side, uint8_t other) {
    return (uint8_t)(OVERLAY_BEAM_NORTH_EAST + (other == ((side + 1) & 3) ? side : other));
}

constexpr TilePos next_cell(TilePos pos, DIRECTION dir) {
    if(dir == NORTH)
        --pos.y;
    else if(dir == EAST)
        ++pos.x;
    else if(dir == SOUTH)
        ++pos.y;
    else
        --pos.x;
    return pos;
}

constexpr bool turned_in(uint8_t state, uint8_t mirror) {
    return (state >> mirror & 1) != 0;
}

// The frame of a turning mirror that the beam misses. At rest, the map's tile shows it.
constexpr uint8_t dark_mirror_frame(uint8_t state, uint8_t mirror) {
    if(!turned_in(state, mirror))
        return OVERLAY_EMPTY;
    return TURNING[mirror].backslash ? OVERLAY_MIRROR_SLASH : OVERLAY_MIRROR_BACKSLASH;
}

// The frame of a turning mirror with the beam turning at `corner`, as in the laser vault.
constexpr uint8_t lit_mirror_frame(uint8_t state, uint8_t mirror, uint8_t corner) {
    if(!turned_in(state, mirror))
        return corner;
    if(TURNING[mirror].backslash)
        return corner == OVERLAY_BEAM_NORTH_WEST ? OVERLAY_MIRROR_SLASH_NORTH_WEST
                                                 : OVERLAY_MIRROR_SLASH_SOUTH_EAST;
    return corner == OVERLAY_BEAM_NORTH_EAST ? OVERLAY_MIRROR_BACKSLASH_NORTH_EAST
                                             : OVERLAY_MIRROR_BACKSLASH_SOUTH_WEST;
}

struct BeamTable {
    uint8_t frames[LIGHT_STATES][BEAM_CELLS];
};

// Walks the beam and every branch of it with the chamber in arrangement `state`, onto `frames`.
constexpr void walk_beam(uint8_t state, uint8_t (&frames)[BEAM_CELLS]) {
    for(uint8_t& frame : frames)
        frame = OVERLAY_EMPTY;
    auto at = [&](TilePos pos) -> uint8_t& {
        if(!BEAM.contains(pos))
            sunken_beam_leaves_its_region();
        return frames[(pos.y - BEAM.origin.y) * BEAM.width + (pos.x - BEAM.origin.x)];
    };
    for(uint8_t i = 0; i < MIRROR_COUNT; ++i)
        at(TURNING[i].pos) = dark_mirror_frame(state, i);

    uint8_t rest = (uint8_t)(state >> MIRROR_COUNT);
    TilePos const sliding = cell_at(positions::SunkenMirrorRailRegion, rest % MIRROR_RAIL_CELLS);
    rest /= MIRROR_RAIL_CELLS;
    TilePos const west = cell_at(positions::SunkenShutterRailWestRegion, rest % SHUTTER_CELLS);
    TilePos const north = cell_at(positions::SunkenShutterRailNorthRegion, rest / SHUTTER_CELLS);

    struct Branch {
        TilePos pos;
        DIRECTION dir;
    };

    Branch branches[2] = {{positions::SunkenLightSource, EAST}, {{}, EAST}};
    uint8_t count = 1;
    at(positions::SunkenLightSource) = OVERLAY_BEAM_NODE_EAST;
    while(count) {
        Branch const branch = branches[--count];
        TilePos pos = branch.pos;
        DIRECTION dir = branch.dir;
        bool ended = false;
        for(uint16_t length = 0; !ended; ++length) {
            if(length == 2 * FLOOR.width * FLOOR.height)
                sunken_beam_does_not_end();
            pos = next_cell(pos, dir);
            // The side of the new cell that the beam comes in through.
            uint8_t const side = dir ^ 2;
            if(pos == CRYSTALS[0] || pos == CRYSTALS[1]) {
                at(pos) = (uint8_t)(OVERLAY_RECEPTOR_NORTH + side);
                ended = true;
                continue;
            }
            bool turned = false;
            for(uint8_t i = 0; i < MIRROR_COUNT; ++i) {
                if(pos != TURNING[i].pos)
                    continue;
                if(at(pos) != dark_mirror_frame(state, i))
                    sunken_beam_overlaps_itself();
                dir = reflect(dir, TURNING[i].backslash != turned_in(state, i));
                at(pos) = lit_mirror_frame(state, i, corner_frame(side, dir));
                turned = true;
            }
            if(pos == FIXED_MIRRORS[0] || pos == FIXED_MIRRORS[1] || pos == sliding) {
                if(at(pos) != OVERLAY_EMPTY)
                    sunken_beam_overlaps_itself();
                dir = reflect(dir, false);
                at(pos) = corner_frame(side, dir);
                turned = true;
            }
            if(turned)
                continue;
            if(pos == positions::SunkenSplitter) {
                if(at(pos) != OVERLAY_EMPTY)
                    sunken_beam_overlaps_itself();
                DIRECTION const aside = reflect(dir, true);
                // The tee is named for the side that the beam leaves dark.
                at(pos) = (uint8_t)(OVERLAY_BEAM_TEE_NORTH + (aside ^ 2));
                if(count == 2)
                    sunken_beam_has_too_many_branches();
                branches[count++] = {pos, aside};
                continue;
            }
            if(!FLOOR.contains(pos) || pos == positions::SunkenLightSource || pos == west ||
               pos == north) {
                at(pos) = (uint8_t)(OVERLAY_BEAM_IMPACT_NORTH + side);
                ended = true;
                continue;
            }
            bool const across = dir == EAST || dir == WEST;
            if(at(pos) == OVERLAY_EMPTY)
                at(pos) = across ? OVERLAY_BEAM_HORIZONTAL : OVERLAY_BEAM_VERTICAL;
            else if(at(pos) == (across ? OVERLAY_BEAM_VERTICAL : OVERLAY_BEAM_HORIZONTAL))
                at(pos) = OVERLAY_BEAM_CROSS;
            else
                sunken_beam_overlaps_itself();
        }
    }
}

constexpr BeamTable make_beams() {
    BeamTable table{};
    for(uint8_t state = 0; state < LIGHT_STATES; ++state)
        walk_beam(state, table.frames[state]);
    return table;
}

// Every arrangement's picture of the chamber. Only the compiler reads this: the pictures repeat one
// another, so what program memory holds is packed from it below.
constexpr BeamTable PICTURES = make_beams();

constexpr bool lights_both(uint8_t state) {
    for(TilePos crystal : CRYSTALS) {
        uint8_t const frame = PICTURES.frames[state][(crystal.y - BEAM.origin.y) * BEAM.width +
                                                     (crystal.x - BEAM.origin.x)];
        if(frame == OVERLAY_EMPTY)
            return false;
    }
    return true;
}

constexpr uint8_t count_solutions() {
    uint8_t count = 0;
    for(uint8_t state = 0; state < LIGHT_STATES; ++state)
        count = (uint8_t)(count + lights_both(state));
    return count;
}

constexpr uint8_t find_solution() {
    uint8_t state = 0;
    while(state < LIGHT_STATES - 1 && !lights_both(state))
        ++state;
    return state;
}

static_assert(count_solutions() == 1, "exactly one arrangement lights both crystals");
constexpr uint8_t SOLUTION = find_solution();
static_assert(SOLUTION ==
                  light_state_of((1 << MIRROR_COUNT) - 1, MIRROR_GOAL, WEST_GOAL, NORTH_GOAL),
              "a solved chamber shows its sliders where the solution has them");

template <typename Cells> constexpr bool same_cells(Cells const& a, uint8_t const* b) {
    for(uint8_t const& cell : a)
        if(cell != *b++)
            return false;
    return true;
}

// The distinct rows of the pictures, the distinct pictures as the rows that make them, and which
// picture each arrangement shows.
struct BeamIndex {
    uint8_t picture[LIGHT_STATES];
    uint8_t layout[LIGHT_STATES][BEAM.height];
    uint8_t rows[256][BEAM.width];
    uint16_t pictures, row_count;
};

constexpr BeamIndex index_beams() {
    BeamIndex index{};
    for(uint8_t state = 0; state < LIGHT_STATES; ++state) {
        uint8_t layout[BEAM.height]{};
        for(uint8_t y = 0; y < BEAM.height; ++y) {
            uint8_t const* const row = &PICTURES.frames[state][y * BEAM.width];
            uint16_t found = 0;
            while(found < index.row_count && !same_cells(index.rows[found], row))
                ++found;
            if(found == index.row_count) {
                if(found == 256)
                    sunken_beam_has_too_many_rows();
                for(uint8_t x = 0; x < BEAM.width; ++x)
                    index.rows[found][x] = row[x];
                ++index.row_count;
            }
            layout[y] = (uint8_t)found;
        }
        uint16_t found = 0;
        while(found < index.pictures && !same_cells(index.layout[found], layout))
            ++found;
        if(found == index.pictures) {
            for(uint8_t y = 0; y < BEAM.height; ++y)
                index.layout[found][y] = layout[y];
            ++index.pictures;
        }
        index.picture[state] = (uint8_t)found;
    }
    return index;
}

constexpr BeamIndex INDEX = index_beams();

// What program memory holds, sized to what the pictures need.
struct PackedBeams {
    uint8_t picture[LIGHT_STATES];
    uint8_t layout[INDEX.pictures][BEAM.height];
    uint8_t rows[INDEX.row_count][BEAM.width];
};

constexpr PackedBeams pack_beams() {
    PackedBeams packed{};
    for(uint8_t state = 0; state < LIGHT_STATES; ++state)
        packed.picture[state] = INDEX.picture[state];
    for(uint16_t i = 0; i < INDEX.pictures; ++i)
        for(uint8_t y = 0; y < BEAM.height; ++y)
            packed.layout[i][y] = INDEX.layout[i][y];
    for(uint16_t i = 0; i < INDEX.row_count; ++i)
        for(uint8_t x = 0; x < BEAM.width; ++x)
            packed.rows[i][x] = INDEX.rows[i][x];
    return packed;
}

constexpr PackedBeams PROGMEM BEAMS = pack_beams();

// Read back by value, since a reference cannot reach into program memory.
constexpr bool packed_faithfully() {
    for(uint8_t state = 0; state < LIGHT_STATES; ++state)
        for(uint16_t cell = 0; cell < BEAM_CELLS; ++cell) {
            uint8_t const row = BEAMS.layout[BEAMS.picture[state]][cell / BEAM.width];
            if(BEAMS.rows[row][cell % BEAM.width] != PICTURES.frames[state][cell])
                return false;
        }
    return true;
}

static_assert(packed_faithfully(), "the packed beams hold every arrangement's picture");

uint8_t state_byte(uint8_t index) {
    return game.transient_bits.read_byte(index);
}

FLAG solved_flag(uint8_t piece) {
    return piece < BLOCK_COUNT ? FLAG_SUNKEN_BLOCKS_SOLVED : FLAG_SUNKEN_LIGHT_SOLVED;
}

// The cells that a piece may stand on.
TileRegion piece_bounds(uint8_t piece) {
    if(piece < BLOCK_COUNT)
        return positions::SunkenBlockBoardRegion;
    if(piece == BLOCK_COUNT)
        return positions::SunkenMirrorRailRegion;
    return piece == BLOCK_COUNT + 1 ? positions::SunkenShutterRailWestRegion
                                    : positions::SunkenShutterRailNorthRegion;
}

// The sliders' cells as the chamber stands, laid out as byte 0 keeps them.
uint8_t sliders_now() {
    if(game.get_flag(FLAG_SUNKEN_LIGHT_SOLVED))
        return SLIDER_GOALS;
    return (uint8_t)(state_byte(LIGHT_BYTE) ^ SLIDER_STARTS);
}

TilePos mirror_pos(uint8_t sliders) {
    constexpr TilePos rail = positions::SunkenMirrorRailRegion.origin;
    return {rail.area, (uint8_t)(rail.x + ((sliders >> 4) & 3)), rail.y};
}

TilePos west_pos(uint8_t sliders) {
    constexpr TilePos rail = positions::SunkenShutterRailWestRegion.origin;
    return {rail.area, (uint8_t)(rail.x + ((sliders >> 6) & 1)), rail.y};
}

TilePos north_pos(uint8_t sliders) {
    constexpr TilePos rail = positions::SunkenShutterRailNorthRegion.origin;
    return {rail.area, rail.x, (uint8_t)(rail.y + (sliders >> 7))};
}

// Records that a piece has come to rest on `cell`.
void rest_piece(uint8_t piece, TilePos cell) {
    if(piece < BLOCK_COUNT) {
        game.transient_bits.write_byte((uint16_t)(BLOCK_BYTE + piece),
                                       (uint8_t)(board_cell(cell) ^ BLOCK_STARTS[piece]));
        return;
    }
    uint8_t const index = cell_in(piece_bounds(piece), cell);
    uint8_t cells = (uint8_t)(state_byte(LIGHT_BYTE) ^ SLIDER_STARTS);
    if(piece == BLOCK_COUNT)
        cells = (uint8_t)((cells & ~slider_cells(3, 0, 0)) | slider_cells(index, 0, 0));
    else if(piece == BLOCK_COUNT + 1)
        cells = (uint8_t)((cells & ~slider_cells(0, 1, 0)) | slider_cells(0, index, 0));
    else
        cells = (uint8_t)((cells & ~slider_cells(0, 0, 1)) | slider_cells(0, 0, index));
    game.transient_bits.write_byte(LIGHT_BYTE, (uint8_t)(cells ^ SLIDER_STARTS));
}

PixelPos pixels(TilePos cell) {
    return {(uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE)};
}

// The blocks are home once each rests on a seal. No two share a cell, so every seal then holds one.
void check_blocks() {
    for(uint8_t i = 0; i < BLOCK_COUNT; ++i)
        if(!positions::SunkenSealsRegion.contains(piece_pos(i)))
            return;
    game.set_flag(FLAG_SUNKEN_BLOCKS_SOLVED);
    sfx_play(SFX_ORB_LIGHT, SFX_GRIND_OPEN);
}

bool check_light() {
    if(light_state() != SOLUTION)
        return false;
    game.set_flag(FLAG_SUNKEN_LIGHT_SOLVED);
    sfx_play(SFX_ORB_LIGHT, SFX_GRIND_OPEN);
    return true;
}

// A step onto a plate while the cell is shut.
void step_plate(uint8_t plate) {
    game.transient_bits.toggle_flag((uint16_t)(PLATE_BIT + plate));
    if(game.transient_bits.read_bits(PLATE_BIT, PLATE_COUNT) == PLATE_PATTERN) {
        game.set_flag(FLAG_EXPLORER_FREED);
        // The last plate is heard to sink, and then the bars to grind open.
        sfx_play(SFX_PLATE_DOWN, SFX_GRIND_OPEN);
        return;
    }
    sfx_play(plate_lit(plate) ? SFX_PLATE_DOWN : SFX_PLATE_UP);
}

} // namespace

TilePos piece_pos(uint8_t piece) {
    if(piece < BLOCK_COUNT) {
        // The seals lie along one row, so the solved blocks take its cells in turn.
        uint8_t const cell =
            game.get_flag(FLAG_SUNKEN_BLOCKS_SOLVED)
                ? (uint8_t)(board_cell(positions::SunkenSealsRegion.origin) + piece)
                : (uint8_t)(state_byte((uint8_t)(BLOCK_BYTE + piece)) ^ BLOCK_STARTS[piece]);
        constexpr TilePos origin = positions::SunkenBlockBoardRegion.origin;
        return {origin.area, (uint8_t)(origin.x + (cell & 15)), (uint8_t)(origin.y + (cell >> 4))};
    }
    uint8_t const sliders = sliders_now();
    if(piece == BLOCK_COUNT)
        return mirror_pos(sliders);
    return piece == BLOCK_COUNT + 1 ? west_pos(sliders) : north_pos(sliders);
}

uint8_t moving_piece() {
    uint8_t const move = state_byte(MOVE_BYTE);
    return move && state_byte(FRAME_BYTE) ? (uint8_t)((move - 1) / 4) : PIECE_COUNT;
}

// Out of line, like show_sliders: every chunk of the chamber shares it.
RPG_NOINLINE void show_blocks() {
    uint8_t const moving = moving_piece();
    for(uint8_t i = 0; i < BLOCK_COUNT; ++i) {
        if(i == moving)
            continue;
        TilePos const pos = piece_pos(i);
        set_tile(pos, positions::SunkenSealsRegion.contains(pos) ? DUNGEON_TILE_STONE_BLOCK_SET
                                                                 : DUNGEON_TILE_STONE_BLOCK);
    }
}

RPG_NOINLINE void show_sliders() {
    uint8_t const moving = moving_piece(), sliders = sliders_now();
    if(moving != BLOCK_COUNT)
        set_tile(mirror_pos(sliders), DUNGEON_TILE_SLIDING_MIRROR);
    if(moving != BLOCK_COUNT + 1)
        set_tile(west_pos(sliders), DUNGEON_TILE_STONE_BLOCK);
    if(moving != BLOCK_COUNT + 2)
        set_tile(north_pos(sliders), DUNGEON_TILE_STONE_BLOCK);
}

RPG_NOINLINE void push_piece(uint8_t first, uint8_t end) {
    TilePos const faced = faced_cell();
    // Every piece at rest is drawn, so the faced tile tells whether there is one to look for.
    uint8_t const tile = cached_tile(faced);
    if(tile != DUNGEON_TILE_STONE_BLOCK && tile != DUNGEON_TILE_STONE_BLOCK_SET &&
       tile != DUNGEON_TILE_SLIDING_MIRROR)
        return;
    // A solved chamber's pieces stay where they are.
    if(game.get_flag(solved_flag(first)))
        return;
    for(uint8_t i = first; i < end; ++i) {
        if(piece_pos(i) != faced)
            continue;
        game.can_interact = true;
        if(!(frame_pressed & BTN_A))
            return;
        frame_pressed &= (uint8_t)~BTN_A;
        TilePos const to = next_cell(faced, game.player.facing);
        if(state_byte(MOVE_BYTE) || !piece_bounds(i).contains(to)) {
            sfx_play(SFX_ERROR);
            return;
        }
        game.transient_bits.write_byte(MOVE_BYTE, (uint8_t)(1 + 4 * i + game.player.facing));
        return;
    }
}

RPG_NOINLINE void advance_push() {
    uint8_t const move = state_byte(MOVE_BYTE);
    if(!move)
        return;
    uint8_t const piece = (uint8_t)((move - 1) / 4);
    DIRECTION const dir = (DIRECTION)((move - 1) % 4);
    TilePos const from = piece_pos(piece);
    TilePos const to = next_cell(from, dir);
    uint8_t elapsed = state_byte(FRAME_BYTE);
    NPC_ID actor;
    if(!elapsed) {
        // The cell ahead takes the piece only if nothing stands there. A drain takes none.
        uint8_t const tile = cached_tile(to);
        actor = NPC_NONE;
        if(!tile_solid(tile) && !tile_portal(tile) && tile != DUNGEON_TILE_FLOOR_GRATE &&
           !player_foot_overlaps({to, 1, 1}) && !npc_square_occupied(pixels(to)))
            actor = npc_static_spawn({pixels(from), piece == BLOCK_COUNT
                                                        ? (uint8_t)NPC_STATIC_SLIDING_MIRROR
                                                        : (uint8_t)NPC_STATIC_STONE_BLOCK});
        if(!actor) {
            game.transient_bits.write_byte(MOVE_BYTE, 0);
            sfx_play(SFX_ERROR);
            return;
        }
        npc_static_reserve(actor, pixels(to));
        game.transient_bits.write_bits(ACTOR_BIT, ACTOR_BITS, (uint8_t)(actor - NPC_MANUAL_FIRST));
        sfx_play(SFX_BOULDER_ROLL);
    } else {
        actor = (NPC_ID)(NPC_MANUAL_FIRST + (state_byte(ACTOR_BIT / 8) & ((1u << ACTOR_BITS) - 1)));
    }

    if(++elapsed == TILE) {
        rest_piece(piece, to);
        game.transient_bits.write_byte(MOVE_BYTE, 0);
        game.transient_bits.write_byte(FRAME_BYTE, 0);
        game.transient_bits.write_bits(ACTOR_BIT, ACTOR_BITS, 0);
        npc_static_retire(actor);
        if(piece < BLOCK_COUNT)
            check_blocks();
        else
            check_light();
        return;
    }
    game.transient_bits.write_byte(FRAME_BYTE, elapsed);
    PixelPos position = pixels(from);
    if(dir == NORTH)
        position.y -= elapsed;
    else if(dir == EAST)
        position.x += elapsed;
    else if(dir == SOUTH)
        position.y += elapsed;
    else
        position.x -= elapsed;
    npc_static_place(actor, position);
}

uint8_t light_state() {
    if(game.get_flag(FLAG_SUNKEN_LIGHT_SOLVED))
        return SOLUTION;
    uint8_t const sliders = sliders_now();
    return light_state_of(state_byte(LIGHT_BYTE) & 15, (sliders >> 4) & 3, (sliders >> 6) & 1,
                          sliders >> 7);
}

// Out of line: every chunk of the chamber shares it.
RPG_NOINLINE void show_beam() {
    // The picture's rows are found by a 16-bit offset: indexing the array takes a wide multiply.
    uint16_t const layout = (uint16_t)(BEAMS.picture[light_state()] * BEAM.height);
    overlay_copy_rows(BEAM, reinterpret_cast<uint8_t const PROGMEM*>(BEAMS.layout) + layout,
                      reinterpret_cast<uint8_t const PROGMEM*>(BEAMS.rows));
}

// Out of line: every turning mirror shares it.
RPG_NOINLINE void turn_mirror(uint8_t mirror) {
    game.transient_bits.toggle_flag((uint16_t)(MIRROR_BIT + mirror));
    if(!check_light())
        sfx_play(game.transient_bits.get_flag((uint16_t)(MIRROR_BIT + mirror)) ? SFX_LEVER_ON
                                                                               : SFX_LEVER_OFF);
}

// One pass over the board: a call and an edit for each plate cost the cell's hall too much.
RPG_NOINLINE void show_plates() {
    static_assert(PLATE_BIT == 55 && PLATE_COUNT == 9, "the plates end byte 6 and fill byte 7");
    uint16_t const lit = game.get_flag(FLAG_EXPLORER_FREED)
                             ? PLATE_PATTERN
                             : (uint16_t)(state_byte(PLATE_BIT / 8) >> (PLATE_BIT % 8) |
                                          state_byte(PLATE_BIT / 8 + 1) << 1);
    set_tiles<positions::SunkenPlatesRegion>(lit, DUNGEON_TILE_PRESSURE_PLATE_DOWN);
}

bool plate_lit(uint8_t plate) {
    if(game.get_flag(FLAG_EXPLORER_FREED))
        return (PLATE_PATTERN >> plate & 1) != 0;
    return game.transient_bits.get_flag((uint16_t)(PLATE_BIT + plate));
}

// Out of line: only a traveler who walks on the board comes here.
RPG_NOINLINE void walk_plates() {
    constexpr TileRegion board = positions::SunkenPlatesRegion;
    TilePos const on{board.origin.area, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                     (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)};
    // Only the step that enters a plate counts.
    if(on != game.previous_player_tile && !game.get_flag(FLAG_EXPLORER_FREED))
        step_plate(cell_in(board, on));
}

} // namespace sunken_hall
