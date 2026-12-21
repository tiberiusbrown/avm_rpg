/* Generated from TMX/TSX; do not edit. */

#pragma once
#include "npc.h"
namespace routes {
inline constexpr uint8_t BramStepsAside = 1;
inline constexpr uint8_t CourtyardPatrolRoute = 2;
inline constexpr uint8_t EastRoadPatrolNorthRoute = 3;
inline constexpr uint8_t EastRoadPatrolSouthRoute = 4;
inline constexpr uint8_t GarrickToBridge = 6;
inline constexpr uint8_t GarrickToRuins = 7;
inline constexpr uint8_t GarrickWalksHome = 8;
inline constexpr uint8_t KeepLawnPatrolRoute = 10;
inline constexpr uint8_t VenlorRoadPatrolRoute = 11;
inline constexpr uint8_t InnGuestPace = 9;
inline constexpr uint8_t GarrickLeavesTower = 5;
constexpr uint8_t area_for(uint8_t id) {
    switch(id) {
        case 1: return 1;
        case 2: return 1;
        case 3: return 1;
        case 4: return 1;
        case 6: return 1;
        case 7: return 1;
        case 8: return 1;
        case 10: return 1;
        case 11: return 1;
        case 9: return 2;
        case 5: return 8;
        default: return 0;
    }
}
}
