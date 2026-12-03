#ifndef LOGIC_AREA_BARN_H
#define LOGIC_AREA_BARN_H

#include "hazard.h"
#include "map_positions.h"
#include "mechanisms.h"

namespace handler_impl {

bool barn_crate_sliding();
void barn_slide_crate();
void barn_push_crate();

template <TilePos POS> void barn_hatch(Gameplay<POS>) {
    if(!frame_simulating)
        return;
    if(!(frame_pressed & BTN_A) && barn_crate_sliding())
        barn_slide_crate();
    // The player can follow the moving crate and already be over the hole when it clears.
    if(game.get_flag(FLAG_BARN_HATCH_REVEALED) && player_foot_overlaps(one_cell(POS)))
        teleport_player<passage_arrival<POS>()>(passage_facing<POS>());
}

template <TilePos POS> void barn_hatch(Tiles<POS>) {
    if(game.get_flag(FLAG_BARN_HATCH_REVEALED) || barn_crate_sliding())
        set_tile<POS>(HOUSE_TILE_HOLE_LADDER);
}

template <TilePos POS> void barn_hatch(Dialog<POS>) {
    if(!game.get_flag(FLAG_BARN_HATCH_REVEALED) && !barn_crate_sliding() &&
       game.player.facing == EAST && player_just_interacted<POS>())
        barn_push_crate();
}

template <TilePos POS> void barn_crate_aside(Tiles<POS>) {
    if(game.get_flag(FLAG_BARN_HATCH_REVEALED))
        set_tile<POS>(HOUSE_TILE_CRATE);
}

} // namespace handler_impl

#endif
