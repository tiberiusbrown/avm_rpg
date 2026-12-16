#pragma once

#include "map_positions.h"
#include "rpg.h"

namespace seal {
inline constexpr uint8_t INTRO = 3, CLOCK = 1, INTERFERENCE = 2;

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

inline bool interrupted(uint8_t mask) {
    return mask == 3 || mask == 5 || mask == 6;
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

inline uint8_t interference() {
    return game.transient_bits.read_byte(INTERFERENCE);
}

Actor projection(uint8_t tick, bool upper);
TilePos nearest();
void operate(uint8_t bit);
void update();
} // namespace seal
