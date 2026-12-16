#ifndef QUEST_STOLEN_HOUR_H
#define QUEST_STOLEN_HOUR_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// The imp's floury tracks lead from the bakery to Corin's workbench. The clock key opens the
// cases on the north wall. The riddle and the fight both return the hour to Hesper.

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
        if(game.get_flag(FLAG_HOUR_KEY))
            return dialog::stolen_hour::summary_key();
        return dialog::stolen_hour::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_HOUR_CLEAR))
            return dialog::stolen_hour::objective_report();
        return game.get_flag(FLAG_HOUR_KEY) ? dialog::stolen_hour::objective_clock()
                                            : dialog::stolen_hour::objective_bench();
    }

    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_HOUR_CLEAR)) {
            if(quest_fixed_marker<positions::ClockmakerDoor>(area, out))
                return true;
            if(game.get_flag(FLAG_HOUR_KEY))
                return quest_fixed_marker<positions::ClockWallRegion.tile_at(1, 0)>(area, out);
            return quest_fixed_marker<positions::CorinBench>(area, out);
        }
        return quest_actor_marker<positions::CorinBank>(NPC_CORIN, area, out);
    }

    static void start() {
        game.set_flag(FLAG_HOUR_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_HOUR_KEY, FLAG_HOUR_STARTED) &&
               quest_follows(FLAG_HOUR_CLEAR, FLAG_HOUR_STARTED) &&
               quest_follows(FLAG_HOUR_REPORTED, FLAG_HOUR_CLEAR);
    }
};

#endif
