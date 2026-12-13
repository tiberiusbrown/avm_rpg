#include "logic/crystal_cave.h"

#include "chunk.h"
#include "hazard.h"
#include "logic/shockwave.h"
#include "overlay.h"
#include "sfx.h"
#include "tile_ids.h"

namespace {

constexpr TileRegion FLOOR = SHOCKWAVE_FLOOR;
using GrottoShockwave = Shockwave<FLOOR, WAVE_RADIUS, PULSE_CRYSTALS, SHOCKWAVE_ROCKS>;

constexpr auto PROGMEM WAVES = GrottoShockwave::make_waves();
constexpr auto PROGMEM OMENS = GrottoShockwave::make_omens(WAVES);
constexpr auto PROGMEM REACH = GrottoShockwave::make_reach(WAVES);

// Finds the wave that is abroad, if any.
bool wave_abroad(uint8_t& crystal, uint8_t& ring) {
    for(uint8_t c = 0; c < PULSE_CRYSTAL_COUNT; ++c) {
        ring = wave_ring(crystal_cave_clock(game.ticks, PULSE_DELAYS[c]));
        if(ring) {
            crystal = c;
            return true;
        }
    }
    return false;
}

// Whether `test` holds for a tile under the traveler's foot box.
template <typename Test> bool under_foot(Test test) {
    uint8_t const left = (uint8_t)((game.player.x + FOOT_LEFT) >> TILE_SHIFT),
                  right = (uint8_t)((game.player.x + FOOT_RIGHT) >> TILE_SHIFT),
                  top = (uint8_t)((game.player.y + FOOT_TOP) >> TILE_SHIFT),
                  bottom = (uint8_t)((game.player.y + FOOT_BOTTOM) >> TILE_SHIFT);
    for(uint8_t y = top; y <= bottom; ++y)
        for(uint8_t x = left; x <= right; ++x)
            if(test(TilePos{game.area, x, y}))
                return true;
    return false;
}

// Whether the clock of an obstacle comes to `mark` on this tick, as its sound there starts.
bool cue(uint8_t delay, uint8_t mark) {
    return obstacle_clock_reaches(game.ticks, CRYSTAL_CAVE_RATE, delay, mark);
}

} // namespace

uint8_t shockwave_frame(uint8_t crystal, uint8_t ring, TilePos tile) {
    return GrottoShockwave::frame_at(WAVES, crystal, ring, tile);
}

bool shockwave_reaches(TilePos tile) {
    return GrottoShockwave::reaches(REACH, tile);
}

// Out of line, as the other steps below: the handlers of several tiles and chunks share each.
RPG_NOINLINE void crystal_cave_judge_spikes(uint8_t field, TileRegion part) {
    judge_spikes<CRYSTAL_CAVE_RATE>(SPIKE_DELAYS[field], part);
}

RPG_NOINLINE void crystal_cave_show_spikes(uint8_t field, TileRegion part) {
    SPIKE_STATE const state = spike_state(crystal_cave_clock(game.ticks, SPIKE_DELAYS[field]));
    // The map shows the spikes at rest in their holes.
    if(state == SPIKE_RESTING)
        return;
    uint8_t const tile = state == SPIKE_RAISED ? CAVE_TILE_SPIKES_UP : CAVE_TILE_SPIKES_WARNING;
    for(uint8_t y = 0; y < part.height; ++y)
        for(uint8_t x = 0; x < part.width; ++x)
            set_tile({part.origin.area, (uint8_t)(part.origin.x + x), (uint8_t)(part.origin.y + y)},
                     tile);
}

RPG_NOINLINE void crystal_cave_judge_shockwave() {
    uint8_t crystal, ring;
    if(wave_abroad(crystal, ring) && under_foot([&](TilePos tile) {
           return shockwave_frame(crystal, ring, tile) != OVERLAY_EMPTY;
       }))
        player_defeat();
}

RPG_NOINLINE void crystal_cave_show_shockwave() {
    uint8_t crystal, ring;
    if(wave_abroad(crystal, ring)) {
        overlay_copy(FLOOR, WAVES.frames[crystal][ring - 1], FLOOR.width);
        return;
    }
    for(crystal = 0; crystal < PULSE_CRYSTAL_COUNT; ++crystal)
        if(pulse_charging(crystal_cave_clock(game.ticks, PULSE_DELAYS[crystal])))
            overlay_copy(FLOOR, OMENS.frames[crystal], FLOOR.width);
}

RPG_NOINLINE void crystal_cave_sound_pulse(uint8_t crystal, TilePos at) {
    uint8_t const delay = PULSE_DELAYS[crystal];
    // The charge is heard to gather, and then the wave to burst out. Both carry as far as the
    // wave does, and a little farther.
    bool const bursts = cue(delay, 0);
    if((bursts || cue(delay, 256 - PULSE_CHARGE_TICKS)) &&
       hazard_in_earshot(at, WAVE_RADIUS + 2, WAVE_RADIUS))
        sfx_play(bursts ? SFX_CRYSTAL_PULSE : SFX_CRYSTAL_CHARGE);
}

RPG_NOINLINE void crystal_cave_judge_stone(uint8_t stone) {
    uint8_t const delay = stone_delay(stone);
    if(!stone_holds(stone_state(crystal_cave_clock(game.ticks, delay))))
        player_defeat();
    else if(cue(delay, STONE_STANDING_TICKS - STONE_CRACKING_TICKS))
        sfx_play(SFX_STONE_CRACK);
}

RPG_NOINLINE uint8_t crystal_cave_stone_tile(uint8_t stone) {
    switch(stone_state(crystal_cave_clock(game.ticks, stone_delay(stone)))) {
        case STONE_WHOLE:
            return CAVE_TILE_STONE_PHASING;
        case STONE_CRACKING:
            return CAVE_TILE_STONE_CRACKING;
        case STONE_FORMING:
            return CAVE_TILE_STONE_FORMING;
        default:
            return 0;
    }
}
