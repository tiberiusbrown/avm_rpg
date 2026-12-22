#ifndef LOGIC_AREA_SUNKEN_HALL_H
#define LOGIC_AREA_SUNKEN_HALL_H

#include "area_ids.h"
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "hazard.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "overlay.h"
#include "story.h"
#include "sunken_hall.h"
#include "tile_ids.h"

// The sunken hall, under the fallen stones south of the river, where the explorer Jory has been
// shut in (quests/lost_explorer.h). The way down shows only once Nessa has asked the traveler to
// look for him. Its chambers make a ring:
//   1. the entrance chamber, with two barred ways;
//   2. the block chamber, whose three stones go onto three seals (sunken_hall.h);
//   3. the spiders' chamber, whose way north is shut by their web;
//   4. the light chamber, whose beam must hold both crystals at once;
//   5. the cell's hall, where nine plates open the cell and both gates of the way back down to the
//      entrance chamber.
// The game saves nowhere in it, as in every puzzle dungeon.

inline constexpr BattleEncounter PROGMEM BATTLE_SUNKEN_SPIDERS =
    battle_encounter(BATTLEFIELDS_DUNGEON, ENEMY_GIANT_SPIDER, ENEMY_GIANT_SPIDER);

// The two fight as one group: meeting either brings both.
struct SunkenSpiderHooks : EnemyHooks {
    static void victory() {
        defeat_enemy_group<SUNKEN_SPIDER_WEST_SPAWN, SUNKEN_SPIDER_EAST_SPAWN>();
    }
};

inline constexpr EnemySettings SUNKEN_SPIDER_SETTINGS{.wander_x = 2 * TILE,
                                                      .wander_y = TILE,
                                                      .detect = 4 * TILE,
                                                      .disengage = 6 * TILE,
                                                      .leash = 7 * TILE};

template <TilePos POS>
using SunkenSpider = EnemySpawn<POS, &BATTLE_SUNKEN_SPIDERS, 19, ENEMY_CHASE, SPEED_NORMAL, 0,
                                RESPAWN_NEVER, SunkenSpiderHooks, SUNKEN_SPIDER_SETTINGS>;

using SunkenHallEnemies =
    TypeList<SunkenSpider<positions::SunkenSpiderWest>, SunkenSpider<positions::SunkenSpiderEast>>;

inline bool sunken_spiders_beaten() {
    return game.get_flag(enemy_defeated_flag_at(SUNKEN_SPIDER_WEST_SPAWN));
}

#ifndef RPG_NPC_POLICY_HEADER
inline bool jory_home() {
    return game.get_flag(FLAG_EXPLORER_THANKED);
}

// Jory waits in the cell until they have thanked the traveler, and is at home from then on.
template <>
struct NpcPolicy<NPC_JORY>
    : AtOneOf<positions::JoryCell, When<positions::JoryHomeSite, jory_home>> {};
#endif

template <> struct NpcContent<NPC_JORY> {
    static constexpr auto name = F("Jory");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 2, 0, 0, 0, 0, 5, 0, 33, true, NPC_BODY_FIXED};

    static void talk() {
        story_talk(NPC_JORY);
    }
};

