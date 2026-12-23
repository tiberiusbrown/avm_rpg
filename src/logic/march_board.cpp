#include "logic/march_board.h"

#include "dialog.h"
#include "hazard.h"
#include "logic/sliding_blocks.h"
#include "logic/story.h"
#include "npc.h"
#include "sfx.h"
#include "tile_ids.h"
#include <string.h>

// Declared and never defined. A layout that breaks its board's rules reaches this call while the
// boards are worked out at compile time, which fails to compile.
void march_board_layout_is_wrong();

namespace march_board {

namespace {

// The boards, as the maps draw them (tests/test_march_board.cpp compares the two):
//   # solid           . floor          , floor that neither of them marches onto
//   ^ > v <  spouts, and s, the spout that the valve plate V shuts
//   B Sir Bertram     L Linnet         w a web
//   1 a plate         x the gate that the plate holds open
//   E where the traveler comes in      G the way on
// The tarn's first jet teaches the rest: it fills the only way in, Sir Bertram waits beside the
// entrance, and the plate behind him shuts it.
constexpr char const* TARN[] = {
    "##,G,####", ".>.....##", "......#..", ".##......", ".......<.",
    "..#V...#.", "s........", "#,B,,,,##", "##,E#####",
};
constexpr char const* TOR[] = {
    "#####G####", "#####x####", "##1.......", ".....#...#", ".#v....^#.",
    "....#>..B.", "##........", "##........", "##,E,#####",
};
constexpr char const* CRAG[] = {
    "######,G,##", "#....w....#", "#B#..#.....", "...w.##v...",
    "...<.......", ".#.....v..#", "##...#...##", "##,E,######",
};
constexpr char const* STRAND[] = {
    "#####G####", "#####x####", "#.1......#", "##.>.#.#..", ".....##...",
    ".v#.......", "..#..>.L..", "#..B....##", "###,E,####",
};

constexpr bool one_of(char mark, char const* marks) {
    for(; *marks; ++marks)
        if(*marks == mark)
            return true;
    return false;
}

template <unsigned ROWS>
constexpr Board read_board(TileRegion region, char const* const (&layout)[ROWS]) {
    Board board{};
    board.area = region.origin.area;
    board.x = region.origin.x;
    board.y = region.origin.y;
    if(ROWS != region.height || region.width > 16 || ROWS > BOARD_ROWS)
        march_board_layout_is_wrong();
    for(uint8_t* cell : {&board.start[0], &board.start[1], &board.plate, &board.gate, &board.valve,
                         &board.goal, &board.web[0], &board.web[1], &board.spout[0],
                         &board.spout[1], &board.spout[2]})
        *cell = NO_CELL;
    uint8_t webs = 0, spouts = 0;
    for(uint8_t y = 0; y < ROWS; ++y)
        for(uint8_t x = 0; x < region.width; ++x) {
            char const mark = layout[y][x];
            uint8_t const cell = (uint8_t)(y << 4 | x);
            if(mark == 'B')
                board.start[PIECE_BERTRAM] = cell;
            else if(mark == 'L')
                board.start[PIECE_LINNET] = cell;
            else if(mark == '1')
                board.plate = cell;
            else if(mark == 'x')
                board.gate = cell;
            else if(mark == 'V')
                board.valve = cell;
            else if(mark == 'G')
                board.goal = cell;
            else if(mark == 'w')
                board.web[webs++] = cell;
            if(one_of(mark, "^>v<s")) {
                board.spout[spouts] = cell;
                board.blows[spouts++] = mark == '^'   ? NORTH
                                        : mark == 'v' ? SOUTH
                                        : mark == '<' ? WEST
                                                      : EAST;
            } else if(one_of(mark, ".,BL1xVwEG")) {
                board.floor[y] |= (uint16_t)(1u << x);
            } else if(mark != '#') {
                march_board_layout_is_wrong();
            }
        }
    // The valve shuts the first spout, so a board with one lists that spout first.
    if(board.valve != NO_CELL) {
        uint8_t first = 0;
        while(layout[board.spout[first] >> 4][board.spout[first] & 15] != 's')
            ++first;
        uint8_t const cell = board.spout[first], blows = board.blows[first];
        board.spout[first] = board.spout[0];
        board.blows[first] = board.blows[0];
        board.spout[0] = cell;
        board.blows[0] = blows;
    }
    return board;
}

template <unsigned ROWS> constexpr ClearRows read_clear(char const* const (&layout)[ROWS]) {
    ClearRows clear{};
    for(uint8_t y = 0; y < ROWS; ++y)
        for(uint8_t x = 0; layout[y][x]; ++x)
            if(one_of(layout[y][x], ",VEG"))
                clear.rows[y] |= (uint16_t)(1u << x);
    return clear;
}

// In transient_bits. A visit starts with every byte clear, so each byte holds the difference from
// how the board is set out.
constexpr uint8_t PIECE_BYTE = 0; // One for each piece: its cell, exclusive-or where it starts.
constexpr uint8_t BOARD_BYTE = 2; // Bits 0-1 torn webs, 2 the valve, 4-5 and 6-7 the facings.
constexpr uint8_t STEPS_BYTE = 3; // On the march: 1 + the steps still to go, MARCH_PIXELS each.
constexpr uint8_t MARCH_BYTE = 4; // Bit 0 the piece, 1-2 the direction, 3-7 the ticks below.
constexpr uint8_t BODY_BYTE = 5;  // One for each piece: 1 + its manual actor.
constexpr uint8_t SAID_BYTE = 7;
static_assert(RPG_TRANSIENT_BITS >= 8 * (SAID_BYTE + 1) && WEB_LIMIT == 2 && PIECE_LIMIT == 2);
constexpr uint8_t VALVE_BIT = 4;
constexpr uint8_t SAID_ORDER = 1, WAS_FLAT = 2, SAID_FINE = 4, JET_HITS = 8;

constexpr uint8_t MARCH_PIXELS = 2, CELL_STEPS = TILE / MARCH_PIXELS;
// The ticks of a march count down from FLAT_TICKS while he lies on the floor. At ON_FEET he is done
// with the cell that he stands in, and 0 means that he walks, or has only just come to a cell.
constexpr uint8_t ON_FEET = 1, FLAT_TICKS = ON_FEET + 18;
static_assert(FLAT_TICKS < 32 && 15 * CELL_STEPS < 255);

uint8_t state_byte(uint8_t index) {
    return game.transient_bits.read_byte(index);
}

void write_state(uint8_t index, uint8_t value) {
    game.transient_bits.write_byte(index, value);
}

constexpr uint8_t beyond(uint8_t cell, DIRECTION dir) {
    if(dir == NORTH)
        return cell < 16 ? NO_CELL : (uint8_t)(cell - 16);
    if(dir == SOUTH)
        return (cell >> 4) == BOARD_ROWS - 1 ? NO_CELL : (uint8_t)(cell + 16);
    if(dir == EAST)
        return (cell & 15) == 15 ? NO_CELL : (uint8_t)(cell + 1);
    return (cell & 15) ? (uint8_t)(cell - 1) : NO_CELL;
}

// The cell that one on the march has last come to, when the march ends at `cell`.
uint8_t cell_on_march(uint8_t cell) {
    DIRECTION const back = (DIRECTION)((state_byte(MARCH_BYTE) >> 1 ^ 2) & 3);
    uint8_t const left = (uint8_t)(state_byte(STEPS_BYTE) - 1);
    for(uint8_t steps = 0; steps < left; steps += CELL_STEPS)
        cell = beyond(cell, back);
    return cell;
}

// A board as it stands: its layout, with the two where they are and the cells that the traveler's
// foot touches. Everything is read once, because single reads of flash are slow.
struct Setting : Board {
    uint8_t at[PIECE_LIMIT]; // Where each of them is now, or NO_CELL for one who is away.
    uint8_t torn;            // The BOARD_BYTE.
    uint8_t foot_left, foot_right, foot_top, foot_bottom;
    uint8_t foot; // The cell under the middle of the foot, or NO_CELL.
    bool open;    // For good.

