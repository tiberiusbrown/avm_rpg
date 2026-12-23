#include "quests/vanishing_act.h"

#include "dialog.h"
#include "encounter.h"
#include "equipment.h"
#include "logic/story.h"
#include "map_positions.h"
#include "sfx.h"

static constexpr uint8_t ROSE_EXPERIENCE = 40, ROSE_GOLD = 60;

// Whatever tells the traveler first starts the quest, and its notice says where to look.
RPG_NOINLINE static void begin() {
    if(!game.get_flag(FLAG_ROSE_STARTED))
        quest_start(QUEST_VANISHING_ACT);
}

// People speak of the weaver until the traveler has seen her empty house. Each says it at the end
// of whatever else there is to say.
RPG_NOINLINE void rose_rumor(NPC_ID id) {
    if(id == NPC_VOSS && game.get_flag(FLAG_ROSE_STARTED) && !game.get_flag(FLAG_ROSE_AGNES))
        return dialog::vanishing_act::voss();
    if(game.get_flag(FLAG_ROSE_HOUSE))
        return;
    // The people whom the traveler sees most say it once. The two in the village wait until the
    // bridge is open, because nobody can get to Stonehaven before.
    bool const villager = id == NPC_MAREN || id == NPC_ELIZA;
    if((villager || id == NPC_GRETA) && game.get_flag(FLAG_ROSE_STARTED))
        return;
    if(villager && !game.get_flag(FLAG_TROUBLE_REPORTED))
        return;
    switch(id) {
        case NPC_GRETA:
            dialog::vanishing_act::greta();
            break;
        case NPC_DUNN:
            dialog::vanishing_act::dunn();
            break;
        case NPC_PELL:
            dialog::vanishing_act::pell();
            break;
        case NPC_HESPER:
            dialog::vanishing_act::hesper();
            break;
        case NPC_IVEN:
            dialog::vanishing_act::iven();
            break;
        case NPC_ELIZA:
            dialog::vanishing_act::eliza();
            break;
        case NPC_MAREN:
            dialog::vanishing_act::maren();
            break;
        case NPC_SIMEON:
            dialog::vanishing_act::simeon();
            break;
        case NPC_TESSA:
            dialog::vanishing_act::tessa();
            break;
        case NPC_LOWEN:
            dialog::vanishing_act::lowen();
            break;
        case NPC_PIERS:
            dialog::vanishing_act::piers();
            break;
        case NPC_HOODED_FIGURE:
            dialog::vanishing_act::malrec();
            break;
        case NPC_NONE: // The notice at Town Hall.
            dialog_show(dialog::vanishing_act::notice());
            break;
        default:
            return;
    }
    begin();
}

// The door, bolted from the inside. He calls, and the scene shows the rest from within. The room
// behind it stays open from then on.
RPG_NOINLINE void rose_door() {
    dialog::vanishing_act::door();
    quest_start(QUEST_VANISHING_ACT);
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

// The silk rose that Agnes left is the key to everything of the showman's.
RPG_NOINLINE void rose_house_played() {
    game.set_flag(FLAG_ROSE_HOUSE);
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(dialog::vanishing_act::silk_rose());
}

RPG_NOINLINE void rose_stool() {
    dialog_show(dialog::vanishing_act::stool());
    begin();
}

// The poster plays the act over again, and the traveler turns it over after the scene. Whoever
// comes back to it reads both sides.
RPG_NOINLINE void rose_fold_poster() {
    dialog_show(dialog::vanishing_act::poster());
    if(game.get_flag(FLAG_ROSE_FOLD))
        dialog_show(dialog::vanishing_act::poster_back());
    else
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE void rose_act_played() {
    dialog_show(dialog::vanishing_act::poster_back());
    game.set_flag(FLAG_ROSE_FOLD);
}

RPG_NOINLINE void rose_river_note() {
    dialog_show(dialog::vanishing_act::river_note());
    game.set_flag(FLAG_ROSE_RIVER);
}

RPG_NOINLINE void rose_bridge_figure() {
    if(rose_trail_read()) {
        dialog_show(dialog::vanishing_act::bridge_figure());
        return;
    }
    dialog_show(dialog::vanishing_act::bridge_figure_quiet());
    begin();
}

RPG_NOINLINE void rose_bridge_won() {
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(dialog::vanishing_act::brass_rose());
}

RPG_NOINLINE void rose_finale_won() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

// Agnes will not have the hat back.
RPG_NOINLINE void rose_after_played() {
    game.set_flag(FLAG_ROSE_REPORTED);
    equipment_acquire(ITEM_SHOWMANS_HAT);
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(dialog::vanishing_act::showmans_hat());
    quest_award_reward(QUEST_VANISHING_ACT, ROSE_EXPERIENCE, ROSE_GOLD);
    story_show_rewards();
}

RPG_NOINLINE void rose_agnes_talk() {
    dialog::vanishing_act::home();
    dialog::vanishing_act::home_rose();
}

// Pettifer shares the cell under the Keep with Malrec, unless Malrec serves at the abbey.
RPG_NOINLINE void rose_pettifer_talk() {
    if(game.get_flag(FLAG_CIRCLE_BROKEN) && !game.get_flag(FLAG_ABBEY_CUSTODY))
        dialog::vanishing_act::cellmates();
    dialog::vanishing_act::pettifer_cell();
    dialog::vanishing_act::pettifer_cell_again();
}
