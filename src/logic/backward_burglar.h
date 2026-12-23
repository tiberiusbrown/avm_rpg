#ifndef LOGIC_BACKWARD_BURGLAR_H
#define LOGIC_BACKWARD_BURGLAR_H

#include "area_village.h" // The Keeper content.
#include "dialog.h"
#include "enemy_spawn.h"
#include "hazard.h"
#include "lock_board.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "overlay.h"
#include "story.h"
#include "tile_ids.h"

// The Backward Burglar (quests/backward_burglar.h) in the world: the doors of the stores outside
// town, the brass key on Voss's floor, the handcart on the west road, Bess's kitchen, and Osbert's
// sacks and granary. The four stores are areas of their own (area_mill_cellar.h, area_lake_store.h,
// area_quarry_store.h, and area_granary_vault.h), and share their locks' handlers from here. This
// header also owns the five fights, and Bess and Osbert.

inline constexpr BattleEncounter PROGMEM BATTLE_BURGLAR_MILL =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_BEETLE);
inline constexpr BattleEncounter PROGMEM BATTLE_BURGLAR_LAKE =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_SLIME, ENEMY_SLIME, ENEMY_SNAKE);
inline constexpr BattleEncounter PROGMEM BATTLE_BURGLAR_ROAD =
    battle_encounter(ENEMY_BRUTE, ENEMY_GOBLIN);
inline constexpr BattleEncounter PROGMEM BATTLE_BURGLAR_QUARRY =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_GIANT_BEETLE, ENEMY_GIANT_BEETLE, ENEMY_GIANT_BAT);
// The cloak puts Osbert and his rats wherever they like.
inline constexpr BattleEncounter PROGMEM BATTLE_BURGLAR_OSBERT =
    battle_ambush(BATTLEFIELDS_DUNGEON, ENEMY_OSBERT, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT);

// The creatures of a store are in sight only once its lock is open.
template <uint8_t BOARD> struct BurglarStoreHooks : EnemyHooks {
    static bool available() {
        return lock_board::solved(BOARD);
    }
};

struct BurglarSceneHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void victory() {
        burglar_fight_won();
    }
};

// They stand at the sack that Osbert left for them, and go for whoever comes into the room. The
// traveler is faster, and what he came for is on the wall, so he can also run round them.
inline constexpr EnemySettings BURGLAR_STORE_SETTINGS{
    .wander_x = 0, .wander_y = 0, .detect = 7 * TILE, .disengage = 10 * TILE, .leash = 9 * TILE};

using BurglarEnemies = TypeList<
    EnemySpawn<positions::MillNest, &BATTLE_BURGLAR_MILL, 16, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_NEVER, BurglarStoreHooks<lock_board::BOARD_MILL>, BURGLAR_STORE_SETTINGS>,
    EnemySpawn<positions::LakeNest, &BATTLE_BURGLAR_LAKE, 22, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_NEVER, BurglarStoreHooks<lock_board::BOARD_LAKE>, BURGLAR_STORE_SETTINGS>,
    EnemySpawn<positions::Handcart, &BATTLE_BURGLAR_ROAD, 25, ENEMY_WANDER, SPEED_NORMAL, 0,
               RESPAWN_NEVER, BurglarSceneHooks>,
    EnemySpawn<positions::QuarryNest, &BATTLE_BURGLAR_QUARRY, 20, ENEMY_CHASE, SPEED_NORMAL, 0,
               RESPAWN_NEVER, BurglarStoreHooks<lock_board::BOARD_QUARRY>, BURGLAR_STORE_SETTINGS>,
    EnemySpawn<positions::VaultStage, &BATTLE_BURGLAR_OSBERT, OSBERT_CLOAK_ROW, ENEMY_WANDER,
               SPEED_NORMAL, 0, RESPAWN_NEVER, BurglarSceneHooks>>;

#ifndef RPG_NPC_POLICY_HEADER
// Bess is always one step ahead: at each store that she has already emptied, on the street, at her
// cart, and at home.
inline bool bess_at_mill() {
    return game.get_flag(FLAG_BURGLAR_STARTED) && !game.get_flag(FLAG_BURGLAR_TALLY) &&
           !burglar_stores_found();
}

inline bool bess_at_lake() {
    return game.get_flag(FLAG_BURGLAR_TALLY) && !burglar_stores_found();
}

inline bool bess_on_street() {
    return burglar_stores_found() && !game.get_flag(FLAG_BURGLAR_PLAN);
}

inline bool bess_at_cart() {
    return game.get_flag(FLAG_BURGLAR_WATCHED) && !game.get_flag(FLAG_BURGLAR_ROAD_CLEAR);
}

inline bool bess_in_kitchen() {
    return game.get_flag(FLAG_BURGLAR_ROAD_CLEAR) && !game.get_flag(FLAG_BURGLAR_LEDGER);
}

// She goes round to the far side of the first lock, and works in the granary in the end.
inline bool bess_in_granary() {
    return game.get_flag(FLAG_BURGLAR_REPORTED) ||
           (game.get_flag(FLAG_BURGLAR_LEDGER) && !game.get_flag(FLAG_BURGLAR_GRANARY_FIRST));
}

