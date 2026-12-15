#ifndef LOGIC_RIVERBANK_H
#define LOGIC_RIVERBANK_H

#include "area_ids.h"
#include "area_village.h" // Resident, and the outdoor area's tables.
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "story.h"
#include "tile_ids.h"

// The river upstream of the bridge, with the ferryman's rock and his bench (quests/serpent_ford.h).
// A causeway of stones reaches out from the south bank to the rock where Piers stands, and the
// north bank holds his bench. This header owns Piers's policy and content, the snake and the slime
// of the rock, and the two places along the river that hold equipment: the bench and a chest on
// the north bank east of the ford.

// The snake and the slime that come ashore on the causeway. They never stand in the world: the
// scene at the rock starts their fight with encounter_contact, on the riverbank's board, whose
// narrow strip of ground keeps them to one or two at a time. Their defeat bit is FLAG_FORD_CLEAR,
// and the catalog place of the spawn is beside the wolves'.
inline constexpr BattleEncounter PROGMEM BATTLE_FORD =
    battle_encounter(battlefield_bit(BATTLEFIELD_RIVERBANK), ENEMY_SNAKE, ENEMY_SLIME);

struct FordHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }
};

using FordEnemies = TypeList<EnemySpawn<positions::FordCoil, &BATTLE_FORD, 21, ENEMY_WANDER,
                                        SPEED_NORMAL, 0, RESPAWN_NEVER, FordHooks>>;

#ifndef RPG_NPC_POLICY_HEADER
// Piers stands on the rock until Hamlin has been told that he is safe, and then on the north bank
// by his bench. The change comes while the traveler is in the village, so no walk is seen: a walk
// from the rock would cross water, and the frames that it costs are not worth the sight.
inline bool ford_home() {
    return game.get_flag(FLAG_FORD_REPORTED);
}

template <>
struct NpcPolicy<NPC_PIERS> : AtOneOf<positions::FordRock, When<positions::FordBench, ford_home>> {
};
#endif

// Piers holds his ground, on the rock or beside his bench, and turns to whoever speaks.
template <> struct NpcContent<NPC_PIERS> : Resident<NPC_PIERS, 2> {
    static constexpr auto name = F("Piers");

    static void talk() {
        ford_piers_talk();
    }
};

namespace handler_impl {

// The coat of woven reeds lies on the bench from the day that Piers is home, which is the day that
// Hamlin has paid. Before that the bench holds his note.
template <> struct FindReward<positions::FordBenchLog> : ItemFind<ITEM_REED_ARMOR> {
    static constexpr auto MESSAGE = dialog::finds::reed_armor_found();
    static constexpr auto EMPTY = dialog::finds::reed_armor_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_FORD_REPORTED)) {
            dialog_show(dialog::finds::reed_armor_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

template <>
struct ChestReward<positions::RiverChest> : ContainerReward<0, ItemReward{ITEM_RIVER_CLOAK}> {
    static constexpr auto MESSAGE = dialog::chests::river_cloak();
};

} // namespace handler_impl

#endif
