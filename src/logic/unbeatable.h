#ifndef LOGIC_UNBEATABLE_H
#define LOGIC_UNBEATABLE_H

#include "area_village.h" // The Resident and Keeper content.
#include "dialog.h"
#include "enemy_spawn.h"
#include "hazard.h"
#include "march_board.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "overlay.h"
#include "story.h"
#include "tile_ids.h"

// The Unbeatable Sir Bertram (quests/unbeatable.h) in the world: the inn at Stonehaven, the plaques
// beside the three caves, the red thread, and the shore. The four caves are areas of their own
// (area_tarn_cave.h, area_tor_cave.h, area_crag_cave.h, and area_strand_cave.h), and share their
// board's handlers from here. This header also owns the four fights, and Sir Bertram and Linnet
// at the inn. On the boards they are bodies that march_board.cpp moves, and not these characters.

inline constexpr BattleEncounter PROGMEM BATTLE_BERTRAM_TARN =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_SLIME, ENEMY_SLIME, ENEMY_SLIME);
inline constexpr BattleEncounter PROGMEM BATTLE_BERTRAM_TOR =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_BRUTE, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_BERTRAM_CRAG = battle_encounter(
    BATTLEFIELDS_CAVE, ENEMY_GIANT_SPIDER, ENEMY_GIANT_SPIDER, ENEMY_GIANT_BAT);
inline constexpr BattleEncounter PROGMEM BATTLE_BERTRAM_STRAND =
    battle_encounter(BATTLEFIELDS_CAVE, ENEMY_MANTICORE, ENEMY_WOLF);

// The creatures of the three sites are in sight only once the board before them is open.
template <uint8_t BOARD> struct BertramSiteHooks : EnemyHooks {
    static bool available() {
        return march_board::solved(BOARD);
    }

    static void victory() {
        bertram_fight_won();
    }
};

struct BertramStrandHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void victory() {
        bertram_fight_won();
    }
};

inline constexpr EnemySettings BERTRAM_SITE_SETTINGS{.wander_x = TILE / 2, .wander_y = TILE / 2};

using UnbeatableEnemies =
    TypeList<EnemySpawn<positions::TarnSlimes, &BATTLE_BERTRAM_TARN, 22, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, BertramSiteHooks<march_board::BOARD_TARN>,
                        BERTRAM_SITE_SETTINGS>,
             EnemySpawn<positions::TorBrute, &BATTLE_BERTRAM_TOR, 25, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, BertramSiteHooks<march_board::BOARD_TOR>,
                        BERTRAM_SITE_SETTINGS>,
             EnemySpawn<positions::CragSpiders, &BATTLE_BERTRAM_CRAG, 19, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, BertramSiteHooks<march_board::BOARD_CRAG>,
                        BERTRAM_SITE_SETTINGS>,
             EnemySpawn<positions::StrandStage, &BATTLE_BERTRAM_STRAND, 44, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, BertramStrandHooks>>;

#ifndef RPG_NPC_POLICY_HEADER
inline bool bertram_at_table() {
    return !game.get_flag(FLAG_BERTRAM_HIRED) || game.get_flag(FLAG_BERTRAM_STRAND_CLEAR);
}

inline bool linnet_at_table() {
    return game.get_flag(FLAG_BERTRAM_STRAND_CLEAR);
}

template <>
struct NpcPolicy<NPC_BERTRAM>
    : AtOneOf<NO_LOCATION, When<positions::BertramTable, bertram_at_table>> {};

template <>
struct NpcPolicy<NPC_LINNET> : AtOneOf<NO_LOCATION, When<positions::LinnetTable, linnet_at_table>> {
};
#endif

template <> struct NpcContent<NPC_BERTRAM> : Keeper<BERTRAM_ROW> {
    static constexpr auto name = F("Sir Bertram");

    static void talk() {
        bertram_talk();
    }
};

template <> struct NpcContent<NPC_LINNET> : Keeper<LINNET_ROW> {
    static constexpr auto name = F("Linnet");

    static void talk() {
        bertram_linnet_talk();
    }
};

namespace handler_impl {

// A board's handlers cover its whole region, and the first tile of each chunk's part of it runs.
// One part draws the board, the one that holds its first tile in view, and one works it, the one
// that holds the traveler's foot.
template <TilePos POS> constexpr TileRegion march_board_part() {
    static_assert(march_board::board_at<POS>() < march_board::BOARD_COUNT);
    return chunk_part(march_board::REGIONS[march_board::board_at<POS>()], POS);
}

template <TilePos POS>
    requires(march_board_part<POS>().origin == POS)
void march_board(Gameplay<POS>) {
    constexpr uint8_t board = march_board::board_at<POS>();
    if(frame_simulating &&
       player_foot_first_in(march_board::REGIONS[board], march_board_part<POS>()))
        march_board::advance(board);
}

template <TilePos POS>
    requires(march_board_part<POS>().origin == POS)
void march_board(Tiles<POS>) {
    constexpr uint8_t board = march_board::board_at<POS>();
    if(overlay_in_view(march_board::REGIONS[board]) &&
       overlay_first_in(march_board::REGIONS[board], march_board_part<POS>()))
        march_board::show(board);
}

template <TilePos POS>
    requires(march_board_part<POS>().origin == POS)
void march_board(Dialog<POS>) {
    constexpr uint8_t board = march_board::board_at<POS>();
    if(player_foot_first_in(march_board::REGIONS[board], march_board_part<POS>()))
        march_board::interact(board);
}

template <TilePos POS> void bertram_ballad(Dialog<POS>) {
    if(player_just_interacted<POS>())
        ::bertram_ballad();
}

template <TilePos POS> void bertram_plaque(Dialog<POS>) {
    constexpr uint8_t site = POS == positions::TarnPlaque  ? 0
                             : POS == positions::TorPlaque ? 1
                                                           : 2;
    if(player_just_interacted<POS>())
        ::bertram_plaque(site);
}

// The sewing basket stands in his room once he has gone up to mend his coat.
template <TilePos POS> void bertram_basket(Tiles<POS>) {
    if(bertram_gear_found())
        set_tile<POS>(HOUSE_TILE_WOOL_BASKET);
}

template <TilePos POS> void bertram_basket(Dialog<POS>) {
    if(player_just_interacted<POS>())
        ::bertram_basket();
}

// A piece of the thread lies every few steps from the inn to the shore, until the traveler has come
// to the end of it.
inline bool bertram_thread_lies() {
    return game.get_flag(FLAG_BERTRAM_THREAD) && !game.get_flag(FLAG_BERTRAM_LINNET);
}

template <TilePos POS> void bertram_thread(Tiles<POS>) {
    if(bertram_thread_lies())
        set_tile<POS>(TILE_THREAD);
}

// The gray figure waits at the cave.
template <TilePos POS>
    requires(chunk_part(positions::StrandShoreRegion, POS).origin == POS)
void bertram_shore(Dialog<POS>) {
    if(bertram_thread_lies() && frame_simulating && !encounter_pending() &&
       !game.get_flag(FLAG_CUTSCENE_PENDING) &&
       game.player_is_in_region(positions::StrandShoreRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

} // namespace handler_impl

#endif
