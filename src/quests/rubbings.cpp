#include "quests/rubbings.h"

#include "dialog.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "npc.h"
#include "sfx.h"

static constexpr uint8_t RUBBINGS_EXPERIENCE = 30, RUBBINGS_GOLD = 60;

// Edda gives the paper and charcoal to a traveler who will copy the marks.
RPG_NOINLINE static void offer_the_kit() {
    if(dialog::rubbings::offer()) {
        dialog::rubbings::accept();
        quest_start(QUEST_RUBBINGS);
        quest_select(QUEST_RUBBINGS);
    } else {
        dialog::rubbings::decline();
    }
}

RPG_NOINLINE static void talk_to_edda() {
    if(game.get_flag(FLAG_RUBBINGS_SHOWN)) {
        dialog::rubbings::farewell();
    } else if(!game.get_flag(FLAG_RUBBINGS_STARTED)) {
        offer_the_kit();
    } else if(rubbings_all_copied()) {
        dialog::rubbings::reading();
        game.set_flag(FLAG_RUBBINGS_SHOWN);
    } else {
        dialog::rubbings::waiting();
    }
}

// Anselm reads the copies Edda sent. The quest ends with his reward, and he asks for quiet.
RPG_NOINLINE static void anselm_reads() {
    dialog::rubbings::anselm_reads();
    game.set_flag(FLAG_RUBBINGS_REPORTED);
    dialog::rubbings::anselm_asks();
    quest_award_reward(QUEST_RUBBINGS, RUBBINGS_EXPERIENCE, RUBBINGS_GOLD);
    story_show_rewards();
    dialog::rubbings::anselm_thanks();
}

RPG_NOINLINE bool rubbings_talk(NPC_ID id) {
    if(id == NPC_EDDA) {
        talk_to_edda();
        return true;
    }
    if(id == NPC_ANSELM && game.get_flag(FLAG_RUBBINGS_SHOWN)) {
        if(game.get_flag(FLAG_RUBBINGS_REPORTED))
            dialog::rubbings::anselm_after();
        else
            anselm_reads();
        return true;
    }
    return false;
}

// The paper goes down over a mark, and the quest's flag keeps it copied. Before the quest the
// marks are only scenery, and a mark already copied is only remarked on.
RPG_NOINLINE void rubbings_rub(uint8_t site) {
    if(!game.get_flag(FLAG_RUBBINGS_STARTED))
        return;
    if(rubbed(site)) {
        dialog::rubbings::copied();
        return;
    }
    switch(site) {
        case RUBBING_EAST:
            dialog::rubbings::rub_east();
            break;
        case RUBBING_OAK:
            dialog::rubbings::rub_oak();
            break;
        case RUBBING_QUARRY:
            dialog::rubbings::rub_quarry();
            break;
        default:
            dialog::rubbings::rub_ruins();
            break;
    }
    game.set_flag((FLAG)(FLAG_RUBBED_EAST + site));
    if(rubbings_all_copied())
        dialog::rubbings::rubbed_all();
}
