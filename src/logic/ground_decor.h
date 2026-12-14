#ifndef LOGIC_GROUND_DECOR_H
#define LOGIC_GROUND_DECOR_H

#include "handler_defaults.h"
#include "overlay.h"

// Walkable decorations that appear in a place or two, laid on the overlay over ordinary ground so
// that they take no atlas cells. A map point with one of these handlers marks each cell. Handlers
// named decor_ lay their frame always, and the map previews show it too.

namespace handler_impl {

#define RPG_GROUND_DECOR(handler, frame)                                                           \
    template <TilePos POS> void handler(Tiles<POS>) {                                              \
        set_overlay(POS, frame);                                                                   \
    }

// The mark burned into the ground among the ruin's stones.
RPG_GROUND_DECOR(decor_scorch_north_west, OVERLAY_SCORCH_NORTH_WEST)
RPG_GROUND_DECOR(decor_scorch_north_east, OVERLAY_SCORCH_NORTH_EAST)
RPG_GROUND_DECOR(decor_scorch_south_west, OVERLAY_SCORCH_SOUTH_WEST)
RPG_GROUND_DECOR(decor_scorch_south_east, OVERLAY_SCORCH_SOUTH_EAST)
// The torn ends and the one turn of the quarry's track, which the straight rails join.
RPG_GROUND_DECOR(decor_rail_end_north, OVERLAY_RAIL_END_NORTH)
RPG_GROUND_DECOR(decor_rail_end_south, OVERLAY_RAIL_END_SOUTH)
RPG_GROUND_DECOR(decor_rail_end_east, OVERLAY_RAIL_END_EAST)
RPG_GROUND_DECOR(decor_rail_end_west, OVERLAY_RAIL_END_WEST)
RPG_GROUND_DECOR(decor_rail_east_north, OVERLAY_RAIL_EAST_NORTH)

RPG_GROUND_DECOR(decor_wheel_rut, OVERLAY_WHEEL_RUT)
// The two sets of steps beside the camp, then only the watchman's boots.
RPG_GROUND_DECOR(decor_camp_footprints, OVERLAY_CAMP_FOOTPRINTS)
RPG_GROUND_DECOR(decor_camp_bootprints, OVERLAY_CAMP_BOOTPRINTS)

#undef RPG_GROUND_DECOR

} // namespace handler_impl

#endif