    bool foot_on(uint8_t cell) const {
        uint8_t const column = cell & 15, row = cell >> 4;
        return column >= foot_left && column <= foot_right && row >= foot_top &&
               row <= foot_bottom;
    }

    bool held(uint8_t cell) const {
        return cell != NO_CELL && (cell == at[0] || cell == at[1]);
    }

    // The gate stands open while its plate is held or somebody is in it.
    bool gate_open() const {
        return open || held(plate) || foot == plate || held(gate) || foot_on(gate);
    }

    bool web_whole(uint8_t index) const {
        return !open && web[index] != NO_CELL && !(torn >> index & 1);
    }

    // Whether nothing of the board's own fills a cell.
    bool clear(uint8_t cell) const {
        return cell != NO_CELL && (floor[cell >> 4] >> (cell & 15) & 1) &&
               !(cell == gate && !gate_open()) && !(cell == web[0] && web_whole(0)) &&
               !(cell == web[1] && web_whole(1));
    }
};

RPG_NOINLINE void read_setting(uint8_t board, Setting& set) {
    memcpy_P(static_cast<Board*>(&set), &BOARDS[board], sizeof(Board));
    set.open = solved(board);
    set.torn = state_byte(BOARD_BYTE);
    uint8_t const moving = state_byte(STEPS_BYTE) ? state_byte(MARCH_BYTE) & 1 : PIECE_LIMIT;
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i) {
        // From here `start` holds where each of them stands, or comes to rest.
        set.start[i] ^= state_byte((uint8_t)(PIECE_BYTE + i));
        if(!present(board, i))
            set.start[i] = NO_CELL;
        set.at[i] = i == moving ? cell_on_march(set.start[i]) : set.start[i];
    }
    auto column = [&](uint8_t dx) {
        return (uint8_t)(((game.player.x + dx) >> TILE_SHIFT) - set.x);
    };
    auto row = [&](uint8_t dy) {
        return (uint8_t)(((game.player.y + dy) >> TILE_SHIFT) - set.y);
    };
    set.foot_left = column(FOOT_LEFT);
    set.foot_right = column(FOOT_RIGHT);
    set.foot_top = row(FOOT_TOP);
    set.foot_bottom = row(FOOT_BOTTOM);
    uint8_t const x = column(FOOT_CENTER_X), y = row(FOOT_CENTER_Y);
    set.foot = x < 16 && y < BOARD_ROWS ? (uint8_t)(y << 4 | x) : NO_CELL;
}

TilePos tile_at(Board const& set, uint8_t cell) {
    return {set.area, (uint8_t)(set.x + (cell & 15)), (uint8_t)(set.y + (cell >> 4))};
}

constexpr uint8_t PROGMEM JET_TILES[4] = {CAVE_TILE_STEAM_VERTICAL, CAVE_TILE_STEAM_HORIZONTAL,
                                         CAVE_TILE_WIND_VERTICAL, CAVE_TILE_WIND_HORIZONTAL};

// Runs each jet from its spout to whatever stops it, and shows it on the way. Every frame with a
// board in view does this, so whatever stops a jet is taken out of the floor's bits first, and the
// jet's tiles go straight into the cache. Returns whether a jet blows against Sir Bertram.
RPG_NOINLINE bool show_jets(Setting& set, bool wind) {
    auto stop_at = [&](uint8_t cell) {
        if(cell != NO_CELL)
            set.floor[cell >> 4] &= (uint16_t)~(1u << (cell & 15));
    };
    if(!set.gate_open())
        stop_at(set.gate);
    for(uint8_t i = 0; i < WEB_LIMIT; ++i)
        if(set.web_whole(i))
            stop_at(set.web[i]);
    stop_at(set.at[PIECE_BERTRAM]);
    for(uint8_t row = set.foot_top;; row = set.foot_bottom) {
        if(row < BOARD_ROWS) {
            if(set.foot_left < 16)
                stop_at((uint8_t)(row << 4 | set.foot_left));
            if(set.foot_right < 16)
                stop_at((uint8_t)(row << 4 | set.foot_right));
        }
        if(row == set.foot_bottom)
            break;
    }

    uint8_t tiles[2];
    memcpy_P(tiles, &JET_TILES[wind ? 2 : 0], sizeof(tiles));
    uint8_t const linnet = set.at[PIECE_LINNET], bertram = set.at[PIECE_BERTRAM];
    bool hits = false;
    for(uint8_t i = 0; i < SPOUT_LIMIT; ++i) {
        uint8_t cell = set.spout[i];
        if(cell == NO_CELL || (!i && (set.torn & VALVE_BIT)))
            continue;
        uint8_t dir = set.blows[i];
        bool turned = false;
        uint8_t x = (uint8_t)(set.x + (cell & 15) - cache.origin_tx),
                y = (uint8_t)(set.y + (cell >> 4) - cache.origin_ty);
        uint16_t column = (uint16_t)(1u << (cell & 15));
        for(;;) {
            // Past the board's edge there is no bit of floor, or no row.
            if(dir == NORTH) {
                cell -= 16;
                --y;
            } else if(dir == SOUTH) {
                cell += 16;
                ++y;
            } else if(dir == EAST) {
                ++cell;
                ++x;
                column <<= 1;
            } else {
                --cell;
                --x;
                column >>= 1;
            }
            uint8_t const row = cell >> 4;
            if(row >= BOARD_ROWS || !(set.floor[row] & column)) {
                hits |= cell == bertram;
                break;
            }
            if(cell == linnet) {
                uint8_t const leaves = piece_facing(PIECE_LINNET);
                if(turned || !((leaves ^ dir) & 1))
                    break;
                turned = true;
                dir = leaves;
                continue;
            }
            if(x < CACHE_WIDTH && y < CACHE_HEIGHT)
                cache.tiles[y * CACHE_WIDTH + x] = tiles[dir & 1];
        }
    }
    note_tile_edit();
    return hits;
}

constexpr uint8_t PROGMEM ROWS_OF[PIECE_LIMIT] = {BERTRAM_ROW, LINNET_ROW};

// Keeps each of them in the actor pool as a body that nothing walks through, which the board moves.
RPG_NOINLINE void show_pieces(Setting const& set) {
    uint8_t const march = state_byte(MARCH_BYTE);
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i) {
        uint8_t const body = state_byte((uint8_t)(BODY_BYTE + i));
        NPC_ID id = (NPC_ID)(NPC_MANUAL_FIRST + body - 1);
        Npc* npc = body ? npc_find(id) : nullptr;
        uint8_t const cell = set.start[i];
        if(cell == NO_CELL) {
            if(npc)
                npc_static_retire(id);
            write_state((uint8_t)(BODY_BYTE + i), 0);
            continue;
        }
        if(!npc) {
            id = npc_static_spawn({{0, 0}, (uint8_t)(NPC_STATIC_ACTOR | ROWS_OF[i])});
            if(!id)
                continue; // The pool has no room for now.
            write_state((uint8_t)(BODY_BYTE + i), (uint8_t)(id - NPC_MANUAL_FIRST + 1));
            npc = npc_find(id);
        }
        uint16_t x = (uint16_t)((set.x + (cell & 15)) * TILE),
                 y = (uint16_t)((set.y + (cell >> 4)) * TILE);
        uint8_t const steps = (march & 1) == i ? state_byte(STEPS_BYTE) : 0;
        uint8_t const left = steps ? (uint8_t)(steps - 1) : 0;
        bool const flat = steps && (march >> 3) > ON_FEET;
        DIRECTION const facing = piece_facing(i);
        uint8_t const pixels = (uint8_t)(left * MARCH_PIXELS);
        if(facing == NORTH)
            y += pixels;
        else if(facing == EAST)
            x -= pixels;
        else if(facing == SOUTH)
            y -= pixels;
        else
            x += pixels;
        npc->actor = {x, y, facing, (uint8_t)(left && !flat)};
        npc->waypoint = flat ? (uint8_t)NPC_STATIC_BERTRAM_FLAT
                             : (uint8_t)(NPC_STATIC_ACTOR | ROWS_OF[i]);
    }
}

