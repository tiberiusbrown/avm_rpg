#include "logic/laser_vault.h"

#include "overlay.h"
#include "sfx.h"

// Declared and never defined. A map that reaches one of these calls while the beam is worked out
// at compile time fails to compile: a beam that leaves its region, one that meets a mirror twice
// or runs along itself, or one that never ends.
void laser_beam_leaves_its_region();
void laser_beam_overlaps_itself();
void laser_beam_does_not_end();

namespace {

// "/" swaps north with east and south with west; "\" swaps north with west and east with south.
constexpr DIRECTION reflect(DIRECTION dir, MIRROR_FACING facing) {
    return (DIRECTION)(facing == MIRROR_BACKSLASH ? (uint8_t)(WEST - dir) : (uint8_t)(dir ^ 1));
}

static_assert(reflect(EAST, MIRROR_SLASH) == NORTH && reflect(SOUTH, MIRROR_SLASH) == WEST &&
                  reflect(EAST, MIRROR_BACKSLASH) == SOUTH &&
                  reflect(NORTH, MIRROR_BACKSLASH) == WEST,
              "mirrors turn a beam a quarter turn");

// The corner piece that joins two sides a quarter turn apart.
constexpr uint8_t corner_frame(uint8_t side, uint8_t other) {
    return (uint8_t)(OVERLAY_BEAM_NORTH_EAST + (other == ((side + 1) & 3) ? side : other));
}

static_assert(corner_frame(NORTH, EAST) == OVERLAY_BEAM_NORTH_EAST &&
                  corner_frame(SOUTH, EAST) == OVERLAY_BEAM_SOUTH_EAST &&
                  corner_frame(WEST, SOUTH) == OVERLAY_BEAM_SOUTH_WEST &&
                  corner_frame(NORTH, WEST) == OVERLAY_BEAM_NORTH_WEST,
              "the corner frames follow the quarter turns");

constexpr bool turned_in(uint8_t state, uint8_t mirror) {
    return (state >> mirror & 1) != 0;
}

// Both rooms cast east. The layout, solution and pictures are compile-time data.
struct Vault {
    static constexpr auto floor = positions::LaserVaultFloorRegion;
    static constexpr auto beam = LASER_VAULT_BEAM;
    static constexpr auto source = positions::LaserVaultSource;
    static constexpr auto receptor = positions::LaserVaultReceptor;
    static constexpr auto& turning = LASER_VAULT_TURNING;
    static constexpr auto count = LASER_VAULT_TURNING_COUNT;
    static constexpr auto& fixed = LASER_VAULT_FIXED;
    static constexpr auto& blockers = LASER_VAULT_BLOCKERS;
    static constexpr auto solved = FLAG_LASER_VAULT_SOLVED;
};

struct Cellar {
    static constexpr auto floor = positions::MalrecCellarFloorRegion;
    static constexpr auto beam = positions::MalrecCellarBeamRegion;
    static constexpr auto source = positions::MalrecCellarSource;
    static constexpr auto receptor = positions::MalrecCellarReceptor;
    static constexpr auto& turning = CELLAR_TURNING;
    static constexpr auto count = CELLAR_MIRROR_COUNT;
    static constexpr TilePos blockers[] = {positions::MalrecCellarDesk};
    static constexpr auto solved = FLAG_FALLEN_LIT;
};

template <typename Room> struct LightPuzzle {
    // The floor that the beam crosses. It strikes whatever lies outside.
    static constexpr TileRegion FLOOR = Room::floor;
    static constexpr TileRegion BEAM = Room::beam;
    static constexpr uint16_t BEAM_CELLS = BEAM.width * BEAM.height;
    static constexpr uint8_t STATES = 1 << Room::count;

    // What the beam's region shows with the mirrors in one arrangement.
    struct BeamPicture {
        uint8_t frames[BEAM_CELLS];
        bool lit; // The beam ends in the receptor.
    };

    static constexpr MIRROR_FACING facing_in(uint8_t state, uint8_t mirror) {
        return (MIRROR_FACING)(Room::turning[mirror].rest ^ turned_in(state, mirror));
    }

    // The frame of a turning mirror that the beam misses. At rest, the map's tile shows it.
    static constexpr uint8_t dark_mirror_frame(uint8_t state, uint8_t mirror) {
        if(!turned_in(state, mirror))
            return OVERLAY_EMPTY;
        return facing_in(state, mirror) == MIRROR_SLASH ? OVERLAY_MIRROR_SLASH
                                                        : OVERLAY_MIRROR_BACKSLASH;
    }

    // The frame of a turning mirror with the beam turning at `corner`. At rest, the corner piece
    // lies over the map's tile. A turned mirror takes a frame that covers the tile: a "/" mirror
    // makes the north-west and south-east corners, and a "\" mirror the other two.
    static constexpr uint8_t lit_mirror_frame(uint8_t state, uint8_t mirror, uint8_t corner) {
        if(!turned_in(state, mirror))
            return corner;
        if(facing_in(state, mirror) == MIRROR_SLASH)
            return corner == OVERLAY_BEAM_NORTH_WEST ? OVERLAY_MIRROR_SLASH_NORTH_WEST
                                                     : OVERLAY_MIRROR_SLASH_SOUTH_EAST;
        return corner == OVERLAY_BEAM_NORTH_EAST ? OVERLAY_MIRROR_BACKSLASH_NORTH_EAST
                                                 : OVERLAY_MIRROR_BACKSLASH_SOUTH_WEST;
    }

    // Walks the beam from the source with the mirrors in arrangement `state`.
    static constexpr BeamPicture walk_beam(uint8_t state) {
        BeamPicture picture{};
        for(uint8_t& frame : picture.frames)
            frame = OVERLAY_EMPTY;
        auto at = [&](TilePos pos) -> uint8_t& {
            if(!BEAM.contains(pos))
                laser_beam_leaves_its_region();
            return picture.frames[(pos.y - BEAM.origin.y) * BEAM.width + (pos.x - BEAM.origin.x)];
        };
        for(uint8_t i = 0; i < Room::count; ++i)
            at(Room::turning[i].pos) = dark_mirror_frame(state, i);

        TilePos pos = Room::source;
        DIRECTION dir = EAST;
        at(pos) = OVERLAY_BEAM_NODE_EAST;
        // A beam enters each floor cell at most once along each axis.
        for(uint16_t length = 0; length < 2 * FLOOR.width * FLOOR.height; ++length) {
            if(dir == NORTH)
                --pos.y;
            else if(dir == EAST)
                ++pos.x;
            else if(dir == SOUTH)
                ++pos.y;
            else
                --pos.x;
            // The side of the new cell that the beam comes in through.
            uint8_t const side = dir ^ 2;
            if(pos == Room::receptor) {
                at(pos) = (uint8_t)(OVERLAY_RECEPTOR_NORTH + side);
                picture.lit = true;
                return picture;
            }

            bool turned = false;
            for(uint8_t i = 0; i < Room::count; ++i) {
                if(pos != Room::turning[i].pos)
                    continue;
                if(at(pos) != dark_mirror_frame(state, i))
                    laser_beam_overlaps_itself();
                dir = reflect(dir, facing_in(state, i));
                at(pos) = lit_mirror_frame(state, i, corner_frame(side, dir));
                turned = true;
            }
            if constexpr(requires { Room::fixed; })
                for(TilePos fixed : Room::fixed) {
                    if(pos != fixed)
                        continue;
                    if(at(pos) != OVERLAY_EMPTY)
                        laser_beam_overlaps_itself();
                    dir = reflect(dir, MIRROR_SLASH);
                    at(pos) = corner_frame(side, dir);
                    turned = true;
                }
            if(turned)
                continue;

            bool blocked = !FLOOR.contains(pos) || pos == Room::source;
            for(TilePos blocker : Room::blockers)
                blocked = blocked || pos == blocker;
            if(blocked) {
                at(pos) = (uint8_t)(OVERLAY_BEAM_IMPACT_NORTH + side);
                return picture;
            }
            // A cell that the beam already runs along one way is crossed the other way.
            bool const across = dir == EAST || dir == WEST;
            if(at(pos) == OVERLAY_EMPTY)
                at(pos) = across ? OVERLAY_BEAM_HORIZONTAL : OVERLAY_BEAM_VERTICAL;
            else if(at(pos) == (across ? OVERLAY_BEAM_VERTICAL : OVERLAY_BEAM_HORIZONTAL))
                at(pos) = OVERLAY_BEAM_CROSS;
            else
                laser_beam_overlaps_itself();
        }
        laser_beam_does_not_end();
        return picture;
    }

    struct BeamTable {
        uint8_t frames[STATES][BEAM_CELLS];
    };

    static constexpr BeamTable make_beams() {
        BeamTable table{};
        for(uint8_t state = 0; state < STATES; ++state) {
            BeamPicture const picture = walk_beam(state);
            for(uint16_t cell = 0; cell < BEAM_CELLS; ++cell)
                table.frames[state][cell] = picture.frames[cell];
        }
        return table;
    }

    static constexpr uint8_t count_lit_arrangements() {
        uint8_t count = 0;
        for(uint8_t state = 0; state < STATES; ++state)
            count = (uint8_t)(count + walk_beam(state).lit);
        return count;
    }

    static constexpr uint8_t find_solution() {
        uint8_t state = 0;
        while(state < STATES - 1 && !walk_beam(state).lit)
            ++state;
        return state;
    }

    static_assert(count_lit_arrangements() == 1, "exactly one arrangement lights the receptor");
    static constexpr uint8_t SOLUTION = find_solution();
    static_assert(SOLUTION != 0, "the vault does not start solved");

    // Every arrangement's picture of the room, in program memory.
    static constexpr BeamTable PROGMEM BEAMS = make_beams();

    static uint8_t state_bits() {
        if(game.get_flag(Room::solved))
            return SOLUTION;
        return game.transient_bits.read_byte(0) & (STATES - 1);
    }

    // Out of line: every chunk of the room shares it.
    static void show_beam() {
        overlay_copy(BEAM, BEAMS.frames[state_bits()], BEAM.width);
    }

    // Out of line: every turning mirror shares it.
    static void turn_mirror(uint8_t mirror) {
        game.transient_bits.toggle_flag(mirror);
        uint8_t const state = state_bits();
        if(state == SOLUTION) {
            game.set_flag(Room::solved);
            // The receptor wakes and the lock opens.
            sfx_play(SFX_ORB_LIGHT, SFX_GRIND_OPEN);
            return;
        }
        sfx_play((state >> mirror & 1) ? SFX_LEVER_ON : SFX_LEVER_OFF);
    }
};
} // namespace

uint8_t laser_vault_state() {
    return LightPuzzle<Vault>::state_bits();
}

RPG_NOINLINE void laser_vault_show_beam() {
    LightPuzzle<Vault>::show_beam();
}

RPG_NOINLINE void laser_vault_turn_mirror(uint8_t mirror) {
    LightPuzzle<Vault>::turn_mirror(mirror);
}

RPG_NOINLINE void cellar_show_beam() {
    LightPuzzle<Cellar>::show_beam();
}

RPG_NOINLINE void cellar_turn_mirror(uint8_t mirror) {
    LightPuzzle<Cellar>::turn_mirror(mirror);
}
