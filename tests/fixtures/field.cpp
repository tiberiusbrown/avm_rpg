// Installs the fixture maps before main (or before setup() on the guest), so engine tests never
// depend on the game's own maps.
#include "cast.h"
#include "field_tiles.h"
#include "tile_ids.h"
#include "world_assets.h"

// The field is as wide as the outdoor map and no taller, so that its chunks are numbered the same
// way and fit the outdoor area's chunk tables.
static_assert(OUTDOOR_WIDTH == 64 && OUTDOOR_HEIGHT >= 32);

namespace {

constexpr uint8_t FIELD_HEIGHT = 32, FIELD_CHUNK_ROWS = 8;
static_assert(FIELD_CHUNK_ROWS <= OUTDOOR_CHUNK_ROWS);

struct OpenFloor {
    uint8_t tiles[VILLAGE_INTERIORS_WIDTH * VILLAGE_INTERIORS_HEIGHT];
};

constexpr OpenFloor open_floor() {
    OpenFloor floor{};
    for(uint8_t& tile : floor.tiles)
        tile = HOUSE_TILE_FLOOR_WOOD_A;
    return floor;
}

constexpr OpenFloor PROGMEM FLOOR = open_floor();

constexpr Area PROGMEM OUTDOOR{
    OUTDOOR_WIDTH,         FIELD_HEIGHT,
    OUTDOOR_CHUNK_COLUMNS, FIELD_CHUNK_ROWS,
    FIXTURE_FIELD_TILES,   {(sites::PLAYER_START.x) * TILE, (sites::PLAYER_START.y) * TILE}};

constexpr Area PROGMEM VILLAGE_INTERIORS{VILLAGE_INTERIORS_WIDTH,
                                         VILLAGE_INTERIORS_HEIGHT,
                                         VILLAGE_INTERIORS_CHUNK_COLUMNS,
                                         VILLAGE_INTERIORS_CHUNK_ROWS,
                                         FLOOR.tiles,
                                         {TILE, TILE}};

struct Install {
    Install() {
        world_area_override(AREA_OUTDOOR, &OUTDOOR);
        world_area_override(AREA_VILLAGE_INTERIORS, &VILLAGE_INTERIORS);
    }
};

Install install;

} // namespace
