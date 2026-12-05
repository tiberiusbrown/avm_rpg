#ifndef QUEST_CLEAR_THE_MINE_H
#define QUEST_CLEAR_THE_MINE_H

#include "dialog.h"
#include "logic/area_southern_mine.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Foreman Brenna asks the traveler to clear the southern mine of the strange creatures that came
// up from its deeper galleries. The creatures are there from the start, so the traveler may clear
// the mine before or after being asked. Telling Brenna that it is clear completes the quest.
// clear_the_mine.cpp plays the story, and assets/dialog/clear_the_mine.md holds the words.

// A conversation with `id`. Returns whether the quest had something to say.
bool mine_talk(NPC_ID id);

template <> struct Quest<QUEST_CLEAR_THE_MINE> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_MINE_QUEST_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_MINE_QUEST_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::clear_the_mine::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_MINE_QUEST_REPORTED))
            return dialog::clear_the_mine::summary_done();
        if(mine_cleared())
            return dialog::clear_the_mine::summary_cleared();
        return dialog::clear_the_mine::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return mine_cleared() ? dialog::clear_the_mine::objective_report()
                              : dialog::clear_the_mine::objective_clear();
    }

    // Outdoors the marker names the mine's entrance, or the dwelling once the mine is clear.
    // Inside, it follows the remaining creature, or Brenna.
    static bool marker(uint8_t area, TilePos& out) {
        if(area == positions::MineEntrance.area)
            return mine_cleared() ? quest_fixed_marker<positions::MinerDwellingDoor>(area, out)
                                  : quest_fixed_marker<positions::MineEntrance>(area, out);
        if(mine_cleared())
            return quest_actor_marker<positions::BrennaPost>(NPC_BRENNA, area, out);
        if(!game.get_flag(enemy_defeated_flag_at(MINE_SKELETON_SPAWN)))
            return quest_actor_marker<positions::MineSkeleton>(
                (NPC_ID)(NPC_ENEMY_FIRST + MINE_SKELETON_SPAWN), area, out);
        if(!game.get_flag(enemy_defeated_flag_at(MINE_GOBLIN_SPAWN)))
            return quest_actor_marker<positions::MineGoblins>(
                (NPC_ID)(NPC_ENEMY_FIRST + MINE_GOBLIN_SPAWN), area, out);
        return quest_actor_marker<positions::MineRats>((NPC_ID)(NPC_ENEMY_FIRST + MINE_RATS_SPAWN),
                                                       area, out);
    }

    static void start() {
        game.set_flag(FLAG_MINE_QUEST_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_MINE_QUEST_REPORTED, FLAG_MINE_QUEST_STARTED) &&
               (!game.get_flag(FLAG_MINE_QUEST_REPORTED) || mine_cleared());
    }
};

#endif
