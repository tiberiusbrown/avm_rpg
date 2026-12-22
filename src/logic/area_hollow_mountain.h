#pragma once

#include "crystal_cave.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "mechanisms.h"

inline constexpr BattleEncounter PROGMEM BATTLE_HOLLOW_BATS =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_GIANT_BAT, ENEMY_MUSHROOM, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_HOLLOW_GHOST =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_GHOST, ENEMY_SNAKE, ENEMY_SLIME);

using HollowEnemies = TypeList<EnemySpawn<positions::HollowBats, &BATTLE_HOLLOW_BATS, 18,
                                          ENEMY_WANDER, SPEED_NORMAL, 0, RESPAWN_NEVER>,
                               EnemySpawn<positions::HollowGhost, &BATTLE_HOLLOW_GHOST, 27,
                                          ENEMY_WANDER, SPEED_NORMAL, 0, RESPAWN_NEVER>>;

namespace handler_impl {

template <> inline constexpr TilePos AREA_EXIT<AREA_HOLLOW_MOUNTAIN> = positions::HollowExit;

template <> struct AreaMessages<AREA_HOLLOW_MOUNTAIN> {
    static constexpr Message TABLE[] = {
        {positions::HollowSign, dialog::signs::hollow_seal()},
    };
};

template <TilePos POS> void mine_exit(Gameplay<POS>) {
    constexpr auto stair = positions::MineTorch;
    if(player_is_walking_onto<POS>())
        teleport_player<TilePos{stair.area, stair.x - 1, stair.y}>(WEST);
}

template <TilePos POS> void mine_points(Dialog<POS>) {
    if(!game.get_flag(FLAG_MINE_POINTS) && player_just_interacted<POS>()) {
        game.set_flag(FLAG_MINE_POINTS);
        sfx_play(SFX_SCRAPE_OPEN);
        dialog_show(dialog::hollow_mountain::click());
    }
}

template <TilePos POS> void mine_points(Tiles<POS>) {
    if(game.get_flag(FLAG_MINE_POINTS))
        set_tile<POS>(CAVE_TILE_SWITCH_RIGHT);
}

namespace mine {
void release();
void advance();
void show_cart();
} // namespace mine

template <TilePos POS> void mine_cart(Dialog<POS>) {
    if(!game.get_flag(FLAG_TIMBER_BROKEN) && !game.transient_bits.read_byte(0) &&
       player_just_interacted<POS>())
        mine::release();
}

template <TilePos POS> void mine_cart(Gameplay<POS>) {
    if(frame_simulating && game.transient_bits.read_byte(0))
        mine::advance();
}

template <TilePos POS> void mine_cart(Tiles<POS>) {
    mine::show_cart();
}

template <TilePos POS> void mine_evidence(Dialog<POS>) {
    if(!game.transient_bits.read_byte(0) && player_just_interacted<POS>())
        dialog_show(POS == positions::HollowMeal ? dialog::hollow_mountain::meal()
                                                 : dialog::hollow_mountain::count());
}

template <TilePos POS> void mine_timber(Dialog<POS>) {
    if(!game.get_flag(FLAG_TIMBER_BROKEN) && !game.transient_bits.read_byte(0) &&
       player_just_interacted<POS>())
        dialog_show(dialog::hollow_mountain::braces());
}

template <TilePos POS> void mine_timber(Tiles<POS>) {
    if(game.get_flag(FLAG_TIMBER_BROKEN))
        set_tile<POS>(CAVE_TILE_RAIL_HORIZONTAL);
}

template <TilePos POS> void mine_drain(Dialog<POS>) {
    if(!game.get_flag(FLAG_MINE_DRAINED) && player_just_interacted<POS>()) {
        game.set_flag(FLAG_MINE_DRAINED);
        sfx_play(SFX_WATER_SPLASH);
        dialog_show(dialog::hollow_mountain::sluice());
    }
}

template <TilePos POS> void mine_drain(Tiles<POS>) {
    if(game.get_flag(FLAG_MINE_DRAINED))
        set_tile<POS>(CAVE_TILE_SWITCH_RIGHT);
}

// The sluice empties the whole pool. The track that ran under its middle column shows again, and
// bare floor lies on either side of it.
template <TilePos POS> void mine_flood(Tiles<POS>) {
    if(game.get_flag(FLAG_MINE_DRAINED)) {
        set_tile<POS>(CAVE_TILE_RAIL_VERTICAL);
        set_tile<TilePos{POS.area, POS.x, POS.y - 1}>(CAVE_TILE_RAIL_VERTICAL);
        set_tile<TilePos{POS.area, POS.x, POS.y - 2}>(CAVE_TILE_RAIL_VERTICAL);
        set_tile<TilePos{POS.area, POS.x - 1, POS.y}>(CAVE_TILE_FLOOR_B);
        set_tile<TilePos{POS.area, POS.x - 1, POS.y - 1}>(CAVE_TILE_FLOOR_C);
        set_tile<TilePos{POS.area, POS.x - 1, POS.y - 2}>(CAVE_TILE_FLOOR_A);
        set_tile<TilePos{POS.area, POS.x + 1, POS.y}>(CAVE_TILE_FLOOR_C);
        set_tile<TilePos{POS.area, POS.x + 1, POS.y - 1}>(CAVE_TILE_FLOOR_A);
        set_tile<TilePos{POS.area, POS.x + 1, POS.y - 2}>(CAVE_TILE_FLOOR_B);
    }
}

template <TilePos POS> void mine_pulse(Gameplay<POS>) {
    crystal_cave_sound_pulse(0, POS);
}

template <TilePos POS> void mine_pulse(Tiles<POS>) {
    if(pulse_charging(crystal_cave_clock(game.ticks, 0)))
        set_tile<POS>(CAVE_TILE_PULSE_CRYSTAL_CHARGING);
}

// The fixed island between the two flights starts the next group of three.
template <TilePos POS>
constexpr uint8_t MINE_STEP =
    positions::HollowStoneA.x - POS.x - (POS.x <= positions::HollowStoneD.x);

template <TilePos POS> void mine_stone(Gameplay<POS>) {
    if(game.player_is_on_tile<POS>())
        crystal_cave_judge_stone(MINE_STEP<POS>);
}

template <TilePos POS> void mine_stone(Tiles<POS>) {
    if(uint8_t tile = crystal_cave_stone_tile(MINE_STEP<POS>))
        set_tile<POS>(tile);
}

template <TilePos POS> void mine_landing(Dialog<POS>) {
    if(!game.get_flag(FLAG_HOLLOW_SHORTCUT) && game.player_is_on_tile<POS>()) {
        game.set_flag(FLAG_HOLLOW_SHORTCUT);
        sfx_play(SFX_GRIND_OPEN);
        dialog_show(dialog::hollow_mountain::shortcut());
    }
}

template <TilePos POS> void mine_gate(Tiles<POS>) {
    if(game.get_flag(FLAG_HOLLOW_SHORTCUT))
        set_tile<POS>(CAVE_TILE_GATE_FRONT_OPEN);
}

template <TilePos POS> void mine_gate(Dialog<POS>) {
    if(!game.get_flag(FLAG_HOLLOW_SHORTCUT) && player_just_interacted<POS>())
        dialog_show(dialog::hollow_mountain::barred());
}

} // namespace handler_impl