// The words that go with a march, each once in a visit, and only where the player learns the rule.
RPG_NOINLINE void say(uint8_t board, uint8_t which) {
    uint8_t const said = state_byte(SAID_BYTE);
    if(said & which)
        return;
    write_state(SAID_BYTE, said | which);
    if(which == SAID_FINE)
        dialog::unbeatable::board_fine();
    else if(board == BOARD_TARN)
        dialog::unbeatable::board_order();
}

} // namespace

constexpr Board PROGMEM BOARDS[BOARD_COUNT] = {
    read_board(REGIONS[BOARD_TARN], TARN), read_board(REGIONS[BOARD_TOR], TOR),
    read_board(REGIONS[BOARD_CRAG], CRAG), read_board(REGIONS[BOARD_STRAND], STRAND)};

constexpr ClearRows PROGMEM KEPT_CLEAR[BOARD_COUNT] = {read_clear(TARN), read_clear(TOR),
                                                       read_clear(CRAG), read_clear(STRAND)};

static constexpr FLAG PROGMEM OPEN_FLAGS[BOARD_COUNT] = {
    FLAG_BERTRAM_TARN_OPEN, FLAG_BERTRAM_TOR_OPEN, FLAG_BERTRAM_CRAG_OPEN,
    FLAG_BERTRAM_STRAND_OPEN};

