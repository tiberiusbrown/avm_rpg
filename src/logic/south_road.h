#ifndef LOGIC_SOUTH_ROAD_H
#define LOGIC_SOUTH_ROAD_H

#include "area_ids.h"
#include "area_village.h" // The house links.
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "npc_routes.h"
#include "stone_guardian.h"
#include "quests/missing_watchman.h"
#include "story.h"
#include "tile_ids.h"

// The countryside south of the river, in the middle of the outdoor map, with the old
// watchtower, a ruin and the one room of the watchtower. This header owns Garrick's policy and
// content, the creatures that roam on both sides of the landslide, and the handlers of the chest
// and the cot. The outdoor area's tables are in area_village.h.

// A skeleton and a giant bat circle the watchtower, and fight as one group.
inline constexpr BattleEncounter PROGMEM BATTLE_WATCHTOWER =
    battle_encounter(ENEMY_SKELETON, ENEMY_GIANT_BAT);
// The creatures that roam the countryside, one to a fight.
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_SNAKE = battle_encounter(ENEMY_SNAKE);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_SLIME = battle_encounter(ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_SPIDER = battle_encounter(ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_ROAD_WOLF = battle_encounter(ENEMY_WOLF);

// Garrick's demonstration starts this battle directly after the scene at the ruin.
struct RuinSlimeHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void after_victory() {
        missing_watchman_slime_cleared();
    }
};

using RuinEnemies =
    TypeList<EnemySpawn<positions::RuinsMark, &BATTLE_ROAD_SLIME, 22, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, RuinSlimeHooks>>;

// The wolves that circle the trader's wagon (quests/moon_hunt.h). They never stand in the world:
// the scene at the wagon starts their fight with encounter_contact, on the woodland path's board,
// whose trees and broken path give cover. Their defeat bit is FLAG_MOON_CLEAR, and the catalog
// place of the spawn is the last of the enemies.
inline constexpr BattleEncounter PROGMEM BATTLE_MOON_WOLVES =
    battle_encounter(battlefield_bit(BATTLEFIELD_WOODLAND_PATH), ENEMY_WOLF, ENEMY_WOLF);

struct MoonHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The wolves leave the road while the screen is still black from the fight.
    static void victory() {
        npc_leave_scene(NPC_MOON_WOLF_NORTH);
        npc_leave_scene(NPC_MOON_WOLF_SOUTH);
    }

    static void after_victory() {
        moon_hunt_wolves_beaten();
    }
};

using MoonEnemies = TypeList<EnemySpawn<positions::MoonWagon, &BATTLE_MOON_WOLVES, 17, ENEMY_WANDER,
                                        SPEED_NORMAL, 0, RESPAWN_NEVER, MoonHooks>>;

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

// Dunn climbs down from the roof of his wagon on the south road, which the scene shows him on, and
// stands beside it until the traveler has seen it home. Then he keeps his carriers' hall in
// Stonehaven.
template <>
struct NpcPolicy<NPC_DUNN>
    : AtOneOf<NO_LOCATION, When<positions::CarriersHallCounter, moon_hall_open>,
              When<positions::MoonTrader, moon_wagon_standing>> {};

template <>
struct NpcPolicy<NPC_MOON_WOLF_NORTH>
    : AtOneOf<NO_LOCATION, When<positions::MoonWolfNorth, moon_wolves_waiting>> {};

template <>
struct NpcPolicy<NPC_MOON_WOLF_SOUTH>
    : AtOneOf<NO_LOCATION, When<positions::MoonWolfSouth, moon_wolves_waiting>> {};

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

// A wolf prowls at Dunn's side, restlessly: a few pixels out and back, then a stop to watch the
// road. It holds its ground, so the traveler cannot pass it, and it says nothing.
struct MoonWolf {
    static constexpr char const PROGMEM* name = nullptr;
    static constexpr NpcDefinition PROGMEM definition{
        NPC_PROWL, WEST, 4, 10, 12, 0, 0, 3, 0, 17, false, NPC_BODY_FIXED};

    static void talk() {}
};

template <> struct NpcContent<NPC_MOON_WOLF_NORTH> : MoonWolf {};

template <> struct NpcContent<NPC_MOON_WOLF_SOUTH> : MoonWolf {};

