#include "story.h"

#include "dialog.h"
#include "lights_out_cave.h"
#include "quests/giant_rat.h"
#include "quests/go_home.h"

RPG_NOINLINE void story_update() {
    // The quests in order. One that moved the story on lets its panel appear first.
    if(!go_home_update())
        giant_rat_update();
}

// Bram turns everyone back. A traveler who has fought one of the creatures says so. Out of line,
// so that the exploration frame, where conversations start, stays small.
RPG_NOINLINE static void talk_to_bram() {
    dialog::bram::blocked();
    if(game.get_flag(FLAG_RAT_DEFEATED))
        dialog::bram::rat_reply();
}

void story_talk(NPC_ID id) {
    if(!giant_rat_talk(id) && id == NPC_BRAM)
        talk_to_bram();
}

// Out of line for the same reason: every boulder answers through it.
RPG_NOINLINE void story_push_boulder(NPC_ID id) {
    if(id == NPC_LIGHTS_OUT_CAVE_BOULDER)
        lights_out_cave_push_boulder();
    else
        go_home_push_boulder(id);
}

// Out of line: the exploration loop asks every frame, and inlining would grow the frame that
// every deep path stands on.
RPG_NOINLINE bool story_class_choice_due() {
    return giant_rat_class_choice_due();
}

void story_choose_classes(MOVEMENT_CLASS movement, ATTACK_CLASS attack) {
    PartyMember& traveler = game.party.members[0];
    traveler.movement_class = movement;
    traveler.attack_class = attack;
    game.set_flag(FLAG_CLASSES_CHOSEN);
}

// A new game opens with its cutscene before the first exploration frame, which is the one in which
// the traveler speaks on waking. Out of line, because the exploration loop asks every frame.
RPG_NOINLINE CUTSCENE story_cutscene_due() {
    return game.get_flag(FLAG_INTRO_SHOWN) ? CUTSCENE_NONE : CUTSCENE_OPENING;
}

uint16_t story_locked_menu_items() {
    uint16_t locked = 0;
    if(!game.get_flag(FLAG_MENU_PARTY))
        locked |= 1u << PAUSE_PARTY;
    if(!game.get_flag(FLAG_MENU_SUPPLIES))
        locked |= 1u << PAUSE_SUPPLIES;
    if(!game.get_flag(FLAG_MENU_JOURNAL))
        locked |= 1u << PAUSE_JOURNAL;
    return locked;
}
