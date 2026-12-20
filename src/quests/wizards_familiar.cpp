#include "quests/wizards_familiar.h"

#include "dialog.h"
#include "logic/story.h"

static constexpr uint8_t FAMILIAR_EXPERIENCE = 6, FAMILIAR_GOLD = 0;

// Whoever takes the rat in pays the same, and only once.
RPG_NOINLINE static void rat_home(bool with_eliza) {
    game.set_flag(FLAG_FAMILIAR_REPORTED);
    if(with_eliza)
        game.set_flag(FLAG_FAMILIAR_ELIZA);
    quest_award_reward(QUEST_FAMILIAR, FAMILIAR_EXPERIENCE, FAMILIAR_GOLD);
    story_show_rewards();
}

// Malrec speaks the same way in the keep's cell and at the abbey, with a few words of his place.
bool familiar_malrec_talk() {
    if(!game.get_flag(FLAG_PIE))
        return false;
    bool const abbey = game.get_flag(FLAG_ABBEY_CUSTODY);
    if(game.get_flag(FLAG_FAMILIAR_REPORTED)) {
        if(game.get_flag(FLAG_FAMILIAR_ELIZA)) {
            if(abbey)
                dialog::wizards_familiar::malrec_eliza_abbey();
            else
                dialog::wizards_familiar::malrec_eliza_keep();
        } else if(abbey) {
            dialog::wizards_familiar::malrec_home_abbey();
        } else {
            dialog::wizards_familiar::malrec_home_keep();
        }
    } else if(game.get_flag(FLAG_FAMILIAR_CLEAR)) {
        if(abbey)
            dialog::wizards_familiar::malrec_return_abbey();
        else
            dialog::wizards_familiar::malrec_return_keep();
        rat_home(false);
    } else if(game.get_flag(FLAG_FAMILIAR_STARTED)) {
        dialog::wizards_familiar::waiting();
    } else {
        // The rat's escape plays after this frame.
        dialog::wizards_familiar::warning();
        game.set_flag(FLAG_CUTSCENE_PENDING);
    }
    return true;
}

// Eliza, once the rat is beaten, is asked whether she wants it. A traveler who says no takes it
// to Malrec; one who never asks takes it there anyway.
bool familiar_eliza_talk() {
    if(game.get_flag(FLAG_FAMILIAR_REPORTED)) {
        if(!game.get_flag(FLAG_FAMILIAR_ELIZA))
            return false;
        dialog::wizards_familiar::eliza_crumb();
        return true;
    }
    if(!game.get_flag(FLAG_FAMILIAR_CLEAR))
        return false;
    dialog::wizards_familiar::eliza_rat();
    if(dialog::wizards_familiar::eliza_ask()) {
        dialog::wizards_familiar::eliza_keeps();
        rat_home(true);
    } else {
        dialog::wizards_familiar::eliza_declines();
    }
    return true;
}

void familiar_escape_played() {
    quest_start(QUEST_FAMILIAR);
}

// The aftermath begins from the black of the battle.
void familiar_victory() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}
