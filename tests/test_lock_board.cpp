// The walk-in locks of The Backward Burglar (src/logic/lock_board.h): the locks agree with the
// maps, every arrangement of every lock leaves a way on or a way out, everything in a lock matters
// to its answer, an open lock stays open, and the game itself behaves as an independent model of
// the rules does, both along the shortest answer and on long random walks.

#include "logic/lock_board.h"

#include "dialog.h"
#include "encounter.h"
#include "logic/debug_start.h"
#include "logic/story.h"
#include "npc.h"
#include "quest.h"
#include "story_stub.h"
#include "tile_ids.h"
#include "world_assets.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <random>
#include <vector>

using namespace lock_board;

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if(!(condition)) {                                                                         \
            std::fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition);               \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while(0)

bool dialog_show(char const*) {
    return true;
}

bool dialog_show(NPC_ID, char const*) {
    return true;
}

bool dialog_ask(char const*) {
    return true;
}

bool dialog_ask(NPC_ID, char const*) {
    return true;
}

namespace {

constexpr uint8_t BUTTONS[] = {BTN_UP, BTN_RIGHT, BTN_DOWN, BTN_LEFT};
constexpr int DX[] = {0, 1, 0, -1}, DY[] = {-1, 0, 1, 0};
constexpr char const* NAMES[] = {"mill", "lake", "quarry", "granary", "vault"};

// Where each lock is entered, and the fewest plates, pushes, and pulls that open it.
struct Way {
    uint8_t in;
    unsigned actions;
};

constexpr Way WAYS[BOARD_COUNT] = {{0x82, 8}, {0x77, 8}, {0x66, 9}, {0x74, 7}, {0x70, 11}};

// Every flag of the quest that comes before each lock is worked, and the one that it sets.
constexpr FLAG BEFORE[BOARD_COUNT] = {FLAG_BURGLAR_KEY, FLAG_BURGLAR_MILL_CLEAR,
                                      FLAG_BURGLAR_KITCHEN, FLAG_BURGLAR_SACK,
                                      FLAG_BURGLAR_GRANARY_FIRST};
constexpr FLAG OPEN[BOARD_COUNT] = {FLAG_BURGLAR_MILL_OPEN, FLAG_BURGLAR_LAKE_OPEN,
                                    FLAG_BURGLAR_QUARRY_OPEN, FLAG_BURGLAR_GRANARY_FIRST,
                                    FLAG_BURGLAR_GRANARY_OPEN};

TilePos tile_of(uint8_t board, uint8_t cell) {
    TilePos const origin = REGIONS[board].origin;
    return {origin.area, (uint8_t)(origin.x + (cell & 15)), (uint8_t)(origin.y + (cell >> 4))};
}

uint8_t painted(TilePos at) {
    Area const* area = world_area(at.area);
    return area->tiles[(unsigned)at.y * area->width + at.x];
}

bool inside(uint8_t board, int x, int y) {
    return x >= 0 && y >= 0 && x < REGIONS[board].width && y < REGIONS[board].height;
}

uint8_t next_cell(uint8_t board, uint8_t cell, unsigned dir) {
    int const x = (cell & 15) + DX[dir], y = (cell >> 4) + DY[dir];
    return inside(board, x, y) ? (uint8_t)(y << 4 | x) : NO_CELL;
}

// ---- The model: the rules, written again from the design and the painted map alone ----

struct State {
    uint8_t foot = 0;
    uint8_t flipped = 0;
    uint8_t mover = NO_CELL;
    uint8_t bess = 0;

    auto operator<=>(State const&) const = default;
};

struct Model {
    uint8_t board;
    Board rules;
    uint8_t ground[BOARD_ROWS][16]; // Painted tiles.
    std::vector<uint8_t> moat;      // Clockwise.
    // One thing at a time can be taken away, to see whether the lock needs it.
    uint8_t missing_plate = NO_CELL;
    bool no_mover = false, no_cord = false;

