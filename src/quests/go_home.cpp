#include "quests/go_home.h"

#include "dialog.h"
#include "map_positions.h"
#include "npc.h"
#include "sfx.h"

static constexpr uint8_t GO_HOME_EXPERIENCE = 3;

bool go_home_update() {
    if(!game.get_flag(FLAG_INTRO_SHOWN)) {
        game.set_flag(FLAG_INTRO_SHOWN);
        dialog::go_home::waking();
        return true;
    }
    if(!game.get_flag(FLAG_HOME_STARTED)) {
        // Wandering away from the nap spot sets the traveler looking for the way home.
        if(game.area != positions::PlayerStart.area ||
           game.player_is_in_region(positions::NapAreaRegion))
            return false;
        dialog::go_home::which_way();
        quest_start(QUEST_GO_HOME);
        quest_select(QUEST_GO_HOME);
        return true;
    }
    // The quest's panel appears before this frame, so the Journal hint follows it.
    if(!game.get_flag(FLAG_MENU_JOURNAL)) {
        game.set_flag(FLAG_MENU_JOURNAL);
        dialog::go_home::journal_hint();
        return true;
    }
    if(game.get_flag(FLAG_HOME_REACHED))
        return false;
    if(game.player_is_in_region(positions::AldenRoomsRegion)) {
        game.set_flag(FLAG_HOME_REACHED);
        quest_award_reward(QUEST_GO_HOME, GO_HOME_EXPERIENCE, 0);
        return true;
    }
    if(game.get_flag(FLAG_LEFT_CLEARING))
        return false;
    if(game.player_is_in_region(positions::PathEastRegion)) {
        game.set_flag(FLAG_LEFT_CLEARING);
        return true;
    }
    if(game.get_flag(FLAG_BOULDERS_NOTICED) ||
       !game.player_is_in_region(positions::BoulderSightRegion))
        return false;
    game.set_flag(FLAG_BOULDERS_NOTICED);
    dialog::go_home::boulders();
    return true;
}

void go_home_push_boulder(NPC_ID id) {
    sfx_play(npc_push(id, game.player.facing, positions::BoulderGateRegion) ? SFX_BOULDER_ROLL
                                                                            : SFX_ERROR);
}
