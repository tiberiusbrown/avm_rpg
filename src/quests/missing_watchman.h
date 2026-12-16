#ifndef QUEST_MISSING_WATCHMAN_H
#define QUEST_MISSING_WATCHMAN_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Bram asks the traveler to find Garrick at the old watchtower beyond the river. Garrick is hurt
// and pinned there by creatures; once they are gone, he leads the way to a ruin where he saw
// creatures appear, then returns to the village. The quest completes when Bram hears of it.
// Afterwards Garrick can join the party from home. missing_watchman.cpp plays the story, and
// assets/dialog/missing_watchman.md holds the words.

// One frame of the story, after the NPC dialog.
void missing_watchman_update();
// A conversation with `id`. Returns whether the quest had something to say.
bool missing_watchman_talk(NPC_ID id);
// The creatures around the watchtower are gone.
void missing_watchman_tower_cleared();
// Garrick has walked to the ruin.
void missing_watchman_garrick_arrived();
// A rest on the cot in the watchtower, which heals the party.
void missing_watchman_rest();

inline constexpr uint8_t WATCH_HANDOFF = 16;

inline bool spear_due() {
    return game.get_flag(FLAG_WATCHMAN_STARTED) && game.get_flag(FLAG_GARRICK_FOUND) &&
           game.get_flag(FLAG_TOWER_DEFEATED) && !game.get_flag(FLAG_GARRICK_LEADING);
}

inline bool returning_spear() {
    return game.area == AREA_WATCHTOWER && game.transient_bits.get_flag(WATCH_HANDOFF);
}

template <> struct Quest<QUEST_MISSING_WATCHMAN> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_WATCHMAN_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_WATCHMAN_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::missing_watchman::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_WATCHMAN_REPORTED))
            return dialog::missing_watchman::summary_done();
        if(game.get_flag(FLAG_RUINS_SEEN))
            return dialog::missing_watchman::summary_ruin();
        if(game.get_flag(FLAG_GARRICK_LEADING))
            return dialog::missing_watchman::summary_leading();
        if(!game.get_flag(FLAG_GARRICK_FOUND))
            return dialog::missing_watchman::summary_start();
        if(spear_due() && !returning_spear())
            return dialog::missing_watchman::summary_spear();
        if(game.get_flag(FLAG_TOWER_DEFEATED))
            return dialog::missing_watchman::summary_cleared();
        return dialog::missing_watchman::summary_pinned();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_RUINS_SEEN))
            return dialog::missing_watchman::objective_return();
        if(game.get_flag(FLAG_GARRICK_LEADING))
            return dialog::missing_watchman::objective_follow();
        if(!game.get_flag(FLAG_GARRICK_FOUND))
            return dialog::missing_watchman::objective_find();
        if(spear_due() && !returning_spear())
            return dialog::missing_watchman::objective_spear();
        return game.get_flag(FLAG_TOWER_DEFEATED) ? dialog::missing_watchman::objective_tell()
                                                  : dialog::missing_watchman::objective_drive_off();
    }

    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_RUINS_SEEN))
            return quest_actor_marker<positions::BramBesideBridge>(NPC_BRAM, area, out);
        if(game.get_flag(FLAG_GARRICK_AT_RUINS))
            return quest_actor_marker<positions::GarrickRuins>(NPC_GARRICK, area, out);
        // Garrick sets out from beside the tower whenever they are cast on the way, so an absent
        // Garrick is met there.
        if(game.get_flag(FLAG_GARRICK_LEADING))
            return quest_actor_marker<positions::GarrickOutsideTower>(NPC_GARRICK, area, out);
        if(spear_due() && !returning_spear())
            return quest_fixed_marker<positions::WatchSpear>(area, out) ||
                   quest_fixed_marker<positions::WatchtowerExit>(area, out);
        bool const found = game.get_flag(FLAG_GARRICK_FOUND);
        bool const cleared = game.get_flag(FLAG_TOWER_DEFEATED);
        if(found && !cleared)
            return quest_actor_marker<positions::TowerSkeleton>(
                (NPC_ID)(NPC_ENEMY_FIRST + TOWER_SKELETON_SPAWN), area, out);
        if(quest_actor_marker<positions::GarrickShelter>(NPC_GARRICK, area, out))
            return true;
        return quest_fixed_marker<positions::WatchtowerDoor>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_WATCHMAN_STARTED);
    }

    static bool consistent() {
        FLAG const bat = (FLAG)(FLAG_ENEMY_FIRST + TOWER_BAT_SPAWN);
        return quest_follows(FLAG_WATCHMAN_STARTED, FLAG_TROUBLE_REPORTED) &&
               quest_follows(FLAG_GARRICK_FOUND, FLAG_WATCHMAN_STARTED) &&
               quest_follows(FLAG_TOWER_DEFEATED, FLAG_WATCHMAN_STARTED) &&
               game.get_flag(bat) == game.get_flag(FLAG_TOWER_DEFEATED) &&
               quest_follows(FLAG_GARRICK_LEADING, FLAG_GARRICK_FOUND) &&
               quest_follows(FLAG_GARRICK_LEADING, FLAG_TOWER_DEFEATED) &&
               quest_follows(FLAG_GARRICK_AT_RUINS, FLAG_GARRICK_LEADING) &&
               quest_follows(FLAG_RUINS_SEEN, FLAG_GARRICK_AT_RUINS) &&
               quest_follows(enemy_defeated_flag_at(RUIN_SLIME_SPAWN), FLAG_RUINS_SEEN) &&
               quest_follows(FLAG_WATCHMAN_REPORTED, FLAG_RUINS_SEEN) &&
               quest_follows(FLAG_SOUTH_ROAD_CHEST_LOOTED, FLAG_TROUBLE_REPORTED);
    }
};

#endif
