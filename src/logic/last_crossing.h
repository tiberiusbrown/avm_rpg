#pragma once

#include "enemy_spawn.h"
#include "map_positions.h"

namespace crossing {

void wave_won();

inline uint8_t lanes() {
    return game.get_flag(FLAG_MINE_QUEST_REPORTED) + 2 * game.get_flag(FLAG_EXPLORER_REPORTED);
}

inline constexpr BattleEncounter PROGMEM LANE =
    battle_encounter(ENEMY_GIANT_BAT, ENEMY_GIANT_RAT, ENEMY_MUSHROOM);
inline constexpr BattleEncounter PROGMEM WAVE =
    battle_encounter(BATTLEFIELDS_BRIDGE, ENEMY_BRUTE, ENEMY_SNAKE, ENEMY_SLIME, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM INN_COVERED =
    battle_encounter(BATTLEFIELDS_BRIDGE, ENEMY_BRUTE, ENEMY_SNAKE, ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM POND_COVERED =
    battle_encounter(BATTLEFIELDS_BRIDGE, ENEMY_BRUTE, ENEMY_SNAKE, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BOTH_COVERED =
    battle_encounter(BATTLEFIELDS_BRIDGE, ENEMY_BRUTE, ENEMY_SNAKE);
inline constexpr BattleEncounter PROGMEM GIANT =
    battle_encounter(BATTLEFIELDS_BRIDGE, ENEMY_STONE_GIANT, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM EAST_COVERED =
    battle_encounter(BATTLEFIELDS_BRIDGE, ENEMY_STONE_GIANT);

struct LaneHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_BRAM_WARNED);
    }
};

struct BridgeHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }
};

struct WaveHooks : BridgeHooks {
    static auto select_battle(BattleEncounter const PROGMEM*) {
        switch(lanes()) {
            case 1:
                return &INN_COVERED;
            case 2:
                return &POND_COVERED;
            case 3:
                return &BOTH_COVERED;
            default:
                return &WAVE;
        }
    }

    static void after_victory() {
        wave_won();
    }
};

struct GiantHooks : BridgeHooks {
    static auto select_battle(BattleEncounter const PROGMEM*) {
        return game.get_flag(FLAG_BRIDGE_BUILT) ? &EAST_COVERED : &GIANT;
    }

    static void victory() {
        game.set_flag(FLAG_CUTSCENE_PENDING);
    }
};

} // namespace crossing

using CrossingEnemies =
    TypeList<EnemySpawn<positions::BarnLaneBat, &crossing::LANE, 18, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, crossing::LaneHooks>,
             EnemySpawn<positions::CrossingWave, &crossing::WAVE, 25, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, crossing::WaveHooks>,
             EnemySpawn<positions::CrossingGiant, &crossing::GIANT, 39, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, crossing::GiantHooks>>;