inline bool bess_in_square() {
    return game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR) && !game.get_flag(FLAG_BURGLAR_REPORTED);
}

template <>
struct NpcPolicy<NPC_BESS>
    : AtOneOf<NO_LOCATION, When<positions::BessStump, bess_at_mill>,
              When<positions::BessLake, bess_at_lake>, When<positions::BessStreet, bess_on_street>,
              When<positions::BessCart, bess_at_cart>,
              When<positions::BessKitchen, bess_in_kitchen>,
              When<positions::BessGranary, bess_in_granary>,
              When<positions::OsbertSquare, bess_in_square>> {};

inline bool osbert_in_square() {
    return !game.get_flag(FLAG_BURGLAR_LEDGER);
}

inline bool osbert_in_cell() {
    return game.get_flag(FLAG_BURGLAR_REPORTED);
}

template <>
struct NpcPolicy<NPC_OSBERT> : AtOneOf<NO_LOCATION, When<positions::OsbertSquare, osbert_in_square>,
                                       When<positions::OsbertCell, osbert_in_cell>> {};
#endif

template <> struct NpcContent<NPC_BESS> : Keeper<BESS_ROW> {
    static constexpr auto name = F("Bess");

    static void talk() {
        burglar_bess_talk();
    }
};

template <> struct NpcContent<NPC_OSBERT> : Keeper<OSBERT_ROW> {
    static constexpr auto name = F("Osbert");

    static void talk() {
        burglar_osbert_talk();
    }
};

namespace handler_impl {

// A lock's handlers cover its whole region, and the first tile of each chunk's part of it runs. One
// part draws the lock, the one that holds its first tile in view, and one works it, the one that
// holds the traveler's foot.
template <TilePos POS> constexpr TileRegion lock_board_part() {
    static_assert(lock_board::board_at<POS>() < lock_board::BOARD_COUNT);
    return chunk_part(lock_board::REGIONS[lock_board::board_at<POS>()], POS);
}

template <TilePos POS>
    requires(lock_board_part<POS>().origin == POS)
void lock_board(Gameplay<POS>) {
    constexpr uint8_t board = lock_board::board_at<POS>();
    if(frame_simulating && player_foot_first_in(lock_board::REGIONS[board], lock_board_part<POS>()))
        lock_board::advance(board);
}

template <TilePos POS>
    requires(lock_board_part<POS>().origin == POS)
void lock_board(Tiles<POS>) {
    constexpr uint8_t board = lock_board::board_at<POS>();
    if(overlay_in_view(lock_board::REGIONS[board]) &&
       overlay_first_in(lock_board::REGIONS[board], lock_board_part<POS>()))
        lock_board::show(board);
}

template <TilePos POS>
    requires(lock_board_part<POS>().origin == POS)
void lock_board(Dialog<POS>) {
    constexpr uint8_t board = lock_board::board_at<POS>();
    if(player_foot_first_in(lock_board::REGIONS[board], lock_board_part<POS>()))
        lock_board::interact(board);
}

// The doors of the three stores outside town. The brass key opens two of them, and Bess has the
// quarry's. A lock that has been walked through leaves its door standing open.
template <TilePos POS> struct BurglarDoor {
    static constexpr bool quarry = POS == positions::QuarryStoreDoor;
    static constexpr FLAG key = quarry ? FLAG_BURGLAR_KITCHEN : FLAG_BURGLAR_KEY;
    static constexpr FLAG open = quarry                        ? FLAG_BURGLAR_QUARRY_OPEN
                                 : POS == positions::MillHatch ? FLAG_BURGLAR_MILL_OPEN
                                                               : FLAG_BURGLAR_LAKE_OPEN;
    static constexpr uint8_t tile =
        POS == positions::MillHatch ? TILE_WREN_HATCH_OPEN : TILE_WREN_DOOR_OPEN;
};

template <TilePos POS> void burglar_door(Tiles<POS>) {
    if(game.get_flag(BurglarDoor<POS>::open))
        set_tile<POS>(BurglarDoor<POS>::tile);
}

template <TilePos POS> void burglar_door(Gameplay<POS>) {
    if(game.get_flag(BurglarDoor<POS>::open)) {
        take_passage<POS>(Gameplay<POS>{});
    } else if(game.get_flag(BurglarDoor<POS>::key) && player_just_interacted<POS>()) {
        sfx_play(SFX_DOOR_UNLOCK);
        teleport_player<passage_arrival<POS>()>(passage_facing<POS>());
    }
}

template <TilePos POS> void burglar_door(Dialog<POS>) {
    if(!game.get_flag(BurglarDoor<POS>::key) && player_just_interacted<POS>())
        ::burglar_door();
}

// The key lies where the burglar dropped it. With Voss away in the party, the scene of the night
// plays as the traveler comes in with him.
template <TilePos POS> void burglar_key(Tiles<POS>) {
    if(game.get_flag(FLAG_BURGLAR_VISIT) && !game.get_flag(FLAG_BURGLAR_KEY))
        set_tile<POS>(HOUSE_TILE_BRASS_KEY);
}

template <TilePos POS> void burglar_key(Dialog<POS>) {
    if(game.get_flag(FLAG_BURGLAR_KEY) || !frame_simulating)
        return;
    if(!game.get_flag(FLAG_BURGLAR_VISIT)) {
        if(party_contains(NPC_VOSS) && !encounter_pending() &&
           !game.get_flag(FLAG_CUTSCENE_PENDING) &&
           game.player_is_in_region(positions::VeteranRoomsRegion))
            game.set_flag(FLAG_CUTSCENE_PENDING);
    } else if(player_just_interacted<POS>() || game.player_is_on_tile(POS)) {
        burglar_key_found();
    }
}

// The watch, the handcart, and the last room each wait for the traveler to come near.
template <TilePos POS>
    requires(chunk_part(positions::StakeoutRegion, POS).origin == POS)
void burglar_stakeout(Dialog<POS>) {
    if(game.get_flag(FLAG_BURGLAR_PLAN) && !game.get_flag(FLAG_BURGLAR_WATCHED) &&
       frame_simulating && !encounter_pending() && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
       game.player_is_in_region(positions::StakeoutRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

inline bool burglar_cart_stands() {
    return game.get_flag(FLAG_BURGLAR_WATCHED) && !game.get_flag(FLAG_BURGLAR_ROAD_CLEAR);
}

template <TilePos POS>
    requires(chunk_part(positions::HandcartRoadRegion, POS).origin == POS)
void burglar_cart_region(Dialog<POS>) {
    if(burglar_cart_stands() && frame_simulating && !encounter_pending() &&
       !game.get_flag(FLAG_CUTSCENE_PENDING) &&
       game.player_is_in_region(positions::HandcartRoadRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

template <TilePos POS> void burglar_cart(Tiles<POS>) {
    if(burglar_cart_stands())
        set_tile<POS>(TILE_HANDCART);
}

template <TilePos POS> void burglar_square_sack(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(game.get_flag(FLAG_BURGLAR_REPORTED)
                        ? dialog::backward_burglar::square_sack_after()
                        : dialog::backward_burglar::square_sack());
}

// Bess's house opens once she has asked the traveler to tea, and the granary once she waits in it.
template <TilePos POS> void bess_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_BURGLAR_ROAD_CLEAR))
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void bess_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_BURGLAR_ROAD_CLEAR) && player_just_interacted<POS>())
        dialog_show(dialog::backward_burglar::door_nobody());
}

template <TilePos POS> void granary_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_BURGLAR_LEDGER))
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void granary_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_BURGLAR_LEDGER) && player_just_interacted<POS>())
        dialog_show(dialog::backward_burglar::door_granary());
}