bool solved(uint8_t board) {
    return game.get_flag((FLAG)OPEN_FLAGS[board]);
}

// Sir Bertram is at a site from when he sets out until its creatures are beaten. He goes into the
// strand's cave alone, and nobody finds him there before his sister does.
bool present(uint8_t board, uint8_t piece) {
    if(board == BOARD_STRAND)
        return game.get_flag(FLAG_BERTRAM_LINNET) && !game.get_flag(FLAG_BERTRAM_STRAND_CLEAR);
    return piece == PIECE_BERTRAM && game.get_flag(FLAG_BERTRAM_HIRED) &&
           !bertram_site_cleared(board);
}

uint8_t piece_cell(uint8_t board, uint8_t piece) {
    return (uint8_t)(state_byte((uint8_t)(PIECE_BYTE + piece)) ^ BOARDS[board].start[piece]);
}

DIRECTION piece_facing(uint8_t piece) {
    return (DIRECTION)((state_byte(BOARD_BYTE) >> (4 + 2 * piece) & 3) ^ SOUTH);
}

bool marching() {
    return state_byte(STEPS_BYTE) != 0;
}

RPG_NOINLINE uint8_t landing(uint8_t board, uint8_t piece, DIRECTION dir) {
    Setting set;
    read_setting(board, set);
    uint8_t& cell = set.at[piece];
    for(;;) {
        uint8_t const next = beyond(cell, dir);
        if(next == NO_CELL || set.held(next) || set.foot_on(next) ||
           (KEPT_CLEAR[board].rows[next >> 4] >> (next & 15) & 1))
            return cell;
        bool const web = (next == set.web[0] && set.web_whole(0)) ||
                         (next == set.web[1] && set.web_whole(1));
        if(!web && !set.clear(next))
            return cell;
        cell = next;
        if(web)
            return cell;
    }
}

