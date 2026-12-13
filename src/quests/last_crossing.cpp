#include "quests/last_crossing.h"

#include "logic/last_crossing.h"
#include "supplies.h"

namespace crossing {

RPG_NOINLINE void rook() {
    if(game.get_flag(FLAG_GIANT_DEFEATED)) {
        dialog::last_crossing::thanks();
    } else if(game.get_flag(FLAG_ROOK_SAFE)) {
        dialog::last_crossing::safe();
    } else if(!game.get_flag(FLAG_LANE_CLEAR)) {
        dialog::last_crossing::hidden();
    } else {
        dialog::last_crossing::found();
        game.set_flag(FLAG_ROOK_SAFE);
        quest_select(QUEST_LAST_CROSSING);
    }
}

RPG_NOINLINE static bool ready_to_defend() {
    if(game.get_flag(FLAG_WAVE_HELD)) {
        if(game.get_flag(FLAG_BRIDGE_BUILT))
            dialog::last_crossing::east_guarded();
        else
            dialog::last_crossing::east_open();
        return dialog::last_crossing::ready();
    }

    dialog::last_crossing::pledge();
    if(game.get_flag(FLAG_MINE_QUEST_REPORTED))
        dialog::last_crossing::inn_guarded();
    else
        dialog::last_crossing::inn_open();
    if(game.get_flag(FLAG_EXPLORER_REPORTED))
        dialog::last_crossing::pond_guarded();
    else
        dialog::last_crossing::pond_open();
    if(game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN)))
        dialog::last_crossing::relief();
    else
        dialog::last_crossing::duel();
    if(game.get_flag(FLAG_COLD_IRON_REPORTED))
        dialog::last_crossing::smith_ready();
    else
        dialog::last_crossing::smith_offer();
    return dialog::last_crossing::defend();
}

RPG_NOINLINE void bram() {
    if(game.get_flag(FLAG_EDDA_PLAN)) {
        dialog::last_crossing::quiet();
    } else if(game.get_flag(FLAG_GIANT_DEFEATED)) {
        dialog::last_crossing::bank();
    } else if(!game.get_flag(FLAG_LANE_CLEAR)) {
        dialog::last_crossing::orders();
    } else if(!game.get_flag(FLAG_ROOK_SAFE)) {
        dialog::last_crossing::find();
    } else if(ready_to_defend()) {
        quest_select(QUEST_LAST_CROSSING);
        game.set_flag(FLAG_CUTSCENE_PENDING);
    } else {
        dialog::last_crossing::wait();
    }
}

void wave_won() {
    dialog::last_crossing::rumble();
    if(game.get_flag(FLAG_COLD_IRON_REPORTED)) {
        dialog::last_crossing::supplies();
        supplies_add(game.supplies, SUPPLY_POTION, 1);
        supplies_add(game.supplies, SUPPLY_POTION, 1);
        supplies_add(game.supplies, SUPPLY_REVIVE, 1);
    }
    if(game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN))) {
        dialog::last_crossing::aid();
        party_rest(game.party);
    }
}

void giant_won() {
    // Edda's post is already in view. Allow arrivals on the first world update
    // after battle without resetting Bram or the other active villagers.
    game.npcs.entering = 1;
    if(!game.get_flag(FLAG_BRIDGE_BUILT))
        dialog::last_crossing::late();
    dialog::last_crossing::held();
}

RPG_NOINLINE void edda() {
    dialog::last_crossing::notebook();
    game.set_flag(FLAG_EDDA_PLAN);
    quest_award_reward(QUEST_LAST_CROSSING, 75, 0);
    quest_track_followup(QUEST_MADNESS);
}

} // namespace crossing
