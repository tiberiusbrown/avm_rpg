#ifndef QUEST_BACKWARD_BURGLAR_H
#define QUEST_BACKWARD_BURGLAR_H

#include "dialog.h"
#include "logic/story.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Somebody breaks into the houses of Stonehaven at night and leaves things behind. It is Bess, who
// is giving back what Osbert, the treasurer, stole from the Keep's strongroom in the flood winter.
// He hid it in four stores behind walk-in locks (logic/lock_board.h). She has emptied two of them,
// and the traveler opens the other two for her.
//
// Every store stands in the world from the start, and it waits for nothing in the story. The mill
// and the lake take the brass key that she dropped in Voss's room, the quarry the key that she
// hands over at her table, and the granary is hers to unlock. backward_burglar.cpp plays the
// story, and assets/dialog/backward_burglar.md holds the words.

template <> struct Quest<QUEST_BACKWARD_BURGLAR> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_BURGLAR_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_BURGLAR_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::backward_burglar::title();
    }

    static char const PROGMEM* summary() {
        if(game.get_flag(FLAG_BURGLAR_REPORTED))
            return dialog::backward_burglar::summary_done();
        if(game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR))
            return dialog::backward_burglar::summary_rounds();
        if(game.get_flag(FLAG_BURGLAR_SACK))
            return dialog::backward_burglar::summary_vault();
        if(game.get_flag(FLAG_BURGLAR_LEDGER))
            return dialog::backward_burglar::summary_granary();
        if(game.get_flag(FLAG_BURGLAR_KITCHEN))
            return dialog::backward_burglar::summary_quarry();
        if(game.get_flag(FLAG_BURGLAR_ROAD_CLEAR))
            return dialog::backward_burglar::summary_kitchen();
        if(game.get_flag(FLAG_BURGLAR_WATCHED))
            return dialog::backward_burglar::summary_cart();
        if(game.get_flag(FLAG_BURGLAR_PLAN))
            return dialog::backward_burglar::summary_watch();
        if(burglar_stores_found())
            return dialog::backward_burglar::summary_iven();
        if(game.get_flag(FLAG_BURGLAR_TALLY))
            return dialog::backward_burglar::summary_lake();
        if(game.get_flag(FLAG_BURGLAR_MILL_OPEN))
            return dialog::backward_burglar::summary_tally();
        if(game.get_flag(FLAG_BURGLAR_LAKE_TALLY))
            return dialog::backward_burglar::summary_mill();
        if(game.get_flag(FLAG_BURGLAR_KEY))
            return game.get_flag(FLAG_BURGLAR_BELL) ? dialog::backward_burglar::summary_both()
                                                    : dialog::backward_burglar::summary_stores();
        if(game.get_flag(FLAG_BURGLAR_VISIT))
            return dialog::backward_burglar::summary_key();
        return game.get_flag(FLAG_BURGLAR_HEARD) ? dialog::backward_burglar::summary_start()
                                                 : dialog::backward_burglar::summary_door();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR))
            return dialog::backward_burglar::objective_rounds();
        if(game.get_flag(FLAG_BURGLAR_GRANARY_OPEN))
            return dialog::backward_burglar::objective_osbert();
        if(game.get_flag(FLAG_BURGLAR_LEDGER))
            return game.get_flag(FLAG_BURGLAR_SACK) ? dialog::backward_burglar::objective_vault()
                                                    : dialog::backward_burglar::objective_granary();
        if(game.get_flag(FLAG_BURGLAR_QUARRY_OPEN))
            return dialog::backward_burglar::objective_ledger();
        if(game.get_flag(FLAG_BURGLAR_KITCHEN))
            return dialog::backward_burglar::objective_quarry();
        if(game.get_flag(FLAG_BURGLAR_ROAD_CLEAR))
            return dialog::backward_burglar::objective_kitchen();
        if(game.get_flag(FLAG_BURGLAR_WATCHED))
            return dialog::backward_burglar::objective_cart();
        if(game.get_flag(FLAG_BURGLAR_PLAN))
            return dialog::backward_burglar::objective_watch();
        if(burglar_stores_found())
            return dialog::backward_burglar::objective_iven();
        if(game.get_flag(FLAG_BURGLAR_KEY))
            return game.get_flag(FLAG_BURGLAR_TALLY)
                       ? game.get_flag(FLAG_BURGLAR_LAKE_OPEN)
                             ? dialog::backward_burglar::objective_lake_tally()
                             : dialog::backward_burglar::objective_lake()
                   : game.get_flag(FLAG_BURGLAR_MILL_OPEN)
                       ? dialog::backward_burglar::objective_tally()
                       : dialog::backward_burglar::objective_mill();
        if(game.get_flag(FLAG_BURGLAR_VISIT))
            return dialog::backward_burglar::objective_key();
        return game.get_flag(FLAG_BURGLAR_HEARD) ? dialog::backward_burglar::objective_voss()
                                                 : dialog::backward_burglar::objective_door();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR))
            return quest_fixed_marker<OsbertSquare>(area, out);
        if(game.get_flag(FLAG_BURGLAR_SACK))
            return quest_fixed_marker<GranaryDoor>(area, out) ||
                   quest_fixed_marker<GranaryTrapdoor>(area, out) ||
                   quest_fixed_marker<VaultStage>(area, out);
        if(game.get_flag(FLAG_BURGLAR_LEDGER))
            return quest_fixed_marker<GranaryDoor>(area, out) ||
                   quest_fixed_marker<BessGranary>(area, out);
        if(game.get_flag(FLAG_BURGLAR_KITCHEN))
            return quest_fixed_marker<QuarryStoreDoor>(area, out) ||
                   quest_fixed_marker<QuarryLedger>(area, out);
        if(game.get_flag(FLAG_BURGLAR_ROAD_CLEAR))
            return quest_fixed_marker<WidowDoor>(area, out) ||
                   quest_fixed_marker<BessKitchen>(area, out);
        if(game.get_flag(FLAG_BURGLAR_WATCHED))
            return quest_fixed_marker<BessCart>(area, out);
        if(game.get_flag(FLAG_BURGLAR_PLAN))
            return quest_fixed_marker<StakeoutSpot>(area, out);
        if(burglar_stores_found())
            return quest_fixed_marker<TollkeeperDoor>(area, out) ||
                   quest_fixed_marker<IvenOffice>(area, out);
        // What a store has to tell is on its wall, and not in the creatures that eat there.
        if(game.get_flag(FLAG_BURGLAR_TALLY))
            return quest_fixed_marker<LakeStoreDoor>(area, out) ||
                   quest_fixed_marker<LakeTally>(area, out);
        if(game.get_flag(FLAG_BURGLAR_KEY))
            return quest_fixed_marker<MillHatch>(area, out) ||
                   quest_fixed_marker<MillTally>(area, out);
        // Nobody has told of the visit to Voss yet, and Osbert tells everyone.
        if(!game.get_flag(FLAG_BURGLAR_HEARD))
            return quest_fixed_marker<OsbertSquare>(area, out);
        return quest_fixed_marker<VeteranDoor>(area, out) ||
               quest_fixed_marker<BurglarKey>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_BURGLAR_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_BURGLAR_HEARD, FLAG_BURGLAR_STARTED) &&
               quest_follows(FLAG_BURGLAR_VISIT, FLAG_BURGLAR_HEARD) &&
               quest_follows(FLAG_BURGLAR_KEY, FLAG_BURGLAR_VISIT) &&
               quest_follows(FLAG_BURGLAR_MILL_OPEN, FLAG_BURGLAR_KEY) &&
               quest_follows(FLAG_BURGLAR_MILL_CLEAR, FLAG_BURGLAR_MILL_OPEN) &&
               quest_follows(FLAG_BURGLAR_LAKE_OPEN, FLAG_BURGLAR_KEY) &&
               quest_follows(FLAG_BURGLAR_LAKE_CLEAR, FLAG_BURGLAR_LAKE_OPEN) &&
               quest_follows(FLAG_BURGLAR_PLAN, FLAG_BURGLAR_MILL_OPEN) &&
               quest_follows(FLAG_BURGLAR_PLAN, FLAG_BURGLAR_LAKE_OPEN) &&
               quest_follows(FLAG_BURGLAR_WATCHED, FLAG_BURGLAR_PLAN) &&
               quest_follows(FLAG_BURGLAR_ROAD_CLEAR, FLAG_BURGLAR_WATCHED) &&
               quest_follows(FLAG_BURGLAR_KITCHEN, FLAG_BURGLAR_ROAD_CLEAR) &&
               quest_follows(FLAG_BURGLAR_QUARRY_OPEN, FLAG_BURGLAR_KITCHEN) &&
               quest_follows(FLAG_BURGLAR_QUARRY_CLEAR, FLAG_BURGLAR_QUARRY_OPEN) &&
               quest_follows(FLAG_BURGLAR_LEDGER, FLAG_BURGLAR_QUARRY_OPEN) &&
               quest_follows(FLAG_BURGLAR_SACK, FLAG_BURGLAR_LEDGER) &&
               quest_follows(FLAG_BURGLAR_GRANARY_FIRST, FLAG_BURGLAR_SACK) &&
               quest_follows(FLAG_BURGLAR_GRANARY_OPEN, FLAG_BURGLAR_GRANARY_FIRST) &&
               quest_follows(FLAG_BURGLAR_OSBERT_CLEAR, FLAG_BURGLAR_GRANARY_OPEN) &&
               quest_follows(FLAG_BURGLAR_REPORTED, FLAG_BURGLAR_OSBERT_CLEAR) &&
               quest_follows(FLAG_BURGLAR_BELL, FLAG_BURGLAR_HEARD) &&
               quest_follows(FLAG_BURGLAR_TALLY, FLAG_BURGLAR_MILL_OPEN) &&
               quest_follows(FLAG_BURGLAR_LAKE_TALLY, FLAG_BURGLAR_LAKE_OPEN);
    }
};

#endif
