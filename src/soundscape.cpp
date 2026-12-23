#include "soundscape.h"
#include "runtime_workspace.h"

// Out of line: the exploration loop calls it, and inlined it would grow that loop's frame, which
// every path through the game's deepest calls stands on.
RPG_NOINLINE SFX ambient_sound_now() {
    uint16_t ticks = game.ticks;
    // Only the grain ticks are judged, and the platform does not even call on the others.
    if(!sound_listening(ticks))
        return SFX_NONE;
    bool moment = sound_moment(ticks);

    uint8_t player_x = (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT);
    uint8_t player_y = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
    // Only a tileset with wind frames has gusts.
    if(tile_wind_base(cache.tileset) && wind_passes(ticks, player_x, player_y))
        return SFX_WIND;
    if(!moment)
        return SFX_NONE;

    uint16_t pick = sound_pick(ticks);
    if(!sound_rolls(pick))
        return SFX_NONE;

    for(uint8_t index = 0; index < SOUND_PROBES; ++index) {
        SoundProbe probe = sound_probe(pick, index);
        // An offset past the west or north edge wraps to beyond the opposite one, so one comparison
        // on each axis finds the tiles outside the map.
        static_assert(MAX_MAP_WIDTH + HEARING_REACH_X <= 256 &&
                      MAX_MAP_HEIGHT + HEARING_REACH_Y <= 256);
        uint8_t const x = (uint8_t)(player_x + probe.dx), y = (uint8_t)(player_y + probe.dy);
        if(x >= game.dimensions.width_tiles || y >= game.dimensions.height_tiles)
            continue;
        uint8_t const ambient_class = tile_ambient(cached_tile(x, y));
        if(ambient_class == AMBIENT_NONE)
            continue;
        uint16_t const taste = sound_taste(probe);
        SFX const sound =
            tile_sound(cache.tileset, ambient_class, (uint8_t)taste, (uint8_t)(taste >> 8));
        if(sound != SFX_NONE)
            return sound;
    }
    return SFX_NONE;
}
