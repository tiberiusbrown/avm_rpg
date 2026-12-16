#ifndef QUEST_BLACK_KNIGHT_H
#define QUEST_BLACK_KNIGHT_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Maud, the newest guard of the Stonehaven gatehouse, shows the traveler a shield that a challenger
// split in two and left for the next volunteer, with a polite note, and the suit of armor in the
// armory has stood very straight since. The traveler answers its challenge at the armor's stand: the
// armor steps out, bows, draws its sword and points it, and the fight is a bout of the whole party
// against it, on the house's board, that pays nothing, never ends the game and leaves the party as
// it was. The traveler may try again as often as they like. When the armor falls, its visor lifts to
// a wisp of blue fire that goes out, and its sword is left on the stand. Maud thanks the traveler
// with the guard's crest, Dara takes over the gate, and Maud offers to travel. The armor never
// speaks: Maud tells what it does. black_knight.cpp plays the story, and
// assets/dialog/black_knight.md holds the words.

template <> struct Quest<QUEST_BLACK_KNIGHT> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_KNIGHT_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_KNIGHT_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::black_knight::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_KNIGHT_REPORTED))
            return dialog::black_knight::summary_done();
        if(game.get_flag(FLAG_KNIGHT_CLEAR))
            return dialog::black_knight::summary_clear();
        return dialog::black_knight::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_KNIGHT_CLEAR) ? dialog::black_knight::objective_report()
                                                : dialog::black_knight::objective_armory();
    }

    // The marker names the gatehouse door, then the armor's stand until the armor is beaten, and then
    // Maud.
    static bool marker(uint8_t area, TilePos& out) {
        if(quest_fixed_marker<positions::GatehouseDoor>(area, out))
            return true;
        if(!game.get_flag(FLAG_KNIGHT_CLEAR))
            return quest_fixed_marker<positions::ArmorStand>(area, out);
        return quest_actor_marker<positions::MaudPost>(NPC_MAUD, area, out);
    }

    static void start() {
        game.set_flag(FLAG_KNIGHT_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_KNIGHT_CLEAR, FLAG_KNIGHT_STARTED) &&
               quest_follows(FLAG_KNIGHT_REPORTED, FLAG_KNIGHT_CLEAR);
    }
};

#endif
