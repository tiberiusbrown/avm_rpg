#pragma once

#include "enemy_spawn.h"
// Test fixtures name a catalog of their own, or none at all.
#if defined(RPG_ENEMY_CATALOG_HEADER)
#include RPG_ENEMY_CATALOG_HEADER
#elif !defined(RPG_DISABLE_ENEMY_SPAWNS)
#include "handlers.h"
#endif

// Catalog order determines enemy IDs and saved defeat flags. Append new spawns at the end.
#if defined(RPG_DISABLE_ENEMY_SPAWNS)
using EnemyEntries = TypeList<>;
#elif defined(RPG_ENEMY_CATALOG_HEADER)
using EnemyEntries = FixtureEnemies;
#else
using EnemyEntries =
    typename Join<VillageEnemies, SouthRoadEnemies, StoneGuardianEnemies, CountrysideEnemies,
                  LowlandEnemies, SouthernMineEnemies, SunkenHallEnemies, StonehavenEnemies,
                  RuinEnemies, MalrecCellarEnemies, UndercroftEnemies, BridgeEnemies, HollowEnemies,
                  SealEnemies, CrossingEnemies, VenlorEnemies, ChainsEnemies, MoonEnemies,
                  FordEnemies, BriarEnemies, GraveyardEnemies, GatehouseEnemies, ClockmakerEnemies,
                  HeadlandEnemies, FamiliarEnemies, WildernessEnemies, SealSlimeEnemies,
                  VanishingEnemies, UnbeatableEnemies, BurglarEnemies>::type;
#endif

template <typename> struct CatalogFor;

template <typename... Entries> struct CatalogFor<TypeList<Entries...>> {
    using type = EnemyCatalog<std::index_sequence_for<Entries...>, TypeList<Entries...>>;
};

using AuthoredEnemies = CatalogFor<EnemyEntries>::type;
#if !defined(RPG_DISABLE_ENEMY_SPAWNS) && !defined(RPG_ENEMY_CATALOG_HEADER)
static_assert(CatalogFor<typename Join<VillageEnemies, SouthRoadEnemies>::type>::type::count ==
                  STONE_GUARDIAN_SPAWN,
              "the stone guardian's catalog place");
static_assert(AuthoredEnemies::positions[CAMP_RATS_SPAWN].area == positions::CampRats.area &&
                  AuthoredEnemies::positions[CAMP_RATS_SPAWN].x == positions::CampRats.x &&
                  AuthoredEnemies::positions[CAMP_RATS_SPAWN].y == positions::CampRats.y &&
                  AuthoredEnemies::resummoned[CAMP_RATS_SPAWN],
              "the camp rats' respawnable catalog place");
static_assert(AuthoredEnemies::positions[SUNKEN_SPIDER_WEST_SPAWN].area == AREA_SUNKEN_HALL &&
                  AuthoredEnemies::positions[SUNKEN_SPIDER_EAST_SPAWN].area == AREA_SUNKEN_HALL,
              "the sunken spiders' catalog places");
static_assert(AuthoredEnemies::positions[RUIN_SLIME_SPAWN].area == positions::RuinsMark.area &&
                  AuthoredEnemies::positions[RUIN_SLIME_SPAWN].x == positions::RuinsMark.x &&
                  AuthoredEnemies::positions[RUIN_SLIME_SPAWN].y == positions::RuinsMark.y &&
                  !AuthoredEnemies::resummoned[RUIN_SLIME_SPAWN],
              "the ruin slime's catalog place");
static_assert(AuthoredEnemies::positions[CELLAR_SLIME_SPAWN].area == positions::MalrecCellarSlime.area &&
                  AuthoredEnemies::positions[CELLAR_SLIME_SPAWN].x == positions::MalrecCellarSlime.x &&
                  AuthoredEnemies::positions[CELLAR_SLIME_SPAWN].y == positions::MalrecCellarSlime.y &&
              AuthoredEnemies::positions[CELLAR_EYE_SPAWN].area == positions::MalrecCellarEye.area &&
                  AuthoredEnemies::positions[CELLAR_EYE_SPAWN].x == positions::MalrecCellarEye.x &&
                  AuthoredEnemies::positions[CELLAR_EYE_SPAWN].y == positions::MalrecCellarEye.y);
