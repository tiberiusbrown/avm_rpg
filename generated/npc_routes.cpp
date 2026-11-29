/* Generated from TMX/TSX; do not edit. */

#include "npc_routes.h"
static constexpr RoutePoint PROGMEM InnGuestPace_POINTS[] = {
    {74, 2},
    {76, 2},
};
static constexpr NpcRoute PROGMEM InnGuestPace_ROUTE{InnGuestPace_POINTS, 2, ROUTE_REVERSE, 96, 2};
NpcRoute const PROGMEM* npc_route(uint8_t id) {
    switch(id) {
        case 1: return &InnGuestPace_ROUTE;
        default: return nullptr;
    }
}
