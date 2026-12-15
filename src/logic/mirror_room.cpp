#include "logic/mirror_room.h"

#include "chunk.h"
#include "overlay.h"
#include "sfx.h"
#include "tile_ids.h"

#include <utility>

// Declared and never defined. A map that reaches one of these calls while the beams are worked out
// at compile time fails to compile: a beam that meets a mirror, the pane or itself twice, one that
// never ends, more branches than are kept, or more distinct rows in the pictures than a byte can
// number.
void mirror_beam_overlaps_itself();
void mirror_beam_does_not_end();
void mirror_beam_has_too_many_branches();
void mirror_beam_has_too_many_rows();

namespace mirror_room {

namespace {

constexpr TileRegion FLOOR = positions::MirrorRoomFloorRegion;
constexpr uint16_t BEAM_CELLS = BEAM.width * BEAM.height;
constexpr uint16_t STATES = 1u << (MIRROR_COUNT + PLATE_COUNT);
constexpr TilePos CRYSTALS[] = {positions::MirrorRoomCrystalNorth,
                                positions::MirrorRoomCrystalSouth};

// "/" swaps north with east and south with west; "\" swaps north with west and east with south.
constexpr DIRECTION reflect(DIRECTION dir, bool backslash) {
    return (DIRECTION)(backslash ? (uint8_t)(WEST - dir) : (uint8_t)(dir ^ 1));
}

constexpr uint8_t corner_frame(uint8_t side, uint8_t other) {
    return (uint8_t)(OVERLAY_BEAM_NORTH_EAST + (other == ((side + 1) & 3) ? side : other));
}

constexpr TilePos next_cell(TilePos pos, DIRECTION dir) {
    if(dir == NORTH)
        --pos.y;
    else if(dir == EAST)
        ++pos.x;
    else if(dir == SOUTH)
        ++pos.y;
    else
        --pos.x;
    return pos;
}

constexpr bool turned_in(uint8_t state, uint8_t mirror) {
    return (state >> mirror & 1) != 0;
}

constexpr bool plate_down_in(uint8_t state, uint8_t plate) {
    return (state >> (PLATE_BIT + plate) & 1) != 0;
}

// Whether block `i` stands raised, in the way and solid, with the plates as `state` has them.
constexpr bool raised_in(uint8_t state, uint8_t i) {
    uint8_t down = (uint8_t)((state >> PLATE_BIT) & PILLARS[i].mask);
    uint8_t parity = 0;
    for(; down; down >>= 1)
        parity ^= down & 1;
    return parity != PILLARS[i].lowered_when;
}

// The frame of a turning mirror that the beam misses. At rest, the map's tile shows it.
constexpr uint8_t dark_mirror_frame(uint8_t state, uint8_t mirror) {
    if(!turned_in(state, mirror))
        return OVERLAY_EMPTY;
    return TURNING[mirror].backslash ? OVERLAY_MIRROR_SLASH : OVERLAY_MIRROR_BACKSLASH;
}

// The frame of a turning mirror with the beam turning at `corner`, as in the laser vault.
constexpr uint8_t lit_mirror_frame(uint8_t state, uint8_t mirror, uint8_t corner) {
    if(!turned_in(state, mirror))
        return corner;
    if(TURNING[mirror].backslash)
        return corner == OVERLAY_BEAM_NORTH_WEST ? OVERLAY_MIRROR_SLASH_NORTH_WEST
                                                 : OVERLAY_MIRROR_SLASH_SOUTH_EAST;
    return corner == OVERLAY_BEAM_NORTH_EAST ? OVERLAY_MIRROR_BACKSLASH_NORTH_EAST
                                             : OVERLAY_MIRROR_BACKSLASH_SOUTH_WEST;
}

struct BeamTable {
    uint8_t frames[STATES][BEAM_CELLS];
};

// Walks the beam and its branch with the room in arrangement `state`, onto `frames`. A beam that
// leaves the beam's region ends there unseen.
constexpr void walk_beam(uint8_t state, uint8_t (&frames)[BEAM_CELLS]) {
    for(uint8_t& frame : frames)
        frame = OVERLAY_EMPTY;
    auto at = [&](TilePos pos) -> uint8_t& {
        return frames[(pos.y - BEAM.origin.y) * BEAM.width + (pos.x - BEAM.origin.x)];
    };
    for(uint8_t i = 0; i < MIRROR_COUNT; ++i)
        at(TURNING[i].pos) = dark_mirror_frame(state, i);

    struct Branch {
        TilePos pos;
        DIRECTION dir;
    };

    Branch branches[2] = {{positions::MirrorRoomSource, EAST}, {{}, EAST}};
    uint8_t count = 1;
    at(positions::MirrorRoomSource) = OVERLAY_BEAM_NODE_EAST;
    while(count) {
        Branch const branch = branches[--count];
        TilePos pos = branch.pos;
        DIRECTION dir = branch.dir;
        bool ended = false;
        for(uint16_t length = 0; !ended; ++length) {
            if(length == 2 * FLOOR.width * FLOOR.height)
                mirror_beam_does_not_end();
            pos = next_cell(pos, dir);
            if(!BEAM.contains(pos)) {
                ended = true;
                continue;
            }
            // The side of the new cell that the beam comes in through.
            uint8_t const side = dir ^ 2;
            if(pos == CRYSTALS[0] || pos == CRYSTALS[1]) {
                at(pos) = (uint8_t)(OVERLAY_RECEPTOR_NORTH + side);
                ended = true;
                continue;
            }
            bool turned = false;
            for(uint8_t i = 0; i < MIRROR_COUNT; ++i) {
                if(pos != TURNING[i].pos)
                    continue;
                if(at(pos) != dark_mirror_frame(state, i))
                    mirror_beam_overlaps_itself();
                dir = reflect(dir, TURNING[i].backslash != turned_in(state, i));
                at(pos) = lit_mirror_frame(state, i, corner_frame(side, dir));
                turned = true;
            }
            if(pos == positions::MirrorRoomFixedMirror) {
                if(at(pos) != OVERLAY_EMPTY)
                    mirror_beam_overlaps_itself();
                dir = reflect(dir, false);
                at(pos) = corner_frame(side, dir);
                turned = true;
            }
            if(turned)
                continue;
            if(pos == positions::MirrorRoomSplitter) {
                if(at(pos) != OVERLAY_EMPTY)
                    mirror_beam_overlaps_itself();
                DIRECTION const aside = reflect(dir, true);
                // The tee is named for the side that the beam leaves dark.
                at(pos) = (uint8_t)(OVERLAY_BEAM_TEE_NORTH + (aside ^ 2));
                if(count == 2)
                    mirror_beam_has_too_many_branches();
                branches[count++] = {pos, aside};
                continue;
            }
            bool blocked = !FLOOR.contains(pos) || pos == positions::MirrorRoomSource;
            for(uint8_t i = 0; i < PILLAR_COUNT; ++i)
                blocked = blocked || (pos == PILLARS[i].pos && raised_in(state, i));
            if(blocked) {
                at(pos) = (uint8_t)(OVERLAY_BEAM_IMPACT_NORTH + side);
                ended = true;
                continue;
            }
            bool const across = dir == EAST || dir == WEST;
            if(at(pos) == OVERLAY_EMPTY)
                at(pos) = across ? OVERLAY_BEAM_HORIZONTAL : OVERLAY_BEAM_VERTICAL;
            else if(at(pos) == (across ? OVERLAY_BEAM_VERTICAL : OVERLAY_BEAM_HORIZONTAL))
                at(pos) = OVERLAY_BEAM_CROSS;
            else
                mirror_beam_overlaps_itself();
        }
    }
}

constexpr BeamTable make_beams() {
    BeamTable table{};
    for(uint16_t state = 0; state < STATES; ++state)
        walk_beam((uint8_t)state, table.frames[state]);
    return table;
}

// Every arrangement's picture of the room. Only the compiler reads this: the pictures repeat one
// another, so what program memory holds is packed from it below.
constexpr BeamTable PICTURES = make_beams();

constexpr bool lights_both(uint16_t state) {
    for(TilePos crystal : CRYSTALS)
        if(PICTURES.frames[state][(crystal.y - BEAM.origin.y) * BEAM.width +
                                  (crystal.x - BEAM.origin.x)] == OVERLAY_EMPTY)
            return false;
    return true;
}

constexpr uint16_t count_solutions() {
    uint16_t count = 0;
    for(uint16_t state = 0; state < STATES; ++state)
        count = (uint16_t)(count + lights_both(state));
    return count;
}

constexpr uint8_t find_solution() {
    uint16_t state = 0;
    while(state < STATES - 1 && !lights_both(state))
        ++state;
    return (uint8_t)state;
}

static_assert(count_solutions() == 1, "exactly one arrangement lights both crystals");
constexpr uint8_t SOLUTION = find_solution();
static_assert(SOLUTION != 0, "the room does not start solved");

template <typename Cells> constexpr bool same_cells(Cells const& a, uint8_t const* b) {
    for(uint8_t const& cell : a)
        if(cell != *b++)
            return false;
    return true;
}

// The distinct rows of the pictures, the distinct pictures as the rows that make them, and which
// picture each arrangement shows.
struct BeamIndex {
    uint16_t picture[STATES];
    uint8_t layout[STATES][BEAM.height];
    uint8_t rows[256][BEAM.width];
    uint16_t pictures, row_count;
};

constexpr BeamIndex index_beams() {
    BeamIndex index{};
    for(uint16_t state = 0; state < STATES; ++state) {
        uint8_t layout[BEAM.height]{};
        for(uint8_t y = 0; y < BEAM.height; ++y) {
            uint8_t const* const row = &PICTURES.frames[state][y * BEAM.width];
            uint16_t found = 0;
            while(found < index.row_count && !same_cells(index.rows[found], row))
                ++found;
            if(found == index.row_count) {
                if(found == 256)
                    mirror_beam_has_too_many_rows();
                for(uint8_t x = 0; x < BEAM.width; ++x)
                    index.rows[found][x] = row[x];
                ++index.row_count;
            }
            layout[y] = (uint8_t)found;
        }
        uint16_t found = 0;
        while(found < index.pictures && !same_cells(index.layout[found], layout))
            ++found;
        if(found == index.pictures) {
            for(uint8_t y = 0; y < BEAM.height; ++y)
                index.layout[found][y] = layout[y];
            ++index.pictures;
        }
        index.picture[state] = found;
    }
    return index;
}

constexpr BeamIndex INDEX = index_beams();
static_assert(INDEX.pictures <= 256, "a picture's number fits a byte");

// What program memory holds, sized to what the pictures need.
struct PackedBeams {
    uint8_t picture[STATES];
    uint8_t layout[INDEX.pictures][BEAM.height];
    uint8_t rows[INDEX.row_count][BEAM.width];
};

constexpr PackedBeams pack_beams() {
    PackedBeams packed{};
    for(uint16_t state = 0; state < STATES; ++state)
        packed.picture[state] = (uint8_t)INDEX.picture[state];
    for(uint16_t i = 0; i < INDEX.pictures; ++i)
        for(uint8_t y = 0; y < BEAM.height; ++y)
            packed.layout[i][y] = INDEX.layout[i][y];
    for(uint16_t i = 0; i < INDEX.row_count; ++i)
        for(uint8_t x = 0; x < BEAM.width; ++x)
            packed.rows[i][x] = INDEX.rows[i][x];
    return packed;
}

constexpr PackedBeams PROGMEM BEAMS = pack_beams();

// Read back by value, since a reference cannot reach into program memory.
constexpr bool packed_faithfully() {
    for(uint16_t state = 0; state < STATES; ++state)
        for(uint16_t cell = 0; cell < BEAM_CELLS; ++cell) {
            uint8_t const row = BEAMS.layout[BEAMS.picture[state]][cell / BEAM.width];
            if(BEAMS.rows[row][cell % BEAM.width] != PICTURES.frames[state][cell])
                return false;
        }
    return true;
}

static_assert(packed_faithfully(), "the packed beams hold every arrangement's picture");

void solve_room() {
    game.set_flag(FLAG_MIRROR_SOLVED);
    // The scene that thanks the traveler plays when they come out of the glass.
    game.set_flag(FLAG_CUTSCENE_PENDING);
    // Both crystals wake, and the girl is heard to laugh.
    sfx_play(SFX_ORB_LIGHT, SFX_GRIND_OPEN);
}

} // namespace

uint8_t state() {
    if(game.get_flag(FLAG_MIRROR_SOLVED))
        return SOLUTION;
    return game.transient_bits.read_byte(0);
}

// The blocks and plates, each drawn at a position that the compiler knows.
template <uint8_t... I>
static void show_fixtures(uint8_t now, std::integer_sequence<uint8_t, I...>) {
    (set_tile<PILLARS[I].pos>(raised_in(now, I) ? DUNGEON_TILE_BLOCK_RAISED
                                                : DUNGEON_TILE_BLOCK_LOWERED),
     ...);
}

template <uint8_t... I> static void show_plates(uint8_t now, std::integer_sequence<uint8_t, I...>) {
    (set_tile<PLATES[I]>(plate_down_in(now, I) ? DUNGEON_TILE_PRESSURE_PLATE_DOWN
                                               : DUNGEON_TILE_PRESSURE_PLATE),
     ...);
}

// Out of line: every chunk of the room shares it.
RPG_NOINLINE void show_room() {
    uint8_t const now = state();
    show_fixtures(now, std::make_integer_sequence<uint8_t, PILLAR_COUNT>{});
    show_plates(now, std::make_integer_sequence<uint8_t, PLATE_COUNT>{});
    // The picture's rows are found by a 16-bit offset: indexing the array takes a wide multiply.
    uint16_t const layout = (uint16_t)(BEAMS.picture[now] * BEAM.height);
    overlay_copy_rows(BEAM, reinterpret_cast<uint8_t const PROGMEM*>(BEAMS.layout) + layout,
                      reinterpret_cast<uint8_t const PROGMEM*>(BEAMS.rows));
}

// Out of line: every turning mirror shares it.
RPG_NOINLINE void turn_mirror(uint8_t mirror) {
    game.transient_bits.toggle_flag(mirror);
    if(state() == SOLUTION)
        solve_room();
    else
        sfx_play(game.transient_bits.get_flag(mirror) ? SFX_LEVER_ON : SFX_LEVER_OFF);
}

// Out of line: every plate shares it.
RPG_NOINLINE void step_plate(uint8_t plate) {
    game.transient_bits.toggle_flag((uint16_t)(PLATE_BIT + plate));
    if(state() == SOLUTION)
        solve_room();
    else
        sfx_play(game.transient_bits.get_flag((uint16_t)(PLATE_BIT + plate)) ? SFX_PLATE_DOWN
                                                                             : SFX_PLATE_UP);
}

} // namespace mirror_room
