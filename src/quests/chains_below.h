#ifndef QUEST_CHAINS_BELOW_H
#define QUEST_CHAINS_BELOW_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Hale's sister Marit rode the quarry lift down a week ago and has not come up, and Hale hears her
// old signal from the shaft. He must work the winch, so he asks the traveler to ride the cage
// down. The traveler faces the hoist and says they are ready: one scene lowers the cage
// (CUTSCENE_CHAINS_DESCENT), and the goblins who hold her below fight as an actorless enemy on the
// cave board. The second scene (CUTSCENE_CHAINS_REUNION) frees her and rides her up to her brother.
// Hale's next word completes the quest, with a Riveted Apron. Both scenes borrow the southern mine
// as a backdrop, so the quest has no map of its own. chains_below.cpp plays the story, and
// assets/dialog/chains_below.md holds the words.

template <> struct Quest<QUEST_CHAINS_BELOW> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_CHAINS_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_CHAINS_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::chains_below::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_CHAINS_REPORTED))
            return dialog::chains_below::summary_done();
        if(game.get_flag(FLAG_CHAINS_CLEAR))
            return dialog::chains_below::summary_clear();
        return dialog::chains_below::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_CHAINS_CLEAR) ? dialog::chains_below::objective_report()
                                                : dialog::chains_below::objective_lift();
    }

    // The marker names the hoist until the goblins are beaten, then follows Hale.
    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_CHAINS_CLEAR))
            return quest_fixed_marker<positions::QuarryHoist>(area, out);
        return quest_actor_marker<positions::MinerHalePost>(NPC_HALE, area, out);
    }

    static void start() {
        game.set_flag(FLAG_CHAINS_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_CHAINS_REPORTED, FLAG_CHAINS_CLEAR) &&
               quest_follows(FLAG_CHAINS_CLEAR, FLAG_CHAINS_STARTED);
    }
};

#endif
