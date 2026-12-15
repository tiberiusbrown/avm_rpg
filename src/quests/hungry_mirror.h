#ifndef QUEST_HUNGRY_MIRROR_H
#define QUEST_HUNGRY_MIRROR_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Petra waved at a girl in the glass of the abandoned house, the girl waved back, and then her
// sandwich was gone. Once Petra has asked, the traveler may press A on the mirror: the glass
// ripples, and it carries them into a small room of mirrors (logic/mirror_room.h) where the girl
// waves from the far wall. Leading light to both crystals beside her solves the room
// (FLAG_MIRROR_SOLVED). Back in the house, the girl steps out of the glass, hands over a sandwich
// with a bite out of it, apologizes and fades (CUTSCENE_MIRROR). Petra will not touch the
// sandwich, and gives a Moonweave Robe for the trouble. Afterward the glass is only glass, and a
// framed portrait of the girl hangs where the mirror was. hungry_mirror.cpp plays the story, and
// assets/dialog/hungry_mirror.md holds the words.

template <> struct Quest<QUEST_HUNGRY_MIRROR> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_MIRROR_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_MIRROR_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::hungry_mirror::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_MIRROR_REPORTED))
            return dialog::hungry_mirror::summary_done();
        if(game.get_flag(FLAG_MIRROR_SOLVED))
            return dialog::hungry_mirror::summary_solved();
        return dialog::hungry_mirror::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_MIRROR_SOLVED) ? dialog::hungry_mirror::objective_report()
                                                 : dialog::hungry_mirror::objective_mirror();
    }

    // The marker names the old house's door outdoors, the glass inside and the girl in the room,
    // until the light has reached her. Then it follows Petra.
    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_MIRROR_SOLVED))
            return quest_actor_marker<positions::PetraLane>(NPC_PETRA, area, out);
        if(area == positions::MirrorRoomGirl.area)
            return quest_fixed_marker<positions::MirrorRoomGirl>(area, out);
        if(area == positions::AbandonedHouseDoor.area)
            return quest_fixed_marker<positions::AbandonedHouseDoor>(area, out);
        return quest_fixed_marker<positions::AbandonedHouseMirror>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_MIRROR_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_MIRROR_SOLVED, FLAG_MIRROR_STARTED) &&
               quest_follows(FLAG_MIRROR_REPORTED, FLAG_MIRROR_SOLVED);
    }
};

#endif
