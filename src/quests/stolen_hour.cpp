#include "quests/stolen_hour.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "sfx.h"

static constexpr uint8_t HOUR_EXPERIENCE = 10, HOUR_GOLD = 8;
static constexpr uint8_t CLEAVER_PRICE = 36;

// Hesper's cleaver axe is for sale once her oven is going again, and the offer stands until it is
// bought.
RPG_NOINLINE static void cleaver_offer() {
    if(!dialog::stolen_hour::cleaver_offer())
        return dialog::stolen_hour::cleaver_declined();
    if(game.gold < CLEAVER_PRICE)
        return dialog::stolen_hour::cleaver_short();
    game.gold -= CLEAVER_PRICE;
    equipment_acquire(ITEM_CLEAVER_AXE);
    sfx_play(SFX_PRICE);
    dialog::stolen_hour::cleaver_sold();
}

// Hesper, in her bakery once the giant is beaten. At first she is caught in the middle of a word,
// and speaking to her begins the scene that follows the imp. Once the hour is back she is herself,
// and her cleaver is for sale. Before the giant she keeps to the street like the other townspeople.
void hour_hesper_talk() {
    if(!game.get_flag(FLAG_GIANT_DEFEATED)) {
        reader_of_marks_talk(NPC_HESPER);
    } else if(!game.get_flag(FLAG_HOUR_STARTED)) {
        game.set_flag(FLAG_CUTSCENE_PENDING);
    } else if(!game.get_flag(FLAG_HOUR_CLEAR)) {
        dialog::stolen_hour::hesper_frozen();
    } else {
        if(equipment_owned(ITEM_CLEAVER_AXE)) {
            dialog::stolen_hour::hesper_thanks();
            return rose_rumor(NPC_HESPER);
        }
        dialog::stolen_hour::hesper_clear();
        cleaver_offer();
    }
}

// Corin tells what he knows, and thanks a traveler who has given him back his hour.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_HOUR_REPORTED);
    dialog::stolen_hour::corin_report();
    if(equipment_acquire(ITEM_DAWN_PENDANT)) {
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::stolen_hour::dawn_pendant());
    }
    quest_award_reward(QUEST_STOLEN_HOUR, HOUR_EXPERIENCE, HOUR_GOLD);
    story_show_rewards();
}

void hour_corin_talk() {
    if(!game.get_flag(FLAG_GIANT_DEFEATED))
        reader_of_marks_talk(NPC_CORIN);
    else if(game.get_flag(FLAG_HOUR_REPORTED))
        dialog::stolen_hour::corin_thanks();
    else if(game.get_flag(FLAG_HOUR_CLEAR))
        thank_the_traveler();
    else if(game.get_flag(FLAG_HOUR_KEY))
        dialog::stolen_hour::corin_hint();
    else if(game.get_flag(FLAG_HOUR_STARTED))
        dialog::stolen_hour::corin_waiting();
    else
        dialog::stolen_hour::corin_locked();
}

// The bakery's scene has played: the imp has gone, and the traveler follows it.
void hour_scene_played() {
    quest_start(QUEST_STOLEN_HOUR);
}

void hour_bench() {
    if(game.get_flag(FLAG_HOUR_STARTED) && !game.get_flag(FLAG_HOUR_KEY)) {
        game.set_flag(FLAG_HOUR_KEY);
        sfx_play(SFX_CHEST_OPEN);
        dialog::stolen_hour::key();
    } else {
        dialog_show(dialog::finds::hourglass_wait());
    }
}

// The wall of clocks in the clockmaker's shop. The hour is in the clock that runs backward. A wrong
// clock costs nothing, and the wall may be shaken for a fight. Either way the hour is let out, and
// the scene that follows shows the bakery start again.
void hour_clock_wall() {
    if(game.get_flag(FLAG_HOUR_CLEAR)) {
        dialog::stolen_hour::wall_done();
        return;
    }
    if(!game.get_flag(FLAG_HOUR_KEY))
        return dialog::stolen_hour::wall_locked();
    switch(dialog::stolen_hour::wall()) {
        case dialog::stolen_hour::WALL::BACKWARD:
            dialog::stolen_hour::wall_right();
            game.set_flag(FLAG_HOUR_CLEAR);
            game.set_flag(FLAG_CUTSCENE_PENDING);
            break;
        case dialog::stolen_hour::WALL::SHAKE:
            dialog::stolen_hour::wall_shake();
            game.set_flag(FLAG_CUTSCENE_PENDING);
            break;
        case dialog::stolen_hour::WALL::FAST:
        case dialog::stolen_hour::WALL::SLOW:
            dialog::stolen_hour::wall_wrong();
            break;
        default:
            break;
    }
}

// The imp and its cousin are beaten: the hour is out, and the bakery starts again from black.
void hour_victory() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}
