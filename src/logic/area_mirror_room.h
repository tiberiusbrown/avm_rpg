#ifndef LOGIC_AREA_MIRROR_ROOM_H
#define LOGIC_AREA_MIRROR_ROOM_H

#include "area_ids.h"
#include "dialog.h"
#include "mechanisms.h"
#include "mirror_room.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "overlay.h"
#include "tile_ids.h"

// The mirror room, behind the glass of the abandoned house (quests/hungry_mirror.h). A pale girl
// waves from the far wall, between the two crystals that must burn at once. The puzzle is in
// mirror_room.h. The room has no saving, like every puzzle dungeon, and a way out in its south wall
// that leads to the house.

#ifndef RPG_NPC_POLICY_HEADER
// The girl waits until the light has reached the crystals, and her scene follows in the house.
inline bool mirror_girl_waits() {
    return !game.get_flag(FLAG_MIRROR_SOLVED);
}

template <>
struct NpcPolicy<NPC_MIRRA>
    : AtOneOf<NO_LOCATION, When<positions::MirrorRoomGirl, mirror_girl_waits>> {};
#endif

// Mirra is out of the traveler's reach, between the crystals: she only stands and watches.
template <> struct NpcContent<NPC_MIRRA> {
    static constexpr auto name = F("Mirra");
    static constexpr NpcDefinition PROGMEM definition{NPC_STAND, WEST, 1, 0,  0,    0,
                                                      0,         4,    0, 10, true, NPC_BODY_FIXED};

    static void talk() {}
};

namespace handler_impl {

template <> inline constexpr TilePos AREA_EXIT<AREA_MIRROR_ROOM> = positions::MirrorRoomExit;

// The glass of the abandoned house is the way in, and this doorway the way out.
template <> struct AreaPassages<AREA_MIRROR_ROOM> {
    static constexpr Passage TABLE[] = {
        {positions::AbandonedHouseMirror, positions::MirrorRoomExit, -1},
    };
};

template <> struct AreaMessages<AREA_MIRROR_ROOM> {
    static constexpr Message TABLE[] = {
        {positions::MirrorRoomPlaque, dialog::signs::mirror_room_plaque()},
        {positions::MirrorRoomSplitter, dialog::signs::sunken_splitter()},
        {positions::MirrorRoomFixedMirror, dialog::signs::laser_vault_fixed_mirror()},
    };
};

// The map puts this handler on the whole of the beam's region, and the first tile of each chunk's
// part of it runs. The one whose part holds the region's first tile in view draws the room.
template <TilePos POS>
    requires(chunk_part(mirror_room::BEAM, POS).origin == POS)
void mirror_room_beam(Tiles<POS>) {
    if(overlay_first_in(mirror_room::BEAM, chunk_part(mirror_room::BEAM, POS)))
        mirror_room::show_room();
}

// A turning mirror's number, which is its transient bit.
template <TilePos POS> consteval uint8_t mirror_room_mirror_number() {
    uint8_t number = 0;
    while(number < mirror_room::MIRROR_COUNT && mirror_room::TURNING[number].pos != POS)
        ++number;
    return number;
}

// Facing a turning mirror and pressing A turns it, until the room is solved.
template <TilePos POS> void mirror_room_mirror(Gameplay<POS>) {
    constexpr uint8_t mirror = mirror_room_mirror_number<POS>();
    static_assert(mirror < mirror_room::MIRROR_COUNT,
                  "mirror_room_mirror belongs on a turning mirror");
    if(!game.get_flag(FLAG_MIRROR_SOLVED) && player_just_interacted<POS>())
        mirror_room::turn_mirror(mirror);
}

template <TilePos POS> consteval uint8_t mirror_room_plate_number() {
    uint8_t number = 0;
    while(number < mirror_room::PLATE_COUNT && mirror_room::PLATES[number] != POS)
        ++number;
    return number;
}

// A step onto a plate toggles it, until the room is solved.
template <TilePos POS> void mirror_room_plate(Gameplay<POS>) {
    constexpr uint8_t plate = mirror_room_plate_number<POS>();
    static_assert(plate < mirror_room::PLATE_COUNT, "mirror_room_plate belongs on a plate");
    if(!game.get_flag(FLAG_MIRROR_SOLVED) && player_is_walking_onto<POS>())
        mirror_room::step_plate(plate);
}

} // namespace handler_impl

#endif
