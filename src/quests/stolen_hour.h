#ifndef QUEST_STOLEN_HOUR_H
#define QUEST_STOLEN_HOUR_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Once the giant is beaten, the baker's door opens on a shop in which time has stopped: Hesper
// stands at her oven with her mouth open on the first half of a word, a loaf hangs in the air above
// the coals, and nothing moves but a small imp that runs out with the clockmaker's hourglass. It
// runs for the clockmaker's shop, whose door opens for the traveler from then on. In the shop the
// hour is hiding in the one of Corin's three clocks that runs backward, and the traveler may open
// it, or may shake the wall and fight the imp and its cousin. Both ways pay the same and both let
// the hour out: Hesper finishes her word, and her oven starts again. Corin gives the traveler a
// pendant for the trouble. The imp never speaks: Corin tells what it is, and what it does. 
// stolen_hour.cpp plays the story, and assets/dialog/stolen_hour.md holds the words.

template <> struct Quest<QUEST_STOLEN_HOUR> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_HOUR_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_HOUR_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::stolen_hour::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_HOUR_REPORTED))
            return dialog::stolen_hour::summary_done();
        if(game.get_flag(FLAG_HOUR_CLEAR))
            return dialog::stolen_hour::summary_clear();
        return dialog::stolen_hour::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_HOUR_CLEAR) ? dialog::stolen_hour::objective_report()
                                              : dialog::stolen_hour::objective_clock();
    }

    // The marker names the clockmaker's door, then the clock wall, and then Corin.
    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_HOUR_CLEAR)) {
            if(quest_fixed_marker<positions::ClockmakerDoor>(area, out))
                return true;
            return quest_fixed_marker<positions::CorinBench>(area, out);
        }
        return quest_actor_marker<positions::CorinBank>(NPC_CORIN, area, out);
    }

    static void start() {
        game.set_flag(FLAG_HOUR_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_HOUR_CLEAR, FLAG_HOUR_STARTED) &&
               quest_follows(FLAG_HOUR_REPORTED, FLAG_HOUR_CLEAR);
    }
};

#endif