RPG_NOINLINE void show(uint8_t board) {
    Setting set;
    read_setting(board, set);
    show_pieces(set);
    if(set.valve != NO_CELL && (set.open || (set.torn & VALVE_BIT)))
        set_tile(tile_at(set, set.valve), CAVE_TILE_PRESSURE_PLATE_DOWN);
    if(set.plate != NO_CELL && (set.open || set.held(set.plate) || set.foot == set.plate))
        set_tile(tile_at(set, set.plate), CAVE_TILE_PRESSURE_PLATE_DOWN);
    if(set.gate != NO_CELL && set.gate_open()) {
        TilePos const at = tile_at(set, set.gate);
        set_tile(at, cached_tile(at) == CAVE_TILE_GATE_FRONT ? CAVE_TILE_GATE_FRONT_OPEN
                                                             : CAVE_TILE_GATE_SIDE_OPEN);
    }
    for(uint8_t i = 0; i < WEB_LIMIT; ++i)
        if(set.web[i] != NO_CELL && !set.web_whole(i))
            set_tile(tile_at(set, set.web[i]), CAVE_TILE_FLOOR_B);
    if(!set.open) {
        bool const hits = show_jets(set, board == BOARD_TOR);
        if(marching()) {
            uint8_t const said = state_byte(SAID_BYTE);
            write_state(SAID_BYTE, hits ? said | JET_HITS : said & (uint8_t)~JET_HITS);
        }
    }
}

