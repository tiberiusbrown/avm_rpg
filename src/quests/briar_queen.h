#ifndef QUEST_BRIAR_QUEEN_H
#define QUEST_BRIAR_QUEEN_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Lowen, in Stonehaven, has heard that Tessa's orchard in the east meadow is losing its apples, its
// ladder and, for an afternoon, her brother-in-law. Tessa waits at the orchard gate with a pruning
// hook. Whoever says that they will go in is walked into the trees (CUTSCENE_BRIAR), where a giant
// spider drops from the branches, and two mushrooms that were not there yesterday come up beside
// it. The fight is an actorless encounter on the grove's board. Afterward Tessa gives the traveler
// her rosette, sells an old coat, and offers a place in the party. A traveler who goes to the
// gate first is started on the quest by saying yes to Tessa. briar_queen.cpp plays the story, and
// assets/dialog/briar_queen.md holds the words.

template <> struct Quest<QUEST_BRIAR_QUEEN> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_BRIAR_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_BRIAR_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::briar_queen::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_BRIAR_REPORTED))
            return dialog::briar_queen::summary_done();
        if(game.get_flag(FLAG_BRIAR_CLEAR))
            return dialog::briar_queen::summary_clear();
        return dialog::briar_queen::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_BRIAR_CLEAR) ? dialog::briar_queen::objective_report()
                                               : dialog::briar_queen::objective_orchard();
    }

    // The marker names the orchard gate, where Tessa waits.
    static bool marker(uint8_t area, TilePos& out) {
        return quest_actor_marker<positions::TessaPost>(NPC_TESSA, area, out);
    }

    static void start() {
        game.set_flag(FLAG_BRIAR_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_BRIAR_CLEAR, FLAG_BRIAR_STARTED) &&
               quest_follows(FLAG_BRIAR_REPORTED, FLAG_BRIAR_CLEAR);
    }
};

#endif
