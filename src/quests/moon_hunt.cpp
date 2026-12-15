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
    if(!equipment_owned(ITEM_TRAVELERS_BOOTS))
        offer_boots();
}

void moon_hunt_dunn_talk() {
    if(game.get_flag(FLAG_MOON_REPORTED))
        keep_the_hall();
    else if(game.get_flag(FLAG_MOON_CLEAR))
        thank_the_traveler();
    else
        dialog::moon_hunt::prices();
}

// Isolde, in the inn, in the order that her news came: the knife for the traveler who saw the
// wagon home, then the blanket for the one who brought Garrick home, then the horn.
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
            quest_select(QUEST_MOON_HUNT);
        } else {
            dialog::moon_hunt::decline();
        }
    }
}

void moon_hunt_fenn_talk() {
    if(game.get_flag(FLAG_MOON_REPORTED) && !equipment_owned(ITEM_SURVIVORS_RIBBON)) {
        dialog::moon_hunt::ribbon();
        equipment_acquire(ITEM_SURVIVORS_RIBBON);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::moon_hunt::survivors_ribbon());
    } else if(game.get_flag(FLAG_MOON_REPORTED)) {
        dialog::moon_hunt::ribbon_again();
    } else {
        village_talk(NPC_FENN);
    }
}

// The scene ends at the wolves. A traveler who found the wagon without being asked is started on
// the quest here.
void moon_hunt_scene_played() {
    if(!game.get_flag(FLAG_MOON_STARTED)) {
        quest_start(QUEST_MOON_HUNT);
        quest_select(QUEST_MOON_HUNT);
    }
}
