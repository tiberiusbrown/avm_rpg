#pragma once

#include "dialog.h"
#include "enemy_spawn.h"
#include "laser_vault.h"
#include "mechanisms.h"
#include "overlay.h"
#include "story.h"
#include "tile_ids.h"

inline constexpr BattleEncounter PROGMEM BATTLE_CELLAR_SLIME =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_CELLAR_EYE =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_FLOATING_EYE);
inline constexpr EnemySettings CELLAR_ROAM{.wander_x = 2 * TILE, .wander_y = TILE};

using MalrecCellarEnemies =
    TypeList<EnemySpawn<positions::MalrecCellarSlime, &BATTLE_CELLAR_SLIME, 22, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, EnemyHooks, CELLAR_ROAM>,
             EnemySpawn<positions::MalrecCellarEye, &BATTLE_CELLAR_EYE, 29, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, EnemyHooks, CELLAR_ROAM>>;

namespace handler_impl {

template <> struct AreaPassages<AREA_MALREC_CELLAR> {
    static constexpr Passage TABLE[] = {
        {positions::DormitoryStair, positions::MalrecCellarExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_MALREC_CELLAR> = positions::MalrecCellarExit;

template <> struct AreaMessages<AREA_MALREC_CELLAR> {
    static constexpr Message TABLE[] = {
        {positions::CellarPondNote, dialog::fallen_brother::experiment_4()},
        {positions::CellarCageNote, dialog::fallen_brother::experiment_27()},
        {positions::CellarRoomNote, dialog::fallen_brother::experiment_41()},
        {positions::MalrecCellarNotes, dialog::fallen_brother::notes()},
    };
};

template <TilePos POS> void dormitory_stair(Dialog<POS>) {
    if(game.get_flag(FLAG_FALLEN_CLUE) && !game.get_flag(FLAG_FALLEN_STAIR) &&
       player_just_interacted<POS>())
        fallen_search();
}

template <TilePos POS> void dormitory_stair(Tiles<POS>) {
    if(game.get_flag(FLAG_FALLEN_STAIR))
        set_tile<POS>(HOUSE_TILE_STAIRS_DOWN);
}

template <TilePos POS> void dormitory_stair(Gameplay<POS>) {
    if(game.get_flag(FLAG_FALLEN_STAIR))
        take_passage<POS>(Gameplay<POS>{});
}

template <TilePos POS> void cellar_desk(Dialog<POS>) {
    if(player_just_interacted<POS>())
        fallen_desk();
}

template <TilePos POS>
    requires(chunk_part(positions::MalrecCellarBeamRegion, POS).origin == POS)
void cellar_beam(Tiles<POS>) {
    constexpr auto beam = positions::MalrecCellarBeamRegion;
    if(overlay_first_in(beam, chunk_part(beam, POS)))
        cellar_show_beam();
}

template <TilePos POS> void cellar_mirror(Gameplay<POS>) {
    constexpr uint8_t mirror = [] {
        uint8_t i = 0;
        while(i < CELLAR_MIRROR_COUNT && CELLAR_TURNING[i].pos != POS)
            ++i;
        return i;
    }();
    static_assert(mirror < CELLAR_MIRROR_COUNT);
    if(!game.get_flag(FLAG_FALLEN_LIT) && player_just_interacted<POS>())
        cellar_turn_mirror(mirror);
}
} // namespace handler_impl
