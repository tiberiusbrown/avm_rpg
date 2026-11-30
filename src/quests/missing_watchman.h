#ifndef QUEST_MISSING_WATCHMAN_H
#define QUEST_MISSING_WATCHMAN_H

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

template <> struct Quest<QUEST_MISSING_WATCHMAN> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_WATCHMAN_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_WATCHMAN_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return F("The Missing Watchman");
    }

    static auto summary() {
        if(game.get_flag(FLAG_WATCHMAN_REPORTED))
            return F("Garrick is safe. Monuments like the ruin stand across the region; someone "
                     "in a neighboring settlement may know more.");
        if(game.get_flag(FLAG_RUINS_SEEN))
            return F("The ruin bears a mark like the one by the mine. Garrick went to Bram, and I "
                     "should join them.");
        if(game.get_flag(FLAG_GARRICK_LEADING))
            return F("Garrick is showing me a ruin where he saw creatures appear out of thin air.");
        if(!game.get_flag(FLAG_GARRICK_FOUND))
            return F(
                "Garrick went to the old watchtower down the south road and hasn't come back.");
        if(game.get_flag(FLAG_TOWER_DEFEATED))
            return F("The creatures around the watchtower are gone. I should tell Garrick.");
        return F("Garrick is hurt in the watchtower, pinned down by the creatures around it.");
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_RUINS_SEEN))
            return F("Return to Bram");
        if(game.get_flag(FLAG_GARRICK_LEADING))
            return F("Follow Garrick");
        if(!game.get_flag(FLAG_GARRICK_FOUND))
            return F("Find Garrick");
        return game.get_flag(FLAG_TOWER_DEFEATED) ? F("Tell Garrick it's safe")
                                                  : F("Drive off the creatures");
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
               quest_follows(FLAG_WATCHMAN_REPORTED, FLAG_RUINS_SEEN) &&
               quest_follows(FLAG_SOUTH_ROAD_CHEST_LOOTED, FLAG_TROUBLE_REPORTED);
    }
};

#endif
