#ifndef QUEST_WIZARDS_FAMILIAR_H
#define QUEST_WIZARDS_FAMILIAR_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// After the pie, Malrec's pet rat sneezes and bolts from his place of custody, to the bedroom in
// Eliza's house where the traveler once met its cousin. It calls two giant rats and hides behind
// them. Afterward the rat goes home with Malrec or stays with Eliza, whichever the traveler
// chooses by whom they ask. assets/dialog/wizards_familiar.md holds the words.

template <> struct Quest<QUEST_FAMILIAR> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_FAMILIAR_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_FAMILIAR_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::wizards_familiar::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_FAMILIAR_REPORTED))
            return game.get_flag(FLAG_FAMILIAR_ELIZA) ? dialog::wizards_familiar::summary_done_eliza()
                                                      : dialog::wizards_familiar::summary_done_malrec();
        if(game.get_flag(FLAG_FAMILIAR_CLEAR))
            return dialog::wizards_familiar::summary_clear();
        return dialog::wizards_familiar::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_FAMILIAR_CLEAR) ? dialog::wizards_familiar::objective_home()
                                                  : dialog::wizards_familiar::objective_follow();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(game.get_flag(FLAG_FAMILIAR_CLEAR)) {
            if(area == AREA_VILLAGE_INTERIORS)
                return quest_actor_marker<ElizaAtAlden>(NPC_ELIZA, area, out);
            return quest_fixed_marker<AldenDoor>(area, out);
        }
        return quest_fixed_marker<ElizaDoor>(area, out) || quest_fixed_marker<RatNest>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_FAMILIAR_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_FAMILIAR_STARTED, FLAG_PIE) &&
               quest_follows(FLAG_FAMILIAR_CLEAR, FLAG_FAMILIAR_STARTED) &&
               quest_follows(FLAG_FAMILIAR_REPORTED, FLAG_FAMILIAR_CLEAR) &&
               quest_follows(FLAG_FAMILIAR_ELIZA, FLAG_FAMILIAR_REPORTED);
    }
};

#endif