static_assert(AuthoredEnemies::positions[TIMBER_BEETLES_SPAWN].area == AREA_OUTDOOR &&
              AuthoredEnemies::positions[TIMBER_BEETLES_SPAWN].x == positions::TimberBeetles.x &&
              AuthoredEnemies::positions[TIMBER_BEETLES_SPAWN].y == positions::TimberBeetles.y);
static_assert(AuthoredEnemies::positions[UNDERCROFT_RAT_SPAWN].area == AREA_UNDERCROFT &&
                  AuthoredEnemies::positions[UNDERCROFT_GHOST_SPAWN].area == AREA_UNDERCROFT,
              "the two groups guarding the map");
static_assert(AuthoredEnemies::positions[BANQUET_SPAWN].area == positions::BanquetRats.area &&
              AuthoredEnemies::positions[BANQUET_SPAWN].x == positions::BanquetRats.x &&
              AuthoredEnemies::positions[BANQUET_SPAWN].y == positions::BanquetRats.y &&
              AuthoredEnemies::positions[FIRST_SUMMONS_SPAWN].area == positions::FirstSummons.area &&
              AuthoredEnemies::positions[FIRST_SUMMONS_SPAWN].x == positions::FirstSummons.x &&
              AuthoredEnemies::positions[FIRST_SUMMONS_SPAWN].y == positions::FirstSummons.y &&
              AuthoredEnemies::positions[DRAGON_SPAWN].area == positions::LastDragon.area &&
              AuthoredEnemies::positions[DRAGON_SPAWN].x == positions::LastDragon.x &&
              AuthoredEnemies::positions[DRAGON_SPAWN].y == positions::LastDragon.y);
static_assert(AuthoredEnemies::positions[BARN_LANE_SPAWN].x == positions::BarnLaneBat.x &&
              AuthoredEnemies::positions[CROSSING_WAVE_SPAWN].y == positions::CrossingWave.y &&
              AuthoredEnemies::positions[GIANT_SPAWN].y == positions::CrossingGiant.y);
static_assert(AuthoredEnemies::positions[KING_SLIME_SPAWN].area == AREA_SEAL_CHAMBER &&
                  !AuthoredEnemies::resummoned[KING_SLIME_SPAWN],
              "King Slime guards the key to Venlor");
static_assert(AuthoredEnemies::positions[CHAINS_SPAWN].area == AREA_SOUTHERN_MINE &&
                  AuthoredEnemies::positions[CHAINS_SPAWN].x == positions::ChainsCell.x &&
                  AuthoredEnemies::positions[CHAINS_SPAWN].y == positions::ChainsCell.y &&
                  !AuthoredEnemies::resummoned[CHAINS_SPAWN],
              "the goblins below the quarry lift's catalog place");
static_assert(AuthoredEnemies::positions[MOON_SPAWN].area == positions::MoonWagon.area &&
                  AuthoredEnemies::positions[MOON_SPAWN].x == positions::MoonWagon.x &&
                  AuthoredEnemies::positions[MOON_SPAWN].y == positions::MoonWagon.y &&
                  !AuthoredEnemies::resummoned[MOON_SPAWN],
              "the wolves at the trader's wagon's catalog place");
static_assert(AuthoredEnemies::positions[FORD_SPAWN].area == positions::FordCoil.area &&
                  AuthoredEnemies::positions[FORD_SPAWN].x == positions::FordCoil.x &&
                  AuthoredEnemies::positions[FORD_SPAWN].y == positions::FordCoil.y &&
                  !AuthoredEnemies::resummoned[FORD_SPAWN],
              "the snake and slime at the ferryman's rock's catalog place");
static_assert(AuthoredEnemies::positions[BRIAR_SPAWN].area == positions::OrchardHeart.area &&
                  AuthoredEnemies::positions[BRIAR_SPAWN].x == positions::OrchardHeart.x &&
                  AuthoredEnemies::positions[BRIAR_SPAWN].y == positions::OrchardHeart.y &&
                  !AuthoredEnemies::resummoned[BRIAR_SPAWN],
              "the spider and mushrooms in the orchard's catalog place");
static_assert(AuthoredEnemies::positions[BELL_SPAWN].area == positions::BellGuard.area &&
                  AuthoredEnemies::positions[BELL_SPAWN].x == positions::BellGuard.x &&
                  AuthoredEnemies::positions[BELL_SPAWN].y == positions::BellGuard.y &&
                  !AuthoredEnemies::resummoned[BELL_SPAWN],
              "the knight's honor guard's catalog place");
