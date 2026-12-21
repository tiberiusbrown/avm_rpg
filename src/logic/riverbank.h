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

// The river upstream of the bridge, with the causeway's rock and the ferryman's bench
// (quests/serpent_ford.h). A causeway of stones reaches out from the south bank to the rock where
// Hamlin's rod jams, and the north bank holds Piers's bench. This header owns Piers's policy and
// content, the float and the rod on the trail, the snake and the slime that the rod brings up, and
// the two places along the river that hold equipment: the bench and a chest on the north bank east
// of the ford.

// The snake and the slime that come ashore on the causeway. They never stand in the world: the
// scene of the pull starts their fight with encounter_contact, on the riverbank's board, whose
// narrow strip of ground keeps them to one or two at a time. Their defeat bit is FLAG_FORD_CLEAR,
// and the catalog place of the spawn is beside the wolves'.
inline constexpr BattleEncounter PROGMEM BATTLE_FORD =
    battle_encounter(battlefield_bit(BATTLEFIELD_RIVERBANK), ENEMY_SNAKE, ENEMY_SLIME);

struct FordHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void after_victory() {
        ford_rod_recovered();
    }
};

using FordEnemies = TypeList<EnemySpawn<positions::FordCoil, &BATTLE_FORD, 21, ENEMY_WANDER,
                                        SPEED_NORMAL, 0, RESPAWN_NEVER, FordHooks>>;

#ifndef RPG_NPC_POLICY_HEADER
template <> struct NpcPolicy<NPC_PIERS> : AtOneOf<positions::FordBench> {};
#endif

// Piers holds his ground beside the bench and turns to whoever speaks.
template <> struct NpcContent<NPC_PIERS> : Resident<NPC_PIERS, 2> {
    static constexpr auto name = F("Piers");

    static void talk() {
        ford_piers_talk();
    }
};

namespace handler_impl {

// The float and the rod lie out while Hamlin's rod is missing.
inline bool ford_trail_open() {
    return game.get_flag(FLAG_FORD_STARTED) && !game.get_flag(FLAG_FORD_CLEAR);
}

template <TilePos POS> void ford_float(Dialog<POS>) {
    if(ford_trail_open() && player_just_interacted<POS>())
        ford_float_examine();
}

template <TilePos POS> void ford_rod(Dialog<POS>) {
    if(ford_trail_open() && player_just_interacted<POS>())
        ford_rod_examine();
}

// The coat of woven reeds lies on the bench from the day that Hamlin has paid. Before that it is
// still drying.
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
