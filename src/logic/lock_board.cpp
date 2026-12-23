#include "logic/lock_board.h"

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
void lock_board_layout_is_wrong();

namespace lock_board {

namespace {

// The locks, as the maps draw them (tests/test_lock_board.cpp compares the two):
//   # solid            . floor             ^ the archway between two rooms
//   a-d plates         A-D raised pins with the same marks, and 1-4 lowered ones
//   ~ the moat         R the raft          = the rail       O the cart on it
//   * the bell cord    x-z Bess's plates in the order that she walks to them, and _ her floor
//   E where the traveler comes in          G the way on
// The mill's first room teaches the rest: its plate lies in the only way on, in sight of its pin.
constexpr char const* MILL[] = {
    "#####G###", ".b.21c###", ".##.##...", "..#C.3ac.", "......#.#",
    "#######^#", "#######D#", "##..d...#", "##E######",
};
constexpr char const* LAKE[] = {
    "###G#####", "##.B.####", "b.~A1~~~~", "..2...c.~",
    "a#~##.##~", ".#~~AR~~C", "........#", "#######E#",
};
constexpr char const* QUARRY[] = {
    "########G", "######.#3", "###a.CA..", "=Ob=c1C=.", "A2....###", ".##.....#", "######E##",
};
constexpr char const* GRANARY[] = {
    "#______#.", "#_x_y_z#.", "##*#####G", ".....#...",
    ".#C##.B##", "1#B.3....", "...a.#...", "####E####",
};
constexpr char const* VAULT[] = {
    "________#.", "__x_y_z_#.", "####*####G", "..#.b#....",
    "..D..#2...", "#==dO3BA2#", "...#.#....", "E#########",
};

struct Rules {
    uint8_t first = NO_CELL, last = NO_CELL; // As in Board.
    char const* bess = "aaa";                // The marks of her plates.
};

template <unsigned ROWS>
constexpr Board read_board(TileRegion region, char const* const (&layout)[ROWS], Rules rules = {}) {
    Board board{};
    board.area = region.origin.area;
    board.x = region.origin.x;
    board.y = region.origin.y;
    if(ROWS != region.height || region.width > 16 || ROWS > BOARD_ROWS)
        lock_board_layout_is_wrong();
    for(uint8_t& cell : board.pin)
        cell = NO_CELL;
    for(uint8_t& cell : board.plate)
        cell = NO_CELL;
    for(uint8_t& cell : board.bess)
        cell = NO_CELL;
    board.goal = board.mover_start = board.cord = NO_CELL;
    board.first = rules.first;
    board.last = rules.last;
    auto in_moat = [&](uint8_t x, uint8_t y) {
        uint8_t const left = rules.first & 15, top = rules.first >> 4, right = rules.last & 15,
                      bottom = rules.last >> 4;
        return top != bottom && x >= left && x <= right && y >= top && y <= bottom &&
               (x == left || x == right || y == top || y == bottom);
    };
    uint8_t pins = 0, plates = 0;
    for(uint8_t y = 0; y < ROWS; ++y)
        for(uint8_t x = 0; x < region.width; ++x) {
            char const mark = layout[y][x];
            uint8_t const cell = (uint8_t)(y << 4 | x);
            bool const raised = mark >= 'A' && mark <= 'D';
            if(raised || (mark >= '1' && mark <= '4')) {
                board.pin[pins] = cell;
                board.pin_mark[pins] = (uint8_t)(mark - (raised ? 'A' : '1'));
                board.raised |= (uint8_t)(raised << pins);
                board.wet |= (uint8_t)(in_moat(x, y) << pins);
                ++pins;
            } else if(mark >= 'a' && mark <= 'd') {
                board.plate[plates] = cell;
                board.plate_mark[plates++] = (uint8_t)(mark - 'a');
            } else if(mark >= 'x' && mark <= 'z') {
                board.bess[mark - 'x'] = cell;
                board.bess_mark[mark - 'x'] = (uint8_t)(rules.bess[mark - 'x'] - 'a');
            } else if(mark == 'R' || mark == 'O') {
                board.mover = mark == 'R' ? MOVER_RAFT : MOVER_CART;
                board.mover_start = cell;
            } else if(mark == '*') {
                board.cord = cell;
            } else if(mark == 'G') {
                board.goal = cell;
            } else if(mark != '#' && mark != '.' && mark != '^' && mark != '~' && mark != '=' &&
                      mark != '_' && mark != 'E') {
                lock_board_layout_is_wrong();
            }
            if((mark == '~' || mark == 'R') && !in_moat(x, y))
                lock_board_layout_is_wrong();
        }
    return board;
}

constexpr FLAG PROGMEM OPEN_FLAGS[BOARD_COUNT] = {
    FLAG_BURGLAR_MILL_OPEN, FLAG_BURGLAR_LAKE_OPEN, FLAG_BURGLAR_QUARRY_OPEN,
    FLAG_BURGLAR_GRANARY_FIRST, FLAG_BURGLAR_GRANARY_OPEN};

// In transient_bits. A visit starts with every byte clear, which is how each lock is set out.
constexpr uint8_t PIN_BYTE = 0;   // Low half: flipped_marks(). High half: the marks on the move.
constexpr uint8_t MOVER_BYTE = 1; // The mover's cell, exclusive-or where it starts.
constexpr uint8_t STEPS_BYTE = 2; // Steps taken of the move that is under way, MOVE_PIXELS each.
constexpr uint8_t MOVE_BYTE = 3;  // Bits 0-1 the direction, 2-3 the MOVE, 4-7 ticks of the pins.
constexpr uint8_t BESS_BYTE = 4;  // Bits 0-1 her plate, BESS_SPOKE, and FOLLOWED.
constexpr uint8_t BESS_SPOKE = 16;
constexpr uint8_t FOLLOWED = 32;    // The traveler stands still, and the camera goes to what moves.
constexpr uint8_t BODY_BYTE = 5;    // Two: 1 + the manual actor of the mover, and of Bess.
constexpr uint8_t PRESSED_BYTE = 7; // 1 + the cell of the plate that the traveler stands on.
static_assert(RPG_TRANSIENT_BITS >= 8 * (PRESSED_BYTE + 1));

enum MOVE : uint8_t { MOVE_NONE, MOVE_MOVER, MOVE_BESS, MOVE_LOOK };

constexpr uint8_t MOVE_PIXELS = 2, CELL_STEPS = TILE / MOVE_PIXELS;
// The pins stand halfway for FLIP_HALF of the FLIP_TICKS that a flip takes.
constexpr uint8_t FLIP_TICKS = 15, FLIP_HALF = 8;
// Once Bess is on her plate a camera that followed her comes back to the pins, and only then do
// they move.
constexpr uint8_t LOOK_STEPS = 26;

uint8_t state_byte(uint8_t index) {
    return game.transient_bits.read_byte(index);
}

void write_state(uint8_t index, uint8_t value) {
    game.transient_bits.write_byte(index, value);
}

MOVE current_move() {
    return (MOVE)(state_byte(MOVE_BYTE) >> 2 & 3);
}

bool followed() {
    return state_byte(BESS_BYTE) & FOLLOWED;
}

void follow(bool on) {
    uint8_t const bess = state_byte(BESS_BYTE);
    write_state(BESS_BYTE, (uint8_t)(on ? bess | FOLLOWED : bess & ~FOLLOWED));
}

void set_move(MOVE move, DIRECTION dir) {
    write_state(MOVE_BYTE, (uint8_t)((state_byte(MOVE_BYTE) & 0xF0) | move << 2 | (dir & 3)));
    write_state(STEPS_BYTE, 0);
}

// The granary's two locks share one visit, and the state belongs to the first that is still shut.
bool live(uint8_t board) {
    return !solved(board) && (board != BOARD_VAULT || solved(BOARD_GRANARY));
}

// A lock as it stands. Everything is read once, because single reads of flash are slow.
struct Setting : Board {
    bool open, live;
    uint8_t flipped; // The PIN_BYTE.
    uint8_t at;      // The mover's cell, or NO_CELL.
    uint8_t foot_left, foot_right, foot_top, foot_bottom;

