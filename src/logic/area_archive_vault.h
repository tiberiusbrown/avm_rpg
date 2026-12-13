#pragma once

#include "dialog.h"
#include "mechanisms.h"
#include "story.h"
#include "tile_ids.h"

namespace handler_impl {

template <> struct AreaPassages<AREA_ARCHIVE_VAULT> {
    static constexpr Passage TABLE[] = {
        {positions::ArchiveVaultDoor, positions::ArchiveVaultExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_ARCHIVE_VAULT> = positions::ArchiveVaultExit;

template <TilePos POS> void archive_vault_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_ARCHIVE_OPEN) && player_just_interacted<POS>()) {
        sfx_play(SFX_DOOR_OPEN);
        teleport_player<passage_arrival<POS>()>(NORTH);
    }
}

template <TilePos POS> void archive_vault_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_ARCHIVE_OPEN) && player_just_interacted<POS>())
        dialog_show(dialog::beneath_stonehaven::locked());
}

template <TilePos POS> void archive_case(Dialog<POS>) {
    if(player_just_interacted<POS>())
        stonehaven_receipt();
}

template <TilePos POS> void archive_case(Tiles<POS>) {
    if(game.get_flag(FLAG_ARCHIVE_RECEIPT))
        set_tile<POS>(HOUSE_TILE_CHEST_OPEN);
}

} // namespace handler_impl
