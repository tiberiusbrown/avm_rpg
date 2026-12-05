#ifndef QUEST_GIANT_RAT_H
#define QUEST_GIANT_RAT_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Eliza comes to the traveler for help with a giant rat in her bedroom. The quest starts as soon as
// Eliza calls out, since it is part of the main story. The rat's defeat is its enemy flag; the
// quest completes when the traveler tells Eliza, who hands over a potion. giant_rat.cpp plays the
// story, and assets/dialog/giant_rat.md holds the words.

// One frame of the story, after the NPC dialog.
void giant_rat_update();
// A conversation with `id`. Returns whether the quest had something to say.
bool giant_rat_talk(NPC_ID id);
// The traveler has seen the rat and must choose classes before going on.
bool giant_rat_class_choice_due();

template <> struct Quest<QUEST_GIANT_RAT> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_RAT_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_ELIZA_GREETED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::giant_rat::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_RAT_REPORTED))
            return dialog::giant_rat::summary_done();
        if(game.get_flag(FLAG_RAT_DEFEATED))
            return dialog::giant_rat::summary_defeated();
        if(game.get_flag(FLAG_RAT_ACCEPTED))
            return dialog::giant_rat::summary_accepted();
        return dialog::giant_rat::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(!game.get_flag(FLAG_RAT_ACCEPTED))
            return dialog::giant_rat::objective_talk();
        return game.get_flag(FLAG_RAT_DEFEATED) ? dialog::giant_rat::objective_return()
                                                : dialog::giant_rat::objective_home();
    }

    // Outdoors the marker names a house. Indoors it follows Eliza or the rat.
    static bool marker(uint8_t area, TilePos& out) {
        bool eliza = !game.get_flag(FLAG_RAT_ACCEPTED) || game.get_flag(FLAG_RAT_DEFEATED);
        if(area == positions::AldenDoor.area)
            return eliza ? quest_fixed_marker<positions::AldenDoor>(area, out)
                         : quest_fixed_marker<positions::ElizaDoor>(area, out);
        return eliza ? quest_actor_marker<positions::ElizaAtAlden>(NPC_ELIZA, area, out)
                     : quest_actor_marker<positions::RatNest>((NPC_ID)NPC_ENEMY_FIRST, area, out);
    }

    static void start() {
        game.set_flag(FLAG_ELIZA_GREETED);
    }

    // Each step follows the one before it.
    static bool consistent() {
        return quest_follows(FLAG_ELIZA_GREETED, FLAG_HOME_REACHED) &&
               quest_follows(FLAG_RAT_ACCEPTED, FLAG_ELIZA_GREETED) &&
               quest_follows(FLAG_RAT_SIGHTED, FLAG_RAT_ACCEPTED) &&
               quest_follows(FLAG_CLASSES_CHOSEN, FLAG_RAT_SIGHTED) &&
               quest_follows(FLAG_MENU_PARTY, FLAG_CLASSES_CHOSEN) &&
               quest_follows(FLAG_RAT_DEFEATED, FLAG_RAT_ACCEPTED) &&
               quest_follows(FLAG_RAT_REPORTED, FLAG_RAT_DEFEATED) &&
               quest_follows(FLAG_MENU_SUPPLIES, FLAG_RAT_REPORTED);
    }
};

#endif
