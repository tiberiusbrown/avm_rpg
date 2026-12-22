#pragma once

#include "map_positions.h"
#include "rpg.h"

namespace seal {
// Visit bits: the dark crystals in the low bits of byte 0 and the introduction above them, the
// patrol's clock, and the lanes whose slime has been beaten.
inline constexpr uint8_t INTRO = 3, CLOCK = 1, BEATEN = 2;

constexpr TilePos fitting(uint8_t bit) {
    if(bit == 1)
        return positions::SealWest;
    if(bit == 2)
        return positions::SealNorth;
    return positions::SealEast;
}

constexpr TilePos stance(uint8_t bit) {
    TilePos p = fitting(bit);
    if(bit == 2)
        ++p.y;
    else
        p.x += bit == 1 ? 1 : -1;
    return p;
}

inline uint8_t dark() {
    return game.transient_bits.read_bits(0, 3);
}

// The spell holds until all three crystals are dark.
inline bool interrupted(uint8_t mask) {
    return mask == 7;
}

inline uint8_t lit_count() {
    uint8_t mask = dark();
    return (uint8_t)(3 - (mask & 1) - (mask >> 1 & 1) - (mask >> 2 & 1));
}

inline bool introduced() {
    return game.transient_bits.get_flag(INTRO);
}

inline bool live() {
    return introduced() && !game.get_flag(FLAG_VENLOR_KEY) && !interrupted(dark());
}

inline uint8_t phase() {
    return game.transient_bits.read_byte(CLOCK);
}

inline bool beaten(uint8_t lane) {
    return (game.transient_bits.read_byte(BEATEN) >> lane & 1) != 0;
}

// The slimes that patrol the chamber. Each sweeps a lane back and forth, and their clocks differ.
inline constexpr uint8_t PROJECTIONS = 7;
static_assert(PROJECTIONS <= 8, "one beaten bit for each lane");
Actor projection(uint8_t tick, uint8_t lane);
TilePos nearest();
void operate(uint8_t bit);
// Marks the slime that started the fight just won, which is the one still touching the traveler.
void beat_slime();
void update();
} // namespace seal
