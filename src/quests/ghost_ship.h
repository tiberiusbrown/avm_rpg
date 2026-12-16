#ifndef QUEST_GHOST_SHIP_H
#define QUEST_GHOST_SHIP_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Once the giant is beaten, Pell shows the traveler a letter that the captain of a sunken ship has
// written back to him, in a handwriting that has improved. The crew is stuck on the headland shore
// east of the road, behind on a toll, and not the kind that a gate keeps: the moaning kind. At the
// shore the fog closes in, the ghost captain and two skeletons of his crew appear, and the fight
// follows. Afterward the crew walks into the mist and the captain tips his hat. Pell has the reply,
// and the hut by the headland path is the galley that they leave. The ship gives no access to Venlor.
// The ghost never speaks: Pell reads what the captain wrote. ghost_ship.cpp plays the story, and
// assets/dialog/ghost_ship.md holds the words.

template <> struct Quest<QUEST_GHOST_SHIP> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_SHIP_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_SHIP_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::ghost_ship::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_SHIP_REPORTED))
            return dialog::ghost_ship::summary_done();
        if(game.get_flag(FLAG_SHIP_CLEAR))
            return dialog::ghost_ship::summary_clear();
        return dialog::ghost_ship::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_SHIP_CLEAR) ? dialog::ghost_ship::objective_report()
                                              : dialog::ghost_ship::objective_headland();
    }

    // The marker names the shore until the crew is settled, and then Pell.
    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_SHIP_CLEAR))
            return quest_fixed_marker<positions::ShipSite>(area, out);
        return quest_actor_marker<positions::PellStreet>(NPC_PELL, area, out);
    }

    static void start() {
        game.set_flag(FLAG_SHIP_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_SHIP_CLEAR, FLAG_SHIP_STARTED) &&
               quest_follows(FLAG_SHIP_REPORTED, FLAG_SHIP_CLEAR);
    }
};

#endif
