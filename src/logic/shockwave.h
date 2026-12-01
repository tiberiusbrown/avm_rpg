#ifndef LOGIC_SHOCKWAVE_H
#define LOGIC_SHOCKWAVE_H

#include "overlay.h"

// Specialize for a floor region, the number of rings, an array of crystal positions, and a
// range of rock regions on the floor. Declare the generated tables constexpr PROGMEM in the
// area source. The area handlers choose when to use each picture and judge its effects.
template <TileRegion Floor, uint8_t Radius, auto const& Crystals, auto const& Rocks>
class Shockwave {
    static constexpr uint16_t FLOOR_CELLS = (uint16_t)Floor.width * Floor.height;
    static constexpr uint16_t CRYSTAL_COUNT = sizeof(Crystals) / sizeof(Crystals[0]);

    static_assert(Floor.width && Floor.height && Radius);
    static_assert((uint16_t)Floor.origin.x + Floor.width <= 256 &&
                  (uint16_t)Floor.origin.y + Floor.height <= 256);
    static_assert(
        [] {
            for(TilePos crystal : Crystals)
                if(!Floor.contains(crystal))
                    return false;
            for(TileRegion rock : Rocks)
                if(!rock.width || !rock.height || !Floor.contains(rock.origin) ||
                   (uint16_t)rock.origin.x + rock.width > (uint16_t)Floor.origin.x + Floor.width ||
                   (uint16_t)rock.origin.y + rock.height > (uint16_t)Floor.origin.y + Floor.height)
                    return false;
            return true;
        }(),
        "the crystals and rock must lie on the shockwave floor");
    static_assert(OVERLAY_WAVE_NORTH_WEST == OVERLAY_WAVE_NORTH + 7 &&
                      OVERLAY_WAVE_EAST == OVERLAY_WAVE_NORTH + 2,
                  "the crest frames follow the eight directions");

    static constexpr TilePos floor_tile(uint16_t cell) {
        return {Floor.origin.area, (uint8_t)(Floor.origin.x + cell % Floor.width),
                (uint8_t)(Floor.origin.y + cell / Floor.width)};
    }

    // Rock and crystals stop a wave.
    static constexpr bool wave_blocker(TilePos pos) {
        for(TileRegion rock : Rocks)
            if(rock.contains(pos))
                return true;
        for(TilePos crystal : Crystals)
            if(crystal == pos)
                return true;
        return false;
    }

    // Whether the segment between the centers of two tiles passes through the inside of a third
    // tile's square. A segment that only grazes a corner passes by.
    static constexpr bool crosses(TilePos from, TilePos to, TilePos square) {
        int32_t const run[2] = {to.x - from.x, to.y - from.y};
        int32_t const at[2] = {square.x - from.x, square.y - from.y};
        // The part of the segment inside both the square's column and its row, as fractions of it.
        int32_t low = 0, low_over = 1, high = 1, high_over = 1;
        for(uint8_t axis = 0; axis < 2; ++axis) {
            if(!run[axis]) {
                if(at[axis])
                    return false;
                continue;
            }
            // The segment lies between the square's two edges from (2 at - 1) / 2 run to
            // (2 at + 1) / 2 run, in the order that its direction gives them.
            int32_t const sign = run[axis] < 0 ? -1 : 1;
            int32_t const middle = 2 * sign * at[axis], over = 2 * sign * run[axis];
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

    // Whether the wave can reach a clear floor tile from the crystal.
    static constexpr bool in_sight(TilePos crystal, TilePos tile, TilePos const* blockers,
                                   uint16_t blocker_count) {
        for(uint16_t i = 0; i < blocker_count; ++i) {
            TilePos const blocker = blockers[i];
            if(blocker != crystal && crosses(crystal, tile, blocker))
                return false;
        }
        return true;
    }

    // The ring of a tile about a crystal: its distance rounded to a whole number of tiles.
    static constexpr uint8_t ring_of(TilePos crystal, TilePos tile) {
        int32_t const dx = tile.x - crystal.x, dy = tile.y - crystal.y;
        int32_t const squared = 4 * (dx * dx + dy * dy);
        for(int32_t ring = 1; ring <= Radius; ++ring)
            if(squared >= (2 * ring - 1) * (2 * ring - 1) &&
               squared < (2 * ring + 1) * (2 * ring + 1))
                return (uint8_t)ring;
        return 0;
    }

    // The crest that bows away from the crystal, in eight directions clockwise from north.
    static constexpr uint8_t crest_frame(TilePos crystal, TilePos tile) {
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

    static constexpr uint16_t floor_cell(TilePos tile) {
        return (uint16_t)((uint16_t)(uint8_t)(tile.y - Floor.origin.y) * Floor.width +
                          (uint8_t)(tile.x - Floor.origin.x));
    }

  public:
    // One row-major picture of the floor for each ring of each crystal's wave.
    struct WavePictures {
        uint8_t frames[CRYSTAL_COUNT][Radius][FLOOR_CELLS];
    };

    static constexpr WavePictures make_waves() {
        // Classify the floor once so each line-of-sight check only visits blocked tiles.
        bool blocked[FLOOR_CELLS]{};
        TilePos blockers[FLOOR_CELLS]{};
        uint16_t blocker_count = 0;
        for(uint16_t cell = 0; cell < FLOOR_CELLS; ++cell) {
            TilePos const tile = floor_tile(cell);
            if(wave_blocker(tile)) {
                blocked[cell] = true;
                blockers[blocker_count++] = tile;
            }
        }

        WavePictures waves{};
        for(auto& crystal : waves.frames)
            for(auto& picture : crystal)
                for(uint8_t& frame : picture)
                    frame = OVERLAY_EMPTY;
        for(uint16_t crystal = 0; crystal < CRYSTAL_COUNT; ++crystal) {
            TilePos const source = Crystals[crystal];
            for(uint16_t cell = 0; cell < FLOOR_CELLS; ++cell) {
                TilePos const tile = floor_tile(cell);
                uint8_t const ring = ring_of(source, tile);
                if(ring && !blocked[cell] && in_sight(source, tile, blockers, blocker_count))
                    waves.frames[crystal][ring - 1][cell] = crest_frame(source, tile);
            }
        }
        return waves;
    }

    // Motes on every tile that each charging crystal's wave will cross.
    struct OmenPictures {
        uint8_t frames[CRYSTAL_COUNT][FLOOR_CELLS];
    };

    static constexpr OmenPictures make_omens(WavePictures const PROGMEM& waves) {
        OmenPictures omens{};
        for(uint16_t crystal = 0; crystal < CRYSTAL_COUNT; ++crystal)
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

    static constexpr WaveReach make_reach(WavePictures const PROGMEM& waves) {
        WaveReach reach{};
        for(auto const& crystal : waves.frames)
            for(auto const& picture : crystal)
                for(uint16_t cell = 0; cell < FLOOR_CELLS; ++cell)
                    reach.cells[cell] = reach.cells[cell] || picture[cell] != OVERLAY_EMPTY;
        return reach;
    }

    static constexpr uint8_t frame_at(WavePictures const PROGMEM& waves, uint8_t crystal,
                                      uint8_t ring, TilePos tile) {
        if(!Floor.contains(tile) || crystal >= CRYSTAL_COUNT || !ring || ring > Radius)
            return OVERLAY_EMPTY;
        return waves.frames[crystal][ring - 1][floor_cell(tile)];
    }

    static constexpr bool reaches(WaveReach const PROGMEM& reach, TilePos tile) {
        return Floor.contains(tile) && reach.cells[floor_cell(tile)];
    }
};

#endif
