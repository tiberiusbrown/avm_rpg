#ifndef QUEST_IDS_H
#define QUEST_IDS_H

#include <stdint.h>

// Quest identities are save and dispatch contracts. Journal order, activity and storage offsets
// never define them, and a quest keeps its ID for as long as it exists.
enum QUEST_ID : uint8_t {
    QUEST_NONE,
    QUEST_GO_HOME,
    QUEST_GIANT_RAT,
    QUEST_TROUBLE_CLOSE_TO_HOME,
    QUEST_MISSING_WATCHMAN,
    QUEST_CLEAR_THE_MINE,
    QUEST_LOST_EXPLORER,
    QUEST_COLD_IRON,
    QUEST_RUBBINGS,
    QUEST_READER_OF_MARKS,
    QUEST_FALLEN_BROTHER,
    QUEST_BENEATH_STONEHAVEN,
    QUEST_FIFTH_SEAL,
    QUEST_SHORTER_ROAD,
    QUEST_HOLLOW_MOUNTAIN,
    QUEST_LAST_CROSSING,
    QUEST_MADNESS,
    QUEST_CHAINS_BELOW,
    QUEST_HUNGRY_MIRROR,
    QUEST_MOON_HUNT,
    QUEST_SERPENT_FORD,
    QUEST_BRIAR_QUEEN,
    QUEST_BELL_DEAD,
    QUEST_BLACK_KNIGHT,
    QUEST_STOLEN_HOUR,
    QUEST_GHOST_SHIP,
    QUEST_FAMILIAR,
    QUEST_VANISHING_ACT,
    QUEST_UNBEATABLE,
    QUEST_BACKWARD_BURGLAR,
    NUM_QUESTS
};

// One past the largest stable identity. Test catalogs override it to build larger registries.
#ifndef RPG_QUEST_ID_LIMIT
#define RPG_QUEST_ID_LIMIT NUM_QUESTS
#endif
inline constexpr uint8_t QUEST_ID_LIMIT = RPG_QUEST_ID_LIMIT;

#endif
