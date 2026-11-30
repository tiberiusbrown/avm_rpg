#ifndef LOGIC_DEBUG_START_H
#define LOGIC_DEBUG_START_H

#include <stdint.h>

// Debug starts: a new game that begins just inside one puzzle area, so that its puzzle can be tried
// without playing the game up to it.
//
// To use one, set DEBUG_START below to the area, build the rpg target, and press A at the title.
// Set it back to DEBUG_START_NONE afterwards, which leaves the game as it ships; the content test
// fails while it names an area, so that such a build is not committed.
//
// A debug start takes the place of the saved game, whatever save there is, and every press of A at
// the title starts it afresh. The story is told and every menu unlocked, and the area's own puzzle
// is untouched. Saving during one overwrites the save slot.
//
// Every puzzle interior area has a debug start. Add one with each new area.
enum DEBUG_START_AREA : uint8_t {
    DEBUG_START_NONE,
    DEBUG_START_LIGHTS_OUT_CAVE,
    DEBUG_START_LASER_VAULT,
    DEBUG_START_INSCRIPTION_SHRINE,
    DEBUG_START_CRYSTAL_CAVE,
};

// The one setting: the area that the title starts in, or DEBUG_START_NONE for the normal game.
inline constexpr DEBUG_START_AREA DEBUG_START = DEBUG_START_NONE;

// Each starts a new game just inside the entrance of its area, as the player would arrive there.
// The caller then prepares and reveals the world, as after a load.
void debug_start_lights_out_cave();
void debug_start_laser_vault();
void debug_start_inscription_shrine();
void debug_start_crystal_cave();
// The debug start of `area`. DEBUG_START_NONE does nothing.
void debug_start(DEBUG_START_AREA area);

#endif
