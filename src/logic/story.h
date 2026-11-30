#ifndef LOGIC_STORY_H
#define LOGIC_STORY_H

#include "rpg.h"

// The story: what happens when the traveler reaches the characters and objects of the world. Each
// quest's part lives in src/quests/<quest>.cpp, and story.cpp calls into them. The per-frame hooks
// are declared in rpg.h.

// A conversation with an essential character, which the quests answer in priority order.
void story_talk(NPC_ID id);
// Rolls a boulder one tile away from the traveler, if the gate or the cave's niche has room.
void story_push_boulder(NPC_ID id);
// A reward has just been handed over in a conversation: the dialog closes and the waiting quest
// panels show at once, before anyone goes on talking.
void story_show_rewards();
// The creatures around the watchtower are gone.
void story_tower_cleared();
// Garrick has walked to the end of his route.
void story_garrick_arrived();
// A rest on the cot in the watchtower.
void story_watchtower_rest();

#endif
