#ifndef LOGIC_AREA_MILL_CELLAR_H
#define LOGIC_AREA_MILL_CELLAR_H

#include "area_ids.h"
#include "backward_burglar.h"
#include "dialog.h"
#include "mechanisms.h"

// The store under the lost mill (quests/backward_burglar.h). Its first room teaches the locks
// (lock_board.h), and Osbert's rats nest beyond the second. Bess has just been here.
// The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_MILL_CELLAR> {
    static constexpr Passage TABLE[] = {
        {positions::MillHatch, positions::MillCellarExit, 1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_MILL_CELLAR> = positions::MillCellarExit;

template <TilePos POS> void burglar_tea(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::backward_burglar::tea());
}

} // namespace handler_impl

#endif
