#ifndef LOGIC_LOCK_BOARD_H
#define LOGIC_LOCK_BOARD_H

#include "chunk.h"
#include "map_positions.h"

// The walk-in locks of The Backward Burglar (quests/backward_burglar.h). Stone pins stand in the
// way, and each plate carries the mark of the pins that it moves. Whatever steps on a plate flips
// every pin with its mark: a raised pin drops, and a lowered one rises. A pin never rises beneath
// anything, and waits until it is clear.
//
// Alden steps on the plates of every lock. The others add one thing that does so for him or that he
// has to steer:
//   - The lake's raft drifts around its moat with the current, clockwise, until a raised pin stops
//     it, and he crosses the water on it. It waits while he stands on it.
//   - The quarry's ore cart rolls along its rail, away from where he faces it and presses A, until
//     a raised pin or the end of the rail stops it, and flips each plate that it passes.
//   - Behind the granary's grille Bess walks to the next of her three plates each time he pulls the
//     bell cord. The last lock has her and a cart.
//
// He walks on while pins move that he can see. When fewer than half of the ones with the mark are
// in the picture, he stands still and the camera shows them. It goes with the raft, the cart, or
// Bess in the same way, only when they are out of the picture. He waits for the cart and for Bess,
// so that he cannot run past a pin that they are about to raise. The raft drifts while he walks,
// and a plate that he comes to meanwhile goes down once it rests.
//
// From every arrangement of each lock the way on or the way out can be reached, and leaving sets it
// out afresh (tests/test_lock_board.cpp). A lock that he has walked through stays open.
namespace lock_board {

enum BOARD : uint8_t {
    BOARD_MILL,
    BOARD_LAKE,
    BOARD_QUARRY,
    BOARD_GRANARY,
    BOARD_VAULT,
    BOARD_COUNT
};

enum MOVER : uint8_t { MOVER_NONE, MOVER_RAFT, MOVER_CART };

inline constexpr uint8_t PIN_LIMIT = 7, PLATE_LIMIT = 5, MARK_COUNT = 4, BESS_PLATES = 3;
inline constexpr uint8_t BOARD_ROWS = 9;
// A cell of a board is its row times 16 plus its column, from the region's northwest corner.
inline constexpr uint8_t NO_CELL = 0xFF;

inline constexpr TileRegion REGIONS[BOARD_COUNT] = {
    positions::MillBoardRegion, positions::LakeBoardRegion, positions::QuarryBoardRegion,
    positions::GranaryBoardRegion, positions::VaultBoardRegion};

struct Board {
    uint8_t area, x, y;
    uint8_t goal; // Standing here opens the lock for good.
    uint8_t pin[PIN_LIMIT], pin_mark[PIN_LIMIT];
    uint8_t raised, wet; // One bit for each pin: it starts raised, and it stands in the moat.
    uint8_t plate[PLATE_LIMIT], plate_mark[PLATE_LIMIT];
    uint8_t mover;       // MOVER.
    uint8_t mover_start; // The cell that the raft or the cart starts on.
    uint8_t first, last; // The ends of the cart's rail, or two opposite corners of the moat.
    uint8_t cord;
    uint8_t bess[BESS_PLATES], bess_mark[BESS_PLATES]; // She starts on the first.
};

extern Board const PROGMEM BOARDS[BOARD_COUNT];

template <TilePos POS> consteval uint8_t board_at() {
    uint8_t board = 0;
    while(board < BOARD_COUNT && !REGIONS[board].contains(POS))
        ++board;
    return board;
}

// Whether a lock is open for good.
bool solved(uint8_t board);
// Whether the raft, the cart, or Bess is on the move, or pins are.
bool busy();
// The marks whose pins stand the other way from how the lock was set, one bit each.
uint8_t flipped_marks();
// Where the raft or the cart is, and which of her plates Bess is on.
uint8_t mover_cell(uint8_t board);
uint8_t bess_plate();

void show(uint8_t board);     // Tiles stage: the pins, and whatever moves.
void advance(uint8_t board);  // Gameplay stage: the plates, whatever moves, and the way on.
void interact(uint8_t board); // Dialog stage: the cart and the bell cord.

} // namespace lock_board

#endif
