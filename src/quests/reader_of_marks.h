#ifndef QUEST_READER_OF_MARKS_H
#define QUEST_READER_OF_MARKS_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Bram, hearing from Garrick that the marks are old and that someone in Stonehaven may know what
// they mean, sends the traveler southeast to ask. In Stonehaven the traveler finds out who can read
// them: the people of the streets send a stranger who asks to Odile at the village inn, most of
// them, or to Edda the archivist, some, and the notice on the Town Hall's council table names Edda.
// Odile names Edda too. The quest ends when the traveler meets Edda, who takes up Rubbings
// (quests/rubbings.h) from there. reader_of_marks.cpp plays the story, and
// assets/dialog/reader_of_marks.md holds the words.

// A conversation with `id`: one of the townspeople of Stonehaven, or Odile while the traveler is
// asking. Returns whether the quest had something to say.
bool reader_of_marks_talk(NPC_ID id);
// Bram's request, spoken when he has finished the report of The Missing Watchman.
void reader_of_marks_begin();
// The traveler reads the notice on the Town Hall's council table.
void reader_of_marks_read_notice();
// The traveler's first word with Edda: she greets the traveler, and the quest is complete,
// whichever way the traveler came.
void reader_of_marks_met_edda();

// Whether the traveler is asking after the marks: the request is made and Edda is not yet met.
inline bool reader_of_marks_asking() {
    return game.get_flag(FLAG_READER_STARTED) && !game.get_flag(FLAG_READER_REPORTED);
}

template <> struct Quest<QUEST_READER_OF_MARKS> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_READER_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_READER_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::reader_of_marks::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_READER_REPORTED))
            return dialog::reader_of_marks::summary_done();
        if(game.get_flag(FLAG_READER_EDDA))
            return dialog::reader_of_marks::summary_edda();
        if(game.get_flag(FLAG_READER_ODILE))
            return dialog::reader_of_marks::summary_odile();
        return dialog::reader_of_marks::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_READER_EDDA))
            return dialog::reader_of_marks::objective_edda();
        return game.get_flag(FLAG_READER_ODILE) ? dialog::reader_of_marks::objective_odile()
                                                : dialog::reader_of_marks::objective_stonehaven();
    }

    // The traveler is told only that Stonehaven lies southeast, so the way there has no marker.
    // Once someone has named a person, the marker leads to that person: Edda wherever the traveler
    // has heard of her, and otherwise Odile at the inn. Outdoors it is the door of the house.
    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_READER_EDDA))
            return quest_fixed_marker<positions::ArchiveDoor>(area, out) ||
                   quest_actor_marker<positions::EddaTable>(NPC_EDDA, area, out);
        if(game.get_flag(FLAG_READER_ODILE))
            return quest_fixed_marker<positions::InnDoor>(area, out) ||
                   quest_actor_marker<positions::InnGuestPacing>(NPC_ODILE, area, out);
        return false;
    }

    static void start() {
        game.set_flag(FLAG_READER_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_READER_ODILE, FLAG_READER_STARTED) &&
               quest_follows(FLAG_READER_EDDA, FLAG_READER_STARTED) &&
               quest_follows(FLAG_READER_REPORTED, FLAG_READER_STARTED);
    }
};

#endif
