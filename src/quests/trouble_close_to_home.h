#ifndef QUEST_TROUBLE_CLOSE_TO_HOME_H
#define QUEST_TROUBLE_CLOSE_TO_HOME_H

#include "map_positions.h"
#include "quests/quest_markers.h"

// Bram asks the traveler to look into the creatures by the old mine in the southern clearing. The
// traveler drives them off, finds the mark burned into the ground and reports back, which opens the
// bridge. trouble_close_to_home.cpp plays the story, and assets/dialog/trouble_close_to_home.md
// holds the words.

// One frame of the story, after the NPC dialog.
void trouble_update();
// A conversation with `id`. Returns whether the quest had something to say.
bool trouble_talk(NPC_ID id);

template <> struct Quest<QUEST_TROUBLE_CLOSE_TO_HOME> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_TROUBLE_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_TROUBLE_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return F("Trouble Close to Home");
    }

    static auto summary() {
        if(game.get_flag(FLAG_TROUBLE_REPORTED))
            return F("I drove off the creatures by the old mine and told Bram about the strange "
                     "mark they left.");
        if(game.get_flag(FLAG_MINE_MARKING_SEEN))
            return F("There's a strange mark burned into the ground by the old mine. Bram should "
                     "know.");
        if(game.get_flag(FLAG_CLEARING_DEFEATED))
            return F("The creatures by the old mine are gone. I should look around the clearing.");
        return F("Creatures were seen by the old mine, in the clearing southwest of the village. "
                 "Bram asked me to look.");
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_MINE_MARKING_SEEN))
            return F("Report to Bram");
        return game.get_flag(FLAG_CLEARING_DEFEATED) ? F("Search the clearing")
                                                     : F("Search the old mine");
    }

    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_MINE_MARKING_SEEN))
            return quest_actor_marker<positions::BramPost>(NPC_BRAM, area, out);
        if(game.get_flag(FLAG_CLEARING_DEFEATED))
            return quest_fixed_marker<positions::MineMarking>(area, out);
        return quest_actor_marker<positions::MineBat>(
            (NPC_ID)(NPC_ENEMY_FIRST + CLEARING_BAT_SPAWN), area, out);
    }

    static void start() {
        game.set_flag(FLAG_TROUBLE_STARTED);
    }

    static bool consistent() {
        FLAG const rat = (FLAG)(FLAG_ENEMY_FIRST + CLEARING_RAT_SPAWN);
        return quest_follows(FLAG_TROUBLE_STARTED, FLAG_RAT_REPORTED) &&
               quest_follows(FLAG_CLEARING_DEFEATED, FLAG_TROUBLE_STARTED) &&
               game.get_flag(rat) == game.get_flag(FLAG_CLEARING_DEFEATED) &&
               quest_follows(FLAG_MINE_MARKING_SEEN, FLAG_CLEARING_DEFEATED) &&
               quest_follows(FLAG_TROUBLE_REPORTED, FLAG_MINE_MARKING_SEEN);
    }
};

#endif
