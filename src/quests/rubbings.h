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

inline constexpr uint8_t STONE_SHIFTED = 17, OAK_TRACED = 18, WATER_DIVERTED = 19, MARK_HINT = 20;

// EAST is identified by the confirmation itself. The physical sites retain
// their preparation for this outdoor visit only.
inline bool rubbing_ready(uint8_t site) {
    return game.area == AREA_OUTDOOR && site != RUBBING_EAST &&
           game.transient_bits.get_flag(site == RUBBING_OAK      ? OAK_TRACED
                                        : site == RUBBING_QUARRY ? WATER_DIVERTED
                                                                 : STONE_SHIFTED);
}

bool rubbing_available(uint8_t site);
bool rubbing_eligible(uint8_t site);
// RUBBING_SITES when no eligible footprint owns the request.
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
        if(rubbings_all_copied())
            return dialog::rubbings::summary_copied();
        return dialog::rubbings::summary_start();
    }

    static char const PROGMEM* objective();
    static bool marker(uint8_t area, TilePos& out);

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
