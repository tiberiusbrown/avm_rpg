/* Generated from TMX/TSX; do not edit. */

#pragma once
#include "npc.h"
namespace routes {
inline constexpr uint8_t BramStepsAside = 1;
inline constexpr uint8_t GarrickToBridge = 3;
inline constexpr uint8_t GarrickToRuins = 4;
inline constexpr uint8_t GarrickWalksHome = 5;
inline constexpr uint8_t NessaPace = 7;
inline constexpr uint8_t InnGuestPace = 6;
inline constexpr uint8_t GarrickLeavesTower = 2;
constexpr uint8_t area_for(uint8_t id) {
    switch(id) {
        case 1: return 1;
        case 3: return 1;
        case 4: return 1;
        case 5: return 1;
        case 7: return 1;
        case 6: return 2;
        case 2: return 8;
        default: return 0;
    }
}
}
