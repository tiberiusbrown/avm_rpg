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

// The plates that a step onto `plate` toggles.
constexpr uint16_t lights_out_toggles(uint8_t plate) {
    uint8_t column = plate % LIGHTS_OUT_SIDE, row = plate / LIGHTS_OUT_SIDE;
    uint16_t toggles = (uint16_t)(1u << plate);
    if(column > 0)
        toggles |= (uint16_t)(1u << (plate - 1));
    if(column + 1 < LIGHTS_OUT_SIDE)
        toggles |= (uint16_t)(1u << (plate + 1));
    if(row > 0)
        toggles |= (uint16_t)(1u << (plate - LIGHTS_OUT_SIDE));
    if(row + 1 < LIGHTS_OUT_SIDE)
        toggles |= (uint16_t)(1u << (plate + LIGHTS_OUT_SIDE));
    return toggles;
}

inline bool lights_out_plate_down(uint8_t plate) {
    return game.get_flag(FLAG_LIGHTS_OUT_CAVE_SOLVED) || game.transient_bits.get_flag(plate);
}

// A step onto `plate` of the unsolved board, which toggles `toggles`.
void lights_out_cave_step_plate(uint8_t plate, uint16_t toggles);
// Rolls the boulder off the cave's entrance, which stays open from then on.
void lights_out_cave_push_boulder();

#endif