static_assert(AuthoredEnemies::positions[GARDEN_SPAWN].area == positions::GardenGhost.area &&
                  AuthoredEnemies::positions[GARDEN_SPAWN].x == positions::GardenGhost.x &&
                  AuthoredEnemies::positions[GARDEN_SPAWN].y == positions::GardenGhost.y &&
                  !AuthoredEnemies::resummoned[GARDEN_SPAWN],
              "the ghost and slime on the old garden path's catalog place");
static_assert(AuthoredEnemies::positions[KNIGHT_SPAWN].area == positions::ArmorStand.area &&
                  AuthoredEnemies::positions[KNIGHT_SPAWN].x == positions::ArmorStand.x &&
                  AuthoredEnemies::positions[KNIGHT_SPAWN].y == positions::ArmorStand.y &&
                  !AuthoredEnemies::resummoned[KNIGHT_SPAWN],
              "the armor's bout's catalog place");
static_assert(AuthoredEnemies::positions[HOUR_SPAWN].area == positions::CorinBench.area &&
                  AuthoredEnemies::positions[HOUR_SPAWN].x == positions::CorinBench.x &&
                  AuthoredEnemies::positions[HOUR_SPAWN].y == positions::CorinBench.y &&
                  !AuthoredEnemies::resummoned[HOUR_SPAWN],
              "the imp and its cousin's catalog place");
static_assert(AuthoredEnemies::positions[SHIP_SPAWN].area == positions::ShipSite.area &&
                  AuthoredEnemies::positions[SHIP_SPAWN].x == positions::ShipSite.x &&
                  AuthoredEnemies::positions[SHIP_SPAWN].y == positions::ShipSite.y &&
                  !AuthoredEnemies::resummoned[SHIP_SPAWN],
              "the ghost crew's catalog place");
static_assert(AuthoredEnemies::positions[FAMILIAR_SPAWN].area == positions::RatHall.area &&
                  AuthoredEnemies::positions[FAMILIAR_SPAWN].x == positions::RatHall.x &&
                  AuthoredEnemies::positions[FAMILIAR_SPAWN].y == positions::RatHall.y &&
                  !AuthoredEnemies::resummoned[FAMILIAR_SPAWN],
              "the familiar and its rats' catalog place");
static_assert(AuthoredEnemies::count == ENEMY_SPAWN_CAPACITY &&
                  AuthoredEnemies::positions[ENEMY_WILD_FIRST].area == AREA_OUTDOOR,
              "the wilderness's creatures follow the familiar's fight, one defeat bit each");
static_assert(AuthoredEnemies::positions[SEAL_SLIME_SPAWN].area == AREA_SEAL_CHAMBER &&
                  !AuthoredEnemies::resummoned[SEAL_SLIME_SPAWN],
              "the chamber slimes' catalog place");
static_assert(AuthoredEnemies::positions[ITEM_TRIAL_SPAWN].area ==
                      positions::SouthBankGargoyles.area &&
                  AuthoredEnemies::positions[ITEM_TRIAL_SPAWN].x ==
                      positions::SouthBankGargoyles.x &&
                  AuthoredEnemies::positions[ITEM_TRIAL_SPAWN].y == positions::SouthBankGargoyles.y,
              "the item trials' band of creatures");
static_assert(AuthoredEnemies::positions[VOSS_DUEL_SPAWN].area == AREA_STONEHAVEN_INTERIORS &&
                  !AuthoredEnemies::resummoned[VOSS_DUEL_SPAWN],
              "the veteran's duel's catalog place");
#endif

inline constexpr unsigned ENEMY_SPAWN_COUNT = AuthoredEnemies::count;
inline constexpr unsigned NPC_ENEMY_END = NPC_ENEMY_FIRST + ENEMY_SPAWN_COUNT;
static_assert(NPC_ENEMY_END <= NPC_MANUAL_FIRST, "enemy identities precede manual static NPCs");
static_assert(ENEMY_SPAWN_COUNT <= ENEMY_SPAWN_CAPACITY,
              "enemy defeat flags exceed saved capacity");

constexpr bool npc_is_enemy(NPC_ID id) {
    return ENEMY_SPAWN_COUNT && id >= NPC_ENEMY_FIRST && id < NPC_ENEMY_END;
}

constexpr FLAG enemy_defeated_flag(NPC_ID id) {
    return npc_is_enemy(id) ? enemy_defeated_flag_at(id - NPC_ENEMY_FIRST) : FLAG_COUNT;
}
