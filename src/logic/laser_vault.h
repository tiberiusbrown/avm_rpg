#ifndef LOGIC_LASER_VAULT_H
#define LOGIC_LASER_VAULT_H

#include "map_positions.h"
#include "rpg.h"

// The light puzzle of the laser vault. A source casts a beam east across the room, mirrors turn it
// a quarter turn, and the puzzle is solved when it ends in the crystal receptor. A mirror stands
// "/" or "\". Four of them turn from one to the other and one is fixed. The map paints each turning
// mirror at rest, and turning mirror i stands the other way while bit i of game.transient_bits is
// set. Exactly one arrangement of the turning mirrors lights the receptor.
//
// A beam that reaches the receptor solves the vault for good, which FLAG_LASER_VAULT_SOLVED
// records: the mirrors hold the solving arrangement and take no more turns. Until then every visit
// starts with the mirrors at rest, and a turn is undone by another, so nothing can be lost.
//
// The room is larger than the view and spans several chunks. The beam of every arrangement is
// worked out at compile time from the map's markers, and each tile pass shows the part in view of
// the one that the mirrors make now, so the beam costs little and is never stored. The mirrors that
// are turned from rest and the lit receptor are drawn on the overlay with it, which edits no tiles;
// the map's tiles show the rest.

enum MIRROR_FACING : uint8_t { MIRROR_SLASH, MIRROR_BACKSLASH };

struct LaserMirror {
    TilePos pos;
    MIRROR_FACING rest;
};

// The turning mirrors, in the order of their transient bits, and the way each rests.
inline constexpr LaserMirror LASER_VAULT_TURNING[] = {
    {positions::LaserVaultMirrorA, MIRROR_SLASH},
    {positions::LaserVaultMirrorB, MIRROR_SLASH},
    {positions::LaserVaultMirrorC, MIRROR_SLASH},
    {positions::LaserVaultMirrorD, MIRROR_BACKSLASH},
};
inline constexpr uint8_t LASER_VAULT_TURNING_COUNT =
    sizeof(LASER_VAULT_TURNING) / sizeof(LASER_VAULT_TURNING[0]);
static_assert(LASER_VAULT_TURNING_COUNT <= 8 && 8 <= RPG_TRANSIENT_BITS,
              "the arrangement fits one byte of transient bits");

// The fixed mirrors, which stand "/".
inline constexpr TilePos LASER_VAULT_FIXED[] = {positions::LaserVaultFixedMirror};
// The objects on the floor that stop the beam.
inline constexpr TilePos LASER_VAULT_BLOCKERS[] = {positions::LaserVaultBrazierWest,
                                                   positions::LaserVaultBrazierEast};

// The tiles that the beam can show on, which are the puzzle room with its walls. The map puts the
// laser_vault_beam handler on this whole rectangle.
inline constexpr TileRegion LASER_VAULT_BEAM = positions::LaserVaultBeamRegion;

// The part of the beam's region that lies in the chunk of a tile.
constexpr TileRegion laser_vault_beam_part(TilePos pos) {
    constexpr TileRegion beam = LASER_VAULT_BEAM;
    uint8_t left = (uint8_t)(pos.x / CHUNK_WIDTH * CHUNK_WIDTH);
    uint8_t top = (uint8_t)(pos.y / CHUNK_HEIGHT * CHUNK_HEIGHT);
    uint8_t right = (uint8_t)(left + CHUNK_WIDTH), bottom = (uint8_t)(top + CHUNK_HEIGHT);
    if(left < beam.origin.x)
        left = beam.origin.x;
    if(top < beam.origin.y)
        top = beam.origin.y;
    if(right > beam.origin.x + beam.width)
        right = (uint8_t)(beam.origin.x + beam.width);
    if(bottom > beam.origin.y + beam.height)
        bottom = (uint8_t)(beam.origin.y + beam.height);
    return {{pos.area, left, top}, (uint8_t)(right - left), (uint8_t)(bottom - top)};
}

// Whether a tile is the first of its chunk's part of the region: the one tile of each part whose
// handler runs.
constexpr bool laser_vault_beam_anchor(TilePos pos) {
    return LASER_VAULT_BEAM.contains(pos) && laser_vault_beam_part(pos).origin == pos;
}

// The arrangement of the turning mirrors: bit i is set when mirror i stands the other way from its
// rest. A solved vault holds the arrangement that solved it.
uint8_t laser_vault_state();
// Shows what is in view of the beam, as the mirrors stand now.
void laser_vault_show_beam();
// Turns a mirror of the unsolved vault, and solves it when the beam then reaches the receptor.
void laser_vault_turn_mirror(uint8_t mirror);

inline constexpr LaserMirror CELLAR_TURNING[] = {
    {positions::MalrecCellarMirrorA, MIRROR_BACKSLASH},
    {positions::MalrecCellarMirrorB, MIRROR_BACKSLASH},
    {positions::MalrecCellarMirrorC, MIRROR_SLASH},
    {positions::MalrecCellarMirrorD, MIRROR_SLASH},
};
inline constexpr uint8_t CELLAR_MIRROR_COUNT = sizeof(CELLAR_TURNING) / sizeof(CELLAR_TURNING[0]);

void cellar_show_beam();
void cellar_turn_mirror(uint8_t mirror);

#endif