// Dunn holds his ground, beside his wagon or behind his counter, and turns to whoever speaks.
template <> struct NpcContent<NPC_DUNN> : Keeper<1> {
    static constexpr auto name = F("Dunn");

    static void talk() {
        moon_hunt_dunn_talk();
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
                        RESPAWN_SUMMONED, RoadHooks, ROAD_WANDER_SETTINGS>,
             EnemySpawn<positions::RoadSlime, &BATTLE_ROAD_SLIME, 22, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_SUMMONED, RoadHooks, ROAD_WANDER_SETTINGS>,
             EnemySpawn<positions::RoadSpider, &BATTLE_ROAD_SPIDER, 19, ENEMY_CHASE, SPEED_NORMAL,
                        0, RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>,
             EnemySpawn<positions::RoadWolf, &BATTLE_ROAD_WOLF, 17, ENEMY_CHASE, SPEED_NORMAL, 0,
                        RESPAWN_SUMMONED, RoadHooks, ROAD_HUNTER_SETTINGS>>;

template <TilePos POS, BattleEncounter const PROGMEM* BATTLE, uint8_t ROW, typename Hooks,
          ENEMY_BEHAVIOR MODE = ENEMY_WANDER>
using WildernessSpawn =
    EnemySpawn<POS, BATTLE, ROW, MODE, SPEED_NORMAL, 0, RESPAWN_SUMMONED, Hooks>;

// Most encounters between the bridge and the landslide are small wildlife groups.
inline constexpr uint8_t CAMP_RATS_SPAWN = 12;
inline constexpr BattleEncounter PROGMEM BATTLE_MEADOW_BAT =
    battle_encounter(ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_MEADOW_BEETLE =
    battle_encounter(ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_CAMP_RATS =
    battle_encounter(ENEMY_GIANT_RAT, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_FORK_SNAKES =
    battle_encounter(ENEMY_SNAKE, ENEMY_SNAKE);
inline constexpr BattleEncounter PROGMEM BATTLE_WEST_BANK_BAT =
    battle_encounter(ENEMY_GIANT_BAT, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_HILLSIDE_SKELETON =
    battle_encounter(ENEMY_SKELETON, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_POND_SPIDERS =
    battle_encounter(ENEMY_GIANT_SPIDER, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_RIDGE_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GIANT_BEETLE);

using CountrysideEnemies = TypeList<
    WildernessSpawn<positions::MeadowBat, &BATTLE_MEADOW_BAT, 18, RoadHooks>,
    WildernessSpawn<positions::EastMeadowBeetle, &BATTLE_EAST_MEADOW_BEETLE, 20, RoadHooks, ENEMY_CHASE>,
    WildernessSpawn<positions::CampRats, &BATTLE_CAMP_RATS, 16, RoadHooks>,
    WildernessSpawn<positions::ForkSnakes, &BATTLE_FORK_SNAKES, 21, RoadHooks>,
    WildernessSpawn<positions::WestBankBat, &BATTLE_WEST_BANK_BAT, 18, RoadHooks>,
    WildernessSpawn<positions::HillsideSkeleton, &BATTLE_HILLSIDE_SKELETON, 23, RoadHooks>,
    WildernessSpawn<positions::PondSpiders, &BATTLE_POND_SPIDERS, 19, RoadHooks, ENEMY_CHASE>,
    WildernessSpawn<positions::RidgeBrute, &BATTLE_RIDGE_BRUTE, 25, RoadHooks>>;

struct LowlandHooks : EnemyHooks {
    static bool available() {
        return stone_guardian_fallen();
    }
};

// Larger groups roam the quarry and lowlands. The crag and far east have tougher optional fights.
inline constexpr BattleEncounter PROGMEM BATTLE_QUARRY_BEETLES =
    battle_encounter(ENEMY_GIANT_BEETLE, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_QUARRY_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_QUARRY_GHOST =
    battle_encounter(ENEMY_GHOST, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_LOWLAND_MUSHROOM =
    battle_encounter(ENEMY_MUSHROOM, ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_OAK_SPIDERS =
    battle_encounter(ENEMY_GIANT_SPIDER, ENEMY_SNAKE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_STREAM_BEETLE =
    battle_encounter(ENEMY_GIANT_BEETLE, ENEMY_MUSHROOM);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_ROAD_GOBLIN =
    battle_encounter(ENEMY_GOBLIN, ENEMY_ZOMBIE);
inline constexpr BattleEncounter PROGMEM BATTLE_CRAG_SKELETON =
    battle_encounter(ENEMY_SKELETON, ENEMY_ZOMBIE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_WEST_MEADOW_WOLVES =
    battle_encounter(ENEMY_WOLF, ENEMY_WOLF, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_SOUTH_MEADOW_WOLF =
    battle_encounter(ENEMY_WOLF, ENEMY_GIANT_SPIDER);
inline constexpr BattleEncounter PROGMEM BATTLE_FAR_BANK_MUSHROOM =
    battle_encounter(ENEMY_MUSHROOM, ENEMY_SLIME, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_LOWLAND_BRUTE =
    battle_encounter(ENEMY_BRUTE, ENEMY_GOBLIN, ENEMY_GIANT_BEETLE);

using LowlandEnemies = TypeList<
    WildernessSpawn<positions::QuarryBeetles, &BATTLE_QUARRY_BEETLES, 20, LowlandHooks>,
    WildernessSpawn<positions::QuarryBrute, &BATTLE_QUARRY_BRUTE, 25, LowlandHooks>,
    WildernessSpawn<positions::QuarryGhost, &BATTLE_QUARRY_GHOST, 27, LowlandHooks, ENEMY_CHASE>,
    WildernessSpawn<positions::LowlandMushroom, &BATTLE_LOWLAND_MUSHROOM, 28, LowlandHooks>,
    WildernessSpawn<positions::OakSpiders, &BATTLE_OAK_SPIDERS, 19, LowlandHooks, ENEMY_CHASE>,
    WildernessSpawn<positions::StreamBeetle, &BATTLE_STREAM_BEETLE, 20, LowlandHooks>,
    WildernessSpawn<positions::EastRoadGoblin, &BATTLE_EAST_ROAD_GOBLIN, 26, LowlandHooks>,
    WildernessSpawn<positions::CragSkeleton, &BATTLE_CRAG_SKELETON, 23, LowlandHooks>,
    WildernessSpawn<positions::WestMeadowWolves, &BATTLE_WEST_MEADOW_WOLVES, 17, LowlandHooks, ENEMY_CHASE>,
    WildernessSpawn<positions::SouthMeadowWolf, &BATTLE_SOUTH_MEADOW_WOLF, 17, LowlandHooks, ENEMY_CHASE>,
    WildernessSpawn<positions::FarBankMushroom, &BATTLE_FAR_BANK_MUSHROOM, 28, LowlandHooks>,
    WildernessSpawn<positions::EastLowlandBrute, &BATTLE_EAST_LOWLAND_BRUTE, 25, LowlandHooks>>;

namespace handler_impl {

template <TilePos POS> void watch_log(Dialog<POS>) {
    if(player_just_interacted<POS>()) {
        dialog_show(dialog::missing_watchman::log_first());
        dialog_show(dialog::missing_watchman::log_second());
        dialog_show(dialog::missing_watchman::log_third());
    }
}

template <>
struct ChestReward<positions::SouthRoadChest>
    : ContainerReward<15, ItemReward{ITEM_HUNTERS_BLADE}> {
    static constexpr auto MESSAGE = dialog::chests::south_road();
};

// The trader's camp stands off the road, east of it. The wagon and the pennants that lead to it are
// painted into the map, so that the scene at the wagon (CUTSCENE_MOON_HUNT), which runs no
// handlers, shows them. Once the trader is gone, their cells show the grass that lies under each.
template <TilePos POS> void moon_road(Tiles<POS>) {
    if(moon_wagon_standing())
        return;
    set_tile<TilePos{POS.area, (uint8_t)(POS.x - 1), POS.y}>(TILE_GRASS_09);
    set_tile<POS>(TILE_GRASS_09);
    set_tile<TilePos{POS.area, (uint8_t)(POS.x + 1), POS.y}>(TILE_GRASS_08);
}

template <TilePos POS> void moon_road_north(Tiles<POS>) {
    if(moon_wagon_standing())
        return;
    set_tile<TilePos{POS.area, POS.x, (uint8_t)(POS.y - 1)}>(TILE_GRASS_08);
    set_tile<TilePos{POS.area, (uint8_t)(POS.x - 2), (uint8_t)(POS.y + 1)}>(TILE_GRASS_16);
}

// A traveler who comes near the wagon hears the trader call out, once a visit. Nothing else starts
// until the traveler talks to him (moon_hunt_dunn_talk). The map puts this where dialog handlers
// already run, so that no walk elsewhere pays for it.
template <TilePos POS> void moon_road(Dialog<POS>) {
    if(frame_simulating && moon_wolves_waiting() &&
       game.player_is_in_region(positions::MoonWagonApproachRegion) &&
       !game.transient_bits.get_flag(OUTDOOR_BIT_MOON_SHOUT)) {
        game.transient_bits.set_flag(OUTDOOR_BIT_MOON_SHOUT);
        dialog::moon_hunt::shout();
    }
}

// The first torn pennant warns of the wolves while they are at the wagon.
template <TilePos POS> void moon_pennant(Dialog<POS>) {
    if(player_just_interacted<POS>() && moon_wolves_waiting())
        dialog_show(dialog::moon_hunt::pennant());
}

// Facing the cot and pressing A rests the party.
template <TilePos POS> void watchtower_cot(Dialog<POS>) {
    if(player_just_interacted<POS>())
        story_watchtower_rest();
}

} // namespace handler_impl

#endif
