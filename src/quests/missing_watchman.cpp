#include "quests/missing_watchman.h"

#include "dialog.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "npc.h"
#include "npc_routes.h"
#include "quests/reader_of_marks.h"

static constexpr uint8_t WATCHMAN_EXPERIENCE = 15, WATCHMAN_GOLD = 30;

// Garrick says the way to the ruin and walks out of the tower to wait outside.
static void lead_out() {
    dialog::missing_watchman::lead();
    game.set_flag(FLAG_GARRICK_LEADING);
    npc_follow_route(NPC_GARRICK, routes::GarrickLeavesTower);
}

// Garrick waits for the slime battle before walking back to the bridge.
void missing_watchman_slime_cleared() {
    dialog::missing_watchman::ruins();
    game.set_flag(FLAG_RUINS_SEEN);
    npc_follow_route(NPC_GARRICK, routes::GarrickToBridge);
}

static void handoff() {
    if(npc_find(NPC_GARRICK)) {
        game.transient_bits.clear_flag(WATCH_HANDOFF);
        dialog::missing_watchman::returned_spear();
        lead_out();
    }
}

void missing_watchman_update() {
    if(returning_spear() && spear_due()) {
        handoff();
        return;
    }
    if(!game.get_flag(FLAG_GARRICK_AT_RUINS) || game.get_flag(FLAG_RUINS_SEEN) ||
       !game.player_is_in_region(positions::RuinsSightRegion) || !npc_find(NPC_GARRICK))
        return;
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE static void report() {
    dialog::missing_watchman::report();
    game.set_flag(FLAG_WATCHMAN_REPORTED);
    quest_award_reward(QUEST_MISSING_WATCHMAN, WATCHMAN_EXPERIENCE, WATCHMAN_GOLD);
    story_show_rewards();
    dialog::missing_watchman::report_leave();
    npc_follow_route(NPC_GARRICK, routes::GarrickWalksHome);
    // Bram sends the traveler southeast, to ask in Stonehaven what the marks mean.
    reader_of_marks_begin();
}

// Garrick at home, who can join the party and rejoin it after being dismissed.
RPG_NOINLINE static void visit_garrick() {
    if(game.get_flag(FLAG_CAMP_TRACKS)) {
        game.clear_flag(FLAG_CAMP_TRACKS);
        dialog::missing_watchman::carried_home();
    }
    dialog::missing_watchman::home();
    if(!dialog::missing_watchman::offer()) {
        dialog::missing_watchman::decline();
        return;
    }
    dialog::missing_watchman::join();
    party_recruit(NPC_GARRICK);
}

// Garrick in the watchtower, on the way to the ruin, at the bridge and at home.
static void talk_to_garrick() {
    if(game.get_flag(FLAG_WATCHMAN_REPORTED))
        visit_garrick();
    else if(game.get_flag(FLAG_RUINS_SEEN))
        dialog::missing_watchman::at_bridge();
    else if(game.get_flag(FLAG_GARRICK_AT_RUINS))
        game.set_flag(FLAG_CUTSCENE_PENDING);
    else if(game.get_flag(FLAG_GARRICK_LEADING))
        dialog::missing_watchman::walking();
    else if(!game.get_flag(FLAG_GARRICK_FOUND)) {
        game.set_flag(FLAG_GARRICK_FOUND);
        if(game.get_flag(FLAG_TOWER_DEFEATED)) {
            dialog::missing_watchman::found_clear();
        } else {
            dialog::missing_watchman::found();
        }
        dialog::missing_watchman::spear_request();
    } else if(spear_due()) {
        if(returning_spear())
            handoff();
        else
            dialog::missing_watchman::spear_reminder();
    } else
        dialog::missing_watchman::still_there();
}

bool missing_watchman_talk(NPC_ID id) {
    if(!game.get_flag(FLAG_WATCHMAN_STARTED))
        return false;
    if(id == NPC_GARRICK) {
        talk_to_garrick();
        return true;
    }
    if(id != NPC_BRAM)
        return false;
    if(game.get_flag(FLAG_WATCHMAN_REPORTED))
        dialog::missing_watchman::farewell();
    else if(game.get_flag(FLAG_RUINS_SEEN))
        report();
    else
        dialog::missing_watchman::waiting();
    return true;
}

void missing_watchman_tower_cleared() {
    if(game.get_flag(FLAG_GARRICK_FOUND))
        dialog::missing_watchman::cleared();
    else
        dialog::missing_watchman::cleared_unmet();
}

void missing_watchman_garrick_arrived() {
    if(game.get_flag(FLAG_GARRICK_LEADING))
        game.set_flag(FLAG_GARRICK_AT_RUINS);
}

RPG_NOINLINE void missing_watchman_rest() {
    dialog::missing_watchman::rest();
    party_rest(game.party);
    rest_overnight();
    dialog::missing_watchman::rested();
}
