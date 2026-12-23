#ifndef LOGIC_AREA_OLD_FOLD_H
#define LOGIC_AREA_OLD_FOLD_H

#include "area_ids.h"
#include "dialog.h"
#include "mechanisms.h"
#include "story.h"
#include "tile_ids.h"
#include "vanishing_act.h"

// The wool cellar under the old sheepfold northwest of Stonehaven, where Pettifer camped. Outside
// there is only a broken sheep pen with a hatch at the back of it, which opens to the silk rose. One board of practice hats (trade_board.h) lies between the stair and the poster of
// his old act: a first room that shows how scarecrows, cabinets, and hats work, and then the
// puzzle itself. The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_OLD_FOLD> {
    static constexpr Passage TABLE[] = {
        {positions::OldFoldEntrance, positions::OldFoldExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_OLD_FOLD> = positions::OldFoldExit;

template <> struct AreaMessages<AREA_OLD_FOLD> {
    static constexpr Message TABLE[] = {
        {positions::OldFoldRules, dialog::vanishing_act::old_fold_rules()},
    };
};

template <TilePos POS> void rose_fold_door(Tiles<POS>) {
    if(rose_carried())
        set_tile<POS>(TILE_HOLE_LADDER);
}

template <TilePos POS> void rose_fold_door(Gameplay<POS>) {
    if(rose_carried())
        take_passage<POS>(Gameplay<POS>{});
}

template <TilePos POS> void rose_fold_door(Dialog<POS>) {
    if(!rose_carried() && player_just_interacted<POS>())
        dialog_show(dialog::vanishing_act::fold_door());
}

template <TilePos POS> void rose_fold_poster(Dialog<POS>) {
    if(player_just_interacted<POS>())
        ::rose_fold_poster();
}

} // namespace handler_impl

#endif
