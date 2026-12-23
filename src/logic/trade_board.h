#ifndef LOGIC_TRADE_BOARD_H
#define LOGIC_TRADE_BOARD_H

#include "chunk.h"
#include "map_positions.h"

// The showman's practice hats (quests/vanishing_act.h). A hat hangs on a post, and the scarecrow
// that wears its twin stands somewhere on the same board. Alden faces a post and presses A, and he
// and that scarecrow trade places. He pushes a scarecrow one cell by facing it and pressing A. A
// scarecrow goes on through a hollow cabinet, drifts with a current to the
// shoals and across them, and holds a pressure plate down, and Alden can do none of the three.
//
// The hats and scarecrows are on their boards from the start, and answer only to a traveler who
// carries the silk rose from the weaver's house.
//
// Four boards share this module: the cellar of the old fold, the river's islets, and two rooms of
// the Hall of Cabinets. From every arrangement of each board the way on and the way back can both
// be reached (tests/test_trade_board.cpp).
namespace trade_board {

enum BOARD : uint8_t { BOARD_FOLD, BOARD_RIVER, BOARD_HALL_ONE, BOARD_HALL_TWO, BOARD_COUNT };

inline constexpr uint8_t PIECE_LIMIT = 3, POST_LIMIT = 6, PLATE_LIMIT = 2, GATE_LIMIT = 3;
inline constexpr uint8_t BOARD_ROWS = 13;
// A cell of a board is its row times 16 plus its column, from the region's northwest corner.
inline constexpr uint8_t NO_CELL = 0xFF;

inline constexpr TileRegion REGIONS[BOARD_COUNT] = {
    positions::FoldBoardRegion, positions::RiverBoardRegion, positions::HallBoardOneRegion,
    positions::HallBoardTwoRegion};

// What drawing a board needs. show() copies it from flash whole, because single reads are slow.
struct BoardProps {
    uint8_t area, x, y;
    uint8_t pieces;
    uint8_t start[PIECE_LIMIT];
    uint8_t plate[PLATE_LIMIT];
    uint8_t gate[GATE_LIMIT], gate_plate[GATE_LIMIT];
};

struct Board : BoardProps {
    uint8_t post[POST_LIMIT], post_piece[POST_LIMIT]; // The scarecrow that each post's hat calls.
    // One bit per cell, column 0 lowest: where a scarecrow comes to rest, what it goes straight
    // through, and the water that carries it south and east.
    uint16_t rest[BOARD_ROWS], creep[BOARD_ROWS], south[BOARD_ROWS], east[BOARD_ROWS];
};

extern Board const PROGMEM BOARDS[BOARD_COUNT];

template <TilePos POS> consteval uint8_t board_at() {
    uint8_t board = 0;
    while(board < BOARD_COUNT && !REGIONS[board].contains(POS))
        ++board;
    return board;
}

// Where a scarecrow stands now, and where one pushed off a cell comes to rest: NO_CELL if the push
// is refused.
uint8_t piece_cell(uint8_t board, uint8_t piece);
uint8_t landing(uint8_t board, uint8_t cell, DIRECTION dir);
// Whether a plate is down, under a scarecrow or under Alden's foot.
bool plate_held(uint8_t board, uint8_t plate);

inline bool pushing() {
    return (game.transient_bits.read_byte(6) & 15) != 0;
}

void show(uint8_t board);     // Tiles stage.
void interact(uint8_t board); // Dialog stage: a hat or a push.
void advance_push();          // Gameplay stage.
void step(uint8_t board);     // Gameplay stage: the noise of the plates.

} // namespace trade_board

#endif
