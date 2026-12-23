#ifndef LOGIC_MARCH_BOARD_H
#define LOGIC_MARCH_BOARD_H

#include "chunk.h"
#include "map_positions.h"

// Sir Bertram's marching orders (quests/unbeatable.h). Alden faces Sir Bertram and presses A, and
// Sir Bertram marches the way that Alden faces until something stops him. Jets of steam and wind
// bar Alden's way and not Sir Bertram's: he is knocked flat, gets up, and marches on. A jet stops
// at whoever stands in it, so all the way through it he shields everything beyond him. He holds a
// plate down while he stands on it, and tears a web by marching into it, which stops him there.
// His sister Linnet takes orders on the last board as he does, and her pot lid turns a jet that
// meets her from the side: it leaves the way that she faces.
//
// Alden stands still while either of them marches, so nobody can run past a jet in that moment. No
// jet ever harms him, and one that starts where he stands stops at him.
//
// Four boards share this module, one in each cave of the quest. From every arrangement of each
// board either the way on or the way out can be reached, and leaving the cave sets the board out
// afresh (tests/test_march_board.cpp).
namespace march_board {

enum BOARD : uint8_t { BOARD_TARN, BOARD_TOR, BOARD_CRAG, BOARD_STRAND, BOARD_COUNT };
enum PIECE : uint8_t { PIECE_BERTRAM, PIECE_LINNET, PIECE_LIMIT };

inline constexpr uint8_t WEB_LIMIT = 2, SPOUT_LIMIT = 3, BOARD_ROWS = 9;
// A cell of a board is its row times 16 plus its column, from the region's northwest corner.
inline constexpr uint8_t NO_CELL = 0xFF;

inline constexpr TileRegion REGIONS[BOARD_COUNT] = {
    positions::TarnBoardRegion, positions::TorBoardRegion, positions::CragBoardRegion,
    positions::StrandBoardRegion};

struct Board {
    uint8_t area, x, y;
    uint8_t start[PIECE_LIMIT];
    uint8_t plate, gate;   // The plate holds the gate open.
    uint8_t valve;         // A plate that shuts the first spout until the traveler leaves.
    uint8_t goal;          // Standing here opens the board for good.
    uint8_t web[WEB_LIMIT];
    uint8_t spout[SPOUT_LIMIT], blows[SPOUT_LIMIT]; // Which way each spout blows, a DIRECTION.
    // One bit per cell, column 0 lowest: the floor. Gates and webs are floor, and bar it themselves.
    uint16_t floor[BOARD_ROWS];
};

extern Board const PROGMEM BOARDS[BOARD_COUNT];
// The floor that neither of them marches onto: the ways in and out, and the valve.
struct ClearRows {
    uint16_t rows[BOARD_ROWS];
};
extern ClearRows const PROGMEM KEPT_CLEAR[BOARD_COUNT];

template <TilePos POS> consteval uint8_t board_at() {
    uint8_t board = 0;
    while(board < BOARD_COUNT && !REGIONS[board].contains(POS))
        ++board;
    return board;
}

// Whether a board is open for good, and whether one of them is on it.
bool solved(uint8_t board);
bool present(uint8_t board, uint8_t piece);
// Where one of them stands, or comes to rest at the end of the march, and which way they face.
uint8_t piece_cell(uint8_t board, uint8_t piece);
DIRECTION piece_facing(uint8_t piece);
// Where a march in this direction would end: the cell where they stand if they cannot take a step.
uint8_t landing(uint8_t board, uint8_t piece, DIRECTION dir);
// Whether somebody is on the march.
bool marching();

void show(uint8_t board);     // Tiles stage: the jets, the plates, the gate, the webs, and the two.
void advance(uint8_t board);  // Gameplay stage: the march, the plates, and the way on.
void interact(uint8_t board); // Dialog stage: an order.

} // namespace march_board

#endif
