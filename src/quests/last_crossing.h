#pragma once

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

template <> struct Quest<QUEST_LAST_CROSSING> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_EDDA_PLAN))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_BRAM_WARNED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::last_crossing::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_EDDA_PLAN))
            return dialog::last_crossing::done();
        if(game.get_flag(FLAG_GIANT_DEFEATED))
            return dialog::last_crossing::archive();
        if(game.get_flag(FLAG_WAVE_HELD))
            return dialog::last_crossing::giant();
        if(game.get_flag(FLAG_ROOK_SAFE))
            return dialog::last_crossing::bridge();
        return game.get_flag(FLAG_LANE_CLEAR) ? dialog::last_crossing::barn()
                                              : dialog::last_crossing::lane();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_GIANT_DEFEATED))
            return dialog::last_crossing::edda();
        if(game.get_flag(FLAG_WAVE_HELD))
            return dialog::last_crossing::stand();
        if(game.get_flag(FLAG_ROOK_SAFE))
            return dialog::last_crossing::meet();
        return game.get_flag(FLAG_LANE_CLEAR) ? dialog::last_crossing::rescue()
                                              : dialog::last_crossing::fight();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(status() != QUEST_ACTIVE)
            return false;
        if(game.get_flag(FLAG_GIANT_DEFEATED))
            return quest_actor_marker<EddaBridge>(NPC_EDDA, area, out);
        if(game.get_flag(FLAG_ROOK_SAFE))
            return quest_actor_marker<BramBesideBridge>(NPC_BRAM, area, out);
        if(!game.get_flag(FLAG_LANE_CLEAR))
            return quest_actor_marker<BarnLaneBat>((NPC_ID)(NPC_ENEMY_FIRST + BARN_LANE_SPAWN),
                                                   area, out);
        if(area == AREA_BARN)
            return quest_actor_marker<RookCrates>(NPC_ROOK, area, out);
        return quest_fixed_marker<BarnDoor>(area, out);
    }

    static bool consistent() {
        return quest_follows(FLAG_LANE_CLEAR, FLAG_BRAM_WARNED) &&
               quest_follows(FLAG_ROOK_SAFE, FLAG_LANE_CLEAR) &&
               quest_follows(FLAG_WAVE_HELD, FLAG_ROOK_SAFE) &&
               quest_follows(FLAG_GIANT_DEFEATED, FLAG_WAVE_HELD) &&
               quest_follows(FLAG_EDDA_PLAN, FLAG_GIANT_DEFEATED);
    }
};
