#ifndef QUEST_SERPENT_FORD_H
#define QUEST_SERPENT_FORD_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Hamlin watches a man wave from a rock in the river past the bridge, and the man's boat spin in
// the reeds. Out on the stones that reach into the river the ferryman Piers insists that he is
// fine, and the traveler who stands beside him sees why (CUTSCENE_FORD): a coil slips off the rock
// and under the boat, and a snake and a slime come ashore. The fight is an actorless encounter on
// the riverbank's board. Afterward Piers is on the north bank by his bench, never having been in
// danger, and Hamlin pays the traveler and gives a bead from the ferry rope. A traveler who goes
// out to the rock first is started on the quest by the scene. serpent_ford.cpp plays the story,
// and assets/dialog/serpent_ford.md holds the words.

namespace ford {

inline constexpr TilePos BOAT_ADRIFT{
    positions::FordRock.area, positions::FordRock.x + 3, positions::FordRock.y};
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
        return game.get_flag(FLAG_FORD_CLEAR) ? dialog::serpent_ford::objective_report()
                                              : dialog::serpent_ford::objective_rock();
    }

    // The marker names the rock until the creatures are beaten, and then Hamlin on his bank.
    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_FORD_CLEAR))
            return quest_fixed_marker<positions::FordRock>(area, out);
        return quest_actor_marker<positions::HamlinBank>(NPC_HAMLIN, area, out);
    }

    static void start() {
        game.set_flag(FLAG_FORD_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_FORD_CLEAR, FLAG_FORD_STARTED) &&
               quest_follows(FLAG_FORD_REPORTED, FLAG_FORD_CLEAR);
    }
};

#endif
