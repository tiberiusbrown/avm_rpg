#include "logic/crystal_cave.h"

#include "chunk.h"
#include "hazard.h"
#include "overlay.h"
#include "sfx.h"
#include "tile_ids.h"

namespace {

constexpr TileRegion FLOOR = SHOCKWAVE_FLOOR;
constexpr uint16_t FLOOR_CELLS = FLOOR.width * FLOOR.height;

// Rock and crystals stop a wave.
constexpr bool wave_blocker(TilePos pos) {
    for(TileRegion rock : SHOCKWAVE_ROCKS)
        if(rock.contains(pos))
            return true;
    for(TilePos crystal : PULSE_CRYSTALS)
        if(crystal == pos)
            return true;
    return false;
}

// Whether the segment between the centers of two tiles passes through the inside of a third
// tile's square. A segment that only grazes a corner passes by.
constexpr bool crosses(TilePos from, TilePos to, TilePos square) {
    int const run[2] = {to.x - from.x, to.y - from.y};
    int const at[2] = {square.x - from.x, square.y - from.y};
    // The part of the segment inside both the square's column and its row, as fractions of it.
    int low = 0, low_over = 1, high = 1, high_over = 1;
    for(uint8_t axis = 0; axis < 2; ++axis) {
        if(!run[axis]) {
            if(at[axis])
                return false;
            continue;
        }
        // The segment lies between the square's two edges from (2 at - 1) / 2 run to
        // (2 at + 1) / 2 run, in the order that its direction gives them.
        int const sign = run[axis] < 0 ? -1 : 1;
        int const middle = 2 * sign * at[axis], over = 2 * sign * run[axis];
        if((middle - 1) * low_over > low * over) {
            low = middle - 1;
            low_over = over;
        }
        if((middle + 1) * high_over < high * over) {
            high = middle + 1;
            high_over = over;
        }
    }
    return low * high_over < high * low_over;
}

// Whether a wave from a crystal passes over a floor tile: nothing that stops a wave lies between.
constexpr bool in_sight(TilePos crystal, TilePos tile) {
    for(uint8_t y = 0; y < FLOOR.height; ++y) {
        for(uint8_t x = 0; x < FLOOR.width; ++x) {
            TilePos const other{FLOOR.origin.area, (uint8_t)(FLOOR.origin.x + x),
                                (uint8_t)(FLOOR.origin.y + y)};
            if(other != crystal && other != tile && wave_blocker(other) &&
               crosses(crystal, tile, other))
                return false;
        }
    }
    return true;
}

// The ring of a tile about a crystal: its distance rounded to a whole number of tiles.
constexpr uint8_t ring_of(TilePos crystal, TilePos tile) {
    int const dx = tile.x - crystal.x, dy = tile.y - crystal.y;
    int const squared = 4 * (dx * dx + dy * dy);
    for(int ring = 1; ring <= WAVE_RADIUS; ++ring)
        if(squared >= (2 * ring - 1) * (2 * ring - 1) && squared < (2 * ring + 1) * (2 * ring + 1))
            return (uint8_t)ring;
    return 0;
}

// The crest that bows away from the crystal, in eight directions clockwise from north.
constexpr uint8_t crest_frame(TilePos crystal, TilePos tile) {
    int const dx = tile.x - crystal.x, dy = tile.y - crystal.y;
    int const across = dx < 0 ? -dx : dx, along = dy < 0 ? -dy : dy;
    uint8_t octant = 0;
    if(2 * across < along)
        octant = dy < 0 ? 0 : 4;
    else if(2 * along < across)
        octant = dx > 0 ? 2 : 6;
    else if(dy < 0)
        octant = dx > 0 ? 1 : 7;
    else
        octant = dx > 0 ? 3 : 5;
    return (uint8_t)(OVERLAY_WAVE_NORTH + octant);
}

static_assert(OVERLAY_WAVE_NORTH_WEST == OVERLAY_WAVE_NORTH + 7 &&
                  OVERLAY_WAVE_EAST == OVERLAY_WAVE_NORTH + 2,
              "the crest frames follow the eight directions");

// The picture of the grotto for each ring of each crystal's wave.
struct WavePictures {
    uint8_t frames[PULSE_CRYSTAL_COUNT][WAVE_RADIUS][FLOOR_CELLS];
};

constexpr WavePictures make_waves() {
    WavePictures waves{};
    for(auto& crystal : waves.frames)
        for(auto& picture : crystal)
            for(uint8_t& frame : picture)
                frame = OVERLAY_EMPTY;
    for(uint8_t crystal = 0; crystal < PULSE_CRYSTAL_COUNT; ++crystal) {
        TilePos const source = PULSE_CRYSTALS[crystal];
        for(uint16_t cell = 0; cell < FLOOR_CELLS; ++cell) {
            TilePos const tile{FLOOR.origin.area, (uint8_t)(FLOOR.origin.x + cell % FLOOR.width),
                               (uint8_t)(FLOOR.origin.y + cell / FLOOR.width)};
            uint8_t const ring = ring_of(source, tile);
            if(ring && !wave_blocker(tile) && in_sight(source, tile))
                waves.frames[crystal][ring - 1][cell] = crest_frame(source, tile);
        }
    }
    return waves;
}

// What the grotto shows while each crystal charges: motes on every tile that its wave will cross.
struct OmenPictures {
    uint8_t frames[PULSE_CRYSTAL_COUNT][FLOOR_CELLS];
};

constexpr OmenPictures make_omens() {
    WavePictures const waves = make_waves();
    OmenPictures omens{};
    for(uint8_t crystal = 0; crystal < PULSE_CRYSTAL_COUNT; ++crystal)
        for(uint16_t cell = 0; cell < FLOOR_CELLS; ++cell) {
            omens.frames[crystal][cell] = OVERLAY_EMPTY;
            for(auto const& picture : waves.frames[crystal])
                if(picture[cell] != OVERLAY_EMPTY)
                    omens.frames[crystal][cell] = OVERLAY_WAVE_OMEN;
        }
    return omens;
}

struct WaveReach {
    bool cells[FLOOR_CELLS];
};

constexpr WaveReach make_reach() {
    WavePictures const waves = make_waves();
    WaveReach reach{};
    for(auto const& crystal : waves.frames)
        for(auto const& picture : crystal)
            for(uint16_t cell = 0; cell < FLOOR_CELLS; ++cell)
                reach.cells[cell] = reach.cells[cell] || picture[cell] != OVERLAY_EMPTY;
    return reach;
}

static_assert(
    [] {
        for(TilePos crystal : PULSE_CRYSTALS)
            if(!FLOOR.contains(crystal))
                return false;
        for(TileRegion rock : SHOCKWAVE_ROCKS)
            if(!FLOOR.contains(rock.origin) ||
               !FLOOR.contains({rock.origin.area, (uint8_t)(rock.origin.x + rock.width - 1),
                                (uint8_t)(rock.origin.y + rock.height - 1)}))
                return false;
        return true;
    }(),
    "the crystals and the rock of the grotto lie on its floor");

// Every picture of the grotto, in program memory.
constexpr WavePictures PROGMEM WAVES = make_waves();
constexpr OmenPictures PROGMEM OMENS = make_omens();
constexpr WaveReach PROGMEM REACH = make_reach();

// A tile's entry in a picture of the floor.
uint16_t floor_cell(TilePos tile) {
    return (uint16_t)((uint16_t)(uint8_t)(tile.y - FLOOR.origin.y) * FLOOR.width +
                      (uint8_t)(tile.x - FLOOR.origin.x));
}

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

// Whether a tile lies close enough to the traveler for its warning to matter to them.
bool in_earshot(TilePos tile, uint8_t reach_x, uint8_t reach_y) {
    uint8_t const x = (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                  y = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
    return (uint8_t)(tile.x - x + reach_x) <= 2 * reach_x &&
           (uint8_t)(tile.y - y + reach_y) <= 2 * reach_y;
}

// Whether the clock of an obstacle comes to `mark` on this tick, as its sound there starts.
bool cue(uint8_t delay, uint8_t mark) {
    return obstacle_clock_reaches(game.ticks, CRYSTAL_CAVE_RATE, delay, mark);
}

} // namespace

uint8_t shockwave_frame(uint8_t crystal, uint8_t ring, TilePos tile) {
    if(!FLOOR.contains(tile) || crystal >= PULSE_CRYSTAL_COUNT || !ring || ring > WAVE_RADIUS)
        return OVERLAY_EMPTY;
    return WAVES.frames[crystal][ring - 1][floor_cell(tile)];
}

bool shockwave_reaches(TilePos tile) {
    return FLOOR.contains(tile) && REACH.cells[floor_cell(tile)];
}

// Out of line, as the other steps below: the handlers of several tiles and chunks share each.
RPG_NOINLINE void crystal_cave_judge_spikes(uint8_t field, TileRegion part) {
    uint8_t const delay = SPIKE_DELAYS[field];
    if(spike_state(crystal_cave_clock(game.ticks, delay)) == SPIKE_RAISED &&
       player_foot_overlaps(part))
        player_defeat();
    // The tips rattle as they come out, and strike as the field rises.
    bool const rises = cue(delay, 0);
    if((rises || cue(delay, 256 - SPIKE_WARNING_TICKS)) && in_earshot(part.origin, 5, 4))
        sfx_play(rises ? SFX_SPIKE_THRUST : SFX_SPIKE_RATTLE);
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
       in_earshot(at, WAVE_RADIUS + 2, WAVE_RADIUS))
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
