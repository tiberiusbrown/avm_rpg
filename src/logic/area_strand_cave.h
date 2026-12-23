#ifndef LOGIC_AREA_STRAND_CAVE_H
#define LOGIC_AREA_STRAND_CAVE_H

#include "area_ids.h"
#include "dialog.h"
#include "mechanisms.h"
#include "unbeatable.h"

// The cave on the Strand (quests/unbeatable.h). Sir Bertram and Linnet both take orders on its board
// (march_board.h), and her pot lid turns jets. The Beast's den lies at the back of it, with the
// plaque that the town has already put up.
// The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_STRAND_CAVE> {
    static constexpr Passage TABLE[] = {
        {positions::StrandCaveEntrance, positions::StrandCaveExit, 1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_STRAND_CAVE> = positions::StrandCaveExit;

template <> struct AreaMessages<AREA_STRAND_CAVE> {
    static constexpr Message TABLE[] = {
        {positions::StrandCaveNote, dialog::unbeatable::note_strand()},
    };
};

// The scene of the den plays from when its board is open until the Beast is beaten.
template <TilePos POS>
    requires(chunk_part(positions::StrandDenRegion, POS).origin == POS)
void bertram_den(Dialog<POS>) {
    if(game.get_flag(FLAG_BERTRAM_STRAND_OPEN) && !game.get_flag(FLAG_BERTRAM_STRAND_CLEAR) &&
       frame_simulating && !encounter_pending() && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
       game.player_is_in_region(positions::StrandDenRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

// The scenes pull the plaque out of the ground, so the map leaves its place bare.
template <TilePos POS> void bertram_beast_plaque(Tiles<POS>) {
    set_tile<POS>(CAVE_TILE_SIGN);
}

template <TilePos POS> void bertram_beast_plaque(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(game.get_flag(FLAG_BERTRAM_STRAND_CLEAR)
                        ? dialog::unbeatable::plaque_beast_after()
                        : dialog::unbeatable::plaque_beast());
}

} // namespace handler_impl

#endif
