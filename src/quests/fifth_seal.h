#pragma once

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

void sella_talk();
void try_mine_torch();

template <> struct Quest<QUEST_FIFTH_SEAL> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_MINE_STAIR))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_SEAL_MAP_READ) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::fifth_seal::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_MINE_STAIR))
            return dialog::fifth_seal::found();
        if(game.get_flag(FLAG_SELLA_MET))
            return dialog::fifth_seal::lights();
        return game.get_flag(FLAG_BRIDGE_BUILT) ? dialog::fifth_seal::home_bridge()
                                                : dialog::fifth_seal::home();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(!game.get_flag(FLAG_SELLA_MET) &&
           game.player_is_in_region(positions::SouthClearingRegion))
            return dialog::fifth_seal::mine();
        return game.get_flag(FLAG_SELLA_MET) ? dialog::fifth_seal::torch()
                                             : dialog::fifth_seal::lake();
    }

    static bool marker(uint8_t area, TilePos& out) {
        if(status() != QUEST_ACTIVE)
            return false;
        if(game.get_flag(FLAG_SELLA_MET))
            return quest_fixed_marker<positions::MineTorch>(area, out);
        if(game.player_is_in_region(positions::SouthClearingRegion))
            return quest_fixed_marker<positions::SellaMine>(area, out);
        return quest_fixed_marker<positions::SellaLake>(area, out);
    }

    static bool consistent() {
        return quest_follows(FLAG_SELLA_MET, FLAG_SEAL_MAP_READ) &&
               quest_follows(FLAG_MINE_STAIR, FLAG_SELLA_MET);
    }
};
