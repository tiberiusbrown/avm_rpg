#ifndef QUEST_COLD_IRON_H
#define QUEST_COLD_IRON_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Ulf, the smith of Stonehaven, can forge nothing that holds, and asks the traveler for cold iron
// ore. The miners at the old quarry have some set aside, and Tobin, who keeps their ore sacks,
// gives it to a traveler whom Ulf sent. Tobin never joins the party, so the ore is always at his
// post. Taking the ore to Ulf sends him to the forge, which the traveler watches
// (CUTSCENE_FORGING), and a second word with him completes the quest, with an Iron Fang from his
// forge. cold_iron.cpp plays the story, and assets/dialog/cold_iron.md holds the words.

// A conversation with `id`. Returns whether the quest had something to say.
bool cold_iron_talk(NPC_ID id);

template <> struct Quest<QUEST_COLD_IRON> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_COLD_IRON_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_COLD_IRON_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::cold_iron::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_COLD_IRON_REPORTED))
            return dialog::cold_iron::summary_done();
        if(game.get_flag(FLAG_COLD_IRON_FORGED))
            return dialog::cold_iron::summary_forged();
        if(game.get_flag(FLAG_COLD_IRON_ORE))
            return dialog::cold_iron::summary_ore();
        return dialog::cold_iron::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_COLD_IRON_FORGED))
            return dialog::cold_iron::objective_fang();
        return game.get_flag(FLAG_COLD_IRON_ORE) ? dialog::cold_iron::objective_forge()
                                                 : dialog::cold_iron::objective_ore();
    }

    // The marker follows Tobin at the quarry until the traveler has the ore, then names the
    // smithy's door outdoors and follows Ulf inside.
    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_COLD_IRON_ORE))
            return quest_actor_marker<positions::MinerTobinPost>(NPC_TOBIN, area, out);
        if(area == positions::SmithyDoor.area)
            return quest_fixed_marker<positions::SmithyDoor>(area, out);
        return quest_actor_marker<positions::UlfForge>(NPC_ULF, area, out);
    }

    static void start() {
        game.set_flag(FLAG_COLD_IRON_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_COLD_IRON_REPORTED, FLAG_COLD_IRON_FORGED) &&
               quest_follows(FLAG_COLD_IRON_FORGED, FLAG_COLD_IRON_ORE) &&
               quest_follows(FLAG_COLD_IRON_ORE, FLAG_COLD_IRON_STARTED);
    }
};

#endif
