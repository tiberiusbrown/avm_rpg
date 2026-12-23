#ifndef QUEST_VANISHING_ACT_H
#define QUEST_VANISHING_ACT_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Agnes, the weaver of Stonehaven, has been taken from a house bolted on the inside, by a showman
// whose hat trades places with things. A dozen people, a notice, and the things that
// Pettifer's trades leave about the country can each start the quest, and all of them lead to the
// weaver's door. It waits for nothing in the story, however hard it is early on. The trail runs from there through the western field, the cellar of the
// old fold, the river's islets, the abbey bridge, and the Hall of Cabinets to the old fair green.
//
// Every place on the trail stands in the world from the start, and a traveler may find any of them
// first, but none of them lets anyone in or on until the quest has reached the weaver's house.
// Agnes tore a silk rose off her kidnapper's coat there (FLAG_ROSE_HOUSE), and the showman's
// doors and practice hats answer only to someone who carries it. The fold and the islets
// can then be searched in either order. The guard by the bridge comes when both have been read, and
// the brass rose that it held is the handle of the hall's door. vanishing_act.cpp plays the story,
// logic/trade_board.h holds the puzzles, and assets/dialog/vanishing_act.md holds the words.

template <> struct Quest<QUEST_VANISHING_ACT> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_ROSE_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_ROSE_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::vanishing_act::title();
    }

    static char const PROGMEM* summary() {
        if(game.get_flag(FLAG_ROSE_REPORTED))
            return dialog::vanishing_act::summary_done();
        if(game.get_flag(FLAG_ROSE_FINALE_CLEAR))
            return dialog::vanishing_act::summary_finale();
        if(game.get_flag(FLAG_ROSE_AGNES))
            return dialog::vanishing_act::summary_agnes();
        if(game.get_flag(FLAG_ROSE_BRIDGE_CLEAR))
            return dialog::vanishing_act::summary_bridge();
        if(!game.get_flag(FLAG_ROSE_HOUSE))
            return dialog::vanishing_act::summary_start();
        if(!game.get_flag(FLAG_ROSE_FIELD_CLEAR))
            return dialog::vanishing_act::summary_house();
        if(!game.get_flag(FLAG_ROSE_FOLD))
            return dialog::vanishing_act::summary_field();
        return game.get_flag(FLAG_ROSE_RIVER) ? dialog::vanishing_act::summary_river()
                                              : dialog::vanishing_act::summary_fold();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_ROSE_FINALE_CLEAR))
            return dialog::vanishing_act::objective_after();
        if(game.get_flag(FLAG_ROSE_AGNES))
            return dialog::vanishing_act::objective_green();
        if(game.get_flag(FLAG_ROSE_HALL_ONE))
            return dialog::vanishing_act::objective_rescue();
        if(game.get_flag(FLAG_ROSE_BRIDGE_CLEAR))
            return dialog::vanishing_act::objective_hall();
        if(!game.get_flag(FLAG_ROSE_HOUSE))
            return dialog::vanishing_act::objective_house();
        if(!game.get_flag(FLAG_ROSE_FIELD_CLEAR))
            return dialog::vanishing_act::objective_field();
        if(!game.get_flag(FLAG_ROSE_FOLD))
            return dialog::vanishing_act::objective_fold();
        return game.get_flag(FLAG_ROSE_RIVER) ? dialog::vanishing_act::objective_bridge()
                                              : dialog::vanishing_act::objective_river();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(game.get_flag(FLAG_ROSE_AGNES))
            return quest_fixed_marker<FairGreenStage>(area, out);
        if(game.get_flag(FLAG_ROSE_BRIDGE_CLEAR))
            return quest_fixed_marker<HallOfCabinetsEntrance>(area, out) ||
                   quest_fixed_marker<HallAgnes>(area, out);
        if(!game.get_flag(FLAG_ROSE_HOUSE))
            return quest_fixed_marker<WeaverDoor>(area, out);
        if(!game.get_flag(FLAG_ROSE_FIELD_CLEAR))
            return quest_fixed_marker<LoomStool>(area, out);
        if(!game.get_flag(FLAG_ROSE_FOLD))
            return quest_fixed_marker<OldFoldEntrance>(area, out) ||
                   quest_fixed_marker<FoldPoster>(area, out);
        if(!game.get_flag(FLAG_ROSE_RIVER))
            return quest_fixed_marker<RiverNote>(area, out);
        return quest_fixed_marker<RoseBridgeGuard>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_ROSE_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_ROSE_HOUSE, FLAG_ROSE_STARTED) &&
               quest_follows(FLAG_ROSE_FIELD_CLEAR, FLAG_ROSE_HOUSE) &&
               quest_follows(FLAG_ROSE_FOLD, FLAG_ROSE_HOUSE) &&
               quest_follows(FLAG_ROSE_RIVER, FLAG_ROSE_HOUSE) &&
               quest_follows(FLAG_ROSE_BRIDGE_CLEAR, FLAG_ROSE_FIELD_CLEAR) &&
               quest_follows(FLAG_ROSE_BRIDGE_CLEAR, FLAG_ROSE_FOLD) &&
               quest_follows(FLAG_ROSE_BRIDGE_CLEAR, FLAG_ROSE_RIVER) &&
               quest_follows(FLAG_ROSE_HALL_ONE, FLAG_ROSE_BRIDGE_CLEAR) &&
               quest_follows(FLAG_ROSE_HALL_CLEAR, FLAG_ROSE_HALL_ONE) &&
               quest_follows(FLAG_ROSE_HALL_TWO, FLAG_ROSE_HALL_CLEAR) &&
               quest_follows(FLAG_ROSE_AGNES, FLAG_ROSE_HALL_TWO) &&
               quest_follows(FLAG_ROSE_FINALE_CLEAR, FLAG_ROSE_AGNES) &&
               quest_follows(FLAG_ROSE_REPORTED, FLAG_ROSE_FINALE_CLEAR);
    }
};

#endif
