#ifndef LOGIC_AREA_MARKS_H
#define LOGIC_AREA_MARKS_H

#include "handler_defaults.h"
#include "map_positions.h"
#include "quests/rubbings.h"

// The burned marks of the countryside are laid on the overlay by the decor_scorch_ handlers
// (ground_decor.h). Four of them are copied for Rubbings (quests/rubbings.h): a traveler who faces
// any of a mark's four cells and presses A takes the rubbing. The marks by the mine and the ruin
// are not among the sites that the quest names, so a cell outside the four is a map error.

namespace handler_impl {

// The site of the mark that has `POS` as one of its four cells.
template <TilePos POS> consteval uint8_t rubbing_site() {
    constexpr TilePos MARKS[RUBBING_SITES] = {positions::EastMark, positions::OakMark,
                                              positions::QuarryMark, positions::RuinsMark};
    for(uint8_t site = 0; site < RUBBING_SITES; ++site)
        if(POS.area == MARKS[site].area && (uint8_t)(POS.x - MARKS[site].x) < 2 &&
           (uint8_t)(POS.y - MARKS[site].y) < 2)
            return site;
    return RUBBING_SITES;
}

#define RPG_RUBBING_MARK(handler)                                                                  \
    template <TilePos POS> void handler(Dialog<POS>) {                                             \
        static_assert(rubbing_site<POS>() < RUBBING_SITES,                                         \
                      "a scorch that Rubbings does not name");                                     \
        if(player_just_interacted<POS>())                                                          \
            rubbings_rub(rubbing_site<POS>());                                                     \
    }

RPG_RUBBING_MARK(decor_scorch_north_west)
RPG_RUBBING_MARK(decor_scorch_north_east)
RPG_RUBBING_MARK(decor_scorch_south_west)
RPG_RUBBING_MARK(decor_scorch_south_east)

#undef RPG_RUBBING_MARK

} // namespace handler_impl

#endif
