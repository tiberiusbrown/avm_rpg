#ifndef QUEST_RUBBINGS_H
#define QUEST_RUBBINGS_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Edda, the archivist of Stonehaven, cannot judge the marks burned into the ground from a
// description, and sends the traveler to copy four of them: by the ruin, the great oak, the
// quarry's terrace and the meadow north of the town. Her register of old seals shows what the
// copies mean, and Brother Anselm of the abbey's scriptorium reads the hand in them. rubbings.cpp
// plays the story, and assets/dialog/rubbings.md holds the words.

// A conversation with `id`: Edda, and Brother Anselm once he has the copies to read. Returns
// whether the quest had something to say.
bool rubbings_talk(NPC_ID id);

// The four marks to copy. The sites follow their flags: east, oak, quarry, ruins.
enum RUBBING_SITE : uint8_t {
    RUBBING_EAST,
    RUBBING_OAK,
    RUBBING_QUARRY,
    RUBBING_RUINS,
    RUBBING_SITES
};

// The top-left cell of a mark, which covers a block of two by two.
constexpr TilePos rubbing_mark(uint8_t site) {
    switch(site) {
        case RUBBING_EAST:
            return positions::EastMark;
        case RUBBING_OAK:
            return positions::OakMark;
        case RUBBING_QUARRY:
            return positions::QuarryMark;
        default:
            return positions::RuinsMark;
    }
}

// A traveler who has the paper and steps onto a mark asks for the rubbing's scene. The map's
// handlers ask (logic/area_marks.h); the scene is CUTSCENE_RUBBING.
//
// The mark that the traveler stands on, or beside: the nearest of the four.
uint8_t rubbings_site_here();
// The scene at that mark is over: the mark is copied.
void rubbings_copied_here();

inline bool rubbed(uint8_t site) {
    return game.get_flag((FLAG)(FLAG_RUBBED_EAST + site));
}

inline bool rubbings_all_copied() {
    return rubbed(RUBBING_EAST) && rubbed(RUBBING_OAK) && rubbed(RUBBING_QUARRY) &&
           rubbed(RUBBING_RUINS);
}

template <> struct Quest<QUEST_RUBBINGS> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_RUBBINGS_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_RUBBINGS_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::rubbings::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_RUBBINGS_REPORTED))
            return dialog::rubbings::summary_done();
        if(game.get_flag(FLAG_RUBBINGS_SHOWN))
            return dialog::rubbings::summary_shown();
        return dialog::rubbings::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_RUBBINGS_SHOWN))
            return dialog::rubbings::objective_anselm();
        return rubbings_all_copied() ? dialog::rubbings::objective_edda()
                                     : dialog::rubbings::objective_copy();
    }

    // The marker names the nearest mark that is still to copy, nearest to Stonehaven first, then
    // Edda once all four are copied, and Anselm at his desk once she has read them.
    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_RUBBINGS_SHOWN))
            return quest_actor_marker<positions::AnselmDesk>(NPC_ANSELM, area, out);
        if(!rubbed(RUBBING_EAST))
            return quest_fixed_marker<positions::EastMark>(area, out);
        if(!rubbed(RUBBING_OAK))
            return quest_fixed_marker<positions::OakMark>(area, out);
        if(!rubbed(RUBBING_QUARRY))
            return quest_fixed_marker<positions::QuarryMark>(area, out);
        if(!rubbed(RUBBING_RUINS))
            return quest_fixed_marker<positions::RuinsMark>(area, out);
        return quest_actor_marker<positions::EddaTable>(NPC_EDDA, area, out);
    }

    static void start() {
        game.set_flag(FLAG_RUBBINGS_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_RUBBED_EAST, FLAG_RUBBINGS_STARTED) &&
               quest_follows(FLAG_RUBBED_OAK, FLAG_RUBBINGS_STARTED) &&
               quest_follows(FLAG_RUBBED_QUARRY, FLAG_RUBBINGS_STARTED) &&
               quest_follows(FLAG_RUBBED_RUINS, FLAG_RUBBINGS_STARTED) &&
               (!game.get_flag(FLAG_RUBBINGS_SHOWN) || rubbings_all_copied()) &&
               quest_follows(FLAG_RUBBINGS_REPORTED, FLAG_RUBBINGS_SHOWN);
    }
};

#endif
