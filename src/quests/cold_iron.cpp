#include "quests/cold_iron.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "npc.h"
#include "sfx.h"

static constexpr uint8_t COLD_IRON_EXPERIENCE = 25, COLD_IRON_GOLD = 40;

RPG_NOINLINE static void take_ore() {
    game.set_flag(FLAG_COLD_IRON_ORE);
    dialog_show(dialog::cold_iron::ore_received());
}

// Ulf takes the ore to the forge, and the traveler watches him work: the scene follows this
// conversation, and its end sets FLAG_COLD_IRON_FORGED.
RPG_NOINLINE static void forge() {
    dialog::cold_iron::forge();
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

// The fang has cooled, and Ulf puts it in the traveler's hand.
RPG_NOINLINE static void hand_over_the_fang() {
    game.set_flag(FLAG_COLD_IRON_REPORTED);
    dialog::cold_iron::forged();
    quest_award_reward(QUEST_COLD_IRON, COLD_IRON_EXPERIENCE, COLD_IRON_GOLD);
    story_show_rewards();
    if(!equipment_owned(ITEM_IRON_FANG)) {
        equipment_acquire(ITEM_IRON_FANG);
        dialog_show(dialog::cold_iron::iron_fang());
    }
    dialog::cold_iron::thanks();
}

// There was cold iron left over, and Ulf has hammered it into a mail shirt for whoever brought the
// ore. He sells it once, at what the iron cost him.
RPG_NOINLINE static void offer_iron_mail() {
    if(!dialog::cold_iron::iron_mail())
        return;
    if(game.gold < IRON_MAIL_PRICE) {
        dialog::cold_iron::iron_mail_short();
        return;
    }
    game.gold -= IRON_MAIL_PRICE;
    equipment_acquire(ITEM_IRON_MAIL);
    sfx_play(SFX_PRICE);
    dialog::cold_iron::iron_mail_sold();
}

RPG_NOINLINE static void talk_to_ulf() {
    if(game.get_flag(FLAG_COLD_IRON_REPORTED)) {
        dialog::cold_iron::farewell();
        if(!equipment_owned(ITEM_IRON_MAIL))
            offer_iron_mail();
        return;
    }
    if(game.get_flag(FLAG_COLD_IRON_FORGED)) {
        hand_over_the_fang();
    } else if(game.get_flag(FLAG_COLD_IRON_ORE)) {
        forge();
    } else if(game.get_flag(FLAG_COLD_IRON_STARTED)) {
        dialog::cold_iron::waiting();
    } else if(dialog::cold_iron::offer()) {
        dialog::cold_iron::accept();
        quest_start(QUEST_COLD_IRON);
        quest_select(QUEST_COLD_IRON);
    } else {
        dialog::cold_iron::decline();
    }
}

// Tobin hands over the ore to a traveler who comes from Ulf for it.
RPG_NOINLINE static void talk_to_tobin() {
    dialog::cold_iron::from_tobin();
    take_ore();
}

bool cold_iron_talk(NPC_ID id) {
    if(id == NPC_ULF) {
        talk_to_ulf();
        return true;
    }
    if(id == NPC_TOBIN && game.get_flag(FLAG_COLD_IRON_STARTED) &&
       !game.get_flag(FLAG_COLD_IRON_ORE)) {
        talk_to_tobin();
        return true;
    }
    return false;
}
