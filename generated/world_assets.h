/* Generated from TMX/TSX; do not edit. */

#pragma once
#include "rpg.h"
#include "tile_ids.h"
extern uint16_t const PROGMEM TILE_COLLISION[];
extern uint8_t const PROGMEM TILE_PORTALS[];
extern uint8_t const PROGMEM TILE_COMPANION_BLOCKED[];
// One AMBIENT_CLASS per tile, in 256-entry blocks like TILE_COLLISION.
extern uint8_t const PROGMEM TILE_AMBIENT[];
// One-based offset into the wind variants, or zero for an ordinary tile.
extern uint8_t const PROGMEM TILE_WIND_VARIANT[];
inline constexpr uint8_t OUTDOOR_CHUNK_COLUMNS = 16;
inline constexpr uint8_t OUTDOOR_CHUNK_ROWS = 32;
extern uint8_t const PROGMEM OUTDOOR_TILES[];
extern Area const PROGMEM OUTDOOR_AREA;
inline constexpr uint8_t VILLAGE_INTERIORS_WIDTH = 150;
inline constexpr uint8_t VILLAGE_INTERIORS_HEIGHT = 11;
inline constexpr uint8_t VILLAGE_INTERIORS_CHUNK_COLUMNS = 19;
inline constexpr uint8_t VILLAGE_INTERIORS_CHUNK_ROWS = 3;
extern uint8_t const PROGMEM VILLAGE_INTERIORS_TILES[];
extern Area const PROGMEM VILLAGE_INTERIORS_AREA;
inline constexpr uint8_t RITUAL_WIDTH = 30;
inline constexpr uint8_t RITUAL_HEIGHT = 14;
inline constexpr uint8_t RITUAL_CHUNK_COLUMNS = 4;
inline constexpr uint8_t RITUAL_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM RITUAL_TILES[];
extern Area const PROGMEM RITUAL_AREA;
inline constexpr uint8_t VILLAGE_CAVES_WIDTH = 10;
inline constexpr uint8_t VILLAGE_CAVES_HEIGHT = 9;
inline constexpr uint8_t VILLAGE_CAVES_CHUNK_COLUMNS = 2;
inline constexpr uint8_t VILLAGE_CAVES_CHUNK_ROWS = 3;
extern uint8_t const PROGMEM VILLAGE_CAVES_TILES[];
extern Area const PROGMEM VILLAGE_CAVES_AREA;
inline constexpr uint8_t LASER_VAULT_WIDTH = 19;
inline constexpr uint8_t LASER_VAULT_HEIGHT = 11;
inline constexpr uint8_t LASER_VAULT_CHUNK_COLUMNS = 3;
inline constexpr uint8_t LASER_VAULT_CHUNK_ROWS = 3;
extern uint8_t const PROGMEM LASER_VAULT_TILES[];
extern Area const PROGMEM LASER_VAULT_AREA;
inline constexpr uint8_t INSCRIPTION_SHRINE_WIDTH = 21;
inline constexpr uint8_t INSCRIPTION_SHRINE_HEIGHT = 14;
inline constexpr uint8_t INSCRIPTION_SHRINE_CHUNK_COLUMNS = 3;
inline constexpr uint8_t INSCRIPTION_SHRINE_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM INSCRIPTION_SHRINE_TILES[];
extern Area const PROGMEM INSCRIPTION_SHRINE_AREA;
inline constexpr uint8_t CRYSTAL_CAVE_WIDTH = 45;
inline constexpr uint8_t CRYSTAL_CAVE_HEIGHT = 27;
inline constexpr uint8_t CRYSTAL_CAVE_CHUNK_COLUMNS = 6;
inline constexpr uint8_t CRYSTAL_CAVE_CHUNK_ROWS = 7;
extern uint8_t const PROGMEM CRYSTAL_CAVE_TILES[];
extern Area const PROGMEM CRYSTAL_CAVE_AREA;
inline constexpr uint8_t WATCHTOWER_WIDTH = 10;
inline constexpr uint8_t WATCHTOWER_HEIGHT = 9;
inline constexpr uint8_t WATCHTOWER_CHUNK_COLUMNS = 2;
inline constexpr uint8_t WATCHTOWER_CHUNK_ROWS = 3;
extern uint8_t const PROGMEM WATCHTOWER_TILES[];
extern Area const PROGMEM WATCHTOWER_AREA;
inline constexpr uint8_t RUNIC_CAVE_WIDTH = 14;
inline constexpr uint8_t RUNIC_CAVE_HEIGHT = 15;
inline constexpr uint8_t RUNIC_CAVE_CHUNK_COLUMNS = 2;
inline constexpr uint8_t RUNIC_CAVE_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM RUNIC_CAVE_TILES[];
extern Area const PROGMEM RUNIC_CAVE_AREA;
inline constexpr uint8_t BARN_WIDTH = 22;
inline constexpr uint8_t BARN_HEIGHT = 13;
inline constexpr uint8_t BARN_CHUNK_COLUMNS = 3;
inline constexpr uint8_t BARN_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM BARN_TILES[];
extern Area const PROGMEM BARN_AREA;
inline constexpr uint8_t BARN_CELLAR_WIDTH = 27;
inline constexpr uint8_t BARN_CELLAR_HEIGHT = 19;
inline constexpr uint8_t BARN_CELLAR_CHUNK_COLUMNS = 4;
inline constexpr uint8_t BARN_CELLAR_CHUNK_ROWS = 5;
extern uint8_t const PROGMEM BARN_CELLAR_TILES[];
extern Area const PROGMEM BARN_CELLAR_AREA;
inline constexpr uint8_t SOUTHERN_MINE_WIDTH = 46;
inline constexpr uint8_t SOUTHERN_MINE_HEIGHT = 26;
inline constexpr uint8_t SOUTHERN_MINE_CHUNK_COLUMNS = 6;
inline constexpr uint8_t SOUTHERN_MINE_CHUNK_ROWS = 7;
extern uint8_t const PROGMEM SOUTHERN_MINE_TILES[];
extern Area const PROGMEM SOUTHERN_MINE_AREA;
inline constexpr uint8_t SUNKEN_HALL_WIDTH = 41;
inline constexpr uint8_t SUNKEN_HALL_HEIGHT = 29;
inline constexpr uint8_t SUNKEN_HALL_CHUNK_COLUMNS = 6;
inline constexpr uint8_t SUNKEN_HALL_CHUNK_ROWS = 8;
extern uint8_t const PROGMEM SUNKEN_HALL_TILES[];
extern Area const PROGMEM SUNKEN_HALL_AREA;
inline constexpr uint8_t ABBEY_INTERIORS_WIDTH = 115;
inline constexpr uint8_t ABBEY_INTERIORS_HEIGHT = 12;
inline constexpr uint8_t ABBEY_INTERIORS_CHUNK_COLUMNS = 15;
inline constexpr uint8_t ABBEY_INTERIORS_CHUNK_ROWS = 3;
extern uint8_t const PROGMEM ABBEY_INTERIORS_TILES[];
extern Area const PROGMEM ABBEY_INTERIORS_AREA;
inline constexpr uint8_t STONEHAVEN_INTERIORS_WIDTH = 240;
inline constexpr uint8_t STONEHAVEN_INTERIORS_HEIGHT = 16;
inline constexpr uint8_t STONEHAVEN_INTERIORS_CHUNK_COLUMNS = 30;
inline constexpr uint8_t STONEHAVEN_INTERIORS_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM STONEHAVEN_INTERIORS_TILES[];
extern Area const PROGMEM STONEHAVEN_INTERIORS_AREA;
inline constexpr uint8_t STONEHAVEN_FORTRESS_WIDTH = 30;
inline constexpr uint8_t STONEHAVEN_FORTRESS_HEIGHT = 13;
inline constexpr uint8_t STONEHAVEN_FORTRESS_CHUNK_COLUMNS = 4;
inline constexpr uint8_t STONEHAVEN_FORTRESS_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM STONEHAVEN_FORTRESS_TILES[];
extern Area const PROGMEM STONEHAVEN_FORTRESS_AREA;
inline constexpr uint8_t MALREC_CELLAR_WIDTH = 14;
inline constexpr uint8_t MALREC_CELLAR_HEIGHT = 15;
inline constexpr uint8_t MALREC_CELLAR_CHUNK_COLUMNS = 2;
inline constexpr uint8_t MALREC_CELLAR_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM MALREC_CELLAR_TILES[];
extern Area const PROGMEM MALREC_CELLAR_AREA;
inline constexpr uint8_t ARCHIVE_VAULT_WIDTH = 9;
inline constexpr uint8_t ARCHIVE_VAULT_HEIGHT = 6;
inline constexpr uint8_t ARCHIVE_VAULT_CHUNK_COLUMNS = 2;
inline constexpr uint8_t ARCHIVE_VAULT_CHUNK_ROWS = 2;
extern uint8_t const PROGMEM ARCHIVE_VAULT_TILES[];
extern Area const PROGMEM ARCHIVE_VAULT_AREA;
inline constexpr uint8_t UNDERCROFT_WIDTH = 11;
inline constexpr uint8_t UNDERCROFT_HEIGHT = 26;
inline constexpr uint8_t UNDERCROFT_CHUNK_COLUMNS = 2;
inline constexpr uint8_t UNDERCROFT_CHUNK_ROWS = 7;
extern uint8_t const PROGMEM UNDERCROFT_TILES[];
extern Area const PROGMEM UNDERCROFT_AREA;
inline constexpr uint8_t HOLLOW_MOUNTAIN_WIDTH = 24;
inline constexpr uint8_t HOLLOW_MOUNTAIN_HEIGHT = 20;
inline constexpr uint8_t HOLLOW_MOUNTAIN_CHUNK_COLUMNS = 3;
inline constexpr uint8_t HOLLOW_MOUNTAIN_CHUNK_ROWS = 5;
extern uint8_t const PROGMEM HOLLOW_MOUNTAIN_TILES[];
extern Area const PROGMEM HOLLOW_MOUNTAIN_AREA;
inline constexpr uint8_t SEAL_CHAMBER_WIDTH = 11;
inline constexpr uint8_t SEAL_CHAMBER_HEIGHT = 10;
inline constexpr uint8_t SEAL_CHAMBER_CHUNK_COLUMNS = 2;
inline constexpr uint8_t SEAL_CHAMBER_CHUNK_ROWS = 3;
extern uint8_t const PROGMEM SEAL_CHAMBER_TILES[];
extern Area const PROGMEM SEAL_CHAMBER_AREA;
inline constexpr uint8_t VENLOR_WIDTH = 15;
inline constexpr uint8_t VENLOR_HEIGHT = 31;
inline constexpr uint8_t VENLOR_CHUNK_COLUMNS = 2;
inline constexpr uint8_t VENLOR_CHUNK_ROWS = 8;
extern uint8_t const PROGMEM VENLOR_TILES[];
extern Area const PROGMEM VENLOR_AREA;
inline constexpr uint8_t MIRROR_ROOM_WIDTH = 16;
inline constexpr uint8_t MIRROR_ROOM_HEIGHT = 12;
inline constexpr uint8_t MIRROR_ROOM_CHUNK_COLUMNS = 2;
inline constexpr uint8_t MIRROR_ROOM_CHUNK_ROWS = 3;
extern uint8_t const PROGMEM MIRROR_ROOM_TILES[];
extern Area const PROGMEM MIRROR_ROOM_AREA;
inline constexpr uint8_t HALL_OF_CABINETS_WIDTH = 33;
inline constexpr uint8_t HALL_OF_CABINETS_HEIGHT = 24;
inline constexpr uint8_t HALL_OF_CABINETS_CHUNK_COLUMNS = 5;
inline constexpr uint8_t HALL_OF_CABINETS_CHUNK_ROWS = 6;
extern uint8_t const PROGMEM HALL_OF_CABINETS_TILES[];
extern Area const PROGMEM HALL_OF_CABINETS_AREA;
inline constexpr uint8_t OLD_FOLD_WIDTH = 11;
inline constexpr uint8_t OLD_FOLD_HEIGHT = 19;
inline constexpr uint8_t OLD_FOLD_CHUNK_COLUMNS = 2;
inline constexpr uint8_t OLD_FOLD_CHUNK_ROWS = 5;
extern uint8_t const PROGMEM OLD_FOLD_TILES[];
extern Area const PROGMEM OLD_FOLD_AREA;
inline constexpr uint8_t TARN_CAVE_WIDTH = 15;
inline constexpr uint8_t TARN_CAVE_HEIGHT = 22;
inline constexpr uint8_t TARN_CAVE_CHUNK_COLUMNS = 2;
inline constexpr uint8_t TARN_CAVE_CHUNK_ROWS = 6;
extern uint8_t const PROGMEM TARN_CAVE_TILES[];
extern Area const PROGMEM TARN_CAVE_AREA;
inline constexpr uint8_t TOR_CAVE_WIDTH = 14;
inline constexpr uint8_t TOR_CAVE_HEIGHT = 20;
inline constexpr uint8_t TOR_CAVE_CHUNK_COLUMNS = 2;
inline constexpr uint8_t TOR_CAVE_CHUNK_ROWS = 5;
extern uint8_t const PROGMEM TOR_CAVE_TILES[];
extern Area const PROGMEM TOR_CAVE_AREA;
inline constexpr uint8_t CRAG_CAVE_WIDTH = 15;
inline constexpr uint8_t CRAG_CAVE_HEIGHT = 20;
inline constexpr uint8_t CRAG_CAVE_CHUNK_COLUMNS = 2;
inline constexpr uint8_t CRAG_CAVE_CHUNK_ROWS = 5;
extern uint8_t const PROGMEM CRAG_CAVE_TILES[];
extern Area const PROGMEM CRAG_CAVE_AREA;
inline constexpr uint8_t STRAND_CAVE_WIDTH = 17;
inline constexpr uint8_t STRAND_CAVE_HEIGHT = 22;
inline constexpr uint8_t STRAND_CAVE_CHUNK_COLUMNS = 3;
inline constexpr uint8_t STRAND_CAVE_CHUNK_ROWS = 6;
extern uint8_t const PROGMEM STRAND_CAVE_TILES[];
extern Area const PROGMEM STRAND_CAVE_AREA;
inline constexpr uint8_t MILL_CELLAR_WIDTH = 11;
inline constexpr uint8_t MILL_CELLAR_HEIGHT = 19;
inline constexpr uint8_t MILL_CELLAR_CHUNK_COLUMNS = 2;
inline constexpr uint8_t MILL_CELLAR_CHUNK_ROWS = 5;
extern uint8_t const PROGMEM MILL_CELLAR_TILES[];
extern Area const PROGMEM MILL_CELLAR_AREA;
inline constexpr uint8_t LAKE_STORE_WIDTH = 11;
inline constexpr uint8_t LAKE_STORE_HEIGHT = 17;
inline constexpr uint8_t LAKE_STORE_CHUNK_COLUMNS = 2;
inline constexpr uint8_t LAKE_STORE_CHUNK_ROWS = 5;
extern uint8_t const PROGMEM LAKE_STORE_TILES[];
extern Area const PROGMEM LAKE_STORE_AREA;
inline constexpr uint8_t QUARRY_STORE_WIDTH = 11;
inline constexpr uint8_t QUARRY_STORE_HEIGHT = 16;
inline constexpr uint8_t QUARRY_STORE_CHUNK_COLUMNS = 2;
inline constexpr uint8_t QUARRY_STORE_CHUNK_ROWS = 4;
extern uint8_t const PROGMEM QUARRY_STORE_TILES[];
extern Area const PROGMEM QUARRY_STORE_AREA;
inline constexpr uint8_t GRANARY_VAULT_WIDTH = 20;
inline constexpr uint8_t GRANARY_VAULT_HEIGHT = 28;
inline constexpr uint8_t GRANARY_VAULT_CHUNK_COLUMNS = 3;
inline constexpr uint8_t GRANARY_VAULT_CHUNK_ROWS = 7;
extern uint8_t const PROGMEM GRANARY_VAULT_TILES[];
extern Area const PROGMEM GRANARY_VAULT_AREA;
inline constexpr uint8_t WORLD_MAP_SCALE = 2;
inline constexpr uint8_t WORLD_MAP_TILE_SIZE = 16;
struct StaticArea { uint8_t id, width, height, columns, rows; };
inline constexpr StaticArea STATIC_AREAS[] = {
    {1, 128, 128, 16, 32},
    {2, 150, 11, 19, 3},
    {3, 30, 14, 4, 4},
    {4, 10, 9, 2, 3},
    {5, 19, 11, 3, 3},
    {6, 21, 14, 3, 4},
    {7, 45, 27, 6, 7},
    {8, 10, 9, 2, 3},
    {9, 14, 15, 2, 4},
    {10, 22, 13, 3, 4},
    {11, 27, 19, 4, 5},
    {12, 46, 26, 6, 7},
    {13, 41, 29, 6, 8},
    {14, 115, 12, 15, 3},
    {15, 240, 16, 30, 4},
    {16, 30, 13, 4, 4},
    {17, 14, 15, 2, 4},
    {18, 9, 6, 2, 2},
    {19, 11, 26, 2, 7},
    {20, 24, 20, 3, 5},
    {21, 11, 10, 2, 3},
    {22, 15, 31, 2, 8},
    {23, 16, 12, 2, 3},
    {24, 33, 24, 5, 6},
    {25, 11, 19, 2, 5},
    {26, 15, 22, 2, 6},
    {27, 14, 20, 2, 5},
    {28, 15, 20, 2, 5},
    {29, 17, 22, 3, 6},
    {30, 11, 19, 2, 5},
    {31, 11, 17, 2, 5},
    {32, 11, 16, 2, 4},
    {33, 20, 28, 3, 7},
};