    explicit Model(uint8_t index) : board(index), rules(BOARDS[index]) {
        for(uint8_t y = 0; y < REGIONS[board].height; ++y)
            for(uint8_t x = 0; x < REGIONS[board].width; ++x)
                ground[y][x] = painted(tile_of(board, (uint8_t)(y << 4 | x)));
        if(rules.mover == MOVER_RAFT) {
            uint8_t const left = rules.first & 15, top = rules.first >> 4, right = rules.last & 15,
                          bottom = rules.last >> 4;
            for(uint8_t x = left; x < right; ++x)
                moat.push_back((uint8_t)(top << 4 | x));
            for(uint8_t y = top; y < bottom; ++y)
                moat.push_back((uint8_t)(y << 4 | right));
            for(uint8_t x = right; x > left; --x)
                moat.push_back((uint8_t)(bottom << 4 | x));
            for(uint8_t y = bottom; y > top; --y)
                moat.push_back((uint8_t)(y << 4 | left));
        }
    }

    State first() const {
        return {WAYS[board].in, 0, rules.mover_start, 0};
    }

    int pin_at(uint8_t cell) const {
        for(int i = 0; i < PIN_LIMIT; ++i)
            if(cell != NO_CELL && rules.pin[i] == cell)
                return i;
        return -1;
    }

    int plate_at(uint8_t cell) const {
        for(int i = 0; i < PLATE_LIMIT; ++i)
            if(cell != NO_CELL && cell != missing_plate && rules.plate[i] == cell)
                return rules.plate_mark[i];
        return -1;
    }

    // A pin's mark says that it is up, and nothing is over it.
    bool stands(State const& state, uint8_t cell) const {
        int const pin = pin_at(cell);
        if(pin < 0 || cell == state.foot || cell == state.mover)
            return false;
        bool const raised = rules.raised >> pin & 1,
                   turned = state.flipped >> rules.pin_mark[pin] & 1;
        return raised != turned;
    }

    // The ladder down to the mill and the stairs down from the granary stand in the locks' walls.
    // Whoever takes one is out of the lock.
    bool leaves(uint8_t cell) const {
        TilePos const at = tile_of(board, cell);
        return at == TilePos(positions::MillCellarExit) ||
               at == TilePos(positions::GranaryVaultExit);
    }

    bool walkable(State const& state, uint8_t cell) const {
        if(cell == state.mover)
            return rules.mover == MOVER_RAFT;
        int const pin = pin_at(cell);
        if(pin >= 0)
            return !stands(state, cell) && !(rules.wet >> pin & 1);
        // The raft and the cart stand on what is left when they go.
        if(cell == rules.mover_start)
            return rules.mover == MOVER_CART;
        return !tile_solid(ground[cell >> 4][cell & 15]);
    }

    // The current carries the raft on until a raised pin stops it. It never goes round for ever.
    void drift(State& state) const {
        if(rules.mover != MOVER_RAFT || state.foot == state.mover || no_mover)
            return;
        for(std::size_t i = 0; i <= moat.size(); ++i) {
            auto const at = std::find(moat.begin(), moat.end(), state.mover);
            CHECK(at != moat.end());
            uint8_t const next = at + 1 == moat.end() ? moat.front() : *(at + 1);
            if(stands(state, next))
                return;
            state.mover = next;
        }
        CHECK(!"the raft never stops");
    }

