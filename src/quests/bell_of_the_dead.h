#ifndef QUEST_BELL_OF_THE_DEAD_H
#define QUEST_BELL_OF_THE_DEAD_H

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Somebody rings the abbey's old bell every midnight, and the abbey has no bell ringer. Brother
// Cuthbert, in the infirmary, has not slept in a week and sends the traveler to the oldest grave in
// the graveyard. The grave is also a way in of its own: a traveler may press A on it and say that
// they will knock, and is started on the quest once the farewell is over. Both reach CUTSCENE_BELL,
// where the ground heaves and a knight's ghost rises with a bell above its head, and Brother
// Ambrose, who keeps the graves, reads from the burial book why: the knight's funeral invitation
// went to the wrong abbey, and nobody came. The ghost never speaks. The knight's honor guard, two
// skeletons and a zombie, arrives late and closes in, and the fight is an actorless encounter. The
// scene that follows it, CUTSCENE_BELL_FAREWELL, shows the ghost salute and fade, and a token lies
// on the grave. Cuthbert pays the traveler and offers a place in the party, and Brother Wilfrid,
// from the abbey that was sent the invitation, takes over his beds. bell_of_the_dead.cpp plays the
// story, and assets/dialog/bell_of_the_dead.md holds the words.

template <> struct Quest<QUEST_BELL_DEAD> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_BELL_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_BELL_STARTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::bell_of_the_dead::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_BELL_REPORTED))
            return dialog::bell_of_the_dead::summary_done();
        if(game.get_flag(FLAG_BELL_CLEAR))
            return dialog::bell_of_the_dead::summary_clear();
        return dialog::bell_of_the_dead::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        return game.get_flag(FLAG_BELL_CLEAR) ? dialog::bell_of_the_dead::objective_report()
                                              : dialog::bell_of_the_dead::objective_grave();
    }

    // The marker names the oldest grave until the honor guard is beaten, and then Cuthbert.
    static bool marker(uint8_t area, TilePos& out) {
        if(!game.get_flag(FLAG_BELL_CLEAR))
            return quest_fixed_marker<positions::OldestGrave>(area, out);
        return quest_fixed_marker<positions::InfirmaryDoor>(area, out) ||
               quest_actor_marker<positions::CuthbertInfirmary>(NPC_CUTHBERT, area, out);
    }

    static void start() {
        game.set_flag(FLAG_BELL_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_BELL_CLEAR, FLAG_BELL_STARTED) &&
               quest_follows(FLAG_BELL_REPORTED, FLAG_BELL_CLEAR);
    }
};

#endif
