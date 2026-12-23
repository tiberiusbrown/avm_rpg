#ifndef LOGIC_VANISHING_ACT_H
#define LOGIC_VANISHING_ACT_H

#include "area_village.h" // The house links and the Resident content.
#include "dialog.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "overlay.h"
#include "hazard.h"
#include "story.h"
#include "tile_ids.h"
#include "trade_board.h"

// The Vanishing Act (quests/vanishing_act.h) in the world: the weaver's house in Stonehaven, the
// western field, the river's islets, the abbey bridge, and the old fair green. The cellar of the
// old fold and the Hall of Cabinets are areas of their own (area_old_fold.h,
// area_hall_of_cabinets.h). This header also owns the four fights, Agnes at her loom, and Pettifer
// in the cell under the Keep.

// The fights. Two are actorless, and begin with a scene: the wolves that Pettifer trades himself
// and Agnes for, and Pettifer himself. The other two stand on the map, one beside the road to the
// abbey bridge and one between the hall's two boards.
inline constexpr BattleEncounter PROGMEM BATTLE_ROSE_FIELD =
    battle_encounter(battlefield_bit(BATTLEFIELD_MEADOW), ENEMY_WOLF, ENEMY_WOLF);
inline constexpr BattleEncounter PROGMEM BATTLE_ROSE_BRIDGE = battle_encounter(
    battlefield_bit(BATTLEFIELD_RIVERBANK), ENEMY_GARGOYLE, ENEMY_SNAKE);
inline constexpr BattleEncounter PROGMEM BATTLE_ROSE_HALL =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_MANTICORE, ENEMY_MUSHROOM);
inline constexpr BattleEncounter PROGMEM BATTLE_ROSE_FINALE = battle_encounter(
    battlefield_bit(BATTLEFIELD_MEADOW), ENEMY_SHOWMAN, ENEMY_WOLF, ENEMY_GIANT_SPIDER);

struct RoseFieldHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }
};

// The gargoyle that Pettifer traded for at the abbey, which he left to guard the hall's handle.
struct RoseBridgeHooks : EnemyHooks {
    static bool available() {
        return rose_trail_read();
    }

    static void after_victory() {
        rose_bridge_won();
    }
};

// The aftermath follows the fight at once, so it begins from the black of the battle.
struct RoseFinaleHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void victory() {
        rose_finale_won();
    }
};

inline constexpr EnemySettings ROSE_GUARD_SETTINGS{.wander_x = TILE / 2, .wander_y = TILE / 2};

using VanishingEnemies =
    TypeList<EnemySpawn<positions::LoomStool, &BATTLE_ROSE_FIELD, 17, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, RoseFieldHooks>,
             EnemySpawn<positions::RoseBridgeGuard, &BATTLE_ROSE_BRIDGE, 45, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, RoseBridgeHooks, ROSE_GUARD_SETTINGS>,
             EnemySpawn<positions::HallCreature, &BATTLE_ROSE_HALL, 44, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, EnemyHooks, ROSE_GUARD_SETTINGS>,
             EnemySpawn<positions::FairGreenStage, &BATTLE_ROSE_FINALE, 46, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, RoseFinaleHooks>>;

#ifndef RPG_NPC_POLICY_HEADER
template <>
struct NpcPolicy<NPC_AGNES> : AtOneOf<NO_LOCATION, When<positions::AgnesAtLoom, rose_settled>> {};

template <>
struct NpcPolicy<NPC_PETTIFER> : AtOneOf<NO_LOCATION, When<positions::PettiferCell, rose_settled>> {
};
#endif

template <> struct NpcContent<NPC_AGNES> : Resident<NPC_AGNES, 15> {
    static constexpr auto name = F("Agnes");

    static void talk() {
        rose_agnes_talk();
    }
};

template <> struct NpcContent<NPC_PETTIFER> : Resident<NPC_PETTIFER, 2> {
    static constexpr auto name = F("Pettifer");

    static void talk() {
        rose_pettifer_talk();
    }
};

