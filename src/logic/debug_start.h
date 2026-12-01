#ifndef LOGIC_DEBUG_START_H
#define LOGIC_DEBUG_START_H

#include <stdint.h>

// Debug starts: a new game that begins just inside one puzzle area, so that its puzzle can be tried
// without playing the game up to it, or partway through a quest.
//
// To use one, set DEBUG_START below, build the rpg target, and press A at the title. Set it back to
// DEBUG_START_NONE afterwards, which leaves the game as it ships; the content test fails while it
// names a start, so that such a build is not committed.
//
// A debug start takes the place of the saved game, whatever save there is, and every press of A at
// the title starts it afresh. The story is told as far as the start needs and every menu unlocked,
// and what comes after is untouched. Saving during one overwrites the save slot.
//
// Every puzzle interior area has a debug start. Add one with each new area.
enum DEBUG_START_POINT : uint8_t {
    DEBUG_START_NONE,
    DEBUG_START_LIGHTS_OUT_CAVE,
    DEBUG_START_LASER_VAULT,
    DEBUG_START_INSCRIPTION_SHRINE,
    DEBUG_START_CRYSTAL_CAVE,
    // Points in Trouble Close to Home and The Missing Watchman, in story order: each start has
    // everything that happened before it.
    DEBUG_START_TROUBLE_OFFER,    // Facing Bram on the bridge, with the rat dealt with.
    DEBUG_START_TROUBLE_CLEARING, // In the southern clearing, where the creatures wait.
    DEBUG_START_TROUBLE_REPORT,   // Facing Bram, with the creatures gone and the mark seen.
    DEBUG_START_WATCHMAN_BRIDGE,  // On the opened bridge, sent to find Garrick.
    DEBUG_START_WATCHMAN_TOWER,   // At the watchtower's door, among its creatures.
    DEBUG_START_WATCHMAN_ESCORT,  // At the watchtower, as Garrick sets out for the ruin.
    DEBUG_START_WATCHMAN_REPORT,  // Facing Bram beside the bridge, with the ruin seen.
    DEBUG_START_GARRICK_HOME,     // In Garrick's home, before asking them to join.
    // Above the rocks of the stone guardian, with every quest done, from the least prepared to
    // the best. docs/content_authoring.md lists the party of each.
    DEBUG_START_GUARDIAN_UNPREPARED, // Level 3, nothing equipped: a fight that cannot be won.
    DEBUG_START_GUARDIAN_ARMED,      // Level 3, Leap and Rend, one piece of armor: hard.
    DEBUG_START_GUARDIAN_EVEN,       // Level 4, Charge and Strike, weapon and armor: even.
    DEBUG_START_GUARDIAN_VETERAN,    // Level 4, Charge and Reach, every slot filled: strong.
    DEBUG_START_GUARDIAN_COMPANION,  // Level 3, Glide and Arc, bare, with Garrick along.
};

// The one setting: where the title starts, or DEBUG_START_NONE for the normal game.
inline constexpr DEBUG_START_POINT DEBUG_START = DEBUG_START_GUARDIAN_VETERAN;

// Each of these starts a new game just inside the entrance of its area, as the player would arrive
// there. The caller then prepares and reveals the world, as after a load.
void debug_start_lights_out_cave();
void debug_start_laser_vault();
void debug_start_inscription_shrine();
void debug_start_crystal_cave();
// The debug start `point`, of an area or in a quest. DEBUG_START_NONE does nothing.
void debug_start(DEBUG_START_POINT point);

#endif
