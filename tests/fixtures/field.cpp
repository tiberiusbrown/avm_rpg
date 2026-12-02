// Installs the fixture maps before main (or before setup() on the guest), so engine tests never
// depend on the game's own maps.
#include "cast.h"
#include "field_tiles.h"
#include "tile_ids.h"
#include "world_assets.h"

namespace {

constexpr uint8_t FIELD_HEIGHT = 32, FIELD_CHUNK_ROWS = 8;
constexpr unsigned FIELD_WIDTH = sizeof(FIXTURE_FIELD_TILES) / FIELD_HEIGHT;
static_assert(FIELD_WIDTH <= OUTDOOR_WIDTH && FIELD_HEIGHT <= OUTDOOR_HEIGHT);
static_assert(FIELD_CHUNK_ROWS <= OUTDOOR_CHUNK_ROWS);

// Keep the fixture's authored coordinates and the generated outdoor chunk stride.
struct FixtureField {
    uint8_t tiles[OUTDOOR_WIDTH * FIELD_HEIGHT];
};

constexpr FixtureField PROGMEM FIELD = [] {
    FixtureField field{};
    for(uint8_t& tile : field.tiles)
        tile = TILE_GRASS_06;
    for(unsigned y = 0; y < FIELD_HEIGHT; ++y)
        for(unsigned x = 0; x < FIELD_WIDTH; ++x)
            field.tiles[y * OUTDOOR_WIDTH + x] = FIXTURE_FIELD_TILES[y * FIELD_WIDTH + x];
    return field;
}();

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
    FIELD.tiles,           {(sites::PLAYER_START.x) * TILE, (sites::PLAYER_START.y) * TILE}};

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