// The end of a march: what they walked into, and what they stand on.
RPG_NOINLINE static void arrive(uint8_t board, uint8_t piece) {
    write_state(STEPS_BYTE, 0);
    uint8_t const cell = piece_cell(board, piece);
    for(uint8_t i = 0; i < WEB_LIMIT; ++i)
        if(BOARDS[board].web[i] == cell && !(state_byte(BOARD_BYTE) >> i & 1)) {
            write_state(BOARD_BYTE, (uint8_t)(state_byte(BOARD_BYTE) | 1 << i));
            sfx_play(SFX_SMASH);
            return;
        }
    if(BOARDS[board].plate == cell)
        sfx_play(SFX_PLATE_DOWN, SFX_GRIND_OPEN);
}

// One frame of a march. A jet bowls Sir Bertram over on each cell of it that he comes to, the last
// one included. The jet stops at him there, so what tells is that it blows against him.
RPG_NOINLINE static void march_on(uint8_t board) {
    uint8_t const march = state_byte(MARCH_BYTE), piece = march & 1, ticks = march >> 3;
    uint8_t const left = (uint8_t)(state_byte(STEPS_BYTE) - 1);
    hold_player();
    if(ticks > ON_FEET) {
        write_state(MARCH_BYTE, (uint8_t)(march - 8));
        return;
    }
    if(!ticks && !(left % CELL_STEPS) && piece == PIECE_BERTRAM &&
       (state_byte(SAID_BYTE) & JET_HITS)) {
        write_state(MARCH_BYTE, (uint8_t)(march | FLAT_TICKS << 3));
        write_state(SAID_BYTE, state_byte(SAID_BYTE) | WAS_FLAT);
        sfx_play(SFX_STRIKE);
        return;
    }
    if(!left) {
        arrive(board, piece);
        return;
    }
    write_state(MARCH_BYTE, march & 7);
    write_state(STEPS_BYTE, left);
}

