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

#endif
