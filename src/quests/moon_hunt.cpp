#include "quests/moon_hunt.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "sfx.h"

static constexpr uint8_t MOON_EXPERIENCE = 12, MOON_GOLD = 10;

// The wolves are gone, and Dunn has climbed down from the roof to stand beside the wagon.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_MOON_REPORTED);
    dialog::moon_hunt::thanks();
    quest_award_reward(QUEST_MOON_HUNT, MOON_EXPERIENCE, MOON_GOLD);
    story_show_rewards();
}

// Dunn offers a pair of road boots for what he paid, once, to a traveler who has none.
RPG_NOINLINE static void offer_boots() {
    if(!dialog::moon_hunt::boots())
        return dialog::moon_hunt::boots_declined();
    if(game.gold < BOOTS_PRICE)
        return dialog::moon_hunt::boots_short();
    game.gold -= BOOTS_PRICE;
    equipment_acquire(ITEM_TRAVELERS_BOOTS);
    sfx_play(SFX_PRICE);
    dialog::moon_hunt::boots_sold();
}

// The hall of the carriers: Dunn gives a Pack Totem to whoever saw the wagon home, and then sells.
// A traveler who has Isolde along hears her find the stop that the board does not name, once per
// visit.
RPG_NOINLINE static void keep_the_hall() {
    if(!equipment_owned(ITEM_PACK_TOTEM)) {
        dialog::moon_hunt::hall();
        dialog::moon_hunt::totem();
        equipment_acquire(ITEM_PACK_TOTEM);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::moon_hunt::pack_totem());
    } else {
        dialog::moon_hunt::hall_again();
    }
    if(party_contains(NPC_ISOLDE) && game.transient_bits.set_flag(CARRIERS_BIT_UNMARKED_STOP))
        dialog::moon_hunt::unmarked_stop();
    if(!equipment_owned(ITEM_TRAVELERS_BOOTS))
        offer_boots();
    rose_rumor(NPC_DUNN);
    bertram_rumor(NPC_DUNN);
}

// Dunn asks for help, and a yes starts the scene in which the wolves turn on the traveler. A
// traveler who says no can come back.
RPG_NOINLINE static void ask_for_help() {
    if(!dialog::moon_hunt::pinned())
        return dialog::moon_hunt::not_yet();
    dialog::moon_hunt::drive();
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

void moon_hunt_dunn_talk() {
    if(game.get_flag(FLAG_MOON_REPORTED))
        keep_the_hall();
    else if(game.get_flag(FLAG_MOON_CLEAR))
        thank_the_traveler();
    else
        ask_for_help();
}

// Once the wagon is home and Garrick is, Isolde offers to travel, and the offer stands until she is
// in the party. A full party gets the way to her room instead, for the day that a place opens. Her
// room stays hers while she travels, and she returns to it when she is dismissed.
RPG_NOINLINE static void offer_to_travel() {
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::moon_hunt::recruit_full();
    } else if(dialog::moon_hunt::recruit_offer()) {
        dialog::moon_hunt::recruit_join();
        party_recruit(NPC_ISOLDE);
    } else {
        dialog::moon_hunt::recruit_decline();
    }
}

// Isolde, in the inn, in the order that her news came: the knife for the traveler who saw the
// wagon home, then the blanket for the one who brought Garrick home, then the horn, and last the
// offer to travel.
void moon_hunt_isolde_talk() {
    if(game.get_flag(FLAG_MOON_REPORTED) && !equipment_owned(ITEM_PATHFINDERS_KNIFE)) {
        dialog::moon_hunt::knife();
        equipment_acquire(ITEM_PATHFINDERS_KNIFE);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::moon_hunt::pathfinders_knife());
    } else if(game.get_flag(FLAG_WATCHMAN_REPORTED) && !equipment_owned(ITEM_PADDED_SHAWL)) {
        dialog::moon_hunt::shawl();
        equipment_acquire(ITEM_PADDED_SHAWL);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::moon_hunt::padded_shawl());
    } else if(game.get_flag(FLAG_MOON_REPORTED)) {
        if(game.get_flag(FLAG_WATCHMAN_REPORTED))
            offer_to_travel();
        else
            dialog::moon_hunt::knife_again();
    } else if(game.get_flag(FLAG_MOON_STARTED)) {
        dialog::moon_hunt::waiting();
    } else if(!game.get_flag(FLAG_TROUBLE_REPORTED)) {
        village_talk(NPC_ISOLDE);
    } else {
        village_talk(NPC_ISOLDE);
        if(dialog::moon_hunt::ask()) {
            dialog::moon_hunt::accept();
            quest_start(QUEST_MOON_HUNT);
        } else {
            dialog::moon_hunt::decline();
        }
    }
}

// Fenn gives the ribbon first, and afterward remarks on Isolde's absence if she has gone with the
// traveler. A traveler who never asks her along hears the same lines from Fenn as ever.
void moon_hunt_fenn_talk() {
    if(game.get_flag(FLAG_MOON_REPORTED) && !equipment_owned(ITEM_SURVIVORS_RIBBON)) {
        dialog::moon_hunt::ribbon();
        equipment_acquire(ITEM_SURVIVORS_RIBBON);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::moon_hunt::survivors_ribbon());
    } else if(party_contains(NPC_ISOLDE)) {
        dialog::moon_hunt::fenn_travels();
    } else if(game.get_flag(FLAG_MOON_REPORTED)) {
        dialog::moon_hunt::ribbon_again();
    } else {
        village_talk(NPC_FENN);
    }
}

// A traveler who helped without hearing of the trouble from Isolde is started on the quest once the
// wolves are beaten, so that its notice waits for a quiet road instead of coming between the scene
// and the fight. Walking into a wolf starts that fight with no scene (story_moon_wolf_run_into).
void moon_hunt_wolves_beaten() {
    if(!game.transient_bits.get_flag(OUTDOOR_BIT_MOON_RUN_IN)) {
        quest_start(QUEST_MOON_HUNT);
        return;
    }
    // A traveler who walked into the wolves never agreed to anything, so Dunn thanks and pays at
    // once. The quest is over as soon as it starts, so only its completion is announced.
    game.set_flag(FLAG_MOON_STARTED);
    thank_the_traveler();
}
