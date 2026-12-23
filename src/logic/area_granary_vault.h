#ifndef LOGIC_AREA_GRANARY_VAULT_H
#define LOGIC_AREA_GRANARY_VAULT_H

#include "area_ids.h"
#include "backward_burglar.h"
#include "dialog.h"
#include "mechanisms.h"

// The last store, under Osbert's granary (quests/backward_burglar.h). It has two locks, one behind
// the other, and Bess works the far side of both (lock_board.h).
// The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_GRANARY_VAULT> {
    static constexpr Passage TABLE[] = {
        {positions::GranaryTrapdoor, positions::GranaryVaultExit, 1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_GRANARY_VAULT> = positions::GranaryVaultExit;

template <TilePos POS>
    requires(chunk_part(positions::VaultRoomRegion, POS).origin == POS)
void burglar_vault(Dialog<POS>) {
    if(game.get_flag(FLAG_BURGLAR_GRANARY_OPEN) && !game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR) &&
       frame_simulating && !encounter_pending() && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
       game.player_is_in_region(positions::VaultRoomRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

} // namespace handler_impl

#endif
