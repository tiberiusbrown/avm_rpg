#include "quests/ghost_ship.h"

#include "dialog.h"
#include "logic/story.h"
#include "map_positions.h"

static constexpr uint8_t SHIP_EXPERIENCE = 20, SHIP_GOLD = 15;

// Pell has the captain's letter for a traveler who has beaten the giant, and the traveler may take
// the errand or leave it. Once the crew is settled he has the reply, and the hut by the path is
// theirs to leave.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_SHIP_REPORTED);
    dialog::ghost_ship::report();
    quest_award_reward(QUEST_GHOST_SHIP, SHIP_EXPERIENCE, SHIP_GOLD);
    story_show_rewards();
}

void ship_pell_talk() {
    if(!game.get_flag(FLAG_GIANT_DEFEATED))
        return;
    if(game.get_flag(FLAG_SHIP_REPORTED)) {
        dialog::ghost_ship::thanks();
    } else if(game.get_flag(FLAG_SHIP_CLEAR)) {
        thank_the_traveler();
    } else if(game.get_flag(FLAG_SHIP_STARTED)) {
        dialog::ghost_ship::waiting();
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

// The crew is down: the farewell begins from the black of the battle.
void ship_victory() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}
