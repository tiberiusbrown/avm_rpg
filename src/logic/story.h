#ifndef LOGIC_STORY_H
#define LOGIC_STORY_H

#include "rpg.h"

// The story: what happens when the traveler reaches the characters and objects of the world. Each
// quest's part lives in src/quests/<quest>.cpp, and story.cpp calls into them. The per-frame hooks
// are declared in rpg.h.

// A conversation with an essential character, which the quests answer in priority order.
void story_talk(NPC_ID id);

// Interactions in the dormitory and the laboratory below it (The Fallen Brother).
void fallen_search();
void fallen_desk();

// Beneath Stonehaven, in the Archive, toll office, and undercroft.
void stonehaven_edda();
void stonehaven_iven();
void stonehaven_receipt();
void stonehaven_map();

// Odile's and the townspeople's conversations, which belong to The Reader of Marks
// (quests/reader_of_marks.h). Returns whether the quest had something to say.
bool reader_of_marks_talk(NPC_ID id);
// Hale's conversation, and the hoist above the goblins' chains, which belong to The Chains Below
// (quests/chains_below.h).
void chains_hale_talk();
void chains_hoist();
// Rolls a boulder one tile away from the traveler, if the gate or the cave's niche has room.
void story_push_boulder(NPC_ID id);
// A reward has just been handed over in a conversation: the dialog closes and the waiting quest
// panels show at once, before anyone goes on talking.
void story_show_rewards();

// Nessa has a request for a traveler who has proved themself, and waits by the bridge to make it.
inline bool nessa_waiting_by_road() {
    return game.get_flag(FLAG_WATCHMAN_REPORTED) && !game.get_flag(FLAG_EXPLORER_STARTED);
}

// Jory's cell is open and Jory has not yet had their say.
inline bool jory_to_thank() {
    return game.get_flag(FLAG_EXPLORER_FREED) && !game.get_flag(FLAG_EXPLORER_THANKED);
}

// Two scenes of "The Lost Explorer" that map handlers start, in the dialog stage
// (quests/lost_explorer.cpp): Nessa calls to a traveler who comes up from the bridge, and Jory,
// freed, walks out of the cell and has their say.
void story_nessa_calls();
void story_jory_freed();
// The creatures around the watchtower are gone.
void story_tower_cleared();
// The slime that appeared while Garrick was speaking is gone.
void missing_watchman_slime_cleared();
// Garrick has walked to the end of his route.
void story_garrick_arrived();
// A rest on the cot in the watchtower.
void story_watchtower_rest();

#endif