// The plates under the traveler's foot, and the way on, which opens the board for good.
RPG_NOINLINE static void step(uint8_t board) {
    uint8_t const foot_x = (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                  foot_y = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
    if((foot_x == game.previous_player_tile.x && foot_y == game.previous_player_tile.y) ||
       solved(board))
        return;
    auto cell_of = [&](uint8_t x, uint8_t y) {
        x = (uint8_t)(x - BOARDS[board].x);
        y = (uint8_t)(y - BOARDS[board].y);
        return x < 16 && y < BOARD_ROWS ? (uint8_t)(y << 4 | x) : NO_CELL;
    };
    uint8_t const now = cell_of(foot_x, foot_y),
                  before = cell_of(game.previous_player_tile.x, game.previous_player_tile.y);
    if(now == NO_CELL)
        return;
    if(now == BOARDS[board].goal) {
        game.set_flag((FLAG)OPEN_FLAGS[board]);
        sfx_play(SFX_LEVER_ON);
    } else if(now == BOARDS[board].valve && !(state_byte(BOARD_BYTE) & VALVE_BIT)) {
        write_state(BOARD_BYTE, state_byte(BOARD_BYTE) | VALVE_BIT);
        sfx_play(SFX_PLATE_DOWN);
    } else if(now == BOARDS[board].plate) {
        sfx_play(SFX_PLATE_DOWN, SFX_GRIND_OPEN);
    } else if(before == BOARDS[board].plate) {
        sfx_play(SFX_PLATE_UP, SFX_GRIND_CLOSE);
    }
}

RPG_NOINLINE void advance(uint8_t board) {
    if(marching())
        march_on(board);
    else
        step(board);
}

RPG_NOINLINE static void order(uint8_t board, uint8_t piece) {
    if(solved(board)) {
        if(piece == PIECE_BERTRAM)
            dialog::unbeatable::board_door();
        else
            dialog::unbeatable::board_door_linnet();
        return;
    }
    DIRECTION const dir = game.player.facing;
    uint8_t const from = piece_cell(board, piece), to = landing(board, piece, dir);
    bool const turns = piece == PIECE_LINNET && piece_facing(piece) != dir;
    if(from == to && !turns) {
        sfx_play(SFX_ERROR);
        return;
    }
    if(piece == PIECE_BERTRAM)
        say(board, SAID_ORDER);
    uint8_t const shift = (uint8_t)(4 + 2 * piece), kept = state_byte(BOARD_BYTE);
    write_state(BOARD_BYTE, (uint8_t)((kept & ~(3 << shift)) | (dir ^ SOUTH) << shift));
    uint8_t const start = BOARDS[board].start[piece];
    write_state((uint8_t)(PIECE_BYTE + piece), (uint8_t)(to ^ start));
    uint8_t const cells = (dir & 1) ? (uint8_t)((to & 15) > (from & 15) ? to - from : from - to)
                                    : (uint8_t)((to > from ? to - from : from - to) >> 4);
    write_state(MARCH_BYTE, (uint8_t)(piece | dir << 1 | ON_FEET << 3));
    write_state(STEPS_BYTE, cells ? (uint8_t)(1 + cells * CELL_STEPS) : 0);
    if(BOARDS[board].plate == from && cells)
        sfx_play(SFX_PLATE_UP, SFX_GRIND_CLOSE);
    else
        sfx_play(SFX_STEP);
}

RPG_NOINLINE void interact(uint8_t board) {
    if(marching())
        return;
    if((state_byte(SAID_BYTE) & (WAS_FLAT | SAID_FINE)) == WAS_FLAT && board == BOARD_TARN)
        say(board, SAID_FINE);
    TilePos const tile = faced_cell();
    uint8_t const x = (uint8_t)(tile.x - BOARDS[board].x), y = (uint8_t)(tile.y - BOARDS[board].y);
    if(x >= 16 || y >= BOARD_ROWS)
        return;
    uint8_t const faced = (uint8_t)(y << 4 | x);
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i)
        if(present(board, i) && piece_cell(board, i) == faced) {
            game.can_interact = true;
            if(frame_pressed & BTN_A) {
                frame_pressed &= (uint8_t)~BTN_A;
                order(board, i);
            }
            return;
        }
}

} // namespace march_board
