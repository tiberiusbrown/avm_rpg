#ifndef LOGIC_VETERAN_H
#define LOGIC_VETERAN_H

#include "rpg.h"

// Voss, the veteran in his rooms in Stonehaven. A traveler who speaks with him may test themselves
// against him in a duel: alone, for no gold or experience, with no Game Over for a loss. A traveler
// who wins may take him along as a companion. veteran.cpp plays the conversation, and
// assets/dialog/veteran.md holds the words.

// The duel is an actorless enemy of the catalog (area_stonehaven.h), which takes its place in the
// catalog for its battle and for the defeat flag that records that the traveler won.
inline constexpr NPC_ID VOSS_DUEL_ID = (NPC_ID)(NPC_ENEMY_FIRST + VOSS_DUEL_SPAWN);

inline bool voss_beaten() {
    return game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN));
}

// A conversation with `id`. Returns whether the veteran had something to say.
bool veteran_talk(NPC_ID id);
// The traveler has won the duel, and the world is back: Voss has his say, and offers to join.
void veteran_duel_won();
// The traveler has lost the duel, and the world is back.
void veteran_duel_lost();

#endif
