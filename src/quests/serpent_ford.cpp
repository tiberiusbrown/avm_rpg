#include "quests/serpent_ford.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "sfx.h"

static constexpr uint8_t FORD_EXPERIENCE = 10, FORD_GOLD = 8;

// Hamlin guesses at the beast's size, is told what it was, will not believe it, and pays with a
// bead from the ferry rope.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_FORD_REPORTED);
    dialog::serpent_ford::report();
    dialog::serpent_ford::bead();
    quest_award_reward(QUEST_SERPENT_FORD, FORD_EXPERIENCE, FORD_GOLD);
    story_show_rewards();
    if(!equipment_owned(ITEM_FERRY_BEAD)) {
        equipment_acquire(ITEM_FERRY_BEAD);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::serpent_ford::ferry_bead());
    }
}

// Once the bridge is open and the homecoming's words are done, Hamlin asks for a hand with the
// net, and yes brings on the scene that starts the quest. While the bridge is shut Hamlin only
// talks about the river.
RPG_NOINLINE static void offer() {
    if(game.get_flag(FLAG_PIE) || !game.get_flag(FLAG_TROUBLE_REPORTED))
        village_talk(NPC_HAMLIN);
    if(!game.get_flag(FLAG_TROUBLE_REPORTED))
        return;
    if(dialog::serpent_ford::ask())
        game.set_flag(FLAG_CUTSCENE_PENDING);
    else
        dialog::serpent_ford::decline();
}

// What Hamlin says while the rod is missing, which grows with what the traveler has found out.
RPG_NOINLINE static void wait_for_rod() {
    if(game.get_flag(FLAG_FORD_LOCATED))
        dialog::serpent_ford::waiting_located();
    else if(game.get_flag(FLAG_FORD_FLOAT))
        dialog::serpent_ford::waiting_float();
    else
        dialog::serpent_ford::waiting();
}

void ford_hamlin_talk() {
    if(game.get_flag(FLAG_FORD_REPORTED))
        dialog::serpent_ford::thanks();
    else if(game.get_flag(FLAG_FORD_CLEAR))
        thank_the_traveler();
    else if(game.get_flag(FLAG_FORD_STARTED))
        wait_for_rod();
    else
        offer();
}

// Piers on the bench. While the rod is missing Piers tells what Piers saw, and the scene that shows
// it follows.
void ford_piers_talk() {
    if(game.get_flag(FLAG_FORD_REPORTED)) {
        dialog::serpent_ford::bench();
        rose_rumor(NPC_PIERS);
    } else if(game.get_flag(FLAG_FORD_CLEAR))
        dialog::serpent_ford::landed();
    else if(game.get_flag(FLAG_FORD_LOCATED))
        dialog::serpent_ford::located();
    else if(game.get_flag(FLAG_FORD_STARTED)) {
        dialog::serpent_ford::asked();
        game.set_flag(FLAG_CUTSCENE_PENDING);
    } else
        dialog::serpent_ford::idle();
}

// The bite has started the quest, and its notice comes at Hamlin's side.
void ford_bite_played() {
    quest_start(QUEST_SERPENT_FORD);
}

// Piers has shown where the rod is.
void ford_witness_played() {
    game.set_flag(FLAG_FORD_LOCATED);
}

// The float by the bridge, the first thing that the traveler finds on the trail.
void ford_float_examine() {
    game.set_flag(FLAG_FORD_FLOAT);
    dialog::serpent_ford::float_found();
}

// The rod in the stones. Yes pulls, which starts the scene that ends in the fight.
void ford_rod_examine() {
    if(dialog::serpent_ford::pull())
        game.set_flag(FLAG_CUTSCENE_PENDING);
    else
        dialog::serpent_ford::pull_declined();
}

// The rod is back, once the snake and the slime are beaten.
void ford_rod_recovered() {
    dialog_show(dialog::serpent_ford::rod_found());
}