template <TilePos POS> void burglar_parcels(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(game.get_flag(FLAG_BURGLAR_REPORTED) ? dialog::backward_burglar::parcels_after()
                                                         : dialog::backward_burglar::parcels());
}

template <TilePos POS> void burglar_drawings(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(game.get_flag(FLAG_BURGLAR_REPORTED)
                        ? dialog::backward_burglar::drawings_after()
                        : dialog::backward_burglar::drawings());
}

// The third sack comes aside, and the way down is under it.
template <TilePos POS> void burglar_trapdoor(Tiles<POS>) {
    constexpr TilePos aside{POS.area, (uint8_t)(POS.x + 1), (uint8_t)(POS.y - 1)};
    if(game.get_flag(FLAG_BURGLAR_SACK)) {
        set_tile<POS>(HOUSE_TILE_WREN_TRAPDOOR);
        set_tile<aside>(HOUSE_TILE_SHEAF_SACK);
    }
}

template <TilePos POS> void burglar_trapdoor(Gameplay<POS>) {
    if(game.get_flag(FLAG_BURGLAR_SACK))
        take_passage<POS>(Gameplay<POS>{});
}

template <TilePos POS> void burglar_trapdoor(Dialog<POS>) {
    if(!game.get_flag(FLAG_BURGLAR_SACK) && player_just_interacted<POS>())
        burglar_sack_moved();
}

template <TilePos POS> void osbert_bars(Dialog<POS>) {
    if(game.get_flag(FLAG_BURGLAR_REPORTED) && player_just_interacted<POS>())
        burglar_osbert_talk();
}

// What Osbert and Bess left lying about in the stores.
template <TilePos POS> void burglar_shelf(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(POS == positions::MillShelf ? dialog::backward_burglar::shelf_mill()
                                                : dialog::backward_burglar::shelf_lake());
}

template <TilePos POS> void burglar_tally(Dialog<POS>) {
    if(!player_just_interacted<POS>())
        return;
    if constexpr(POS == positions::QuarryTally)
        dialog_show(dialog::backward_burglar::tally_quarry());
    else
        burglar_tally_read(POS == positions::LakeTally);
}

template <TilePos POS> void burglar_sack(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(dialog::backward_burglar::sack());
}

} // namespace handler_impl

#endif