    // What a press toward `dir` does, with A when it is not a step. False for nothing.
    bool apply(State const& state, unsigned dir, State& after, bool& action) const {
        uint8_t const cell = next_cell(board, state.foot, dir);
        if(cell == NO_CELL)
            return false;
        after = state;
        action = true;
        if(cell == rules.cord) {
            if(no_cord)
                return false;
            after.bess = (uint8_t)((state.bess + 1) % BESS_PLATES);
            after.flipped ^= (uint8_t)(1 << rules.bess_mark[after.bess]);
        } else if(rules.mover == MOVER_CART && cell == state.mover) {
            if(no_mover || !(dir & 1))
                return false;
            uint8_t const end = dir == EAST ? rules.last : rules.first;
            while(after.mover != end) {
                uint8_t const next = (uint8_t)(after.mover + DX[dir]);
                if(stands(after, next))
                    break;
                after.mover = next;
                if(int const mark = plate_at(next); mark >= 0)
                    after.flipped ^= (uint8_t)(1 << mark);
            }
            if(after.mover == state.mover)
                return false;
        } else {
            if(!walkable(state, cell) || leaves(cell))
                return false;
            after.foot = cell;
            int const mark = plate_at(cell);
            action = mark >= 0;
            if(action)
                after.flipped ^= (uint8_t)(1 << mark);
        }
        drift(after);
        return true;
    }
};

struct Answer {
    unsigned actions = ~0u;
    std::size_t states = 0, stuck = 0;
    std::vector<uint8_t> moves;
};

// Every arrangement that can be reached, the shortest way on, and the arrangements that lead
// neither on nor back out.
Answer explore(Model const& model) {
    struct Seen {
        unsigned cost;
        State before;
        uint8_t dir;
    };

    State const first = model.first();
    std::map<State, Seen> seen{{first, {0, first, 0}}};
    std::map<State, std::vector<State>> back;
    std::deque<State> queue{first};
    while(!queue.empty()) {
        State const state = queue.front();
        queue.pop_front();
        if(state.foot == model.rules.goal)
            continue;
        unsigned const cost = seen.at(state).cost;
        for(uint8_t dir = 0; dir < 4; ++dir) {
            State after;
            bool action;
            if(!model.apply(state, dir, after, action))
                continue;
            back[after].push_back(state);
            auto const found = seen.find(after);
            if(found != seen.end() && found->second.cost <= cost + action)
                continue;
            seen[after] = {cost + action, state, dir};
            if(action)
                queue.push_back(after);
            else
                queue.push_front(after);
        }
    }

    Answer answer;
    std::map<State, bool> safe;
    State goal{};
    for(auto const& [state, how] : seen) {
        bool const on = state.foot == model.rules.goal;
        if(on || state.foot == WAYS[model.board].in) {
            safe[state] = true;
            queue.push_back(state);
        }
        if(on && how.cost < answer.actions) {
            answer.actions = how.cost;
            goal = state;
        }
    }
    while(!queue.empty()) {
        State const state = queue.front();
        queue.pop_front();
        for(State const& before : back[state])
            if(safe.emplace(before, true).second)
                queue.push_back(before);
    }
    answer.states = seen.size();
    answer.stuck = seen.size() - safe.size();
    if(answer.actions != ~0u)
        for(State at = goal; at != first; at = seen.at(at).before)
            answer.moves.push_back(seen.at(at).dir);
    std::reverse(answer.moves.begin(), answer.moves.end());
    return answer;
}

// ---- The locks against the maps, and what each needs ----

void enter(uint8_t board, FLAG last);

void layouts_match_maps() {
    for(uint8_t board = 0; board < BOARD_COUNT; ++board) {
        // The tiles are read by the tileset of the area that the traveler is in.
        enter(board, BEFORE[board]);
        Model const model(board);
        Board const& rules = model.rules;
        for(uint8_t y = 0; y < REGIONS[board].height; ++y)
            for(uint8_t x = 0; x < REGIONS[board].width; ++x) {
                uint8_t const cell = (uint8_t)(y << 4 | x), tile = model.ground[y][x];
                int const pin = model.pin_at(cell);
                if(pin >= 0) {
                    uint8_t const first = rules.raised >> pin & 1 ? DUNGEON_TILE_PIN_UP_CIRCLE
                                          : rules.wet >> pin & 1  ? DUNGEON_TILE_PIN_SUNK_CIRCLE
                                                                  : DUNGEON_TILE_PIN_DOWN_CIRCLE;
                    CHECK(tile == first + rules.pin_mark[pin]);
                } else {
                    CHECK(!(tile >= DUNGEON_TILE_PIN_UP_CIRCLE && tile <= DUNGEON_TILE_PIN_HALF));
                }
                int mark = model.plate_at(cell);
                for(uint8_t i = 0; i < BESS_PLATES; ++i)
                    if(rules.bess[i] == cell)
                        mark = rules.bess_mark[i];
                // The cart starts over the rail, and its plates lie on it.
                CHECK((mark >= 0) == (tile >= DUNGEON_TILE_LOCK_PLATE_CIRCLE &&
                                      tile < DUNGEON_TILE_LOCK_PLATE_CIRCLE + MARK_COUNT));
                CHECK(mark < 0 || tile == DUNGEON_TILE_LOCK_PLATE_CIRCLE + mark);
                CHECK((cell == rules.cord) == (tile == DUNGEON_TILE_BELL_CORD));
                bool const water =
                    std::find(model.moat.begin(), model.moat.end(), cell) != model.moat.end();
                bool const current =
                    tile >= DUNGEON_TILE_CURRENT_EAST && tile < DUNGEON_TILE_CURRENT_EAST + 8;
                CHECK(current ? water : !water || pin >= 0 || tile == DUNGEON_TILE_RAFT);
            }
        CHECK(!tile_solid(model.ground[rules.goal >> 4][rules.goal & 15]));
        CHECK(!tile_solid(model.ground[WAYS[board].in >> 4][WAYS[board].in & 15]));
    }
}

// One screen shows a plate and some pin that it moves, so that the rule can be seen at work. The
// camera goes to the others.
void plates_show_their_pins() {
    for(uint8_t board = 0; board < BOARD_COUNT; ++board) {
        Model const model(board);
        for(uint8_t i = 0; i < PLATE_LIMIT; ++i) {
            if(model.rules.plate[i] == NO_CELL)
                continue;
            bool seen = false;
            for(uint8_t j = 0; j < PIN_LIMIT; ++j)
                if(model.rules.pin[j] != NO_CELL &&
                   model.rules.pin_mark[j] == model.rules.plate_mark[i])
                    seen |=
                        std::abs((model.rules.pin[j] & 15) - (model.rules.plate[i] & 15)) <= 4 &&
                        std::abs((model.rules.pin[j] >> 4) - (model.rules.plate[i] >> 4)) <= 2;
            if(!seen)
                std::fprintf(stderr, "%s: plate %02x is out of sight of its pins\n", NAMES[board],
                             model.rules.plate[i]);
            CHECK(seen);
        }
    }
}

void everything_matters() {
    for(uint8_t board = 0; board < BOARD_COUNT; ++board) {
        enter(board, BEFORE[board]);
        Model whole(board);
        Answer const answer = explore(whole);
        std::printf("%s: %u actions, %zu moves, %zu states, %zu stuck\n", NAMES[board],
                    answer.actions, answer.moves.size(), answer.states, answer.stuck);
        CHECK(answer.actions == WAYS[board].actions && !answer.stuck);
        auto needs = [&](Model const& without, char const* what) {
            unsigned const cost = explore(without).actions;
            if(cost == answer.actions)
                std::fprintf(stderr, "%s: %s does not matter\n", NAMES[board], what);
            CHECK(cost != answer.actions);
        };
        for(uint8_t plate : whole.rules.plate)
            if(plate != NO_CELL) {
                Model without(board);
                without.missing_plate = plate;
                needs(without, "a plate");
            }
        if(whole.rules.mover == MOVER_CART) {
            Model without(board);
            without.no_mover = true;
            needs(without, "the cart");
        }
        if(whole.rules.cord != NO_CELL) {
            Model without(board);
            without.no_cord = true;
            needs(without, "Bess");
        }
    }
}

// ---- The game against the model ----

void frame(uint8_t held = 0, uint8_t pressed = 0) {
    game_update(held, pressed);
    QuestNotice notice;
    while(quest_take_notice(notice)) {
    }
    quest_take_level_ups();
}

void enter(uint8_t board, FLAG last) {
    game_new();
    game.set_flag(FLAG_TROUBLE_REPORTED);
    for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= last; ++flag)
        game.set_flag((FLAG)flag);
    TilePos const at = tile_of(board, WAYS[board].in);
    world_enter(at.area, (uint16_t)(at.x * TILE), (uint16_t)(at.y * TILE), NORTH);
    update_visible_world(0, false);
    frame();
    frame();
}

