#ifndef LOGIC_AREA_SOUTHERN_MINE_H
#define LOGIC_AREA_SOUTHERN_MINE_H

#include "area_ids.h"
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "lights_out_cave.h"
#include "mechanisms.h"
#include "tile_ids.h"

// The southern mine, reopened by Foreman Brenna's crew and overrun since by strange creatures
// (quests/clear_the_mine.h). Its four chambers lie along one route:
//   1. the skeleton's gallery, below the entrance;
//   2. the goblins' chamber, with a chest in a nook that they guard, and a side passage east;
//   3. the lights-out chamber, a 4x4 board of plates that opens the gate to a second chest;
//   4. the rats' chamber, north of the goblins, with the plate that opens the gate of the
//      shortcut back to the gallery.
// The game saves nowhere in it, as in every puzzle dungeon.

// The wandering skeleton, the goblins that chase and the rats are all there from the start, and
// none of them returns once beaten.
inline constexpr BattleEncounter PROGMEM BATTLE_MINE_SKELETON =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_SKELETON);
inline constexpr BattleEncounter PROGMEM BATTLE_MINE_GOBLINS =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_GOBLIN, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_MINE_RATS = battle_encounter(
    BATTLEFIELDS_CAVE, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT);

inline constexpr EnemySettings MINE_SKELETON_SETTINGS{.wander_x = 2 * TILE, .wander_y = TILE};
// The goblins stand in the mouth of their nook until the traveler comes within four tiles, run
// down whoever it is, and go home when they are lost.
inline constexpr EnemySettings MINE_GOBLIN_SETTINGS{
    .wander_x = 0, .wander_y = 0, .detect = 4 * TILE, .disengage = 6 * TILE, .leash = 7 * TILE};
inline constexpr EnemySettings MINE_RAT_SETTINGS{.wander_x = 3 * TILE, .wander_y = 2 * TILE};

using SouthernMineEnemies =
    TypeList<EnemySpawn<positions::MineSkeleton, &BATTLE_MINE_SKELETON, 23, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, EnemyHooks, MINE_SKELETON_SETTINGS>,
             EnemySpawn<positions::MineGoblins, &BATTLE_MINE_GOBLINS, 26, ENEMY_CHASE, SPEED_NORMAL,
                        0, RESPAWN_NEVER, EnemyHooks, MINE_GOBLIN_SETTINGS>,
             EnemySpawn<positions::MineRats, &BATTLE_MINE_RATS, 16, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, EnemyHooks, MINE_RAT_SETTINGS>>;

// The goblins who hold Hale's sister below the quarry lift (quests/chains_below.h). They never
// stand in the world: the descent scene starts their fight with encounter_contact, and the scene
// that follows their defeat sets the sister free. Their catalog place is the last of the enemies.
inline constexpr BattleEncounter PROGMEM BATTLE_CHAINS =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_BRUTE, ENEMY_GOBLIN, ENEMY_GOBLIN);

void chains_victory();

struct ChainsHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The reunion follows the fight at once, so it begins from the black of the battle. The world
    // does not fade in between, and nobody speaks until the scene.
    static void victory() {
        chains_victory();
    }
};

using ChainsEnemies = TypeList<EnemySpawn<positions::ChainsCell, &BATTLE_CHAINS, 26, ENEMY_WANDER,
                                          SPEED_NORMAL, 0, RESPAWN_NEVER, ChainsHooks>>;

// Whether every creature of the mine has been beaten.
inline bool mine_cleared() {
    return game.get_flag(enemy_defeated_flag_at(MINE_SKELETON_SPAWN)) &&
           game.get_flag(enemy_defeated_flag_at(MINE_GOBLIN_SPAWN)) &&
           game.get_flag(enemy_defeated_flag_at(MINE_RATS_SPAWN));
}

