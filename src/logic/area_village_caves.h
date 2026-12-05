#ifndef LOGIC_AREA_VILLAGE_CAVES_H
#define LOGIC_AREA_VILLAGE_CAVES_H

#include "area_ids.h"
#include "area_village.h" // The Boulder content.
#include "container_rewards.h"
#include "dialog.h"
#include "lights_out_cave.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "tile_ids.h"

// The caves near the village. They share one map, one cave to a room, as the houses share the
// interiors map. This header owns that map's tables, which list every cave, and each cave's
// content.
//
// The lights-out cave lies under the northern clearing. A boulder in a niche hides its entrance.
// Inside, a floor of pressure plates (lights_out_cave.h) holds shut the gate to a small room with a
// chest.

#ifndef RPG_NPC_POLICY_HEADER
inline bool lights_out_cave_opened() {
    return game.get_flag(FLAG_LIGHTS_OUT_CAVE_OPENED);
}

// Once pushed off the hole, the boulder belongs at the back of the niche for good.
template <>
struct NpcPolicy<NPC_LIGHTS_OUT_CAVE_BOULDER>
    : AtOneOf<positions::LightsOutCaveEntrance,
              When<positions::LightsOutCaveBoulderAside, lights_out_cave_opened>> {};
#endif

// The boulder over the hole, whose rim shows around its base as a clue. The niche gives it one way
// to roll, and one push uncovers the hole.
template <>
struct NpcContent<NPC_LIGHTS_OUT_CAVE_BOULDER>
    : Boulder<NPC_LIGHTS_OUT_CAVE_BOULDER, NPC_STATIC_BOULDER> {};

namespace handler_impl {

// A cave pairs the inside end of its passage with the floor that it serves. Both are map markers.
// Quest guidance inside a cave points to that way out.
struct CaveLink {
    TilePos exit;
    TileRegion rooms;
};

inline constexpr CaveLink CAVE_LINKS[] = {
    {positions::LightsOutCaveLadder, positions::LightsOutCaveRoomsRegion},
};

template <> struct AreaPassages<AREA_VILLAGE_CAVES> {
    static constexpr Passage TABLE[] = {
        {positions::LightsOutCaveEntrance, positions::LightsOutCaveLadder, 1},
    };
};

template <> struct AreaMechanisms<AREA_VILLAGE_CAVES> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_GATE, one_cell(positions::LightsOutCaveGate), FLAG_LIGHTS_OUT_CAVE_SOLVED,
         CAVE_TILE_GATE_SIDE_OPEN},
        {MECHANISM_CHEST, one_cell(positions::LightsOutCaveChest), FLAG_LIGHTS_OUT_CAVE_LOOTED,
         CAVE_TILE_CHEST_OPEN},
    };
};

template <>
struct ChestReward<positions::LightsOutCaveChest>
    : ContainerReward<20, ItemReward{ITEM_LEATHER_JERKIN}> {
    static constexpr auto MESSAGE = dialog::chests::village_caves();
};

// The hole under the boulder, which the map paints and the boulder hides. It leads down once the
// boulder has been pushed off it.
template <TilePos POS> void lights_out_cave_entrance(Gameplay<POS>) {
    if(game.get_flag(FLAG_LIGHTS_OUT_CAVE_OPENED))
        take_passage<POS>(Gameplay<POS>{});
}

// The plate's number on the board that the map's LightsOutCavePlates rectangle covers.
template <TilePos POS> consteval uint8_t lights_out_plate_index() {
    constexpr TileRegion board = positions::LightsOutCavePlatesRegion;
    static_assert(board.width == LIGHTS_OUT_SIDE && board.height == LIGHTS_OUT_SIDE &&
                      board.contains(POS),
                  "lights_out_cave_plate belongs on the 3x3 board");
    return (uint8_t)((POS.y - board.origin.y) * LIGHTS_OUT_SIDE + (POS.x - board.origin.x));
}

// A solved board is locked: its plates stay down and take no more steps.
template <TilePos POS> void lights_out_cave_plate(Gameplay<POS>) {
    constexpr uint8_t plate = lights_out_plate_index<POS>();
    if(!game.get_flag(FLAG_LIGHTS_OUT_CAVE_SOLVED) && player_is_walking_onto<POS>())
        lights_out_cave_step_plate(plate, lights_out_toggles(plate));
}

template <TilePos POS> void lights_out_cave_plate(Tiles<POS>) {
    constexpr uint8_t plate = lights_out_plate_index<POS>();
    if(lights_out_plate_down(plate))
        set_tile<POS>(CAVE_TILE_PRESSURE_PLATE_DOWN);
}

} // namespace handler_impl

#endif
