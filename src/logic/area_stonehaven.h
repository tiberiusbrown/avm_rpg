#ifndef LOGIC_AREA_STONEHAVEN_H
#define LOGIC_AREA_STONEHAVEN_H

#include "area_village.h" // The Keeper content.
#include "enemy_spawn.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "veteran.h"

// Stonehaven's people: the smith behind the counter of the smithy, who asks the traveler for cold
// iron (quests/cold_iron.h), and the veteran in his rooms, who fights a duel and may join the party
// (veteran.h). The insides of the town's buildings share one map, whose doors are among the house
// links in area_village.h.

#ifndef RPG_NPC_POLICY_HEADER
template <> struct NpcPolicy<NPC_ULF> : AtOneOf<positions::UlfForge> {};

// A veteran who has joined the party is never cast, so Voss is in his rooms only while he is out of
// it.
template <> struct NpcPolicy<NPC_VOSS> : AtOneOf<positions::VossQuarters> {};
#endif

// Ulf stands behind the smithy's counter, and turns to whoever speaks.
template <> struct NpcContent<NPC_ULF> : Keeper<6> {
    static constexpr auto name = F("Ulf");

    static void talk() {
        story_talk(NPC_ULF);
    }
};

// Voss holds his ground, and walks with the party once he has joined.
template <> struct NpcContent<NPC_VOSS> {
    static constexpr auto name = F("Voss");
    static constexpr NpcDefinition PROGMEM definition{NPC_STAND, SOUTH, 2, 0, 0,    0,
                                                      0,         3,     0, 4, true, NPC_BODY_FIXED};

    static void talk() {
        story_talk(NPC_VOSS);
    }
};

// The duel is fought on a house's board, and its hooks speak for Voss once the world is back. The
// veteran never stands in the world as an enemy: his talk starts the duel with encounter_contact.
inline constexpr BattleEncounter PROGMEM BATTLE_DUEL_VOSS =
    battle_duel(BATTLEFIELDS_HOUSE, ENEMY_VETERAN);

struct VossDuelHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void after_victory() {
        veteran_duel_won();
    }

    static void after_loss() {
        veteran_duel_lost();
    }
};

using StonehavenEnemies =
    TypeList<EnemySpawn<positions::VossQuarters, &BATTLE_DUEL_VOSS, 4, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, VossDuelHooks>>;

#endif