namespace handler_impl {

template <> struct AreaPassages<AREA_SOUTHERN_MINE> {
    static constexpr Passage TABLE[] = {
        {positions::MineEntrance, positions::SouthernMineExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_SOUTHERN_MINE> = positions::SouthernMineExit;

template <> struct AreaMechanisms<AREA_SOUTHERN_MINE> {
    static constexpr Mechanism TABLE[] = {
        // The shortcut's plate is the only way to open its gate, which stays open for good.
        {MECHANISM_GATE, one_cell(positions::SouthernMineShortcutGate), FLAG_MINE_SHORTCUT,
         CAVE_TILE_GATE_FRONT_OPEN},
        {MECHANISM_PLATE, one_cell(positions::SouthernMineShortcutPlate), FLAG_MINE_SHORTCUT,
         CAVE_TILE_PRESSURE_PLATE_DOWN},
        {MECHANISM_GATE, one_cell(positions::SouthernMineLightsOutGate),
         FLAG_MINE_LIGHTS_OUT_SOLVED, CAVE_TILE_GATE_SIDE_OPEN},
        {MECHANISM_CHEST, one_cell(positions::SouthernMineGoblinChest),
         FLAG_MINE_GOBLIN_CHEST_LOOTED, CAVE_TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::SouthernMineLightsOutChest),
         FLAG_MINE_LIGHTS_OUT_LOOTED, CAVE_TILE_CHEST_OPEN},
    };
};

// The goblins' chest is shut to anyone who has not beaten them, however they got past them.
struct MineGoblinChestReward : ContainerReward<25, ItemReward{ITEM_MUD_SLING}> {
    static constexpr auto MESSAGE = dialog::chests::mine_goblins();

    static bool claim() {
        if(!game.get_flag(enemy_defeated_flag_at(MINE_GOBLIN_SPAWN))) {
            dialog_show(dialog::chests::mine_goblins_guarded());
            return false;
        }
        return ContainerReward::claim();
    }
};

template <> struct ChestReward<positions::SouthernMineGoblinChest> : MineGoblinChestReward {};

template <>
struct ChestReward<positions::SouthernMineLightsOutChest>
    : ContainerReward<30, ItemReward{ITEM_GUARD_VEST}> {
    static constexpr auto MESSAGE = dialog::chests::mine_lights_out();
};

// The plate's number on the 4x4 board that the map's SouthernMineLightsOutPlates rectangle covers.
inline constexpr uint8_t MINE_LIGHTS_OUT_SIDE = 4;
inline constexpr uint8_t MINE_LIGHTS_OUT_PLATE_COUNT = MINE_LIGHTS_OUT_SIDE * MINE_LIGHTS_OUT_SIDE;
static_assert(MINE_LIGHTS_OUT_PLATE_COUNT <= TransientBits::RUN_LIMIT &&
                  MINE_LIGHTS_OUT_PLATE_COUNT <= RPG_TRANSIENT_BITS,
              "the board fits one run of transient bits");

template <TilePos POS> consteval uint8_t mine_lights_out_plate_index() {
    constexpr TileRegion board = positions::SouthernMineLightsOutPlatesRegion;
    static_assert(board.width == MINE_LIGHTS_OUT_SIDE && board.height == MINE_LIGHTS_OUT_SIDE &&
                      board.contains(POS),
                  "mine_lights_out_plate belongs on the 4x4 board");
    return (uint8_t)((POS.y - board.origin.y) * MINE_LIGHTS_OUT_SIDE + (POS.x - board.origin.x));
}

// A solved board is locked: its plates stay down and take no more steps.
template <TilePos POS> void mine_lights_out_plate(Gameplay<POS>) {
    constexpr uint8_t plate = mine_lights_out_plate_index<POS>();
    if(!game.get_flag(FLAG_MINE_LIGHTS_OUT_SOLVED) && player_is_walking_onto<POS>())
        lights_out_step_plate(plate, lights_out_toggles(plate, MINE_LIGHTS_OUT_SIDE),
                              MINE_LIGHTS_OUT_PLATE_COUNT, FLAG_MINE_LIGHTS_OUT_SOLVED);
}

template <TilePos POS> void mine_lights_out_plate(Tiles<POS>) {
    constexpr uint8_t plate = mine_lights_out_plate_index<POS>();
    if(game.get_flag(FLAG_MINE_LIGHTS_OUT_SOLVED) || game.transient_bits.get_flag(plate))
        set_tile<POS>(CAVE_TILE_PRESSURE_PLATE_DOWN);
}

} // namespace handler_impl

static_assert(MINE_SKELETON_SPAWN + 1 == MINE_GOBLIN_SPAWN &&
              MINE_GOBLIN_SPAWN + 1 == MINE_RATS_SPAWN);

#endif
