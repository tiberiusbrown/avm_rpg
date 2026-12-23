#ifndef QUEST_UNBEATABLE_H
#define QUEST_UNBEATABLE_H

#include "dialog.h"
#include "logic/story.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Sir Bertram has fought every monster in the land, and nothing has ever beaten him, because his
// sister Linnet sews up his coat each time and is gone before he wakes. He tells the inn at
// Stonehaven otherwise, until a beast comes back to the Strand and he has to send for the gear that
// he left at his three greatest victories. The traveler finds a piece at each, with the creature
// that he slew there, in whatever order, and then follows a red thread to the Strand.
//
// The caves stand open from the start, and it waits for nothing in the story, but a jet fills the
// first passage of each and only Sir Bertram can stand in one (logic/march_board.h). He comes once
// he has asked for help at the inn. unbeatable.cpp plays the story, and
// assets/dialog/unbeatable.md holds the words.

template <> struct Quest<QUEST_UNBEATABLE> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_BERTRAM_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_BERTRAM_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::unbeatable::title();
    }

    static char const PROGMEM* summary() {
        if(game.get_flag(FLAG_BERTRAM_REPORTED))
            return dialog::unbeatable::summary_done();
        if(game.get_flag(FLAG_BERTRAM_STRAND_CLEAR))
            return dialog::unbeatable::summary_after();
        if(game.get_flag(FLAG_BERTRAM_STRAND_OPEN))
            return dialog::unbeatable::summary_den();
        if(game.get_flag(FLAG_BERTRAM_LINNET))
            return dialog::unbeatable::summary_strand();
        if(game.get_flag(FLAG_BERTRAM_THREAD))
            return dialog::unbeatable::summary_thread();
        if(!game.get_flag(FLAG_BERTRAM_HIRED))
            return dialog::unbeatable::summary_start();
        return bertram_gear_found() ? dialog::unbeatable::summary_room()
                                    : dialog::unbeatable::summary_sites();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_BERTRAM_STRAND_CLEAR))
            return dialog::unbeatable::objective_after();
        if(game.get_flag(FLAG_BERTRAM_STRAND_OPEN))
            return dialog::unbeatable::objective_den();
        if(game.get_flag(FLAG_BERTRAM_LINNET))
            return dialog::unbeatable::objective_strand();
        if(game.get_flag(FLAG_BERTRAM_THREAD))
            return dialog::unbeatable::objective_thread();
        if(!game.get_flag(FLAG_BERTRAM_HIRED))
            return dialog::unbeatable::objective_start();
        if(!game.get_flag(FLAG_BERTRAM_TARN_CLEAR))
            return dialog::unbeatable::objective_tarn();
        if(!game.get_flag(FLAG_BERTRAM_TOR_CLEAR))
            return dialog::unbeatable::objective_tor();
        return game.get_flag(FLAG_BERTRAM_CRAG_CLEAR) ? dialog::unbeatable::objective_room()
                                                      : dialog::unbeatable::objective_crag();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(game.get_flag(FLAG_BERTRAM_STRAND_CLEAR) || !game.get_flag(FLAG_BERTRAM_HIRED))
            return quest_fixed_marker<StonehavenInnDoor>(area, out) ||
                   quest_fixed_marker<BertramTable>(area, out);
        if(game.get_flag(FLAG_BERTRAM_LINNET))
            return quest_fixed_marker<StrandCaveEntrance>(area, out) ||
                   quest_fixed_marker<StrandStage>(area, out);
        if(game.get_flag(FLAG_BERTRAM_THREAD))
            return bertram_thread_marker(area, out);
        if(!game.get_flag(FLAG_BERTRAM_TARN_CLEAR))
            return quest_fixed_marker<TarnCaveEntrance>(area, out) ||
                   quest_fixed_marker<TarnSlimes>(area, out);
        if(!game.get_flag(FLAG_BERTRAM_TOR_CLEAR))
            return quest_fixed_marker<TorCaveEntrance>(area, out) ||
                   quest_fixed_marker<TorBrute>(area, out);
        if(!game.get_flag(FLAG_BERTRAM_CRAG_CLEAR))
            return quest_fixed_marker<CragCaveEntrance>(area, out) ||
                   quest_fixed_marker<CragSpiders>(area, out);
        return quest_fixed_marker<StonehavenInnDoor>(area, out) ||
               quest_fixed_marker<BertramBasket>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_BERTRAM_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_BERTRAM_HIRED, FLAG_BERTRAM_STARTED) &&
               quest_follows(FLAG_BERTRAM_TARN_OPEN, FLAG_BERTRAM_HIRED) &&
               quest_follows(FLAG_BERTRAM_TARN_CLEAR, FLAG_BERTRAM_TARN_OPEN) &&
               quest_follows(FLAG_BERTRAM_TOR_OPEN, FLAG_BERTRAM_HIRED) &&
               quest_follows(FLAG_BERTRAM_TOR_CLEAR, FLAG_BERTRAM_TOR_OPEN) &&
               quest_follows(FLAG_BERTRAM_CRAG_OPEN, FLAG_BERTRAM_HIRED) &&
               quest_follows(FLAG_BERTRAM_CRAG_CLEAR, FLAG_BERTRAM_CRAG_OPEN) &&
               quest_follows(FLAG_BERTRAM_THREAD, FLAG_BERTRAM_TARN_CLEAR) &&
               quest_follows(FLAG_BERTRAM_THREAD, FLAG_BERTRAM_TOR_CLEAR) &&
               quest_follows(FLAG_BERTRAM_THREAD, FLAG_BERTRAM_CRAG_CLEAR) &&
               quest_follows(FLAG_BERTRAM_LINNET, FLAG_BERTRAM_THREAD) &&
               quest_follows(FLAG_BERTRAM_STRAND_OPEN, FLAG_BERTRAM_LINNET) &&
               quest_follows(FLAG_BERTRAM_STRAND_CLEAR, FLAG_BERTRAM_STRAND_OPEN) &&
               quest_follows(FLAG_BERTRAM_REPORTED, FLAG_BERTRAM_STRAND_CLEAR);
    }
};

#endif
