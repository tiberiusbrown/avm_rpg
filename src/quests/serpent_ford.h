#ifndef QUEST_SERPENT_FORD_H
#define QUEST_SERPENT_FORD_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// The One That Got Away. Once the bridge is open, Hamlin asks the traveler to hold the net, and
// something drags the lucky rod away upstream under the bridge (CUTSCENE_FORD_BITE). The float it
// left snagged by the bridge points upstream, and Piers, on the bench, saw the rod cross to the
// stones that reach into the river (CUTSCENE_FORD_WITNESS). Pulling it free there brings up a snake
// and a slime (CUTSCENE_FORD), an actorless encounter on the riverbank's board. Hamlin, who never
// saw them, is sure that whatever took the rod was far bigger, and pays with a bead from the ferry
// rope. Only Hamlin starts the quest, so its start notice comes at Hamlin's side. serpent_ford.cpp
// plays the story, and assets/dialog/serpent_ford.md holds the words.

namespace ford {

// Where the float snags, beside the north end of the bridge, and where the rod jams, in the water
// north of the causeway's rock. Both are water, reached from the bank and from the rock.
inline constexpr TilePos FLOAT = positions::FordFloat;
inline constexpr TilePos ROD = positions::FordRodSnag;
inline constexpr TilePos BOAT_MOORED{
    positions::FordBench.area, positions::FordBench.x, positions::FordBench.y + 1};

} // namespace ford

template <> struct Quest<QUEST_SERPENT_FORD> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_FORD_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_FORD_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::serpent_ford::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_FORD_REPORTED))
            return dialog::serpent_ford::summary_done();
        if(game.get_flag(FLAG_FORD_CLEAR))
            return dialog::serpent_ford::summary_clear();
        return dialog::serpent_ford::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_FORD_CLEAR))
            return dialog::serpent_ford::objective_report();
        if(game.get_flag(FLAG_FORD_LOCATED))
            return dialog::serpent_ford::objective_stones();
        return game.get_flag(FLAG_FORD_FLOAT) ? dialog::serpent_ford::objective_piers()
                                              : dialog::serpent_ford::objective_follow();
    }

    // The marker follows the trail: the float, then Piers, then the rod, and then Hamlin.
    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_FORD_CLEAR))
            return quest_actor_marker<positions::HamlinBank>(NPC_HAMLIN, area, out);
        if(game.get_flag(FLAG_FORD_LOCATED))
            return quest_fixed_marker<positions::FordRodSnag>(area, out);
        if(game.get_flag(FLAG_FORD_FLOAT))
            return quest_actor_marker<positions::FordBench>(NPC_PIERS, area, out);
        return quest_fixed_marker<positions::FordFloat>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_FORD_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_FORD_FLOAT, FLAG_FORD_STARTED) &&
               quest_follows(FLAG_FORD_LOCATED, FLAG_FORD_STARTED) &&
               quest_follows(FLAG_FORD_CLEAR, FLAG_FORD_STARTED) &&
               quest_follows(FLAG_FORD_REPORTED, FLAG_FORD_CLEAR);
    }
};

#endif
