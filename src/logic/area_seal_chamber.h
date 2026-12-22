#pragma once

#include "logic/seal.h"
#include "encounter.h"
#include "overlay.h"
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

inline constexpr BattleEncounter PROGMEM BATTLE_SEAL_SLIME =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_SLIME);

// A slime that touches the traveler starts this fight. The one that was beaten stays away until the
// traveler leaves the chamber.
struct SealSlimeHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void victory() {
        seal::beat_slime();
    }
};

using SealSlimeEnemies =
    TypeList<EnemySpawn<positions::SealChamberRing, &BATTLE_SEAL_SLIME, 22, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, SealSlimeHooks>>;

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
    if(frame_simulating && !game.get_flag(FLAG_CUTSCENE_PENDING) && !encounter_pending())
        take_passage(tag);
}

template <TilePos POS> consteval uint8_t crystal_bit() {
    static_assert(POS == positions::SealWest || POS == positions::SealNorth ||
                  POS == positions::SealEast);
    return POS == positions::SealWest ? 1 : POS == positions::SealNorth ? 2 : 4;
}

template <TilePos POS> void seal_crystal(Tiles<POS>) {
    constexpr auto bit = crystal_bit<POS>();
    if(game.get_flag(FLAG_VENLOR_KEY) || (seal::dark() & bit)) {
        set_tile<POS>(DUNGEON_TILE_ORB_DARK);
        return;
    }
    constexpr auto beam = seal::stance(bit);
    set_overlay(beam, bit == 2 ? OVERLAY_BEAM_VERTICAL : OVERLAY_BEAM_HORIZONTAL);
    if constexpr(bit != 2)
        set_overlay({POS.area, (uint8_t)(beam.x + (bit == 1 ? 1 : -1)), POS.y},
                    bit == 1 ? OVERLAY_BEAM_IMPACT_WEST : OVERLAY_BEAM_IMPACT_EAST);
    else
        set_overlay(positions::SealChamberMalrec, OVERLAY_BEAM_IMPACT_NORTH);
}

template <TilePos POS> void seal_crystal(Dialog<POS>) {
    if(frame_simulating && seal::live() && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
       !encounter_pending() && player_just_interacted<POS>())
        seal::operate(crystal_bit<POS>());
}

} // namespace handler_impl
