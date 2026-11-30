#include "quests/trouble_close_to_home.h"

#include "dialog.h"
#include "logic/story.h"
#include "map_positions.h"
#include "npc.h"
#include "npc_routes.h"
#include "quests/missing_watchman.h"

static constexpr uint8_t TROUBLE_EXPERIENCE = 15, TROUBLE_GOLD = 20;

// The traveler notices the mark once the creatures are gone and it shows beside the dialog.
void trouble_update() {
    if(!game.get_flag(FLAG_CLEARING_DEFEATED) || game.get_flag(FLAG_MINE_MARKING_SEEN) ||
       !game.player_is_in_region(positions::MineMarkingSightRegion))
        return;
    game.set_flag(FLAG_MINE_MARKING_SEEN);
    dialog::trouble_close_to_home::marking();
}

// Bram hears of the mark, rewards the traveler, asks them to find Garrick and walks off the bridge
// to open it.
RPG_NOINLINE static void report() {
    dialog::trouble_close_to_home::report();
    game.set_flag(FLAG_TROUBLE_REPORTED);
    quest_award_reward(QUEST_TROUBLE_CLOSE_TO_HOME, TROUBLE_EXPERIENCE, TROUBLE_GOLD);
    story_show_rewards();
    dialog::missing_watchman::send();
    quest_start(QUEST_MISSING_WATCHMAN);
    quest_select(QUEST_MISSING_WATCHMAN);
    dialog::missing_watchman::bridge_open();
    npc_follow_route(NPC_BRAM, routes::BramStepsAside);
}

bool trouble_talk(NPC_ID id) {
    if(id != NPC_BRAM || !game.get_flag(FLAG_RAT_REPORTED) || game.get_flag(FLAG_TROUBLE_REPORTED))
        return false;
    if(!game.get_flag(FLAG_TROUBLE_STARTED)) {
        dialog::trouble_close_to_home::report_rat();
        quest_start(QUEST_TROUBLE_CLOSE_TO_HOME);
        quest_select(QUEST_TROUBLE_CLOSE_TO_HOME);
        return true;
    }
    if(!game.get_flag(FLAG_MINE_MARKING_SEEN)) {
        dialog::trouble_close_to_home::waiting();
        return true;
    }
    report();
    return true;
}
