#include "quests/fifth_seal.h"

#include "sfx.h"

RPG_NOINLINE void sella_talk() {
    if(game.get_flag(FLAG_VENLOR_KEY) && !game.get_flag(FLAG_BRAM_WARNED)) {
        dialog::hollow_mountain::hurry();
    } else if(game.get_flag(FLAG_MINE_STAIR)) {
        dialog::fifth_seal::below();
    } else if(game.get_flag(FLAG_SELLA_MET)) {
        dialog::fifth_seal::hint();
    } else {
        if(game.player_is_in_region(positions::SouthClearingRegion))
            dialog::fifth_seal::hint();
        else
            dialog::fifth_seal::watch();
        game.set_flag(FLAG_SELLA_MET);
        quest_select(QUEST_FIFTH_SEAL);
    }
}

RPG_NOINLINE void try_mine_torch() {
    if(game.get_flag(FLAG_MINE_STAIR)) {
        dialog_show(dialog::fifth_seal::stair());
        return;
    }
    if(!game.get_flag(FLAG_SELLA_MET)) {
        dialog::fifth_seal::shortcut();
        game.set_flag(FLAG_SELLA_MET);
    }
    sfx_play(SFX_DOOR_UNLOCK);
    dialog::fifth_seal::latch();
    game.set_flag(FLAG_MINE_STAIR);
    quest_award_reward(QUEST_FIFTH_SEAL, 45, 0);
    quest_track_followup(QUEST_HOLLOW_MOUNTAIN);
}
