#ifndef LOGIC_AREA_MARKS_H
#define LOGIC_AREA_MARKS_H

#include "handler_defaults.h"
#include "map_positions.h"
#include "quests/rubbings.h"

// The burned marks of the countryside are laid on the overlay by the decor_scorch_ handlers
// (ground_decor.h). Four of them are copied for Rubbings (quests/rubbings.h): a traveler who has
// the paper and steps onto one asks for the rubbing's scene (CUTSCENE_RUBBING), which the
// exploration loop plays once the frame is over. The marks by the mine and the ruin's neighbor are
// not among the sites that the quest names, so a mark's top-left cell that no site owns is a map
// error.
//
// Only a mark's top-left cell asks. Its four cells share a chunk, and the handler sits in the
// dialog stage, where chunk handlers already run, so no walk elsewhere pays for it: before the
// quest starts, a mark costs one flag read a frame.

namespace handler_impl {

// The site whose mark has `POS` as its top-left cell.
template <TilePos POS> consteval uint8_t rubbing_site() {
    for(uint8_t site = 0; site < RUBBING_SITES; ++site)
        if(POS.area == rubbing_mark(site).area && POS.x == rubbing_mark(site).x &&
           POS.y == rubbing_mark(site).y)
            return site;
    return RUBBING_SITES;
}

template <TilePos POS> void decor_scorch_north_west(Dialog<POS>) {
    constexpr uint8_t site = rubbing_site<POS>();
    static_assert(site < RUBBING_SITES, "a scorch that Rubbings does not name");
    if(game.get_flag(FLAG_RUBBINGS_STARTED) && !rubbed(site) &&
       game.player_is_in_region({POS, 2, 2}))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

} // namespace handler_impl

#endif
