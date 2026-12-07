#ifndef LOGIC_SUNKEN_HALL_H
#define LOGIC_SUNKEN_HALL_H

#include "map_positions.h"
#include "rpg.h"
#include "tile_ids.h"

// The three puzzles of the sunken hall (area_sunken_hall.h). Each starts afresh on every visit
// until it is solved, which a world flag records for good. No state can trap the traveler.
//
// The block chamber: three stone blocks to be pushed onto three seals. Facing a block and pressing
// A pushes it one cell away. No block can be pushed onto a drain grate, which keeps both doorways
// clear. Blocks on all three seals set FLAG_SUNKEN_BLOCKS_SOLVED and open the gate east.
//
// The light chamber: a source casts a beam east, and both crystals must hold it at once. Four
// mirrors turn, as in the laser vault. A fixed splitter passes the beam on and also turns it. A
// mirror and two shutter stones slide along rails, pushed as the blocks are. The one arrangement
// that lights both crystals sets FLAG_SUNKEN_LIGHT_SOLVED and opens the gate west.
//
// The cell's hall: nine plates, each of which toggles when it is stepped on and touches no other.
// The outer eight lit and the middle one dark sets FLAG_EXPLORER_FREED, which opens the cell and
// the barred way back to the entrance.

namespace sunken_hall {

// The layout of game.transient_bits. Every frame reads the puzzles, so each value that it reads is
// a whole byte or part of one: reading a run of bits costs far more. A cell is stored as an
// exclusive-or with where it starts, so clear bits are a fresh visit.
//
//   byte 0     the turned mirrors in bits 0-3, and the cells of the sliding mirror and the two
//              shutters along their rails in bits 4-5, 6, and 7
//   bytes 1-3  the cells of the three blocks, each 16 * row + column on the block board
//   byte 4     the push in progress: 1 + 4 * piece + direction, or 0 for none
//   byte 5     its frame
//   bits 48-52 its actor
//   bits 55-63 the plates
inline constexpr uint8_t MIRROR_BIT = 0, MIRROR_COUNT = 4;
inline constexpr uint8_t BLOCK_COUNT = 3, SLIDER_COUNT = 3,
                         PIECE_COUNT = BLOCK_COUNT + SLIDER_COUNT;
inline constexpr uint8_t LIGHT_BYTE = 0, BLOCK_BYTE = 1, MOVE_BYTE = BLOCK_BYTE + BLOCK_COUNT;
inline constexpr uint8_t FRAME_BYTE = MOVE_BYTE + 1;
inline constexpr uint8_t ACTOR_BIT = (FRAME_BYTE + 1) * 8, ACTOR_BITS = 5;
inline constexpr uint8_t PLATE_BIT = 55;
inline constexpr uint8_t PLATE_SIDE = 3, PLATE_COUNT = PLATE_SIDE * PLATE_SIDE;
static_assert(MIRROR_BIT + MIRROR_COUNT <= 4 && ACTOR_BIT + ACTOR_BITS <= PLATE_BIT &&
              PLATE_BIT + PLATE_COUNT <= RPG_TRANSIENT_BITS);

// Every plate but the middle one.
inline constexpr uint16_t PLATE_PATTERN = ((1u << PLATE_COUNT) - 1) & ~(1u << (PLATE_COUNT / 2));

constexpr uint8_t cell_in(TileRegion bounds, TilePos pos) {
    return (uint8_t)((pos.y - bounds.origin.y) * bounds.width + (pos.x - bounds.origin.x));
}

constexpr TilePos cell_at(TileRegion bounds, uint8_t cell) {
    return {bounds.origin.area, (uint8_t)(bounds.origin.x + cell % bounds.width),
            (uint8_t)(bounds.origin.y + cell / bounds.width)};
}

// A block's cell on the board, which takes no division to turn back into a position.
constexpr uint8_t board_cell(TilePos pos) {
    constexpr TileRegion board = positions::SunkenBlockBoardRegion;
    return (uint8_t)(16 * (pos.y - board.origin.y) + (pos.x - board.origin.x));
}

static_assert(positions::SunkenBlockBoardRegion.width <= 16 &&
                  positions::SunkenBlockBoardRegion.height <= 16,
              "a block's cell packs into one byte");
static_assert(positions::SunkenSealsRegion.height == 1 &&
                  positions::SunkenSealsRegion.width == BLOCK_COUNT,
              "a solved chamber shows its blocks along the row of seals");

inline constexpr uint8_t PROGMEM BLOCK_STARTS[BLOCK_COUNT] = {board_cell(positions::SunkenBlockA),
                                                              board_cell(positions::SunkenBlockB),
                                                              board_cell(positions::SunkenBlockC)};

// The sliders are the mirror and the two shutters, each a cell along a rail one tile wide: the
// mirror and the west shutter slide east and west, and the north shutter north and south. Their
// rails and cells are constants of the code, since the tile pass places them on every frame and a
// table of them in program memory costs far more to read.
static_assert(positions::SunkenMirrorRailRegion.height == 1 &&
                  positions::SunkenMirrorRailRegion.width == 3 &&
                  positions::SunkenShutterRailWestRegion.height == 1 &&
                  positions::SunkenShutterRailWestRegion.width == 2 &&
                  positions::SunkenShutterRailNorthRegion.width == 1 &&
                  positions::SunkenShutterRailNorthRegion.height == 2,
              "the sliders' rails");

inline constexpr uint8_t MIRROR_START =
    cell_in(positions::SunkenMirrorRailRegion, positions::SunkenSlidingMirror);
inline constexpr uint8_t WEST_START =
    cell_in(positions::SunkenShutterRailWestRegion, positions::SunkenShutterWest);
inline constexpr uint8_t NORTH_START =
    cell_in(positions::SunkenShutterRailNorthRegion, positions::SunkenShutterNorth);
inline constexpr uint8_t MIRROR_GOAL = 0, WEST_GOAL = 0, NORTH_GOAL = 1;

// The sliders' cells as byte 0 lays them out, in its bits 4-7.
constexpr uint8_t slider_cells(uint8_t mirror, uint8_t west, uint8_t north) {
    return (uint8_t)(mirror << 4 | west << 6 | north << 7);
}

inline constexpr uint8_t SLIDER_STARTS = slider_cells(MIRROR_START, WEST_START, NORTH_START);
inline constexpr uint8_t SLIDER_GOALS = slider_cells(MIRROR_GOAL, WEST_GOAL, NORTH_GOAL);

// The smallest region that holds two others.
constexpr TileRegion enclosing(TileRegion a, TileRegion b) {
    uint8_t const left = a.origin.x < b.origin.x ? a.origin.x : b.origin.x;
    uint8_t const top = a.origin.y < b.origin.y ? a.origin.y : b.origin.y;
    int const right =
        a.origin.x + a.width > b.origin.x + b.width ? a.origin.x + a.width : b.origin.x + b.width;
    int const bottom = a.origin.y + a.height > b.origin.y + b.height ? a.origin.y + a.height
                                                                     : b.origin.y + b.height;
    return {{a.origin.area, left, top}, (uint8_t)(right - left), (uint8_t)(bottom - top)};
}

// The tiles around the three rails, which are all that show_sliders draws.
inline constexpr TileRegion RAILS = enclosing(
    positions::SunkenMirrorRailRegion,
    enclosing(positions::SunkenShutterRailWestRegion, positions::SunkenShutterRailNorthRegion));

// The turning mirrors, in the order of their bits, and whether each rests as "\" or "/".
struct TurningMirror {
    TilePos pos;
    bool backslash;
};

inline constexpr TurningMirror TURNING[MIRROR_COUNT] = {
    {positions::SunkenMirrorA, true},
    {positions::SunkenMirrorB, false},
    {positions::SunkenMirrorC, false},
    {positions::SunkenMirrorD, true},
};

// The arrangements of the light chamber: the turned mirrors in the low four bits, then the cell of
// the sliding mirror and of each shutter.
inline constexpr uint8_t MIRROR_RAIL_CELLS = 3, SHUTTER_CELLS = 2;
inline constexpr uint8_t LIGHT_STATES =
    (1 << MIRROR_COUNT) * MIRROR_RAIL_CELLS * SHUTTER_CELLS * SHUTTER_CELLS;

constexpr uint8_t light_state_of(uint8_t turned, uint8_t rail, uint8_t west, uint8_t north) {
    return (uint8_t)(turned + (1 << MIRROR_COUNT) *
                                  (rail + MIRROR_RAIL_CELLS * (west + SHUTTER_CELLS * north)));
}

// The tiles that the beam can show on: the light chamber with its walls.
inline constexpr TileRegion BEAM = positions::SunkenBeamRegion;

// Pieces are numbered with the blocks first and then the sliders. Where one stands as the puzzles
// stand.
TilePos piece_pos(uint8_t piece);
// The piece that is on its way to the next cell, or PIECE_COUNT.
uint8_t moving_piece();

// Tile pass: draw the blocks, and the sliders, where they rest.
void show_blocks();
void show_sliders();
// Dialog stage: the traveler who faces one of those pieces and presses A queues its push.
void push_piece(uint8_t first, uint8_t end);

// Whether a push is queued or under way. The handlers test it inline, since every chunk of both
// chambers would otherwise judge on each frame whether it is the one to advance a push.
inline bool pushing() {
    return game.transient_bits.read_byte(MOVE_BYTE) != 0;
}

// Gameplay stage: carries the push in progress one frame on.
void advance_push();

// The arrangement of the light chamber now. A solved chamber holds the one that solved it.
uint8_t light_state();
// Shows what is in view of the beam.
void show_beam();
// Turns a mirror of the unsolved chamber.
void turn_mirror(uint8_t mirror);

bool plate_lit(uint8_t plate);
// Tile pass: the lit plates show pressed.
void show_plates();
// Gameplay stage, while the traveler walks on the board: a step onto a plate of the shut cell
// toggles it.
void walk_plates();

} // namespace sunken_hall

#endif
