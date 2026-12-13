#include "quests/fallen_brother.h"

#include "logic/story.h"
#include "sfx.h"

RPG_NOINLINE void fallen_oswin() {
    if(!game.get_flag(FLAG_RUBBINGS_REPORTED)) {
        dialog::abbey::oswin();
    } else if(!game.get_flag(FLAG_FALLEN_OSWIN)) {
        dialog::fallen_brother::oswin();
        game.set_flag(FLAG_FALLEN_OSWIN);
    } else if(!game.get_flag(FLAG_FALLEN_CLUE)) {
        dialog::fallen_brother::reminder();
    } else {
        dialog::fallen_brother::oswin_after();
    }
}

RPG_NOINLINE void fallen_matthias() {
    if(!game.get_flag(FLAG_FALLEN_OSWIN)) {
        dialog::abbey::matthias();
    } else if(!game.get_flag(FLAG_FALLEN_CLUE)) {
        dialog::fallen_brother::clue();
        game.set_flag(FLAG_FALLEN_CLUE);
    } else if(!game.get_flag(FLAG_FALLEN_NOTEBOOK)) {
        dialog::fallen_brother::directions();
    } else if(game.party.count >= PARTY_CAPACITY) {
        dialog::fallen_brother::full();
    } else if(dialog::fallen_brother::recruit()) {
        dialog::fallen_brother::join();
        party_recruit(NPC_MATTHIAS);
    } else {
        dialog::fallen_brother::decline();
    }
}

void fallen_search() {
    dialog::fallen_brother::search();
    game.set_flag(FLAG_FALLEN_STAIR);
    sfx_play(SFX_GRIND_OPEN);
}

void fallen_desk() {
    if(!game.get_flag(FLAG_FALLEN_LIT)) {
        dialog::fallen_brother::locked();
    } else if(game.get_flag(FLAG_FALLEN_NOTEBOOK)) {
        dialog::fallen_brother::found();
    } else {
        dialog::fallen_brother::notebook();
        game.set_flag(FLAG_FALLEN_NOTEBOOK);
    }
}

RPG_NOINLINE void fallen_anselm() {
    if(game.get_flag(FLAG_FALLEN_REPORTED)) {
        dialog::fallen_brother::next();
        return;
    }
    dialog::fallen_brother::anselm();
    game.set_flag(FLAG_FALLEN_REPORTED);
    quest_award_reward(QUEST_FALLEN_BROTHER, 35, 70);
    quest_track_followup(QUEST_BENEATH_STONEHAVEN);
    story_show_rewards();
}
