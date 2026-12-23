#pragma once
#include "area_ids.h"
#include "music_ids.h"
#include "rpg.h"
#include "world_assets.h"

// Music is a matter of place. Every chunk of every map belongs to one zone, and each zone names the
// songs heard in it: one song loops, and several take turns. The platform keeps one byte per chunk,
// so that finding the player's zone costs the same however many zones and regions there are.
//
// To give a place its own music:
//   1. Add its score to assets/music/.
//   2. Add a zone below and name its songs in ZONE_SONGS.
//   3. For a whole area, return the zone from area_zone. For part of a map, give a spare tile of
//      assets/tilesets/music_zones.tsx the zone's name, without ZONE_, and paint the place with it
//      on the map's Music layer in Tiled, in any shape.
enum MUSIC_ZONE : uint8_t {
    ZONE_NONE, // A song asked for by name plays, wherever the player is.
    ZONE_WILDS,
    ZONE_VILLAGE,
    ZONE_CAVE,
    ZONE_DREAD,
    ZONE_ABBEY,
    ZONE_STONEHAVEN,
    ZONE_COUNT,
};

#include "music_paint.h" // PAINTED_CHUNKS, from the maps' Music layers.

// A set of songs, one bit for each track.
using SongSet = uint16_t;
static_assert(MUSIC_COUNT < 16, "widen SongSet");

constexpr SongSet song_bit(MUSIC_TRACK track) {
    return (SongSet)(1u << track);
}

inline constexpr SongSet ZONE_SONGS[ZONE_COUNT] PROGMEM = {
    0,
    // ZONE_WILDS
    song_bit(MUSIC_PEACEFUL) | song_bit(MUSIC_PEACEFUL2),
    // ZONE_VILLAGE
    song_bit(MUSIC_PEACEFUL3),
    // ZONE_CAVE
    song_bit(MUSIC_CAVE),
    // ZONE_DREAD
    song_bit(MUSIC_CREEPY),
    // ZONE_ABBEY
    song_bit(MUSIC_ABBEY),
    // ZONE_STONEHAVEN
    song_bit(MUSIC_STONEHAVEN),
};

// The songs of battle. Each battle chooses one and keeps it to the end.
inline constexpr SongSet BATTLE_SONGS = song_bit(MUSIC_BATTLE) | song_bit(MUSIC_BATTLE2);

// The zone of an area, wherever its map's Music layer paints nothing.
constexpr MUSIC_ZONE area_zone(uint8_t area) {
    switch(area) {
        case AREA_VILLAGE_INTERIORS:
        case AREA_BARN:
            return ZONE_VILLAGE;
        case AREA_ABBEY_INTERIORS:
            return ZONE_ABBEY;
        case AREA_STONEHAVEN_INTERIORS:
        case AREA_STONEHAVEN_FORTRESS:
        case AREA_ARCHIVE_VAULT:
            return ZONE_STONEHAVEN;
        case AREA_VENLOR:
        case AREA_RITUAL:
            return ZONE_DREAD;
        case AREA_VILLAGE_CAVES:
        case AREA_HOLLOW_MOUNTAIN:
        case AREA_SEAL_CHAMBER:
        case AREA_UNDERCROFT:
        case AREA_MALREC_CELLAR:
        case AREA_LASER_VAULT:
        case AREA_MIRROR_ROOM:
        case AREA_HALL_OF_CABINETS:
        case AREA_OLD_FOLD:
        case AREA_TARN_CAVE:
        case AREA_TOR_CAVE:
        case AREA_CRAG_CAVE:
        case AREA_STRAND_CAVE:
        case AREA_MILL_CELLAR:
        case AREA_LAKE_STORE:
        case AREA_QUARRY_STORE:
        case AREA_GRANARY_VAULT:
        case AREA_INSCRIPTION_SHRINE:
        case AREA_CRYSTAL_CAVE:
        case AREA_RUNIC_CAVE:
        case AREA_BARN_CELLAR:
        case AREA_SOUTHERN_MINE:
            return ZONE_CAVE;
        default:
            return ZONE_WILDS;
    }
}

// The areas are numbered from 1 in the order of STATIC_AREAS.
inline constexpr uint8_t ZONE_AREAS = sizeof(STATIC_AREAS) / sizeof(STATIC_AREAS[0]);

inline constexpr uint16_t ZONE_CHUNKS = [] {
    uint16_t chunks = 0;
    for(StaticArea const& area : STATIC_AREAS)
        chunks = (uint16_t)(chunks + area.columns * area.rows);
    return chunks;
}();

// The zone of every chunk: the chunks of each area in rows, after those of the areas before it.
struct ZoneMap {
    uint16_t first[ZONE_AREAS];
    MUSIC_ZONE zones[ZONE_CHUNKS];
};

constexpr ZoneMap make_zone_map() {
    ZoneMap map{};
    uint16_t chunk = 0;
    for(uint8_t a = 0; a < ZONE_AREAS; ++a) {
        map.first[a] = chunk;
        for(uint16_t i = 0; i < STATIC_AREAS[a].columns * STATIC_AREAS[a].rows; ++i)
            map.zones[chunk++] = area_zone(STATIC_AREAS[a].id);
    }
    for(PaintedChunk const& painted : PAINTED_CHUNKS)
        if(painted.area) {
            uint8_t const a = painted.area - 1;
            map.zones[map.first[a] + painted.row * STATIC_AREAS[a].columns + painted.column] =
                painted.zone;
        }
    return map;
}

// What the look-up of the player's chunk relies on.
static_assert(
    [] {
        for(uint8_t a = 0; a < ZONE_AREAS; ++a)
            if(STATIC_AREAS[a].id != a + 1 ||
               STATIC_AREAS[a].columns != (STATIC_AREAS[a].width + CHUNK_WIDTH - 1) / CHUNK_WIDTH)
                return false;
        return true;
    }(),
    "areas are numbered from 1 in table order, with their chunk columns from their widths");

// The next song of a set, chosen by a random number: any song in it but `last`, unless that is
// the only one.
constexpr MUSIC_TRACK song_after(SongSet songs, MUSIC_TRACK last, uint8_t random) {
    SongSet choices = (SongSet)(songs & ~song_bit(last));
    if(!choices)
        choices = songs;

    uint8_t count = 0;
    for(SongSet rest = choices; rest; rest &= (SongSet)(rest - 1))
        ++count;

    uint8_t skip = (uint8_t)(random % count);
    uint8_t track = 0;
    while(!(choices & song_bit((MUSIC_TRACK)track)) || skip--)
        ++track;
    return (MUSIC_TRACK)track;
}
