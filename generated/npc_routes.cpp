/* Generated from TMX/TSX; do not edit. */

#include "npc_routes.h"
static constexpr RoutePoint PROGMEM BramStepsAside_POINTS[] = {
    {45, 28},
    {45, 30},
    {47, 30},
};
static constexpr NpcRoute PROGMEM BramStepsAside_ROUTE{BramStepsAside_POINTS, 3, ROUTE_ONCE, 0, 1};
static constexpr RoutePoint PROGMEM GarrickToBridge_POINTS[] = {
    {29, 53},
    {36, 53},
    {36, 47},
    {33, 47},
    {33, 44},
    {31, 44},
    {31, 40},
    {34, 40},
    {34, 38},
    {40, 38},
    {40, 36},
    {45, 36},
    {45, 30},
    {44, 30},
};
static constexpr NpcRoute PROGMEM GarrickToBridge_ROUTE{GarrickToBridge_POINTS, 14, ROUTE_ONCE, 0, 1};
static constexpr RoutePoint PROGMEM GarrickToRuins_POINTS[] = {
    {12, 52},
    {18, 52},
    {18, 53},
    {22, 53},
    {22, 54},
    {27, 54},
    {27, 53},
    {29, 53},
};
static constexpr NpcRoute PROGMEM GarrickToRuins_ROUTE{GarrickToRuins_POINTS, 8, ROUTE_ONCE, 0, 1};
static constexpr RoutePoint PROGMEM GarrickWalksHome_POINTS[] = {
    {44, 30},
    {45, 30},
    {45, 15},
    {42, 15},
    {42, 14},
    {40, 14},
    {40, 11},
    {41, 11},
    {41, 9},
};
static constexpr NpcRoute PROGMEM GarrickWalksHome_ROUTE{GarrickWalksHome_POINTS, 9, ROUTE_ONCE, 0, 1};
static constexpr RoutePoint PROGMEM InnGuestPace_POINTS[] = {
    {74, 2},
    {76, 2},
};
static constexpr NpcRoute PROGMEM InnGuestPace_ROUTE{InnGuestPace_POINTS, 2, ROUTE_REVERSE, 96, 2};
static constexpr RoutePoint PROGMEM GarrickLeavesTower_POINTS[] = {
    {5, 4},
    {4, 4},
    {4, 7},
};
static constexpr NpcRoute PROGMEM GarrickLeavesTower_ROUTE{GarrickLeavesTower_POINTS, 3, ROUTE_ONCE, 0, 8};
NpcRoute const PROGMEM* npc_route(uint8_t id) {
    switch(id) {
        case 1: return &BramStepsAside_ROUTE;
        case 3: return &GarrickToBridge_ROUTE;
        case 4: return &GarrickToRuins_ROUTE;
        case 5: return &GarrickWalksHome_ROUTE;
        case 6: return &InnGuestPace_ROUTE;
        case 2: return &GarrickLeavesTower_ROUTE;
        default: return nullptr;
    }
}
