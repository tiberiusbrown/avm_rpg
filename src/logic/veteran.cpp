#include "logic/veteran.h"

#include "dialog.h"
#include "encounter.h"
#include "logic/story.h"

// Voss asks to join, and does so on a yes. One who is not taken along stays in his rooms, and asks
// again whenever the traveler comes back.
RPG_NOINLINE static void offer_to_join() {
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::veteran::join_full();
    } else if(dialog::veteran::join_offer()) {
        dialog::veteran::join_yes();
        party_recruit(NPC_VOSS);
    } else {
        dialog::veteran::join_no();
    }
}

// The duel itself begins once the conversation has returned: it is fought from the exploration
// loop, which has the stack for the battle.
RPG_NOINLINE static void talk_to_voss() {
    if(burglar_voss_talk())
        return;
    if(voss_beaten()) {
        if(game.get_flag(FLAG_BURGLAR_REPORTED))
            dialog::backward_burglar::voss_after();
        else
            dialog::veteran::home();
        rose_rumor(NPC_VOSS);
        offer_to_join();
        return;
    }
    bool accepted;
    if(!game.get_flag(FLAG_VOSS_MET)) {
        game.set_flag(FLAG_VOSS_MET);
        // A traveler who came about his boot has met him.
        if(!game.get_flag(FLAG_BURGLAR_VISIT))
            dialog::veteran::meet();
        accepted = dialog::veteran::challenge();
    } else {
        accepted = dialog::veteran::rematch();
    }
    if(accepted) {
        dialog::veteran::accept();
        encounter_contact(VOSS_DUEL_ID);
    } else {
        dialog::veteran::decline();
    }
}

bool veteran_talk(NPC_ID id) {
    if(id != NPC_VOSS)
        return false;
    talk_to_voss();
    return true;
}

void veteran_duel_won() {
    dialog::veteran::won();
    offer_to_join();
}

void veteran_duel_lost() {
    dialog::veteran::lost();
}
