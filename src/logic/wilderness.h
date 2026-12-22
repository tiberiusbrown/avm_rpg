#ifndef LOGIC_WILDERNESS_H
#define LOGIC_WILDERNESS_H

#include "enemy_spawn.h"
#include "south_road.h" // RoadHooks, LowlandHooks and the settings of the countryside's creatures.

// The creatures of the wild, beyond the village, the abbey and Stonehaven. They roam the whole of
// the outdoor map: the nearer the traveler goes to Venlor, the more of them there are and the
// harder they are. Every one has one map actor, a defeat bit in the run that follows the world
// flags (FLAG_WILD_FIRST) and RESPAWN_SUMMONED, which brings them back at Malrec's next practice
// session (§6.4), except the toll guard on the bridge to Venlor, which is the one fight on that
// road that stays won.
//
// They come in five kinds, by how the traveler can meet them:
//
//   guard   stands on its tile (a wanderer with no range) in a pass or at a crossing, so that the
//           traveler cannot go by without touching it
//   wander  walks about its post, and wanders one tile (WILD_WANDER) or two across (WILD_ROAM)
//   hunter  wanders until the traveler comes within three tiles (ROAD_HUNTER_SETTINGS) or four
//           (WILD_KEEN), chases, and gives up at the leash
//   fast    a keen hunter that moves as fast as the traveler does, so that it is outrun only by
//           leaving its leash
//   patrol  walks a route to and fro along a road (the Routes layer of the outdoor map), and
//           releases its place when it is out of sight
//
// A hunter or a guard stands near a chest (the lakeshore's, the plateau's and the quarry's far
// terrace) that holds a piece of equipment (§7.18), so the way to the treasure is a fight or a
// careful walk. Every group is a battle of up to four on the world boards.

inline constexpr EnemySettings WILD_GUARD{.wander_x = 0, .wander_y = 0};
inline constexpr EnemySettings WILD_WANDER{};
inline constexpr EnemySettings WILD_ROAM = ROAD_WANDER_SETTINGS;
inline constexpr EnemySettings WILD_KEEN{
    .detect = 4 * TILE, .disengage = 7 * TILE, .leash = 9 * TILE};

inline constexpr BattleEncounter PROGMEM BATTLE_TOLL_BRIDGE_GUARD =
    battle_encounter(ENEMY_MANTICORE, ENEMY_FLOATING_EYE);
inline constexpr BattleEncounter PROGMEM BATTLE_VENLOR_ROAD_PATROL =
    battle_encounter(ENEMY_ZOMBIE, ENEMY_ZOMBIE, ENEMY_SKELETON);
inline constexpr BattleEncounter PROGMEM BATTLE_VENLOR_FORK_MANTICORES =
    battle_encounter(ENEMY_MANTICORE, ENEMY_MANTICORE, ENEMY_FLOATING_EYE);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTH_SHORE_GHOSTS =
    battle_encounter(ENEMY_GHOST, ENEMY_GHOST, ENEMY_ZOMBIE);
inline constexpr BattleEncounter PROGMEM BATTLE_PLATEAU_GATE =
    battle_encounter(ENEMY_BRUTE, ENEMY_SKELETON, ENEMY_SKELETON);
