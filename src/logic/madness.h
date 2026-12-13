#pragma once

#include "rpg.h"

namespace madness {

inline DIRECTION facing(FLAG idol) {
    return (DIRECTION)((SOUTH + game.flags.read_bits(idol, 2)) & 3);
}

inline bool aligned(FLAG idol) {
    return facing(idol) == (idol == FLAG_WEST_IDOL ? EAST : idol == FLAG_EAST_IDOL ? WEST : NORTH);
}

inline bool open() {
    return aligned(FLAG_WEST_IDOL) && aligned(FLAG_EAST_IDOL) && aligned(FLAG_SOUTH_IDOL);
}

inline uint8_t round() {
    return game.get_flag(FLAG_MALREC_BEATEN)    ? 3
           : game.get_flag(FLAG_SECOND_SUMMONS) ? 2
           : game.get_flag(FLAG_FIRST_SUMMONS)  ? 1
                                                : 0;
}

void turn(FLAG idol);
void treasure();
void circle();
void erase_circle();
void home();
void visit();
void won();

} // namespace madness
