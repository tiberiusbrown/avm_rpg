#ifndef QUEST_MOON_HUNT_H
#define QUEST_MOON_HUNT_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Once the bridge is open, Isolde hears a hunting horn at the inn and sends the traveler down the
// south road, where torn pennants lead to a trader's wagon (CUTSCENE_MOON_HUNT). The trader Dunn
// shouts prices from its roof at two wolves, and the scene ends in their fight, an actorless
// encounter on a board with cover. Dunn thanks the traveler with ten gold and sends a carrier to
// the inn, which opens his carriers' hall in Stonehaven. A traveler who finds the wagon first is
// started on the quest once the wolves are beaten. Afterward the road shows the wagon gone, Isolde
// and Fenn reward the traveler, and the hall holds Dunn's gifts and his boots. moon_hunt.cpp plays
// the story, and assets/dialog/moon_hunt.md holds the words.

template <> struct Quest<QUEST_MOON_HUNT> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_MOON_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_MOON_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::moon_hunt::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_MOON_REPORTED))
            return dialog::moon_hunt::summary_done();
        if(game.get_flag(FLAG_MOON_CLEAR))
            return dialog::moon_hunt::summary_clear();
        return dialog::moon_hunt::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_MOON_CLEAR) ? dialog::moon_hunt::objective_report()
                                              : dialog::moon_hunt::objective_road();
    }

    // The marker names the wagon until the wolves are beaten, and then Dunn beside it.
    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_MOON_CLEAR))
            return quest_fixed_marker<positions::MoonWagon>(area, out);
        return quest_actor_marker<positions::MoonTrader>(NPC_DUNN, area, out);
    }

    static void start() {
        game.set_flag(FLAG_MOON_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_MOON_CLEAR, FLAG_MOON_STARTED) &&
               quest_follows(FLAG_MOON_REPORTED, FLAG_MOON_CLEAR);
    }
};

#endif