bool at_rest() {
    return !busy() && !(game.transient_bits.read_byte(0) >> 4) &&
           !(game.transient_bits.read_byte(3) >> 4);
}

State read_state(uint8_t board) {
    TilePos const origin = REGIONS[board].origin;
    if(game.area != origin.area || game.player.x % TILE || game.player.y % TILE)
        std::fprintf(stderr, "%s: area %d, traveler at %d.%d, %d.%d of the lock\n", NAMES[board],
                     game.area, game.player.x / TILE - origin.x, game.player.x % TILE,
                     game.player.y / TILE - origin.y, game.player.y % TILE);
    CHECK(game.area == origin.area && !(game.player.x % TILE) && !(game.player.y % TILE));
    State state;
    state.foot =
        (uint8_t)((game.player.y / TILE - origin.y) << 4 | (game.player.x / TILE - origin.x));
    state.flipped = flipped_marks();
    state.mover = BOARDS[board].mover == MOVER_NONE ? NO_CELL : mover_cell(board);
    state.bess = bess_plate();
    return state;
}

// Nothing is held until the lock comes to rest.
void settle() {
    // A plate goes down on the frame after the step onto it.
    frame();
    frame();
    for(unsigned i = 0; i < 2000 && !at_rest(); ++i)
        frame();
    frame();
    frame();
    CHECK(at_rest());
}

