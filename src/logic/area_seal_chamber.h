#pragma once

#include "enemy_spawn.h"
#include "mechanisms.h"

void venlor_key();

inline constexpr BattleEncounter PROGMEM BATTLE_KING_SLIME =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_KING_SLIME);

struct KingSlimeHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void after_victory() {
        venlor_key();
    }
};

using SealEnemies =
    TypeList<EnemySpawn<positions::SealChamberKing, &BATTLE_KING_SLIME, 40, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, KingSlimeHooks>>;

namespace handler_impl {

template <> struct AreaPassages<AREA_SEAL_CHAMBER> {
    static constexpr Passage TABLE[] = {
        {positions::HollowDoor, positions::SealChamberExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_SEAL_CHAMBER> = positions::SealChamberExit;

template <TilePos POS> void seal_door(Gameplay<POS> tag) {
    take_passage(tag);
}

template <TilePos POS> void seal_exit(Gameplay<POS> tag) {
    // Revealing the world between the meeting and the fight must not queue it again.
    if(!frame_simulating)
        return;
    if(!game.get_flag(FLAG_VENLOR_KEY))
        game.set_flag(FLAG_CUTSCENE_PENDING);
    else
        take_passage(tag);
}

} // namespace handler_impl
