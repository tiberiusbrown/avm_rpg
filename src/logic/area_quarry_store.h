#ifndef LOGIC_AREA_QUARRY_STORE_H
#define LOGIC_AREA_QUARRY_STORE_H

#include "area_ids.h"
#include "backward_burglar.h"
#include "dialog.h"
#include "mechanisms.h"

// The store at the end of the quarry's old rails (quests/backward_burglar.h). An ore cart rolls
// through its lock (lock_board.h), and Osbert's ledger lies beyond.
// The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_QUARRY_STORE> {
    static constexpr Passage TABLE[] = {
        {positions::QuarryStoreDoor, positions::QuarryStoreExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_QUARRY_STORE> = positions::QuarryStoreExit;

template <TilePos POS> void burglar_ledger(Dialog<POS>) {
    if(player_just_interacted<POS>())
        ::burglar_ledger();
}

template <TilePos POS> void burglar_chest(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::backward_burglar::chest());
}

} // namespace handler_impl

#endif
