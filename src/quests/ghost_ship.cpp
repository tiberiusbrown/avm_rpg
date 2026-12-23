#include "quests/ghost_ship.h"

#include "dialog.h"
#include "encounter.h"
#include "logic/story.h"
#include "sfx.h"

static constexpr uint8_t SHIP_EXPERIENCE = 20, SHIP_GOLD = 15;

// Pell takes charge of the mail once, even if the farewell was skipped.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_SHIP_REPORTED);
    dialog::ghost_ship::report();
    quest_award_reward(QUEST_GHOST_SHIP, SHIP_EXPERIENCE, SHIP_GOLD);
    story_show_rewards();
}

void ship_pell_talk() {
    if(game.get_flag(FLAG_SHIP_REPORTED)) {
        dialog::ghost_ship::thanks();
        rose_rumor(NPC_PELL);
    } else if(game.get_flag(FLAG_SHIP_CLEAR)) {
        thank_the_traveler();
    } else if(game.get_flag(FLAG_SHIP_SIGNAL)) {
        dialog::ghost_ship::reminder();
    } else if(game.get_flag(FLAG_SHIP_STARTED)) {
        dialog::ghost_ship::waiting();
        rose_rumor(NPC_PELL);
    } else {
        dialog::ghost_ship::letter();
        if(dialog::ghost_ship::ask()) {
            dialog::ghost_ship::accept();
            quest_start(QUEST_GHOST_SHIP);
        } else {
            dialog::ghost_ship::decline();
        }
    }
}

void ship_stove() {
    if(game.get_flag(FLAG_SHIP_STARTED)) {
        game.set_flag(FLAG_SHIP_SIGNAL);
        dialog::ghost_ship::stove();
    } else {
        dialog_show(dialog::finds::hearth_ember_wait());
    }
}

void ship_stump() {
    if(!game.get_flag(FLAG_SHIP_STARTED)) {
        dialog_show(dialog::finds::lunar_dial_wait());
        return;
    }
    if(!game.get_flag(FLAG_SHIP_SIGNAL))
        return dialog::ghost_ship::signal_needed();
    if(encounter_pending())
        return;
    switch(dialog::ghost_ship::signal()) {
        case dialog::ghost_ship::SIGNAL::ONE:
            dialog::ghost_ship::water();
            break;
        case dialog::ghost_ship::SIGNAL::TWO:
            sfx_play(SFX_STEP, SFX_STEP);
            game.set_flag(FLAG_CUTSCENE_PENDING);
            break;
        case dialog::ghost_ship::SIGNAL::THREE:
            dialog::ghost_ship::danger();
            break;
        default:
            break;
    }
}

// The crew is down: the farewell begins from the black of the battle.
void ship_victory() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}
