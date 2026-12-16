#ifndef QUEST_GHOST_SHIP_H
#define QUEST_GHOST_SHIP_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// The captain needs a carrier for the crew's last letters. Learn the mail signal at the galley,
// knock on the stump at the shore, and take the letters back to Pell after the fight.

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
        if(game.get_flag(FLAG_SHIP_SIGNAL))
            return dialog::ghost_ship::summary_signal();
        return dialog::ghost_ship::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_SHIP_CLEAR))
            return dialog::ghost_ship::objective_report();
        return game.get_flag(FLAG_SHIP_SIGNAL) ? dialog::ghost_ship::objective_headland()
                                               : dialog::ghost_ship::objective_stove();
    }

    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_SHIP_CLEAR))
            return quest_actor_marker<positions::PellStreet>(NPC_PELL, area, out);
        if(game.get_flag(FLAG_SHIP_SIGNAL))
            return quest_fixed_marker<positions::ShipCompass>(area, out);
        return quest_fixed_marker<positions::HutDoor>(area, out) ||
               quest_fixed_marker<positions::HutStove>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_SHIP_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_SHIP_SIGNAL, FLAG_SHIP_STARTED) &&
               quest_follows(FLAG_SHIP_CLEAR, FLAG_SHIP_STARTED) &&
               quest_follows(FLAG_SHIP_REPORTED, FLAG_SHIP_CLEAR);
    }
};

#endif
