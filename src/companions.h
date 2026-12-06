#ifndef COMPANIONS_H
#define COMPANIONS_H

#include "rpg.h"

// Companion indices start at zero. The traveler occupies the preceding slot in the party.
inline constexpr uint8_t COMPANION_CAPACITY = PARTY_CAPACITY - 1;

struct CompanionExclusionMap {
    uint8_t x, y, width, height;
    uint8_t const PROGMEM* cells;
};
extern CompanionExclusionMap const PROGMEM COMPANION_EXCLUSIONS[NUM_AREAS + 1];

bool companion_excluded(TilePos tile);

inline uint8_t companion_count() {
    return game.party.count > 1 ? (uint8_t)(game.party.count - 1) : 0;
}

inline NPC_ID companion_id(uint8_t index) {
    return game.party.members[index + 1].id;
}

// The party owns their identities and stats. These actors belong to exploration only.
Actor const& companion_actor(uint8_t index);
uint8_t companion_sprite_row(uint8_t index);
void companion_join();
void companion_remove(uint8_t index);
void companions_regroup();
void companions_update();

#endif
