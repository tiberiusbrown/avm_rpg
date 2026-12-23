/* Generated from TMX/TSX; do not edit. */

#pragma once
#include <stdint.h>
#include "tile_ids.h"
inline constexpr uint8_t AREA_OUTDOOR = 1;
inline constexpr uint8_t AREA_VILLAGE_INTERIORS = 2;
inline constexpr uint8_t AREA_RITUAL = 3;
inline constexpr uint8_t AREA_VILLAGE_CAVES = 4;
inline constexpr uint8_t AREA_LASER_VAULT = 5;
inline constexpr uint8_t AREA_INSCRIPTION_SHRINE = 6;
inline constexpr uint8_t AREA_CRYSTAL_CAVE = 7;
inline constexpr uint8_t AREA_WATCHTOWER = 8;
inline constexpr uint8_t AREA_RUNIC_CAVE = 9;
inline constexpr uint8_t AREA_BARN = 10;
inline constexpr uint8_t AREA_BARN_CELLAR = 11;
inline constexpr uint8_t AREA_SOUTHERN_MINE = 12;
inline constexpr uint8_t AREA_SUNKEN_HALL = 13;
inline constexpr uint8_t AREA_ABBEY_INTERIORS = 14;
inline constexpr uint8_t AREA_STONEHAVEN_INTERIORS = 15;
inline constexpr uint8_t AREA_STONEHAVEN_FORTRESS = 16;
inline constexpr uint8_t AREA_MALREC_CELLAR = 17;
inline constexpr uint8_t AREA_ARCHIVE_VAULT = 18;
inline constexpr uint8_t AREA_UNDERCROFT = 19;
inline constexpr uint8_t AREA_HOLLOW_MOUNTAIN = 20;
inline constexpr uint8_t AREA_SEAL_CHAMBER = 21;
inline constexpr uint8_t AREA_VENLOR = 22;
inline constexpr uint8_t AREA_MIRROR_ROOM = 23;
inline constexpr uint8_t AREA_HALL_OF_CABINETS = 24;
inline constexpr uint8_t AREA_OLD_FOLD = 25;
inline constexpr uint8_t AREA_TARN_CAVE = 26;
inline constexpr uint8_t AREA_TOR_CAVE = 27;
inline constexpr uint8_t AREA_CRAG_CAVE = 28;
inline constexpr uint8_t AREA_STRAND_CAVE = 29;
inline constexpr uint8_t AREA_MILL_CELLAR = 30;
inline constexpr uint8_t AREA_LAKE_STORE = 31;
inline constexpr uint8_t AREA_QUARRY_STORE = 32;
inline constexpr uint8_t AREA_GRANARY_VAULT = 33;
// Area IDs run from 1 to NUM_AREAS, with no gaps.
inline constexpr uint8_t NUM_AREAS = 33;
inline constexpr uint8_t TILESET_WORLD = 0;
inline constexpr uint8_t TILESET_CAVE = 1;
inline constexpr uint8_t TILESET_DUNGEON = 2;
inline constexpr uint8_t TILESET_HOUSE = 3;
inline constexpr uint8_t TILESET_COUNT = 4;
// Each area draws and collides with one tileset. Tile IDs are per tileset.
constexpr uint8_t area_tileset(uint8_t area) {
    switch(area) {
        case 2: return TILESET_HOUSE;
        case 3: return TILESET_DUNGEON;
        case 4: return TILESET_CAVE;
        case 5: return TILESET_DUNGEON;
        case 6: return TILESET_DUNGEON;
        case 7: return TILESET_CAVE;
        case 8: return TILESET_HOUSE;
        case 9: return TILESET_CAVE;
        case 10: return TILESET_HOUSE;
        case 11: return TILESET_DUNGEON;
        case 12: return TILESET_CAVE;
        case 13: return TILESET_DUNGEON;
        case 14: return TILESET_HOUSE;
        case 15: return TILESET_HOUSE;
        case 16: return TILESET_HOUSE;
        case 17: return TILESET_DUNGEON;
        case 18: return TILESET_HOUSE;
        case 19: return TILESET_DUNGEON;
        case 20: return TILESET_CAVE;
        case 21: return TILESET_DUNGEON;
        case 22: return TILESET_DUNGEON;
        case 23: return TILESET_DUNGEON;
        case 24: return TILESET_DUNGEON;
        case 25: return TILESET_DUNGEON;
        case 26: return TILESET_CAVE;
        case 27: return TILESET_CAVE;
        case 28: return TILESET_CAVE;
        case 29: return TILESET_CAVE;
        case 30: return TILESET_DUNGEON;
        case 31: return TILESET_DUNGEON;
        case 32: return TILESET_DUNGEON;
        case 33: return TILESET_DUNGEON;
        default: return TILESET_WORLD;
    }
}
// Every animated tile cycles through this many phases. Phase 0 is its atlas cell, and
// tileset_phase_sprites() returns a whole sprite sheet for each phase.
inline constexpr uint8_t TILE_PHASES = 4;
// Wind variants follow the atlas in every phase. Zero means no variants.
constexpr uint16_t tile_wind_base(uint8_t tileset) {
    switch(tileset) {
        case TILESET_WORLD: return TILE_SPRITE_COUNT;
        default: return 0;
    }
}
// What the ambient effects may do on a tile. Tiles of the first two classes have a
// wind frame.
enum AMBIENT_CLASS : uint8_t {
    AMBIENT_NONE,
    AMBIENT_GRASS,
    AMBIENT_FLOWERS,
    AMBIENT_WATER,
    AMBIENT_TREE,
    AMBIENT_FLOOR,
    AMBIENT_PERCH,
    AMBIENT_ROAD,
    AMBIENT_STEAM,
    AMBIENT_CAVE,
    AMBIENT_CRYPT,
    AMBIENT_DRIP,
    AMBIENT_POOL,
    AMBIENT_CRYSTAL,
    AMBIENT_EMBER,
};
// False for a tileset whose tiles all have the class AMBIENT_NONE.
constexpr bool tileset_has_ambient(uint8_t tileset) {
    return tileset == TILESET_WORLD || tileset == TILESET_CAVE || tileset == TILESET_DUNGEON || tileset == TILESET_HOUSE;
}
// True for a tileset with a map that leaves cells unpainted, which show black.
constexpr bool tileset_has_outside(uint8_t tileset) {
    return tileset == TILESET_CAVE || tileset == TILESET_DUNGEON || tileset == TILESET_HOUSE;
}
// True for an outdoor tileset, where birds fly overhead.
constexpr bool tileset_has_sky(uint8_t tileset) {
    return tileset == TILESET_WORLD;
}
inline constexpr uint8_t OUTDOOR_WIDTH = 128;
inline constexpr uint8_t OUTDOOR_HEIGHT = 128;