namespace handler_impl {

// A board's handlers cover its whole region, and the first tile of each chunk's part of it runs.
// One part draws the board, the one that holds its first tile in view, and one works it, the one
// that holds the traveler's foot.
template <TilePos POS> constexpr TileRegion rose_board_part() {
    static_assert(trade_board::board_at<POS>() < trade_board::BOARD_COUNT);
    return chunk_part(trade_board::REGIONS[trade_board::board_at<POS>()], POS);
}

template <TilePos POS>
    requires(rose_board_part<POS>().origin == POS)
void rose_board(Gameplay<POS>) {
    constexpr uint8_t board = trade_board::board_at<POS>();
    if(!frame_simulating ||
       !player_foot_first_in(trade_board::REGIONS[board], rose_board_part<POS>()))
        return;
    if(trade_board::pushing())
        trade_board::advance_push();
    if constexpr(board >= trade_board::BOARD_HALL_ONE)
        if(game.player.walking)
            trade_board::step(board);
}

template <TilePos POS>
    requires(rose_board_part<POS>().origin == POS)
void rose_board(Tiles<POS>) {
    constexpr uint8_t board = trade_board::board_at<POS>();
    if(overlay_in_view(trade_board::REGIONS[board]) &&
       overlay_first_in(trade_board::REGIONS[board], rose_board_part<POS>()))
        trade_board::show(board);
}

template <TilePos POS>
    requires(rose_board_part<POS>().origin == POS)
void rose_board(Dialog<POS>) {
    constexpr uint8_t board = trade_board::board_at<POS>();
    if(player_foot_first_in(trade_board::REGIONS[board], rose_board_part<POS>()))
        trade_board::interact(board);
}

// The weaver's door is bolted on the inside until the traveler breaks it in.
template <TilePos POS> void weaver_door(Gameplay<POS>) {
    if(rose_carried())
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void weaver_door(Dialog<POS>) {
    if(!rose_carried() && !game.get_flag(FLAG_CUTSCENE_PENDING) && player_just_interacted<POS>()) {
        rose_door();
        teleport_player<house_inside(POS)>(NORTH);
    }
}

// What is left of the bolt and its bracket, which CUTSCENE_ROSE_HOUSE shows as they break, lies
// inside the door until Agnes is home.
template <TilePos POS> void rose_door_wreck(Tiles<POS>) {
    if(rose_carried() && !rose_settled())
        set_tile<POS>(HOUSE_TILE_DEBRIS);
}

// The scarecrow keeps Agnes's place until she is home, and then her own stool stands there.
template <TilePos POS> void rose_loom(Tiles<POS>) {
    if(rose_settled())
        set_tile<POS>(HOUSE_TILE_STOOL);
}

template <TilePos POS> void rose_loom(Dialog<POS>) {
    if(!rose_settled() && player_just_interacted<POS>())
        dialog_show(dialog::vanishing_act::scarecrow());
}

template <TilePos POS> void rose_basket(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(rose_settled() ? dialog::vanishing_act::basket_after()
                                   : dialog::vanishing_act::basket());
}

template <TilePos POS> void rose_supper(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(rose_settled() ? dialog::vanishing_act::supper_after()
                                   : dialog::vanishing_act::supper());
}

// The weaver's stool stands in the field until she has it back.
template <TilePos POS> void rose_stool(Tiles<POS>) {
    if(rose_settled())
        set_tile<POS>(TILE_GRASS_09);
}

template <TilePos POS> void rose_stool(Dialog<POS>) {
    if(!rose_settled() && player_just_interacted<POS>())
        ::rose_stool();
}

template <TilePos POS> void rose_river_note(Dialog<POS>) {
    if(rose_carried() && player_just_interacted<POS>())
        ::rose_river_note();
}

template <TilePos POS> void rose_bridge_figure(Dialog<POS>) {
    if(player_just_interacted<POS>())
        ::rose_bridge_figure();
}

// A scene waits for the traveler to stand in a region, as story_cutscene_due asks again.
inline bool rose_scene_free() {
    return frame_simulating && !encounter_pending() && !game.get_flag(FLAG_CUTSCENE_PENDING);
}

// Pettifer and Agnes are in the western field, once the traveler knows whom to look for.
template <TilePos POS>
    requires(chunk_part(positions::RoseFieldRegion, POS).origin == POS)
void rose_field(Dialog<POS>) {
    if(rose_carried() && !game.get_flag(FLAG_ROSE_FIELD_CLEAR) && rose_scene_free() &&
       game.player_is_in_region(positions::RoseFieldRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

// The town is gathered on the green, from Pettifer's flight with Agnes until the hat is Alden's.
template <TilePos POS>
    requires(chunk_part(positions::FairGreenRegion, POS).origin == POS)
void rose_green(Dialog<POS>) {
    if(game.get_flag(FLAG_ROSE_AGNES) && !rose_settled() && rose_scene_free() &&
       game.player_is_in_region(positions::FairGreenRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

// Pettifer talks through the bars, and Malrec with him if they share the cell.
template <TilePos POS> void pettifer_bars(Dialog<POS>) {
    if(rose_settled() && player_just_interacted<POS>())
        rose_pettifer_talk();
}

} // namespace handler_impl

#endif
