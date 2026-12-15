#ifndef LOGIC_MIRROR_ROOM_H
#define LOGIC_MIRROR_ROOM_H

#include "map_positions.h"
#include "rpg.h"

// The puzzle of the mirror room (area_mirror_room.h), behind the glass of the abandoned house. A
// beam from the west must light both crystals at once, one on each side of the girl. Four things
// combine:
//
//   * Five mirrors turn from one slant to the other when the traveler faces them and presses A, as
//     in the laser vault. A sixth is fixed.
//   * A pane of smoked glass at the beam's start splits it: the light passes on, and a second beam
//     leaves the pane to the south.
//   * Three plates in the floor each toggle when stepped onto, and each toggle is undone by
//     another step.
//   * Four blocks stand in the light's way, and also in the traveler's. Each is raised or lowered
//     by the plates it answers to: it lowers when an even or odd number of them (as its rule says)
//     is down, so a plate may move several blocks, and a block may answer to several plates.
//
// The state is one byte of game.transient_bits: bit i is mirror i turned from rest, and bits 5-7
// are the plates. A visit starts afresh until the beam reaches both crystals, which sets
// FLAG_MIRROR_SOLVED: the room then holds the solving arrangement for good. Nothing can trap the
// traveler, because every toggle is undone by another and the content test proves that the floor
// stays connected in all 256 states.
//
// The beam of every state is worked out at compile time from the map's markers, and each tile pass
// draws the one that the room is in, so the beam is never stored.

namespace mirror_room {

inline constexpr uint8_t MIRROR_COUNT = 5, PLATE_COUNT = 3, PILLAR_COUNT = 4;
inline constexpr uint8_t PLATE_BIT = MIRROR_COUNT;
static_assert(PLATE_BIT + PLATE_COUNT == 8, "the room's state is one byte of transient bits");

struct TurningMirror {
    TilePos pos;
    bool backslash; // How it rests.
};

// The turning mirrors in the order of their bits. These tables are read at compile time, by the
// handlers and the beams, and by the code that draws the room, which a template unrolls over them.
// None of them is read by index at run time, so none takes room in memory.
inline constexpr TurningMirror TURNING[MIRROR_COUNT] = {
    {positions::MirrorRoomMirrorA, true},  {positions::MirrorRoomMirrorB, true},
    {positions::MirrorRoomMirrorC, false}, {positions::MirrorRoomMirrorD, true},
    {positions::MirrorRoomMirrorE, false},
};

inline constexpr TilePos PLATES[PLATE_COUNT] = {
    positions::MirrorRoomPlateA, positions::MirrorRoomPlateB, positions::MirrorRoomPlateC};

// A block is lowered, walkable and out of the light's way, when the parity of the plates down among
// those of `mask` is `lowered_when`, and raised otherwise.
struct Pillar {
    TilePos pos;
    uint8_t mask;
    uint8_t lowered_when;
};

inline constexpr Pillar PILLARS[PILLAR_COUNT] = {
    {positions::MirrorRoomPillarA, 0b100, 1},
    {positions::MirrorRoomPillarB, 0b110, 0},
    {positions::MirrorRoomPillarC, 0b111, 1},
    {positions::MirrorRoomPillarD, 0b011, 0},
};

// The tiles that the beam can show on: the room with the walls that it strikes.
inline constexpr TileRegion BEAM = positions::MirrorRoomBeamRegion;

// The arrangement now. A solved room holds the one that solved it.
uint8_t state();
// Tile pass: draws the blocks and plates as they stand, and then what is in view of the beam.
void show_room();
// Gameplay stage: turns a mirror of the unsolved room, and solves it when both crystals burn.
void turn_mirror(uint8_t mirror);
// Gameplay stage: a step onto a plate of the unsolved room toggles it.
void step_plate(uint8_t plate);

} // namespace mirror_room

#endif
