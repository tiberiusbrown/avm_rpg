#ifndef LOGIC_LIGHTS_OUT_CAVE_H
#define LOGIC_LIGHTS_OUT_CAVE_H

#include "rpg.h"

// The floor puzzle of the lights-out cave: Lights Out on a 3x3 board of pressure plates, walked
// instead of pressed. Plates are numbered row by row from the northwest corner, and plate i is bit
// i of game.transient_bits, set while the plate is down. Stepping onto a plate toggles it and the
// plates that share a side with it. All nine down at once solves the board for good, which
// FLAG_LIGHTS_OUT_CAVE_SOLVED records. Until then every visit starts with the plates up.
//
// The plates touch, so a step onto one in the middle passes over its neighbors first. Walking out
// the way that one came in toggles those again, which leaves only the farthest plate's step. Every
// press of the ordinary puzzle can be walked this way, so no arrangement is a dead end.
inline constexpr uint8_t LIGHTS_OUT_SIDE = 3;
inline constexpr uint8_t LIGHTS_OUT_PLATE_COUNT = LIGHTS_OUT_SIDE * LIGHTS_OUT_SIDE;
static_assert(LIGHTS_OUT_PLATE_COUNT <= TransientBits::RUN_LIMIT &&
                  LIGHTS_OUT_PLATE_COUNT <= RPG_TRANSIENT_BITS,
              "the board fits one run of transient bits");

// The plates that a step onto `plate` of a board `side` plates wide toggles. A board holds at
// most one run of transient bits, so side 4 is the largest.
constexpr uint16_t lights_out_toggles(uint8_t plate, uint8_t side = LIGHTS_OUT_SIDE) {
    uint8_t column = plate % side, row = plate / side;
    uint16_t toggles = (uint16_t)(1u << plate);
    if(column > 0)
        toggles |= (uint16_t)(1u << (plate - 1));
    if(column + 1 < side)
        toggles |= (uint16_t)(1u << (plate + 1));
    if(row > 0)
        toggles |= (uint16_t)(1u << (plate - side));
    if(row + 1 < side)
        toggles |= (uint16_t)(1u << (plate + side));
    return toggles;
}

inline bool lights_out_plate_down(uint8_t plate) {
    return game.get_flag(FLAG_LIGHTS_OUT_CAVE_SOLVED) || game.transient_bits.get_flag(plate);
}

// A step onto `plate` of an unsolved board of `count` plates, which toggles `toggles`. Putting
// every plate down sets `solved`. The cave's board and the southern mine's both use it.
void lights_out_step_plate(uint8_t plate, uint16_t toggles, uint8_t count, FLAG solved);

// A step onto `plate` of the unsolved 3x3 board of the lights-out cave.
inline void lights_out_cave_step_plate(uint8_t plate, uint16_t toggles) {
    lights_out_step_plate(plate, toggles, LIGHTS_OUT_PLATE_COUNT, FLAG_LIGHTS_OUT_CAVE_SOLVED);
}
// Rolls the boulder off the cave's entrance, which stays open from then on.
void lights_out_cave_push_boulder();

#endif
