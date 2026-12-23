#include "quests/briar_queen.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "sfx.h"

static constexpr uint8_t BRIAR_EXPERIENCE = 14, BRIAR_GOLD = 10;

// Tessa sells her old work coat once, to a traveler who has not bought it.
RPG_NOINLINE static void offer_the_coat() {
    if(!dialog::briar_queen::armor_offer())
        return dialog::briar_queen::armor_declined();
    if(game.gold < THORNMAIL_PRICE)
        return dialog::briar_queen::armor_short();
    game.gold -= THORNMAIL_PRICE;
    equipment_acquire(ITEM_THORNMAIL);
    sfx_play(SFX_PRICE);
    dialog::briar_queen::armor_sold();
}

// Tessa offers a place in the party, and the offer stands until she is in it. A full party is told
// that she is at her gate. She leaves the gate with the traveler who says yes, and returns to it
// when she is dismissed.
RPG_NOINLINE static void offer_to_travel() {
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::briar_queen::recruit_full();
    } else if(dialog::briar_queen::recruit_offer()) {
        dialog::briar_queen::recruit_join();
        party_recruit(NPC_TESSA);
    } else {
        dialog::briar_queen::recruit_decline();
    }
}

// The orchard is quiet. Tessa has her coat to sell and her offer to make, in that order, because
// she leaves with the traveler who says yes.
RPG_NOINLINE static void after_the_orchard() {
    if(!equipment_owned(ITEM_THORNMAIL))
        offer_the_coat();
    offer_to_travel();
}

RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_BRIAR_REPORTED);
    dialog::briar_queen::mushrooms();
    dialog::briar_queen::reward();
    quest_award_reward(QUEST_BRIAR_QUEEN, BRIAR_EXPERIENCE, BRIAR_GOLD);
    story_show_rewards();
    if(!equipment_owned(ITEM_TESSAS_ROSETTE)) {
        equipment_acquire(ITEM_TESSAS_ROSETTE);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::briar_queen::tessas_rosette());
    }
    after_the_orchard();
}

// Tessa at her gate. Before the fight she says what she has lost and asks whether the traveler will
// go in, and the scene follows a yes. A traveler who agreed in Stonehaven is asked the same.
void briar_tessa_talk() {
    if(game.get_flag(FLAG_BRIAR_REPORTED)) {
        dialog::briar_queen::thanks();
        after_the_orchard();
        rose_rumor(NPC_TESSA);
    } else if(game.get_flag(FLAG_BRIAR_CLEAR)) {
        thank_the_traveler();
    } else {
        if(game.get_flag(FLAG_BRIAR_STARTED))
            dialog::briar_queen::waiting();
        else
            dialog::briar_queen::complaint();
        if(dialog::briar_queen::ask()) {
            dialog::briar_queen::accept();
            // The notice comes here, before the scene. A quest taken in Stonehaven is left as is.
            quest_start(QUEST_BRIAR_QUEEN);
            game.set_flag(FLAG_CUTSCENE_PENDING);
        } else {
            dialog::briar_queen::decline();
        }
    }
}

// Lowen's own words come first. Then, until the orchard is cleared, the rumor and the request, and
// afterward his gift, once, and the horn that he knows of.
void briar_lowen_talk() {
    reader_of_marks_talk(NPC_LOWEN);
    if(game.get_flag(FLAG_BRIAR_CLEAR)) {
        if(!equipment_owned(ITEM_WOLF_FANG)) {
            dialog::briar_queen::fang();
            equipment_acquire(ITEM_WOLF_FANG);
            sfx_play(SFX_CHEST_OPEN);
            dialog_show(dialog::briar_queen::wolf_fang());
        }
        dialog::briar_queen::horn();
        rose_rumor(NPC_LOWEN);
    } else if(game.get_flag(FLAG_BRIAR_STARTED)) {
        dialog::briar_queen::rumor_waiting();
        rose_rumor(NPC_LOWEN);
    } else if(dialog::briar_queen::rumor()) {
        dialog::briar_queen::rumor_accept();
        quest_start(QUEST_BRIAR_QUEEN);
    } else {
        dialog::briar_queen::rumor_decline();
    }
}
