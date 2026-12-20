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
    }
}

static bool relief_ready() {
    return game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN));
}

RPG_NOINLINE static void status_report() {
    using namespace dialog::last_crossing;
    dialog::last_crossing::always();
    bool smith = game.get_flag(FLAG_COLD_IRON_REPORTED);
    bool rest = relief_ready();
    if(!lanes() && !smith && !rest) {
        dialog::last_crossing::none_yet();
        return;
    }
    switch(lanes()) {
        case 0:
            dialog::last_crossing::both_open();
            break;
        case 1:
            dialog::last_crossing::inn_only();
            break;
        case 2:
            dialog::last_crossing::pond_only();
            break;
        default:
            dialog::last_crossing::both_held();
            break;
    }
    if(rest && smith)
        dialog::last_crossing::both_supplied();
    else if(rest)
        dialog::last_crossing::relief();
    else if(smith)
        dialog::last_crossing::smith_ready();
}

RPG_NOINLINE static void leads() {
    using namespace dialog::last_crossing;
    bool east = game.get_flag(FLAG_BRIDGE_BUILT);
    if(lanes() == 3 && relief_ready() && game.get_flag(FLAG_COLD_IRON_REPORTED)) {
        if(east)
            dialog::last_crossing::all_here();
        else
            dialog::last_crossing::no_more();
    } else {
        if(!game.get_flag(FLAG_MINE_QUEST_REPORTED))
            dialog::last_crossing::inn_open();
        if(!game.get_flag(FLAG_EXPLORER_REPORTED))
            dialog::last_crossing::pond_open();
        if(!relief_ready())
            dialog::last_crossing::duel();
        if(!game.get_flag(FLAG_COLD_IRON_REPORTED))
            dialog::last_crossing::smith_offer();
    }
    if(!east)
        dialog::last_crossing::east_help();
}

RPG_NOINLINE static bool ready_to_defend() {
    if(game.get_flag(FLAG_WAVE_HELD)) {
        if(game.get_flag(FLAG_BRIDGE_BUILT))
            dialog::last_crossing::east_guarded();
        else
            dialog::last_crossing::east_open();
        return dialog::last_crossing::ready();
    }

    using namespace dialog::last_crossing;
    dialog::last_crossing::gathering();
    for(;;) {
        switch(dialog::last_crossing::topics()) {
            case TOPICS::STATUS:
                status_report();
                break;
            case TOPICS::HELP:
                leads();
                break;
            case TOPICS::STAND:
                if(dialog::last_crossing::defend())
                    return true;
                break;
            case TOPICS::LEAVE:
            case TOPICS::CANCEL:
                return false;
        }
    }
}

RPG_NOINLINE void bram() {
    if(game.get_flag(FLAG_PIE)) {
        dialog::homecoming::bram();
    } else if(game.get_flag(FLAG_EDDA_PLAN)) {
        dialog::last_crossing::quiet();
    } else if(game.get_flag(FLAG_GIANT_DEFEATED)) {
        dialog::last_crossing::bank();
    } else if(!game.get_flag(FLAG_LANE_CLEAR)) {
        dialog::last_crossing::orders();
    } else if(!game.get_flag(FLAG_ROOK_SAFE)) {
        dialog::last_crossing::find();
    } else if(ready_to_defend()) {
        game.set_flag(FLAG_CUTSCENE_PENDING);
    } else {
        dialog::last_crossing::wait();
    }
}

void wave_won() {
    dialog::last_crossing::rumble();
    if(game.get_flag(FLAG_COLD_IRON_REPORTED)) {
        if(supply_count(game.supplies, SUPPLY_POTION) + 2 > supply_limit(SUPPLY_POTION) ||
           supply_count(game.supplies, SUPPLY_REVIVE) == supply_limit(SUPPLY_REVIVE))
            dialog::last_crossing::full_pack();
        else
            dialog::last_crossing::supplies();
        supplies_add(game.supplies, SUPPLY_POTION, 1);
        supplies_add(game.supplies, SUPPLY_POTION, 1);
        supplies_add(game.supplies, SUPPLY_REVIVE, 1);
    }
    if(relief_ready()) {
        dialog::last_crossing::aid();
        party_rest(game.party);
    }
}

RPG_NOINLINE void edda() {
    dialog::last_crossing::notebook();
    game.set_flag(FLAG_EDDA_PLAN);
    quest_award_reward(QUEST_LAST_CROSSING, 75, 0);
    quest_announce_start(QUEST_MADNESS);
}

} // namespace crossing