inline constexpr BattleEncounter PROGMEM BATTLE_PLATEAU_CHEST_GUARD =
    battle_encounter(ENEMY_BRUTE, ENEMY_SKELETON, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_PLATEAU_EYE =
    battle_encounter(ENEMY_FLOATING_EYE, ENEMY_GIANT_BAT, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTH_MEADOW_WOLVES =
    battle_encounter(ENEMY_WOLF, ENEMY_WOLF, ENEMY_WOLF);
inline constexpr BattleEncounter PROGMEM BATTLE_FAR_NORTH_SKELETONS =
    battle_encounter(ENEMY_SKELETON, ENEMY_SKELETON, ENEMY_GHOST);
inline constexpr BattleEncounter PROGMEM BATTLE_KEEP_LAWN_PATROL =
    battle_encounter(ENEMY_SKELETON, ENEMY_SKELETON, ENEMY_ZOMBIE);
inline constexpr BattleEncounter PROGMEM BATTLE_KEEP_LAWN_GARGOYLE =
    battle_encounter(ENEMY_GARGOYLE, ENEMY_MANTICORE, ENEMY_SKELETON);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_LAWN_GOLEM =
    battle_encounter(ENEMY_GOLEM, ENEMY_ZOMBIE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_KEEP_SHORE_MANTICORES =
    battle_encounter(ENEMY_MANTICORE, ENEMY_MANTICORE, ENEMY_MANTICORE);
inline constexpr BattleEncounter PROGMEM BATTLE_HEADLAND_ROAD_GHOST =
    battle_encounter(ENEMY_GHOST, ENEMY_MANTICORE, ENEMY_SKELETON);
inline constexpr BattleEncounter PROGMEM BATTLE_BRIDGEHEAD_BATS =
    battle_encounter(ENEMY_GIANT_BAT, ENEMY_GIANT_BAT, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_ROAD_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_FORK_SIGN_ZOMBIES =
    battle_encounter(ENEMY_ZOMBIE, ENEMY_ZOMBIE);
inline constexpr BattleEncounter PROGMEM BATTLE_LAKE_CHEST_GUARD =
    battle_encounter(ENEMY_SKELETON, ENEMY_BRUTE);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_SPIDERS =
    battle_encounter(ENEMY_GIANT_SPIDER, ENEMY_GIANT_SPIDER, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_ORCHARD_WOLVES =
    battle_encounter(ENEMY_WOLF, ENEMY_WOLF);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_MEADOW_MUSHROOMS =
    battle_encounter(ENEMY_MUSHROOM, ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_MEADOW_MARK_SKELETONS =
    battle_encounter(ENEMY_SKELETON, ENEMY_ZOMBIE);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_ROAD_PATROL_NORTH =
    battle_encounter(ENEMY_GOBLIN, ENEMY_GOBLIN, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_ROAD_PATROL_SOUTH =
    battle_encounter(ENEMY_SKELETON, ENEMY_ZOMBIE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_RIVERBANK_SNAKES =
    battle_encounter(ENEMY_SNAKE, ENEMY_SNAKE, ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_MID_RIDGE_GOBLINS =
    battle_encounter(ENEMY_GOBLIN, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_STRIP_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_STRIP_BEETLES =
    battle_encounter(ENEMY_GIANT_BEETLE, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTH_ROAD_WOLVES =
    battle_encounter(ENEMY_WOLF, ENEMY_WOLF);
inline constexpr BattleEncounter PROGMEM BATTLE_STONEHAVEN_NORTH_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_RUIN_NICHE_GUARD =
    battle_encounter(ENEMY_SKELETON, ENEMY_ZOMBIE);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTH_MEADOW_RATS =
    battle_encounter(ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_CAVE_ROAD_SLIMES =
    battle_encounter(ENEMY_SLIME, ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTHWEST_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTH_RIDGE_SPIDERS =
    battle_encounter(ENEMY_GIANT_BAT, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTHEAST_SNAKES =
    battle_encounter(ENEMY_SNAKE, ENEMY_SNAKE);
inline constexpr BattleEncounter PROGMEM BATTLE_QUARRY_TERRACE_GUARD =
    battle_encounter(ENEMY_BRUTE, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_ABBEY_NORTH_BEETLES =
    battle_encounter(ENEMY_GIANT_BEETLE, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_ABBEY_EAST_GHOST =
    battle_encounter(ENEMY_GHOST, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTH_ROAD_WEST =
    battle_encounter(ENEMY_WOLF, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTH_CENTRAL_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTH_BANK_SLIMES =
    battle_encounter(ENEMY_SLIME, ENEMY_MUSHROOM, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_FAR_SOUTHWEST_SNAKES =
    battle_encounter(ENEMY_SNAKE, ENEMY_SNAKE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_ABBEY_SOUTH_SKELETONS =
    battle_encounter(ENEMY_SKELETON, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTHMOST_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_CENTER_HILL_SKELETONS =
    battle_encounter(ENEMY_SKELETON, ENEMY_ZOMBIE);
inline constexpr BattleEncounter PROGMEM BATTLE_CENTER_RIDGE_SPIDERS =
    battle_encounter(ENEMY_GIANT_SPIDER, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_WEST_OF_STONEHAVEN_WOLVES =
    battle_encounter(ENEMY_WOLF, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTH_ROAD_GOBLINS =
    battle_encounter(ENEMY_GOBLIN, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_STONEHAVEN_SOUTH_SLIMES =
    battle_encounter(ENEMY_SLIME, ENEMY_SLIME, ENEMY_MUSHROOM);
inline constexpr BattleEncounter PROGMEM BATTLE_MID_SOUTH_MUSHROOMS =
    battle_encounter(ENEMY_MUSHROOM, ENEMY_MUSHROOM);

inline constexpr BattleEncounter PROGMEM BATTLE_CASTLE_GATE_WEST =
    battle_encounter(ENEMY_SENTINEL, ENEMY_GOLEM, ENEMY_DIRE_MANTICORE, ENEMY_SEER);
inline constexpr BattleEncounter PROGMEM BATTLE_CASTLE_GATE_EAST =
    battle_encounter(ENEMY_SENTINEL, ENEMY_SENTINEL, ENEMY_WRAITH, ENEMY_WRAITH);
inline constexpr BattleEncounter PROGMEM BATTLE_COURTYARD_PATROL =
    battle_encounter(ENEMY_SENTINEL, ENEMY_DREAD_GARGOYLE, ENEMY_WRAITH, ENEMY_DIRE_MANTICORE);
inline constexpr BattleEncounter PROGMEM BATTLE_COURTYARD_HUNTERS =
    battle_encounter(ENEMY_DREAD_GARGOYLE, ENEMY_DREAD_GARGOYLE, ENEMY_DIRE_MANTICORE, ENEMY_SEER);
inline constexpr BattleEncounter PROGMEM BATTLE_BRIDGEHEAD_MANTICORES =
    battle_encounter(ENEMY_DIRE_MANTICORE, ENEMY_DIRE_MANTICORE, ENEMY_DIRE_MANTICORE, ENEMY_SEER);
inline constexpr BattleEncounter PROGMEM BATTLE_BRIDGEHEAD_GARGOYLES =
    battle_encounter(ENEMY_DREAD_GARGOYLE, ENEMY_GARGOYLE, ENEMY_GARGOYLE, ENEMY_MANTICORE);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_STRIP_WATCH =
    battle_encounter(ENEMY_SENTINEL, ENEMY_GARGOYLE, ENEMY_MANTICORE, ENEMY_MANTICORE);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTH_CLIFF_EYES =
    battle_encounter(ENEMY_SEER, ENEMY_SEER, ENEMY_DREAD_GARGOYLE, ENEMY_DIRE_MANTICORE);
inline constexpr BattleEncounter PROGMEM BATTLE_NORTH_LAWN_GHOSTS =
    battle_encounter(ENEMY_WRAITH, ENEMY_WRAITH, ENEMY_SENTINEL, ENEMY_MANTICORE);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_FORK_GARGOYLES =
    battle_encounter(ENEMY_DREAD_GARGOYLE, ENEMY_GARGOYLE, ENEMY_SKELETON, ENEMY_MANTICORE);
inline constexpr BattleEncounter PROGMEM BATTLE_WEST_ROAD_MANTICORES =
    battle_encounter(ENEMY_DIRE_MANTICORE, ENEMY_DIRE_MANTICORE, ENEMY_MANTICORE, ENEMY_SEER);
inline constexpr BattleEncounter PROGMEM BATTLE_ROADSIDE_GHOSTS =
    battle_encounter(ENEMY_WRAITH, ENEMY_WRAITH, ENEMY_GHOST, ENEMY_GHOST);
inline constexpr BattleEncounter PROGMEM BATTLE_PLATEAU_FOOT_GOLEMS =
    battle_encounter(ENEMY_GOLEM, ENEMY_GOLEM, ENEMY_MANTICORE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTH_BANK_GARGOYLES =
    battle_encounter(ENEMY_DREAD_GARGOYLE, ENEMY_GARGOYLE, ENEMY_MANTICORE, ENEMY_SKELETON);
inline constexpr BattleEncounter PROGMEM BATTLE_WEST_BANK_EYES =
    battle_encounter(ENEMY_SEER, ENEMY_SEER, ENEMY_WRAITH, ENEMY_DIRE_MANTICORE);

using WildernessEnemies = TypeList<
    EnemySpawn<positions::TollBridgeGuard, &BATTLE_TOLL_BRIDGE_GUARD, 44, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_NEVER, RoadHooks, WILD_GUARD>,
    EnemySpawn<positions::VenlorRoadPatrol, &BATTLE_VENLOR_ROAD_PATROL, 24, ENEMY_ROUTE,
               SPEED_NORMAL, routes::VenlorRoadPatrolRoute, RESPAWN_SUMMONED, RoadHooks,
               WILD_WANDER>,
    EnemySpawn<positions::VenlorForkManticores, &BATTLE_VENLOR_FORK_MANTICORES, 44, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::NorthShoreGhosts, &BATTLE_NORTH_SHORE_GHOSTS, 27, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_ROAM>,
    EnemySpawn<positions::PlateauGate, &BATTLE_PLATEAU_GATE, 25, ENEMY_WANDER, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, WILD_GUARD>,
    EnemySpawn<positions::PlateauChestGuard, &BATTLE_PLATEAU_CHEST_GUARD, 25, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::PlateauEye, &BATTLE_PLATEAU_EYE, 29, ENEMY_WANDER, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::NorthMeadowWolves, &BATTLE_NORTH_MEADOW_WOLVES, 17, ENEMY_CHASE,
               SPEED_FAST, 0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::FarNorthSkeletons, &BATTLE_FAR_NORTH_SKELETONS, 23, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::KeepLawnPatrol, &BATTLE_KEEP_LAWN_PATROL, 23, ENEMY_ROUTE, SPEED_NORMAL,
               routes::KeepLawnPatrolRoute, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::KeepLawnGargoyle, &BATTLE_KEEP_LAWN_GARGOYLE, 45, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::EastLawnGolem, &BATTLE_EAST_LAWN_GOLEM, 30, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::KeepShoreManticores, &BATTLE_KEEP_SHORE_MANTICORES, 44, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::HeadlandRoadGhost, &BATTLE_HEADLAND_ROAD_GHOST, 27, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::BridgeheadBats, &BATTLE_BRIDGEHEAD_BATS, 18, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::EastRoadBrute, &BATTLE_EAST_ROAD_BRUTE, 25, ENEMY_WANDER, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, WILD_ROAM>,
    EnemySpawn<positions::ForkSignZombies, &BATTLE_FORK_SIGN_ZOMBIES, 24, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::LakeChestGuard, &BATTLE_LAKE_CHEST_GUARD, 23, ENEMY_CHASE, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::RoadSpiders, &BATTLE_ROAD_SPIDERS, 19, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::OrchardWolves, &BATTLE_ORCHARD_WOLVES, 17, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::EastMeadowMushrooms, &BATTLE_EAST_MEADOW_MUSHROOMS, 28, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::MeadowMarkSkeletons, &BATTLE_MEADOW_MARK_SKELETONS, 23, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::EastRoadPatrolNorth, &BATTLE_EAST_ROAD_PATROL_NORTH, 26, ENEMY_ROUTE,
               SPEED_NORMAL, routes::EastRoadPatrolNorthRoute, RESPAWN_SUMMONED, RoadHooks,
               WILD_WANDER>,
    EnemySpawn<positions::EastRoadPatrolSouth, &BATTLE_EAST_ROAD_PATROL_SOUTH, 23, ENEMY_ROUTE,
               SPEED_NORMAL, routes::EastRoadPatrolSouthRoute, RESPAWN_SUMMONED, RoadHooks,
               WILD_WANDER>,
    EnemySpawn<positions::RiverbankSnakes, &BATTLE_RIVERBANK_SNAKES, 21, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::MidRidgeGoblins, &BATTLE_MID_RIDGE_GOBLINS, 26, ENEMY_CHASE, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::EastStripBrute, &BATTLE_EAST_STRIP_BRUTE, 25, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::EastStripBeetles, &BATTLE_EAST_STRIP_BEETLES, 20, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::SouthRoadWolves, &BATTLE_SOUTH_ROAD_WOLVES, 17, ENEMY_CHASE, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::StonehavenNorthBrute, &BATTLE_STONEHAVEN_NORTH_BRUTE, 25, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::RuinNicheGuard, &BATTLE_RUIN_NICHE_GUARD, 23, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::NorthMeadowRats, &BATTLE_NORTH_MEADOW_RATS, 16, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::CaveRoadSlimes, &BATTLE_CAVE_ROAD_SLIMES, 22, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::NorthwestBrute, &BATTLE_NORTHWEST_BRUTE, 25, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::NorthRidgeSpiders, &BATTLE_NORTH_RIDGE_SPIDERS, 18, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::NortheastSnakes, &BATTLE_NORTHEAST_SNAKES, 21, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::QuarryTerraceGuard, &BATTLE_QUARRY_TERRACE_GUARD, 25, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, LowlandHooks, WILD_KEEN>,
    EnemySpawn<positions::AbbeyNorthBeetles, &BATTLE_ABBEY_NORTH_BEETLES, 20, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, LowlandHooks, WILD_WANDER>,
    EnemySpawn<positions::AbbeyEastGhost, &BATTLE_ABBEY_EAST_GHOST, 27, ENEMY_CHASE, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, LowlandHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::SouthRoadWest, &BATTLE_SOUTH_ROAD_WEST, 17, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, LowlandHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::SouthCentralBrute, &BATTLE_SOUTH_CENTRAL_BRUTE, 25, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, LowlandHooks, WILD_WANDER>,
    EnemySpawn<positions::SouthBankSlimes, &BATTLE_SOUTH_BANK_SLIMES, 22, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::FarSouthwestSnakes, &BATTLE_FAR_SOUTHWEST_SNAKES, 21, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, LowlandHooks, WILD_WANDER>,
    EnemySpawn<positions::AbbeySouthSkeletons, &BATTLE_ABBEY_SOUTH_SKELETONS, 23, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, LowlandHooks, WILD_WANDER>,
    EnemySpawn<positions::SouthmostBrute, &BATTLE_SOUTHMOST_BRUTE, 25, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, LowlandHooks, WILD_WANDER>,
    EnemySpawn<positions::CenterHillSkeletons, &BATTLE_CENTER_HILL_SKELETONS, 23, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::CenterRidgeSpiders, &BATTLE_CENTER_RIDGE_SPIDERS, 19, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::WestOfStonehavenWolves, &BATTLE_WEST_OF_STONEHAVEN_WOLVES, 17,
               ENEMY_CHASE, SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
    EnemySpawn<positions::SouthRoadGoblins, &BATTLE_SOUTH_ROAD_GOBLINS, 26, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::StonehavenSouthSlimes, &BATTLE_STONEHAVEN_SOUTH_SLIMES, 22, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::MidSouthMushrooms, &BATTLE_MID_SOUTH_MUSHROOMS, 28, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, LowlandHooks, WILD_WANDER>,
    EnemySpawn<positions::CastleGateWest, &BATTLE_CASTLE_GATE_WEST, 30, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_GUARD>,
    EnemySpawn<positions::CastleGateEast, &BATTLE_CASTLE_GATE_EAST, 30, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_GUARD>,
    EnemySpawn<positions::CourtyardPatrol, &BATTLE_COURTYARD_PATROL, 30, ENEMY_ROUTE, SPEED_NORMAL,
               routes::CourtyardPatrolRoute, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::CourtyardHunters, &BATTLE_COURTYARD_HUNTERS, 45, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::BridgeheadManticores, &BATTLE_BRIDGEHEAD_MANTICORES, 44, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::BridgeheadGargoyles, &BATTLE_BRIDGEHEAD_GARGOYLES, 45, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::EastStripWatch, &BATTLE_EAST_STRIP_WATCH, 30, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::NorthCliffEyes, &BATTLE_NORTH_CLIFF_EYES, 29, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::NorthLawnGhosts, &BATTLE_NORTH_LAWN_GHOSTS, 27, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_ROAM>,
    EnemySpawn<positions::RoadForkGargoyles, &BATTLE_ROAD_FORK_GARGOYLES, 45, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::WestRoadManticores, &BATTLE_WEST_ROAD_MANTICORES, 44, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::RoadsideGhosts, &BATTLE_ROADSIDE_GHOSTS, 27, ENEMY_WANDER, SPEED_NORMAL,
               0, RESPAWN_SUMMONED, RoadHooks, WILD_ROAM>,
    EnemySpawn<positions::PlateauFootGolems, &BATTLE_PLATEAU_FOOT_GOLEMS, 30, ENEMY_CHASE,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_KEEN>,
    EnemySpawn<positions::SouthBankGargoyles, &BATTLE_SOUTH_BANK_GARGOYLES, 45, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>,
    EnemySpawn<positions::WestBankEyes, &BATTLE_WEST_BANK_EYES, 29, ENEMY_WANDER, SPEED_NORMAL, 0,
               RESPAWN_SUMMONED, RoadHooks, WILD_WANDER>>;

#endif
