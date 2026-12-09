#ifndef LOGIC_AREA_STONEHAVEN_H
#define LOGIC_AREA_STONEHAVEN_H

#include "area_village.h" // The Keeper content.
#include "enemy_spawn.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "quests/rubbings.h"
#include "veteran.h"

// Stonehaven's people: the smith behind the counter of the smithy, who asks the traveler for cold
// iron (quests/cold_iron.h), the veteran in his rooms, who fights a duel and may join the party
// (veteran.h), and the archivist in the Archive, who sends the traveler to copy
// the burned marks (quests/rubbings.h). The insides of the town's buildings share one map, whose
// doors are among the house links in area_village.h.

#ifndef RPG_NPC_POLICY_HEADER
template <> struct NpcPolicy<NPC_ULF> : AtOneOf<positions::UlfForge> {};

// A veteran who has joined the party is never cast, so Voss is in his rooms only while he is out of
// it.
template <> struct NpcPolicy<NPC_VOSS> : AtOneOf<positions::VossQuarters> {};

template <> struct NpcPolicy<NPC_EDDA> : AtOneOf<positions::EddaTable> {};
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

// Edda stands in the Archive beside the writing desk, clear of the aisle to the archway.
template <> struct NpcContent<NPC_EDDA> {
    static constexpr auto name = F("Edda");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 2, 0, 0, 0, 0, 3, 0, 15, true, NPC_BODY_FIXED};

    static void talk() {
        story_talk(NPC_EDDA);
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

// A ghost and a skeleton come through the broken ring of the mark in the meadow north of the town
// once the traveler has taken up Rubbings, and wander about it.
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_MARK =
    battle_encounter(ENEMY_GHOST, ENEMY_SKELETON);

struct MarkCreatureHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_RUBBINGS_STARTED);
    }
};

using StonehavenEnemies =
    TypeList<EnemySpawn<positions::VossQuarters, &BATTLE_DUEL_VOSS, 4, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, VossDuelHooks>,
             EnemySpawn<positions::EastMarkCreatures, &BATTLE_EAST_MARK, 27, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, MarkCreatureHooks>>;

#endif