// How many of the pins with a mark are in the picture less how many are not, with the picture
// `margin` pixels wider on every side.
int pins_in_view(Board const& rules, uint8_t mark, int margin) {
    int seen = 0;
    for(uint8_t i = 0; i < PIN_LIMIT; ++i)
        if(rules.pin[i] != NO_CELL && rules.pin_mark[i] == mark) {
            int const x = (rules.x + (rules.pin[i] & 15)) * TILE + TILE / 2 - camera.x,
                      y = (rules.y + (rules.pin[i] >> 4)) * TILE + TILE / 2 - camera.y;
            seen += x >= -margin && x < 128 + margin && y >= -margin && y < 64 + margin ? 1 : -1;
        }
    return seen;
}

unsigned walked_on[BOARD_COUNT], stood_still[BOARD_COUNT];

// A plate has just gone down. The traveler stands still only while the camera has to show him pins
// that are out of the picture, and then they get into it.
void watch_plate(Model const& model, uint8_t mark) {
    for(unsigned i = 0; i < 40 && !(game.transient_bits.read_byte(0) >> 4); ++i) {
        // The camera has moved by a few pixels at most when the plate goes down.
        bool const plain = pins_in_view(model.rules, mark, -4) >= 0,
                   hidden = pins_in_view(model.rules, mark, 4) < 0;
        frame();
        if(!(game.transient_bits.read_byte(0) >> 4))
            continue;
        CHECK(!(plain && player_held()) && !(hidden && !player_held()));
        bool const held = player_held();
        ++(held ? stood_still : walked_on)[model.board];
        while(player_held())
            frame();
        CHECK(!held || pins_in_view(model.rules, mark, 0) >= 0);
    }
}

// What stands where, as the world shows it: a tile is solid exactly where the model says that the
// traveler cannot go.
void world_matches(Model const& model, State const& state) {
    refresh_tile_cache();
    show(model.board);
    for(uint8_t dir = 0; dir < 4; ++dir) {
        uint8_t const cell = next_cell(model.board, state.foot, dir);
        if(cell != NO_CELL && cell != model.rules.cord)
            CHECK(tile_solid(cached_tile(tile_of(model.board, cell))) ==
                  !model.walkable(state, cell));
    }
}

// One press in the game, and in the model beside it. A press that does nothing does nothing in
// both.
State press(Model const& model, State const& state, uint8_t dir) {
    State expected;
    bool action = false;
    bool const does = model.apply(state, dir, expected, action);
    uint8_t const cell = next_cell(model.board, state.foot, dir);
    bool const with_a =
        cell != NO_CELL &&
        (cell == model.rules.cord || (model.rules.mover == MOVER_CART && cell == state.mover));
    if(!does)
        expected = state;
    game.player.facing = (DIRECTION)dir;
    if(with_a) {
        frame(0, BTN_A);
        settle();
    } else if(does) {
        TilePos const to = tile_of(model.board, expected.foot);
        // A plate stops the traveler as soon as their whole foot is on it, short of the middle.
        for(unsigned i = 0;
            i < 1000 && (game.player.x != to.x * TILE || game.player.y != to.y * TILE); ++i)
            frame(BUTTONS[dir]);
        // A raft that is off again comes first.
        if(action && at_rest())
            watch_plate(model, (uint8_t)model.plate_at(expected.foot));
        settle();
    }
    if(expected.foot == model.rules.goal)
        return expected;
    State const now = read_state(model.board);
    if(now != expected)
        std::fprintf(stderr,
                     "%s: from foot %02x flipped %x mover %02x bess %d, dir %d: game %02x %x %02x "
                     "%d, model %02x %x %02x %d\n",
                     NAMES[model.board], state.foot, state.flipped, state.mover, state.bess, dir,
                     now.foot, now.flipped, now.mover, now.bess, expected.foot, expected.flipped,
                     expected.mover, expected.bess);
    CHECK(now == expected);
    world_matches(model, now);
    return now;
}

