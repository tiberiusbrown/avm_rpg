#include "quests/serpent_ford.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "sfx.h"

static constexpr uint8_t FORD_EXPERIENCE = 10, FORD_GOLD = 8;

// The ferryman is on the bank by his bench, and Hamlin pays for his return with a bead from the
// ferry rope.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_FORD_REPORTED);
    dialog::serpent_ford::report();
    quest_award_reward(QUEST_SERPENT_FORD, FORD_EXPERIENCE, FORD_GOLD);
    story_show_rewards();
    if(!equipment_owned(ITEM_FERRY_BEAD)) {
        equipment_acquire(ITEM_FERRY_BEAD);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::serpent_ford::ferry_bead());
    }
}

// Hamlin says what he says about the river, and then asks. While the bridge is shut nobody can
// reach the rock, so he only says that.
RPG_NOINLINE static void offer() {
    village_talk(NPC_HAMLIN);
    if(!game.get_flag(FLAG_TROUBLE_REPORTED))
        return;
    if(dialog::serpent_ford::ask()) {
        dialog::serpent_ford::accept();
        quest_start(QUEST_SERPENT_FORD);
        quest_select(QUEST_SERPENT_FORD);
    } else {
        dialog::serpent_ford::decline();
    }
}

void ford_hamlin_talk() {
    if(game.get_flag(FLAG_FORD_REPORTED))
        dialog::serpent_ford::thanks();
    else if(game.get_flag(FLAG_FORD_CLEAR))
        thank_the_traveler();
    else if(game.get_flag(FLAG_FORD_STARTED))
        dialog::serpent_ford::waiting();
    else
        offer();
}

// Piers on his rock, and then on the bank by his bench. On the rock he asks for company, and the
// scene follows this conversation if the traveler gives it.
void ford_piers_talk() {
    if(game.get_flag(FLAG_FORD_CLEAR)) {
        if(game.get_flag(FLAG_FORD_REPORTED))
            dialog::serpent_ford::bench();
        else
            dialog::serpent_ford::rescued();
        return;
    }
    if(!game.get_flag(FLAG_FORD_STARTED))
        dialog::serpent_ford::rock();
    if(dialog::serpent_ford::ready())
        game.set_flag(FLAG_CUTSCENE_PENDING);
    else
        dialog::serpent_ford::ready_declined();
}

// The scene ends at the snake and the slime. A traveler who went out to the rock without being
// asked is started on the quest here. Nobody chose it, so it takes over the arrow only when nothing
// else has it, as the wagon's scene does.
void ford_scene_played() {
    if(!game.get_flag(FLAG_FORD_STARTED)) {
        quest_start(QUEST_SERPENT_FORD);
        if(quest_status(quest_selected()) != QUEST_ACTIVE)
            quest_select(QUEST_SERPENT_FORD);
    }
}
