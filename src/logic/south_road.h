#ifndef LOGIC_SOUTH_ROAD_H
#define LOGIC_SOUTH_ROAD_H

#include "area_ids.h"
#include "area_village.h" // The house links.
#include "container_rewards.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "npc_routes.h"
#include "story.h"
#include "tile_ids.h"

// The countryside south of the river, the southern half of the outdoor map, with the old
// watchtower, a ruin and the one room of the watchtower. This header owns Garrick's policy and
// content, the creatures that roam the countryside, and the handlers of the chest and the cot. The
// outdoor area's tables are in area_village.h.

// A skeleton and a giant bat circle the watchtower, and fight as one group.
inline constexpr BattleEncounter PROGMEM BATTLE_WATCHTOWER =
    battle_encounter(ENEMY_SKELETON, ENEMY_GIANT_BAT);
// The creatures that roam the countryside, one to a fight.
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_SNAKE = battle_encounter(ENEMY_SNAKE);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_SLIME = battle_encounter(ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_SPIDER = battle_encounter(ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_WOLF = battle_encounter(ENEMY_WOLF);

#ifndef RPG_NPC_POLICY_HEADER
// Where Garrick belongs, following the story from its latest step back.
inline bool garrick_home() {
    return game.get_flag(FLAG_WATCHMAN_REPORTED);
}

inline bool garrick_returned() {
    return game.get_flag(FLAG_RUINS_SEEN);
}

inline bool garrick_at_ruins() {
    return game.get_flag(FLAG_GARRICK_AT_RUINS);
}

inline bool garrick_leading() {
    return game.get_flag(FLAG_GARRICK_LEADING);
}

inline bool garrick_sheltering() {
    return game.get_flag(FLAG_WATCHMAN_STARTED);
}

template <>
struct NpcPolicy<NPC_GARRICK> : AtOneOf<NO_LOCATION, When<positions::GarrickHomeSite, garrick_home>,
                                        When<positions::GarrickBesideBridge, garrick_returned>,
                                        When<positions::GarrickRuins, garrick_at_ruins>,
                                        When<positions::GarrickOutsideTower, garrick_leading>,
                                        When<positions::GarrickShelter, garrick_sheltering>> {};
#endif

// Garrick holds their ground, and walks the way to the ruin at half the traveler's pace. A party
// member is never cast, so Garrick appears at home only while out of the party.
template <> struct NpcContent<NPC_GARRICK> {
    static constexpr auto name = F("Garrick");
    static constexpr NpcDefinition PROGMEM definition{NPC_STAND, SOUTH, 2, 0, 0,    0,
                                                      0,         5,     0, 5, true, NPC_BODY_FIXED};

    static void talk() {
        story_talk(NPC_GARRICK);
    }
};

// The watchtower's creatures circle it once Bram has sent the traveler to find Garrick. Fighting
// either brings both into the battle, and winning it frees the tower.
struct TowerHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_WATCHMAN_STARTED);
    }

    static void victory() {
        defeat_enemy_group<TOWER_SKELETON_SPAWN, TOWER_BAT_SPAWN>();
    }

    static void after_victory() {
        story_tower_cleared();
    }
};

// The countryside's creatures roam once the traveler may cross the river.
struct RoadHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_TROUBLE_REPORTED);
    }
};

inline constexpr EnemySettings TOWER_SETTINGS{.wander_x = TILE, .wander_y = TILE / 2};
inline constexpr EnemySettings ROAD_WANDER_SETTINGS{.wander_x = 2 * TILE, .wander_y = TILE};
// A hunter chases a traveler who comes near, and gives up beyond its leash.
inline constexpr EnemySettings ROAD_HUNTER_SETTINGS{
    .detect = 3 * TILE, .disengage = 5 * TILE, .leash = 6 * TILE};

using SouthRoadEnemies =
    TypeList<EnemySpawn<positions::TowerSkeleton, &BATTLE_WATCHTOWER, 23, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, TowerHooks, TOWER_SETTINGS>,
             EnemySpawn<positions::TowerBat, &BATTLE_WATCHTOWER, 18, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, TowerHooks, TOWER_SETTINGS>,
             EnemySpawn<positions::RoadSnake, &BATTLE_ROAD_SNAKE, 21, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, RoadHooks, ROAD_WANDER_SETTINGS>,
             EnemySpawn<positions::RoadSlime, &BATTLE_ROAD_SLIME, 22, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, RoadHooks, ROAD_WANDER_SETTINGS>,
             EnemySpawn<positions::RoadSpider, &BATTLE_ROAD_SPIDER, 19, ENEMY_CHASE, SPEED_NORMAL,
                        0, RESPAWN_NEVER, RoadHooks, ROAD_HUNTER_SETTINGS>,
             EnemySpawn<positions::RoadWolf, &BATTLE_ROAD_WOLF, 17, ENEMY_CHASE, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, RoadHooks, ROAD_HUNTER_SETTINGS>>;

namespace handler_impl {

template <>
struct ChestReward<positions::SouthRoadChest>
    : ContainerReward<15, ItemReward{ITEM_HUNTERS_BLADE}> {
    static constexpr auto MESSAGE = F("You found 15 G and a Hunter's Blade!");
};

// Facing the cot and pressing A rests the party.
template <TilePos POS> void watchtower_cot(Dialog<POS>) {
    if(player_just_interacted<POS>())
        story_watchtower_rest();
}

} // namespace handler_impl

#endif
