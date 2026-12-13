#pragma once

#include "dialog.h"
#include "enemy_spawn.h"
#include "hazard.h"
#include "mechanisms.h"
#include "spikes.h"
#include "story.h"

inline constexpr BattleEncounter PROGMEM BATTLE_STORE_RATS =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT);
inline constexpr BattleEncounter PROGMEM BATTLE_STORE_GHOST =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_GHOST, ENEMY_GIANT_BAT);

struct StoreroomHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_NORTH_GATE_WEDGED);
    }
};

using UndercroftEnemies =
    TypeList<EnemySpawn<positions::UndercroftRat, &BATTLE_STORE_RATS, 16, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, StoreroomHooks>,
             EnemySpawn<positions::UndercroftGhost, &BATTLE_STORE_GHOST, 27, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, StoreroomHooks>>;

namespace handler_impl {

template <> struct AreaPassages<AREA_UNDERCROFT> {
    static constexpr Passage TABLE[] = {
        {positions::UndercroftDoor, positions::UndercroftExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_UNDERCROFT> = positions::UndercroftExit;

template <> struct AreaMessages<AREA_UNDERCROFT> {
    static constexpr Message TABLE[] = {
        {positions::UndercroftInstructions, dialog::beneath_stonehaven::instructions()},
    };
};

template <TilePos POS> void undercroft_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_UNDERCROFT_KEY) && player_just_interacted<POS>()) {
        sfx_play(SFX_DOOR_OPEN);
        teleport_player<passage_arrival<POS>()>(NORTH);
    }
}

template <TilePos POS> void undercroft_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_UNDERCROFT_KEY) && player_just_interacted<POS>())
        dialog_show(dialog::beneath_stonehaven::locked());
}

template <TilePos POS> void undercroft_case(Dialog<POS>) {
    if(!game.get_flag(FLAG_SEAL_MAP) && player_just_interacted<POS>())
        stonehaven_map();
}

template <TilePos POS> void undercroft_case(Tiles<POS>) {
    if(game.get_flag(FLAG_SEAL_MAP))
        set_tile<POS>(DUNGEON_TILE_CHEST_OPEN);
}

namespace undercroft {

// A stone blocks the only approach to each gate. Once pushed, it holds the bars up for good.
template <TilePos POS>
constexpr bool NORTH_PAIR =
    POS == positions::UndercroftNorthStone || POS == positions::UndercroftNorthGate;

constexpr FLAG wedge(bool north) {
    return north ? FLAG_NORTH_GATE_WEDGED : FLAG_SOUTH_GATE_WEDGED;
}

inline bool sliding(bool north) {
    return game.transient_bits.read_byte(north) != 0;
}

inline bool raised(bool north) {
    return obstacle_clock(game.ticks, north ? 512 : 384, 0) < 128;
}

void push(bool north);
void advance(bool north);

inline constexpr uint16_t SPIKE_RATE = 384;

template <TilePos POS> constexpr uint8_t DELAY = POS == positions::UndercroftNorthTrap ? 128 : 0;

} // namespace undercroft

template <TilePos POS> void falling_gate(Tiles<POS>) {
    constexpr bool north = undercroft::NORTH_PAIR<POS>;
    if(game.get_flag(undercroft::wedge(north)) || undercroft::sliding(north) ||
       undercroft::raised(north))
        set_tile<POS>(DUNGEON_TILE_ARCHWAY);
}

template <TilePos POS> void gate_stone(Tiles<POS>) {
    constexpr bool north = undercroft::NORTH_PAIR<POS>;
    if(game.get_flag(undercroft::wedge(north)) || undercroft::sliding(north))
        set_tile<POS>(DUNGEON_TILE_FLOOR_A);
    else if(undercroft::raised(north))
        set_tile<POS>(DUNGEON_TILE_STONE_BLOCK_SET);
}

template <TilePos POS> void gate_stone(Gameplay<POS>) {
    constexpr bool north = undercroft::NORTH_PAIR<POS>;
    if(frame_simulating && undercroft::sliding(north))
        undercroft::advance(north);
}

template <TilePos POS> void gate_stone(Dialog<POS>) {
    constexpr bool north = undercroft::NORTH_PAIR<POS>;
    if(!game.get_flag(undercroft::wedge(north)) && !undercroft::sliding(north) &&
       player_just_interacted<POS>()) {
        if(game.player.facing == NORTH && undercroft::raised(north))
            undercroft::push(north);
        else
            dialog::beneath_stonehaven::bars();
    }
}

template <TilePos POS> void undercroft_spikes(Gameplay<POS>) {
    using namespace undercroft;
    if(!frame_simulating || game.get_flag(FLAG_SEAL_MAP))
        return;
    judge_spikes<SPIKE_RATE>(DELAY<POS>, one_cell(POS));
}

template <TilePos POS> void undercroft_spikes(Tiles<POS>) {
    using namespace undercroft;
    if(game.get_flag(FLAG_SEAL_MAP))
        return;
    auto const state = spike_state(obstacle_clock(game.ticks, SPIKE_RATE, DELAY<POS>));
    if(state != SPIKE_RESTING)
        set_tile<POS>(state == SPIKE_RAISED ? DUNGEON_TILE_TIMED_SPIKES_UP
                                            : DUNGEON_TILE_TIMED_SPIKES_WARNING);
}

} // namespace handler_impl
