#ifndef LOGIC_AREA_HALL_OF_CABINETS_H
#define LOGIC_AREA_HALL_OF_CABINETS_H

#include "area_ids.h"
#include "dialog.h"
#include "mechanisms.h"
#include "story.h"
#include "tile_ids.h"
#include "vanishing_act.h"

// The Hall of Cabinets, where Pettifer rehearsed, in the rocks at the river's last bend. Its door
// stands there from the start and wants the brass rose that the guard by the abbey bridge holds.
// From the entry the way leads through the first board (trade_board.h), past a creature among the
// old props, and through the second board to the room where Agnes is kept. A door at the back of that
// room is the way out once she has been found. No cabinet is ever a way for the traveler. The game saves nowhere in it, as in every puzzle
// dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_HALL_OF_CABINETS> {
    static constexpr Passage TABLE[] = {
        {positions::HallOfCabinetsEntrance, positions::HallOfCabinetsExit, -1},
    };
};

template <>
inline constexpr TilePos AREA_EXIT<AREA_HALL_OF_CABINETS> = positions::HallOfCabinetsExit;

// The plate at the end of each board opens the way on for good, and that board's gates with it.
template <> struct AreaMechanisms<AREA_HALL_OF_CABINETS> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_PLATE, one_cell(positions::HallPlateOne), FLAG_ROSE_HALL_ONE,
         DUNGEON_TILE_PRESSURE_PLATE_DOWN},
        {MECHANISM_GATE, one_cell(positions::HallDoorOne), FLAG_ROSE_HALL_ONE,
         DUNGEON_TILE_GATE_SIDE_OPEN},
        {MECHANISM_PLATE, one_cell(positions::HallPlateTwo), FLAG_ROSE_HALL_TWO,
         DUNGEON_TILE_PRESSURE_PLATE_DOWN},
        {MECHANISM_GATE, one_cell(positions::HallDoorTwo), FLAG_ROSE_HALL_TWO,
         DUNGEON_TILE_GATE_SIDE_OPEN},
    };
};

template <> struct AreaMessages<AREA_HALL_OF_CABINETS> {
    static constexpr Message TABLE[] = {
        {positions::HallNoteEntry, dialog::vanishing_act::hall_note_entry()},
        {positions::HallNoteWagon, dialog::vanishing_act::hall_note_wagon()},
        {positions::HallNoteTwo, dialog::vanishing_act::hall_note_two()},
    };
};

// The door in the rock. The brass rose is its handle.
template <TilePos POS> void rose_hall_door(Tiles<POS>) {
    if(game.get_flag(FLAG_ROSE_BRIDGE_CLEAR))
        set_tile<POS>(TILE_CLIFF_CAVE);
}

template <TilePos POS> void rose_hall_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_ROSE_BRIDGE_CLEAR))
        take_passage<POS>(Gameplay<POS>{});
}

template <TilePos POS> void rose_hall_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_ROSE_BRIDGE_CLEAR) && player_just_interacted<POS>())
        dialog_show(dialog::vanishing_act::hall_shut());
}

// The creature among the props keeps the way to the second board shut.
template <TilePos POS> void rose_portcullis(Tiles<POS>) {
    if(game.get_flag(FLAG_ROSE_HALL_CLEAR))
        set_tile<POS>(DUNGEON_TILE_ARCHWAY);
}

template <TilePos POS>
    requires(chunk_part(positions::HallAgnesRoomRegion, POS).origin == POS)
void rose_agnes_room(Dialog<POS>) {
    if(game.get_flag(FLAG_ROSE_HALL_TWO) && !game.get_flag(FLAG_ROSE_AGNES) && rose_scene_free() &&
       player_foot_overlaps(positions::HallAgnesRoomRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

// The scarecrow that Pettifer left in Agnes's place, which CUTSCENE_ROSE_AGNES shows arriving.
template <TilePos POS> void rose_hall_figure(Tiles<POS>) {
    if(game.get_flag(FLAG_ROSE_AGNES))
        set_tile<POS>(DUNGEON_TILE_TRADE_SCARECROW_A);
}

template <TilePos POS> void rose_way_out(Tiles<POS>) {
    if(game.get_flag(FLAG_ROSE_AGNES))
        set_tile<POS>(DUNGEON_TILE_DUNGEON_DOOR_OPEN);
}

template <TilePos POS> void rose_way_out(Gameplay<POS>) {
    if(game.get_flag(FLAG_ROSE_AGNES) && player_is_walking_onto<POS>()) {
        // The exit's cell takes its area from POS, so that the tables of passages are read once
        // every environment header has registered its own.
        constexpr TilePos EXIT{POS.area, positions::HallOfCabinetsExit.x,
                               positions::HallOfCabinetsExit.y};
        sfx_play(SFX_ARCANE_SURGE);
        teleport_player<passage_arrival<EXIT>()>(SOUTH);
    }
}

} // namespace handler_impl

#endif
