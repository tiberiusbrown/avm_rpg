#include "quests/bell_of_the_dead.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "sfx.h"

static constexpr uint8_t BELL_EXPERIENCE = 18, BELL_GOLD = 12;

// Cuthbert offers a place in the party, and the offer stands until he is in it. A full party is
// told that he is in the infirmary. He leaves it with the traveler who says yes, and returns to it
// when he is dismissed, and Brother Wilfrid keeps the beds meanwhile.
RPG_NOINLINE static void offer_to_travel() {
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::bell_of_the_dead::recruit_full();
    } else if(dialog::bell_of_the_dead::recruit_offer()) {
        dialog::bell_of_the_dead::recruit_join();
        party_recruit(NPC_CUTHBERT);
    } else {
        dialog::bell_of_the_dead::recruit_decline();
    }
}

// The bell is quiet. Wilfrid has come to the infirmary at the same moment, because the flag that
// is set here is the one that places him.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_BELL_REPORTED);
    dialog::bell_of_the_dead::reward();
    quest_award_reward(QUEST_BELL_DEAD, BELL_EXPERIENCE, BELL_GOLD);
    story_show_rewards();
    dialog::bell_of_the_dead::substitute();
    offer_to_travel();
}

// Cuthbert in the infirmary. Before the fight he says what keeps him awake and asks whether the
// traveler will go to the grave, and a traveler who went there unasked is told where to go as one
// who has not. Afterward he thanks the traveler, once, and his offer stands.
void bell_cuthbert_talk() {
    if(game.get_flag(FLAG_BELL_REPORTED)) {
        dialog::bell_of_the_dead::thanks();
        offer_to_travel();
    } else if(game.get_flag(FLAG_BELL_CLEAR)) {
        thank_the_traveler();
    } else if(game.get_flag(FLAG_BELL_STARTED)) {
        dialog::bell_of_the_dead::waiting();
    } else {
        dialog::bell_of_the_dead::complaint();
        if(dialog::bell_of_the_dead::ask()) {
            dialog::bell_of_the_dead::accept();
            quest_start(QUEST_BELL_DEAD);
        } else {
            dialog::bell_of_the_dead::decline();
        }
    }
}

// Wilfrid has come from the abbey that was sent the invitation, and has the infirmary's cabinet. He
// gives the traveler the blade that he found in it once, whoever has the traveler's company.
void bell_wilfrid_talk() {
    dialog::bell_of_the_dead::wilfrid();
    if(!equipment_owned(ITEM_MERCY_BLADE)) {
        dialog::bell_of_the_dead::wilfrid_cabinet();
        equipment_acquire(ITEM_MERCY_BLADE);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::bell_of_the_dead::mercy_blade());
    } else {
        dialog::bell_of_the_dead::wilfrid_after();
    }
}

// The oldest grave, before the knight has been quieted: the traveler is asked whether to knock.
void bell_grave_knock() {
    if(dialog::bell_of_the_dead::knock())
        game.set_flag(FLAG_CUTSCENE_PENDING);
    else
        dialog::bell_of_the_dead::knock_decline();
}

// The honor guard is down, and the farewell follows the fight at once, from the black of the
// battle.
void bell_victory() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

// A traveler who knocked before talking to Cuthbert is started on the quest once the farewell is
// over, so that its notice comes in a quiet graveyard and names Cuthbert.
void bell_farewell_played() {
    quest_start(QUEST_BELL_DEAD);
}

// The ghost and the slime of the old garden path are beaten, and the slime was sitting on a tooth.
void bell_garden_won() {
    if(equipment_owned(ITEM_SIPHON_TOOTH))
        return;
    equipment_acquire(ITEM_SIPHON_TOOTH);
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(dialog::finds::siphon_tooth_found());
}

// Alys makes a commission for a traveler once the infirmary has help, and the offer stands until
// the pendant is bought.
void bell_pendant_offer() {
    if(!game.get_flag(FLAG_BELL_REPORTED) || equipment_owned(ITEM_VITAL_PENDANT))
        return;
    if(!dialog::bell_of_the_dead::pendant_offer())
        return dialog::bell_of_the_dead::pendant_declined();
    if(game.gold < PENDANT_PRICE)
        return dialog::bell_of_the_dead::pendant_short();
    game.gold -= PENDANT_PRICE;
    equipment_acquire(ITEM_VITAL_PENDANT);
    sfx_play(SFX_PRICE);
    dialog::bell_of_the_dead::pendant_sold();
}
