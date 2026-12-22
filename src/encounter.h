#ifndef ENCOUNTER_H
#define ENCOUNTER_H

#include "rpg.h"

inline constexpr uint16_t PRACTICE_DELAY_FRAMES = 15000;
// A hostile actor starts a battle once its position is within this many pixels of the player's
// along both axes, so one on any neighboring tile does. A solid tile between two actors keeps
// them farther apart than this.
inline constexpr uint8_t ENEMY_CONTACT_RANGE = TILE;

struct EnemyPursuit {
    uint8_t detect, disengage, leash;
};

EnemyPursuit enemy_pursuit(NPC_ID id);
void encounter_contact(NPC_ID id);
// Whether a battle has been asked for and has not begun.
bool encounter_pending();
// The enemy whose battle or return-to-world scene is in progress.
NPC_ID encounter_active_enemy();
void encounter_restore();
PLAY_EXIT encounter_run();
// Drops what a game that ends in defeat leaves pending. Every Game Over calls it, whether a battle
// or a map obstacle ended the game; the title's load or new game comes next.
void defeat_reset();
bool practice_tick(); // Once per exploration frame, after modal work.
void practice_reset();
bool encounter_save_valid();

#endif