namespace handler_impl {

template <> struct AreaPassages<AREA_SUNKEN_HALL> {
    static constexpr Passage TABLE[] = {
        {positions::SunkenHallEntrance, positions::SunkenHallExit, 1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_SUNKEN_HALL> = positions::SunkenHallExit;

// The puzzles set their flags (sunken_hall.cpp), and these cells follow them.
template <> struct AreaMechanisms<AREA_SUNKEN_HALL> {
    static constexpr Mechanism TABLE[] = {
        // Solved, the three stones lie on their seals for good, drawn as any other cells.
        {MECHANISM_BLOCKS, positions::SunkenSealsRegion, FLAG_SUNKEN_BLOCKS_SOLVED,
         DUNGEON_TILE_STONE_BLOCK_SET},
        // Jory's spare key draws the bars of the antechamber down.
        {MECHANISM_GATE, one_cell(positions::SunkenKeyGate), FLAG_EXPLORER_GATE,
         DUNGEON_TILE_GATE_FRONT_OPEN},
        {MECHANISM_GATE, one_cell(positions::SunkenBlockGate), FLAG_SUNKEN_BLOCKS_SOLVED,
         DUNGEON_TILE_GATE_SIDE_OPEN},
        {MECHANISM_GATE, one_cell(positions::SunkenLightGate), FLAG_SUNKEN_LIGHT_SOLVED,
         DUNGEON_TILE_GATE_SIDE_OPEN},
        {MECHANISM_GATE, one_cell(positions::SunkenCellGate), FLAG_EXPLORER_FREED,
         DUNGEON_TILE_GATE_SIDE_OPEN},
        // The two ends of the way back.
        {MECHANISM_GATE, one_cell(positions::SunkenReturnTopGate), FLAG_EXPLORER_FREED,
         DUNGEON_TILE_GATE_SIDE_OPEN},
        {MECHANISM_GATE, one_cell(positions::SunkenReturnGate), FLAG_EXPLORER_FREED,
         DUNGEON_TILE_GATE_FRONT_OPEN},
        {MECHANISM_CHEST, one_cell(positions::SunkenChest), FLAG_SUNKEN_CHEST_LOOTED,
         DUNGEON_TILE_CHEST_OPEN},
    };
};

template <>
struct ChestReward<positions::SunkenChest>
    : ContainerReward<30, ItemReward{ITEM_FIRSTSTRIKE_SWORD}> {
    static constexpr auto MESSAGE = dialog::chests::sunken_cell();
};

template <> struct AreaMessages<AREA_SUNKEN_HALL> {
    static constexpr Message TABLE[] = {
        {positions::SunkenHallPlaque, dialog::signs::sunken_hall_plaque()},
        {positions::SunkenSplitter, dialog::signs::sunken_splitter()},
        {positions::SunkenInscription, dialog::signs::sunken_inscription()},
    };
};

// The gate past the antechamber opens to Jory's spare key.
template <TilePos POS> void sunken_key_gate(Tiles<POS>) {
    apply_state<POS>();
}

template <TilePos POS> void sunken_key_gate(Dialog<POS>) {
    if(!game.get_flag(FLAG_EXPLORER_GATE) && player_just_interacted<POS>())
        story_jory_gate();
}

template <TilePos POS> void jory_note(Dialog<POS>) {
    if(player_just_interacted<POS>())
        story_jory_note();
}

// The web over the way north parts once the spiders are gone.
template <TilePos POS> void sunken_web_arch(Tiles<POS>) {
    if(sunken_spiders_beaten())
        set_tile<POS>(DUNGEON_TILE_ARCHWAY);
}

// The block chamber and the light chamber are each larger than a chunk, so the map puts their
// handlers on whole rooms, and the first tile of each chunk's part runs. Of those, one part draws
// the room's pieces, the one that holds its first tile in view, and one works them, the one that
// holds the traveler's foot.
template <TilePos POS> constexpr TileRegion sunken_block_part() {
    return chunk_part(positions::SunkenBlockRoomRegion, POS);
}

template <TilePos POS> constexpr TileRegion sunken_slider_part() {
    return chunk_part(positions::SunkenSliderRoomRegion, POS);
}

template <TilePos POS>
    requires(sunken_block_part<POS>().origin == POS)
void sunken_blocks(Gameplay<POS>) {
    if(frame_simulating && sunken_hall::pushing() &&
       player_foot_first_in(positions::SunkenBlockRoomRegion, sunken_block_part<POS>()))
        sunken_hall::advance_push();
}

template <TilePos POS>
    requires(sunken_block_part<POS>().origin == POS)
void sunken_blocks(Tiles<POS>) {
    if(!game.get_flag(FLAG_SUNKEN_BLOCKS_SOLVED) &&
       overlay_in_view(positions::SunkenBlockBoardRegion) &&
       overlay_first_in(positions::SunkenBlockRoomRegion, sunken_block_part<POS>()))
        sunken_hall::show_blocks();
}

template <TilePos POS>
    requires(sunken_block_part<POS>().origin == POS)
void sunken_blocks(Dialog<POS>) {
    if(!game.get_flag(FLAG_SUNKEN_BLOCKS_SOLVED) &&
       player_foot_first_in(positions::SunkenBlockRoomRegion, sunken_block_part<POS>()))
        sunken_hall::push_piece(0, sunken_hall::BLOCK_COUNT);
}

template <TilePos POS>
    requires(sunken_slider_part<POS>().origin == POS)
void sunken_sliders(Gameplay<POS>) {
    if(frame_simulating && sunken_hall::pushing() &&
       player_foot_first_in(positions::SunkenSliderRoomRegion, sunken_slider_part<POS>()))
        sunken_hall::advance_push();
}

template <TilePos POS>
    requires(sunken_slider_part<POS>().origin == POS)
void sunken_sliders(Tiles<POS>) {
    if(overlay_in_view(sunken_hall::RAILS) &&
       overlay_first_in(positions::SunkenSliderRoomRegion, sunken_slider_part<POS>()))
        sunken_hall::show_sliders();
}

template <TilePos POS>
    requires(sunken_slider_part<POS>().origin == POS)
void sunken_sliders(Dialog<POS>) {
    if(player_foot_first_in(positions::SunkenSliderRoomRegion, sunken_slider_part<POS>()))
        sunken_hall::push_piece(sunken_hall::BLOCK_COUNT, sunken_hall::PIECE_COUNT);
}

template <TilePos POS>
    requires(chunk_part(sunken_hall::BEAM, POS).origin == POS)
void sunken_beam(Tiles<POS>) {
    // The beam shows on the floor, and on the walls only where it strikes them. A view of the walls
    // alone, as from the spiders' chamber below, leaves it out.
    if(overlay_in_view(positions::SunkenLightFloorRegion) &&
       overlay_first_in(sunken_hall::BEAM, chunk_part(sunken_hall::BEAM, POS)))
        sunken_hall::show_beam();
}

// A turning mirror's number, which is its transient bit.
template <TilePos POS> consteval uint8_t sunken_mirror_number() {
    uint8_t number = 0;
    while(number < sunken_hall::MIRROR_COUNT && sunken_hall::TURNING[number].pos != POS)
        ++number;
    return number;
}

// Facing a turning mirror and pressing A turns it, until the chamber is solved.
template <TilePos POS> void sunken_mirror(Gameplay<POS>) {
    constexpr uint8_t mirror = sunken_mirror_number<POS>();
    static_assert(mirror < sunken_hall::MIRROR_COUNT, "sunken_mirror belongs on a turning mirror");
    if(!game.get_flag(FLAG_SUNKEN_LIGHT_SOLVED) && player_just_interacted<POS>())
        sunken_hall::turn_mirror(mirror);
}

// A plate toggles when it is stepped on, until the cell is open. Each chunk's part of the board
// asks once whether the traveler walks on it: nine plates that each asked for themselves would cost
// a walk beside the board too much of its frame.
template <TilePos POS>
    requires(chunk_part(positions::SunkenPlatesRegion, POS).origin == POS)
void sunken_plate(Gameplay<POS>) {
    constexpr TileRegion part = chunk_part(positions::SunkenPlatesRegion, POS);
    if(game.player.walking &&
       (uint16_t)(game.player.x + FOOT_CENTER_X - part.origin.x * TILE) < part.width * TILE &&
       (uint16_t)(game.player.y + FOOT_CENTER_Y - part.origin.y * TILE) < part.height * TILE)
        sunken_hall::walk_plates();
}

// The board lies within one chunk, so its first cell's handler draws all of it.
template <TilePos POS>
    requires(POS == positions::SunkenPlatesRegion.origin)
void sunken_plate(Tiles<POS>) {
    constexpr TileRegion board = positions::SunkenPlatesRegion;
    static_assert(board.width == sunken_hall::PLATE_SIDE &&
                      board.height == sunken_hall::PLATE_SIDE &&
                      chunk_part(board, POS).width == board.width &&
                      chunk_part(board, POS).height == board.height,
                  "sunken_plate belongs on a 3x3 board within one chunk");
    sunken_hall::show_plates();
}

// With the cell open, Jory comes out. The chest has dialog handlers in the same chunk.
template <TilePos POS>
    requires(POS == positions::SunkenPlatesRegion.origin)
void sunken_plate(Dialog<POS>) {
    if(jory_to_thank())
        story_jory_freed();
}

} // namespace handler_impl

static_assert(SUNKEN_SPIDER_WEST_SPAWN + 1 == SUNKEN_SPIDER_EAST_SPAWN);

#endif