    bool foot_on(uint8_t cell) const {
        uint8_t const column = cell & 15, row = cell >> 4;
        return column >= foot_left && column <= foot_right && row >= foot_top && row <= foot_bottom;
    }

    // The cell that holds the whole foot, or NO_CELL while it lies across an edge.
    uint8_t foot() const {
        return foot_left == foot_right && foot_top == foot_bottom && foot_left < 16 &&
                       foot_top < BOARD_ROWS
                   ? (uint8_t)(foot_top << 4 | foot_left)
                   : NO_CELL;
    }

    bool up(uint8_t index) const {
        return !open && ((raised >> index ^ flipped >> pin_mark[index]) & 1) && pin[index] != at &&
               !foot_on(pin[index]);
    }

    bool shut(uint8_t cell) const {
        for(uint8_t i = 0; i < PIN_LIMIT; ++i)
            if(pin[i] == cell)
                return up(i);
        return false;
    }
};

RPG_NOINLINE void read_setting(uint8_t board, Setting& set) {
    memcpy_P(static_cast<Board*>(&set), &BOARDS[board], sizeof(Board));
    set.open = solved(board);
    set.live = live(board);
    set.flipped = set.live ? state_byte(PIN_BYTE) : 0;
    // In an open lock the cart stands at the end of its rail, out of the way.
    set.at = set.live ? (uint8_t)(set.mover_start ^ state_byte(MOVER_BYTE))
             : set.open && set.mover == MOVER_CART ? set.last
                                                   : set.mover_start;
    set.foot_left = (uint8_t)(((game.player.x + FOOT_LEFT) >> TILE_SHIFT) - set.x);
    set.foot_right = (uint8_t)(((game.player.x + FOOT_RIGHT) >> TILE_SHIFT) - set.x);
    set.foot_top = (uint8_t)(((game.player.y + FOOT_TOP) >> TILE_SHIFT) - set.y);
    set.foot_bottom = (uint8_t)(((game.player.y + FOOT_BOTTOM) >> TILE_SHIFT) - set.y);
}

// The way that the current runs at a cell of the moat.
DIRECTION current_at(Board const& set, uint8_t cell) {
    uint8_t const x = cell & 15, y = cell >> 4;
    if(y == (set.first >> 4) && x != (set.last & 15))
        return EAST;
    if(x == (set.last & 15) && y != (set.last >> 4))
        return SOUTH;
    return y == (set.last >> 4) && x != (set.first & 15) ? WEST : NORTH;
}

uint8_t beyond(uint8_t cell, DIRECTION dir) {
    return (uint8_t)(cell + (dir == NORTH ? -16 : dir == EAST ? 1 : dir == SOUTH ? 16 : -1));
}

// Whether the mover can go on from its cell, and which way: the raft with the current, and the cart
// the way that it was pushed.
bool mover_goes(Setting const& set, DIRECTION& dir) {
    if(set.mover == MOVER_RAFT) {
        dir = current_at(set, set.at);
        // It waits for the traveler to step off.
        return !set.foot_on(set.at) && !set.shut(beyond(set.at, dir));
    }
    return set.at != (dir == WEST ? set.first : set.last) && !set.shut(beyond(set.at, dir));
}

PixelPos pixels(Board const& set, uint8_t cell) {
    return {(uint16_t)((set.x + (cell & 15)) * TILE), (uint16_t)((set.y + (cell >> 4)) * TILE)};
}

// Whether the middle of a tile's square is in the picture.
bool in_view(PixelPos at) {
    return (uint16_t)(at.x + TILE / 2 - camera.x) < DISPLAY_TILE_WIDTH * TILE &&
           (uint16_t)(at.y + TILE / 2 - camera.y) < DISPLAY_TILE_HEIGHT * TILE;
}

// The pins with a mark change places. The traveler walks on if half of them or more are in the
// picture. Otherwise he stands still, and the camera shows them.
RPG_NOINLINE void flip(Setting const& set, uint8_t mark) {
    uint8_t const bit = (uint8_t)(1 << mark), pins = state_byte(PIN_BYTE);
    write_state(PIN_BYTE, (uint8_t)((pins ^ bit) | bit << 4));
    write_state(MOVE_BYTE, (uint8_t)((state_byte(MOVE_BYTE) & 15) | FLIP_TICKS << 4));
    int8_t seen = 0;
    for(uint8_t i = 0; i < PIN_LIMIT; ++i)
        if(set.pin[i] != NO_CELL && set.pin_mark[i] == mark)
            seen += in_view(pixels(set, set.pin[i])) ? 1 : -1;
    // The camera does not leave a cart that it follows to its last plate.
    if(seen < 0 || current_move() == MOVE_NONE)
        follow(seen < 0);
    sfx_play(SFX_PLATE_DOWN, SFX_GRIND_OPEN);
}

int8_t clamped(int16_t value, int8_t limit) {
    return value > limit ? limit : value < -limit ? (int8_t)-limit : (int8_t)value;
}

// The camera goes with what moves, no further than keeps the traveler in the picture.
void watch(PixelPos at) {
    camera_watch(clamped((int16_t)(at.x - game.player.x), 52),
                 clamped((int16_t)(at.y - game.player.y), 24));
}

// The camera shows the pins that are on the move: the middle of the ones with their marks.
RPG_NOINLINE void watch_pins(Setting const& set) {
    uint8_t left = 15, right = 0, top = 15, bottom = 0;
    for(uint8_t i = 0; i < PIN_LIMIT; ++i) {
        if(set.pin[i] == NO_CELL || !(set.flipped >> 4 >> set.pin_mark[i] & 1))
            continue;
        uint8_t const x = set.pin[i] & 15, y = set.pin[i] >> 4;
        left = x < left ? x : left;
        right = x > right ? x : right;
        top = y < top ? y : top;
        bottom = y > bottom ? y : bottom;
    }
    if(left <= right)
        watch({(uint16_t)(set.x * TILE + (left + right) * (TILE / 2)),
               (uint16_t)(set.y * TILE + (top + bottom) * (TILE / 2))});
}

void shift(PixelPos& at, DIRECTION dir, uint8_t by) {
    if(dir == NORTH)
        at.y -= by;
    else if(dir == EAST)
        at.x += by;
    else if(dir == SOUTH)
        at.y += by;
    else
        at.x -= by;
}

// Bess steps back from her plate, walks along behind the grille, and steps down onto the next.
struct BessWalk {
    PixelPos at;
    DIRECTION facing;
    bool there;
};

RPG_NOINLINE BessWalk bess_walk(Setting const& set) {
    uint8_t const from = bess_plate(), to = (uint8_t)(from == 2 ? 0 : from + 1);
    uint8_t steps = state_byte(STEPS_BYTE);
    BessWalk walk{pixels(set, set.bess[from]), SOUTH, false};
    if(current_move() == MOVE_LOOK) {
        walk.at = pixels(set, set.bess[to]);
        return walk;
    }
    if(current_move() != MOVE_BESS)
        return walk;
    if(steps < CELL_STEPS) {
        walk.at.y -= steps * MOVE_PIXELS;
        walk.facing = NORTH;
        return walk;
    }
    steps -= CELL_STEPS;
    uint8_t const x = set.bess[from] & 15, goal = set.bess[to] & 15;
    uint8_t const across = (uint8_t)((goal > x ? goal - x : x - goal) * CELL_STEPS);
    walk.at.y -= TILE;
    walk.facing = goal > x ? EAST : WEST;
    if(steps < across) {
        shift(walk.at, walk.facing, (uint8_t)(steps * MOVE_PIXELS));
        return walk;
    }
    walk.at.x = pixels(set, set.bess[to]).x;
    walk.facing = SOUTH;
    steps -= across;
    walk.there = steps >= CELL_STEPS;
    walk.at.y += walk.there ? TILE : steps * MOVE_PIXELS;
    return walk;
}

// Keeps a body in the actor pool for the mover on its way, or for Bess.
RPG_NOINLINE void show_body(uint8_t which, PixelPos at, uint8_t frame, DIRECTION facing,
                            bool walking) {
    uint8_t const body = state_byte((uint8_t)(BODY_BYTE + which));
    NPC_ID id = (NPC_ID)(NPC_MANUAL_FIRST + body - 1);
    Npc* npc = body ? npc_find(id) : nullptr;
    if(!npc) {
        id = npc_static_spawn({at, frame});
        if(!id)
            return; // The pool has no room for now.
        write_state((uint8_t)(BODY_BYTE + which), (uint8_t)(id - NPC_MANUAL_FIRST + 1));
        npc = npc_find(id);
    }
    npc->actor = {at.x, at.y, facing, (uint8_t)walking};
    npc->waypoint = frame;
}

void hide_body(uint8_t which) {
    uint8_t const body = state_byte((uint8_t)(BODY_BYTE + which));
    if(!body)
        return;
    npc_static_retire((NPC_ID)(NPC_MANUAL_FIRST + body - 1));
    write_state((uint8_t)(BODY_BYTE + which), 0);
}

// The camera goes along only with what is, or gets, out of the picture.
void watch_mover(PixelPos at) {
    if(!followed() && in_view(at))
        return;
    follow(true);
    hold_player();
    watch(at);
}

// The end of the move: the mover is in the next cell, and rolls over whatever is there.
RPG_NOINLINE void mover_arrives(Setting& set, DIRECTION dir) {
    set.at = beyond(set.at, dir);
    write_state(MOVER_BYTE, (uint8_t)(set.at ^ set.mover_start));
    if(set.mover == MOVER_CART)
        for(uint8_t i = 0; i < PLATE_LIMIT; ++i)
            if(set.plate[i] == set.at) {
                flip(set, set.plate_mark[i]);
                set.flipped = state_byte(PIN_BYTE);
            }
    if(mover_goes(set, dir)) {
        set_move(MOVE_MOVER, dir);
        return;
    }
    set_move(MOVE_NONE, STILL);
    sfx_play(set.mover == MOVER_CART ? SFX_CLASH : SFX_WATER_PLIP);
}

RPG_NOINLINE void move_on(Setting& set) {
    // What the cart or Bess does to the pins must not find him already past them. The raft only
    // goes where he cannot walk.
    if(set.mover != MOVER_RAFT)
        hold_player();
    uint8_t const steps = (uint8_t)(state_byte(STEPS_BYTE) + 1);
    MOVE const move = current_move();
    write_state(STEPS_BYTE, steps);
    if(move == MOVE_MOVER) {
        DIRECTION const dir = (DIRECTION)(state_byte(MOVE_BYTE) & 3);
        PixelPos at = pixels(set, set.at);
        shift(at, dir, (uint8_t)(steps * MOVE_PIXELS));
        watch_mover(at);
        if(steps >= CELL_STEPS)
            mover_arrives(set, dir);
        return;
    }
    if(move == MOVE_BESS) {
        BessWalk const walk = bess_walk(set);
        watch_mover(walk.at);
        if(!walk.there)
            return;
        if(followed()) {
            set_move(MOVE_LOOK, SOUTH);
            return;
        }
    } else {
        camera_watch(0, TILE / 2);
        if(steps < LOOK_STEPS)
            return;
    }
    uint8_t const next = (uint8_t)(bess_plate() == 2 ? 0 : bess_plate() + 1);
    write_state(BESS_BYTE, (uint8_t)((state_byte(BESS_BYTE) & 0xFC) | next));
    set_move(MOVE_NONE, STILL);
    flip(set, set.bess_mark[next]);
}

// The traveler has walked through: every pin goes down for good, and what moved goes back.
RPG_NOINLINE void open_lock(uint8_t board) {
    hide_body(0);
    hide_body(1);
    for(uint8_t i = 0; i <= PRESSED_BYTE; ++i)
        write_state(i, 0);
    game.set_flag((FLAG)OPEN_FLAGS[board]);
    sfx_play(SFX_LEVER_ON, SFX_GRIND_OPEN);
}

} // namespace

constexpr Board PROGMEM BOARDS[BOARD_COUNT] = {
    read_board(REGIONS[BOARD_MILL], MILL),
    read_board(REGIONS[BOARD_LAKE], LAKE, {.first = 0x22, .last = 0x58}),
    read_board(REGIONS[BOARD_QUARRY], QUARRY, {.first = 0x30, .last = 0x37}),
    read_board(REGIONS[BOARD_GRANARY], GRANARY, {.bess = "acb"}),
    read_board(REGIONS[BOARD_VAULT], VAULT, {.first = 0x51, .last = 0x58, .bess = "acd"})};

bool solved(uint8_t board) {
    return game.get_flag((FLAG)OPEN_FLAGS[board]);
}

bool busy() {
    return state_byte(MOVE_BYTE) >> 2 != 0;
}

uint8_t flipped_marks() {
    return state_byte(PIN_BYTE) & 15;
}

uint8_t mover_cell(uint8_t board) {
    return (uint8_t)(BOARDS[board].mover_start ^ state_byte(MOVER_BYTE));
}

uint8_t bess_plate() {
    return state_byte(BESS_BYTE) & 3;
}

RPG_NOINLINE void show(uint8_t board) {
    Setting set;
    read_setting(board, set);
    auto draw = [&](uint8_t cell, uint8_t tile) {
        uint8_t const x = (uint8_t)(set.x + (cell & 15) - cache.origin_tx),
                      y = (uint8_t)(set.y + (cell >> 4) - cache.origin_ty);
        if(x < CACHE_WIDTH && y < CACHE_HEIGHT)
            cache.tiles[y * CACHE_WIDTH + x] = tile;
    };
    bool const half = set.live && (state_byte(MOVE_BYTE) >> 4) > FLIP_TICKS - FLIP_HALF;
    for(uint8_t i = 0; i < PIN_LIMIT; ++i) {
        if(set.pin[i] == NO_CELL)
            break;
        uint8_t const mark = set.pin_mark[i];
        // The moat's pins stand level with its banks once the lock is open, and bridge it.
        uint8_t const down = (set.wet >> i & 1) && !set.open ? DUNGEON_TILE_PIN_SUNK_CIRCLE
                                                             : DUNGEON_TILE_PIN_DOWN_CIRCLE;
        uint8_t tile = (uint8_t)((set.up(i) ? DUNGEON_TILE_PIN_UP_CIRCLE : down) + mark);
        if(half && (set.flipped >> 4 >> mark & 1) && set.pin[i] != set.at &&
           !set.foot_on(set.pin[i]))
            tile = DUNGEON_TILE_PIN_HALF;
        draw(set.pin[i], tile);
    }
    MOVE const move = set.live ? current_move() : MOVE_NONE;
    if(set.mover != MOVER_NONE) {
        if(move == MOVE_MOVER) {
            DIRECTION const dir = (DIRECTION)(state_byte(MOVE_BYTE) & 3);
            PixelPos at = pixels(set, set.at);
            shift(at, dir, (uint8_t)(state_byte(STEPS_BYTE) * MOVE_PIXELS));
            show_body(0, at,
                      set.mover == MOVER_CART ? (uint8_t)NPC_STATIC_ORE_CART
                                              : (uint8_t)NPC_STATIC_RAFT,
                      SOUTH, false);
        } else {
            if(set.live)
                hide_body(0);
            draw(set.at, set.mover == MOVER_CART ? DUNGEON_TILE_ORE_CART : DUNGEON_TILE_RAFT);
        }
    }
    note_tile_edit();
    if(set.live && set.cord != NO_CELL) {
        BessWalk const walk = bess_walk(set);
        show_body(1, walk.at, (uint8_t)(NPC_STATIC_ACTOR | BESS_ROW), walk.facing,
                  move == MOVE_BESS);
    }
}

RPG_NOINLINE void advance(uint8_t board) {
    if(!live(board))
        return;
    Setting set;
    read_setting(board, set);
    // A plate comes up once the foot is off it, and goes down under the whole foot.
    uint8_t const foot = set.foot();
    uint8_t pressed = state_byte(PRESSED_BYTE);
    if(pressed && !set.foot_on((uint8_t)(pressed - 1))) {
        pressed = 0;
        write_state(PRESSED_BYTE, 0);
    }
    uint8_t mark = NO_CELL;
    if(foot != NO_CELL && pressed != foot + 1)
        for(uint8_t i = 0; i < PLATE_LIMIT; ++i)
            if(set.plate[i] == foot)
                mark = set.plate_mark[i];

    uint8_t const ticks = state_byte(MOVE_BYTE) >> 4;
    if(ticks)
        write_state(MOVE_BYTE, (uint8_t)(state_byte(MOVE_BYTE) - 16));
    if(current_move() != MOVE_NONE) {
        // The plate that he has come to waits for the raft to come to rest, and he waits on it.
        if(mark != NO_CELL || foot == set.goal)
            hold_player();
        move_on(set);
        return;
    }
    if(ticks && followed()) {
        hold_player();
        watch_pins(set);
        return;
    }
    if(!ticks) {
        if(set.flipped >> 4)
            write_state(PIN_BYTE, set.flipped & 15);
        DIRECTION dir = STILL;
        if(set.mover == MOVER_RAFT && mover_goes(set, dir)) {
            sfx_play(SFX_WATER_SPLASH);
            set_move(MOVE_MOVER, dir);
            follow(false);
            return;
        }
    }
    if(foot == set.goal) {
        open_lock(board);
        return;
    }
    if(mark == NO_CELL)
        return;
    write_state(PRESSED_BYTE, (uint8_t)(foot + 1));
    flip(set, mark);
    if(followed())
        hold_player();
}

// The cart and the bell cord.
static RPG_NOINLINE void work_board(uint8_t board) {
    Setting set;
    read_setting(board, set);
    TilePos const tile = faced_cell();
    uint8_t const x = (uint8_t)(tile.x - set.x), y = (uint8_t)(tile.y - set.y);
    if(x >= 16 || y >= BOARD_ROWS)
        return;
    uint8_t const faced = (uint8_t)(y << 4 | x);
    bool const cart = set.mover == MOVER_CART && faced == set.at;
    if(!cart && faced != set.cord)
        return;
    game.can_interact = true;
    if(!(frame_pressed & BTN_A))
        return;
    frame_pressed &= (uint8_t)~BTN_A;
    if(!cart) {
        sfx_play(SFX_CRYSTAL_CHIME);
        follow(false);
        set_move(MOVE_BESS, SOUTH);
        return;
    }
    DIRECTION dir = game.player.facing;
    if(!(dir & 1) || !mover_goes(set, dir)) {
        sfx_play(SFX_ERROR);
        return;
    }
    // He pushes from the middle of the rail, clear of the cells beside it.
    uint16_t const top = (uint16_t)(tile.y * TILE);
    if(game.player.y > top)
        game.player.y = top;
    else if(game.player.y + FOOT_TOP < top)
        game.player.y = (uint16_t)(top - FOOT_TOP);
    sfx_play(SFX_BOULDER_ROLL);
    follow(false);
    set_move(MOVE_MOVER, dir);
}

RPG_NOINLINE void interact(uint8_t board) {
    if(!live(board) || current_move() != MOVE_NONE)
        return;
    // She calls through the grille to a traveler who comes to each of her locks. The dialog needs
    // the stack that a Setting takes.
    if(board >= BOARD_GRANARY && !(state_byte(BESS_BYTE) & BESS_SPOKE)) {
        write_state(BESS_BYTE, (uint8_t)(state_byte(BESS_BYTE) | BESS_SPOKE));
        burglar_lock_bess(board == BOARD_VAULT);
        return;
    }
    work_board(board);
}

} // namespace lock_board
