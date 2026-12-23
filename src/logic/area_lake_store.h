#ifndef LOGIC_AREA_LAKE_STORE_H
#define LOGIC_AREA_LAKE_STORE_H

#include "area_ids.h"
#include "backward_burglar.h"
#include "dialog.h"
#include "mechanisms.h"

// The store in the crag above the lake (quests/backward_burglar.h). A raft drifts around the moat
// of its lock (lock_board.h). Bess left a mitten here. The game saves nowhere in it, as in every
// puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_LAKE_STORE> {
    static constexpr Passage TABLE[] = {
        {positions::LakeStoreDoor, positions::LakeStoreExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_LAKE_STORE> = positions::LakeStoreExit;

template <TilePos POS> void burglar_mitten(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::backward_burglar::mitten());
}

} // namespace handler_impl

#endif