void plays_through(uint8_t board) {
    enter(board, BEFORE[board]);
    Model const model(board);
    State state = model.first();
    CHECK(read_state(board) == state);
    for(uint8_t dir : explore(model).moves)
        state = press(model, state, dir);
    CHECK(state.foot == model.rules.goal && game.get_flag(OPEN[board]));
    CHECK(solved(board) && !flipped_marks());

    // An open lock is a room to walk through, there and back, and nothing in it moves any more.
    enter(board, OPEN[board]);
    std::vector<uint8_t> found{WAYS[board].in};
    for(std::size_t i = 0; i < found.size(); ++i)
        for(uint8_t dir = 0; dir < 4; ++dir) {
            uint8_t const cell = next_cell(board, found[i], dir);
            if(cell == NO_CELL || std::find(found.begin(), found.end(), cell) != found.end())
                continue;
            TilePos const at = tile_of(board, found[i]);
            game.player.x = (uint16_t)(at.x * TILE);
            game.player.y = (uint16_t)(at.y * TILE);
            refresh_tile_cache();
            show(board);
            if(!tile_solid(cached_tile(tile_of(board, cell))))
                found.push_back(cell);
        }
    if(std::find(found.begin(), found.end(), model.rules.goal) == found.end()) {
        std::fprintf(stderr, "%s: the open lock does not let the traveler through, only to",
                     NAMES[board]);
        for(uint8_t cell : found)
            std::fprintf(stderr, " %02x", cell);
        std::fprintf(stderr, "\n");
    }
    CHECK(std::find(found.begin(), found.end(), model.rules.goal) != found.end());
    for(uint8_t i = 0; i < 60; ++i)
        frame();
    CHECK(at_rest());
}

void random_walks(uint8_t board, std::mt19937& random) {
    Model const model(board);
    for(unsigned walk = 0; walk < 12; ++walk) {
        enter(board, BEFORE[board]);
        State state = model.first();
        for(unsigned i = 0; i < 400; ++i) {
            uint8_t const dir = (uint8_t)(random() % 4), cell = next_cell(board, state.foot, dir);
            // Out by the way in, or on by the way on, is another matter.
            if(cell == NO_CELL || cell == model.rules.goal)
                continue;
            state = press(model, state, dir);
        }
    }
}

// The traveler never stops for the pins or the raft: step follows step while they are still on the
// move, and the lock ends as it would have if he had waited each time.
void running_walks(uint8_t board, std::mt19937& random) {
    Model const model(board);
    for(unsigned walk = 0; walk < 60; ++walk) {
        enter(board, BEFORE[board]);
        State state = model.first();
        for(unsigned i = 0; i < 60; ++i) {
            uint8_t const dir = (uint8_t)(random() % 4), cell = next_cell(board, state.foot, dir);
            if(cell == NO_CELL || cell == model.rules.goal || cell == model.rules.cord ||
               (model.rules.mover == MOVER_CART && cell == state.mover))
                continue;
            State after;
            bool action;
            if(!model.apply(state, dir, after, action))
                continue;
            TilePos const to = tile_of(board, cell);
            unsigned frames = 0;
            for(; frames < 2000 && (game.player.x != to.x * TILE || game.player.y != to.y * TILE);
                ++frames)
                frame(BUTTONS[dir]);
            if(frames == 2000)
                std::fprintf(stderr, "%s: running from %02x to %02x, he is stopped for good\n",
                             NAMES[board], state.foot, cell);
            CHECK(frames < 2000);
            state = after;
        }
        settle();
        State const now = read_state(board);
        if(now != state)
            std::fprintf(
                stderr, "%s: after running to %02x: game flipped %x mover %02x, model %x %02x\n",
                NAMES[board], state.foot, now.flipped, now.mover, state.flipped, state.mover);
        CHECK(now == state);
        world_matches(model, now);
    }
}

} // namespace

int main() {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    layouts_match_maps();
    plates_show_their_pins();
    everything_matters();
    std::mt19937 random(9);
    for(uint8_t board = 0; board < BOARD_COUNT; ++board) {
        plays_through(board);
        random_walks(board, random);
        running_walks(board, random);
        std::printf("%s: %u plates walked over, %u stood still for\n", NAMES[board],
                    walked_on[board], stood_still[board]);
    }
    std::puts("PASS lock boards");
}
