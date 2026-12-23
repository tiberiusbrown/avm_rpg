// Sir Bertram's marching orders (src/logic/march_board.h): the boards agree with the maps, every
// arrangement of every board leaves a way on or a way out, nobody passes a board without him, a
// solved board stays open, and the shortest answer to each plays through in the game itself.

#include "logic/march_board.h"

#include "companions.h"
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
#include <array>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <string>
#include <vector>

using namespace march_board;

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if(!(condition)) {                                                                         \
            std::fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition);               \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while(0)

namespace {

std::vector<std::string> lines;

} // namespace

bool dialog_show(char const* words) {
    lines.push_back(words);
    return true;
}

bool dialog_show(NPC_ID, char const* words) {
    return dialog_show(words);
}

bool dialog_ask(char const* question) {
    return dialog_show(question);
}

bool dialog_ask(NPC_ID, char const* question) {
    return dialog_show(question);
}

namespace {

constexpr uint8_t BUTTONS[] = {BTN_UP, BTN_RIGHT, BTN_DOWN, BTN_LEFT};
constexpr int DX[] = {0, 1, 0, -1}, DY[] = {-1, 0, 1, 0};

// Where each board is entered, and the fewest orders that open it.
struct Way {
    DEBUG_START_POINT start;
    uint8_t in;
    unsigned orders;
};

constexpr Way WAYS[BOARD_COUNT] = {
    {DEBUG_START_BERTRAM_TARN, 0x83, 8},
    {DEBUG_START_BERTRAM_TOR, 0x83, 8},
    {DEBUG_START_BERTRAM_CRAG, 0x73, 9},
    {DEBUG_START_BERTRAM_STRAND, 0x84, 11},
};

// A board at rest: where everyone stands, the webs and the valve, and which way Linnet faces.
struct State {
    uint8_t foot = 0;
    std::array<uint8_t, PIECE_LIMIT> pieces{};
    uint8_t torn = 0; // Bits 0-1 the webs, 2 the valve.
    uint8_t linnet = SOUTH;

    auto operator<=>(State const&) const = default;
};

TilePos tile_of(uint8_t board, uint8_t cell) {
    TilePos const origin = REGIONS[board].origin;
    return {origin.area, (uint8_t)(origin.x + (cell & 15)), (uint8_t)(origin.y + (cell >> 4))};
}

uint8_t painted(TilePos at) {
    Area const* area = world_area(at.area);
    return area->tiles[(unsigned)at.y * area->width + at.x];
}

bool marked(uint16_t const* rows, uint8_t cell) {
    return (rows[cell >> 4] >> (cell & 15) & 1) != 0;
}

uint8_t next_cell(uint8_t board, uint8_t cell, unsigned dir) {
    int const x = (cell & 15) + DX[dir], y = (cell >> 4) + DY[dir];
    if(x < 0 || y < 0 || x >= REGIONS[board].width || y >= REGIONS[board].height)
        return NO_CELL;
    return (uint8_t)(y << 4 | x);
}

// The board's part of the visit, as the module keeps it, and the world drawn from it.
void set_state(uint8_t board, State const& state) {
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i)
        game.transient_bits.write_byte(i, (uint8_t)(state.pieces[i] ^ BOARDS[board].start[i]));
    game.transient_bits.write_byte(2, (uint8_t)(state.torn | (state.linnet ^ SOUTH) << 6));
    game.transient_bits.write_byte(3, 0);
    TilePos const at = tile_of(board, state.foot);
    game.player.x = (uint16_t)(at.x * TILE);
    game.player.y = (uint16_t)(at.y * TILE);
    game.previous_player_tile = at;
    refresh_tile_cache();
    show(board);
}

State read_state(uint8_t board) {
    State state;
    TilePos const origin = REGIONS[board].origin;
    CHECK(game.area == origin.area);
    state.foot =
        (uint8_t)((game.player.y / TILE - origin.y) << 4 | (game.player.x / TILE - origin.x));
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i)
        state.pieces[i] = piece_cell(board, i);
    state.torn = game.transient_bits.read_byte(2) & 7;
    state.linnet = piece_facing(PIECE_LINNET);
    return state;
}

// What a press toward `dir` comes to in the state that is set, by the module's own rules and the
// tiles that it shows: an order to whoever stands there, or a step. False for nothing.
bool apply(uint8_t board, State const& state, unsigned dir, State& after, bool& order) {
    uint8_t const cell = next_cell(board, state.foot, dir);
    if(cell == NO_CELL)
        return false;
    after = state;
    order = false;
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i)
        if(present(board, i) && state.pieces[i] == cell) {
            order = true;
            uint8_t const to = landing(board, i, (DIRECTION)dir);
            after.pieces[i] = to;
            if(i == PIECE_LINNET)
                after.linnet = (uint8_t)dir;
            for(uint8_t web = 0; web < WEB_LIMIT; ++web)
                if(BOARDS[board].web[web] == to)
                    after.torn |= (uint8_t)(1 << web);
            return after != state;
        }
    if(tile_solid(cached_tile(tile_of(board, cell))))
        return false;
    after.foot = cell;
    if(BOARDS[board].valve == cell)
        after.torn |= 4;
    return true;
}

// Every flag of the quest through `last`, and none after it.
void tell(FLAG last) {
    for(uint16_t flag = FLAG_BERTRAM_STARTED; flag <= FLAG_BERTRAM_REPORTED; ++flag)
        game.clear_flag((FLAG)flag);
    for(uint16_t flag = FLAG_BERTRAM_STARTED; flag <= last; ++flag)
        game.set_flag((FLAG)flag);
}

constexpr FLAG BEFORE[BOARD_COUNT] = {FLAG_BERTRAM_HIRED, FLAG_BERTRAM_TARN_CLEAR,
                                      FLAG_BERTRAM_TOR_CLEAR, FLAG_BERTRAM_LINNET};
constexpr FLAG OPEN[BOARD_COUNT] = {FLAG_BERTRAM_TARN_OPEN, FLAG_BERTRAM_TOR_OPEN,
                                    FLAG_BERTRAM_CRAG_OPEN, FLAG_BERTRAM_STRAND_OPEN};

State enter_board(uint8_t board, FLAG last) {
    tell(last);
    TilePos const at = tile_of(board, WAYS[board].in);
    world_enter(at.area, (uint16_t)(at.x * TILE), (uint16_t)(at.y * TILE), NORTH);
    update_visible_world(0, false);
    State first;
    first.foot = WAYS[board].in;
    for(uint8_t i = 0; i < PIECE_LIMIT; ++i)
        first.pieces[i] = BOARDS[board].start[i];
    return first;
}

// Each kind of cell of a layout stands on the tile that the map paints for it.
void layouts_match_maps() {
    for(uint8_t board = 0; board < BOARD_COUNT; ++board) {
        Board const& rules = BOARDS[board];
        enter_board(board, BEFORE[board]);
        for(uint8_t y = 0; y < REGIONS[board].height; ++y)
            for(uint8_t x = 0; x < REGIONS[board].width; ++x) {
                uint8_t const cell = (uint8_t)(y << 4 | x), tile = painted(tile_of(board, cell));
                bool const gate = cell == rules.gate;
                bool const web = cell == rules.web[0] || cell == rules.web[1];
                if(gate || web)
                    CHECK(marked(rules.floor, cell));
                else if(marked(rules.floor, cell) == tile_solid(tile)) {
                    std::fprintf(stderr, "board %d cell %02x tile %02x\n", board, cell, tile);
                    CHECK(!"the floor of the layout and of the map differ");
                }
                CHECK(gate == (tile == CAVE_TILE_GATE_FRONT || tile == CAVE_TILE_GATE_SIDE));
                CHECK(web == (tile == CAVE_TILE_WEB));
                CHECK((cell == rules.plate || cell == rules.valve) ==
                      (tile == CAVE_TILE_PRESSURE_PLATE));
                uint8_t spout = NO_CELL;
                for(uint8_t i = 0; i < SPOUT_LIMIT; ++i)
                    if(rules.spout[i] == cell)
                        spout = rules.blows[i];
                CHECK(spout == (tile == CAVE_TILE_SPOUT_NORTH   ? NORTH
                                : tile == CAVE_TILE_SPOUT_EAST  ? EAST
                                : tile == CAVE_TILE_SPOUT_SOUTH ? SOUTH
                                : tile == CAVE_TILE_SPOUT_WEST  ? WEST
                                                                : NO_CELL));
            }
        CHECK(rules.goal != NO_CELL && rules.start[PIECE_BERTRAM] != NO_CELL);
        CHECK((rules.start[PIECE_LINNET] != NO_CELL) == (board == BOARD_STRAND));
        CHECK(marked(KEPT_CLEAR[board].rows, rules.goal) &&
              marked(KEPT_CLEAR[board].rows, WAYS[board].in));
    }
}

// Every arrangement that can be reached, from which each leads on to the goal or back to the way
// in, and the shortest way on: fewest orders, whatever the walk between them.
std::vector<uint8_t> explore(uint8_t board) {
    State const first = enter_board(board, BEFORE[board]);

    struct Seen {
        unsigned cost;
        State before;
        uint8_t dir;
    };

    std::map<State, Seen> seen{{first, {0, first, 0}}};
    std::map<State, std::vector<State>> back;
    std::deque<State> queue{first};
    while(!queue.empty()) {
        State const state = queue.front();
        queue.pop_front();
        // Standing on the way on opens the board for good.
        if(state.foot == BOARDS[board].goal)
            continue;
        set_state(board, state);
        unsigned const cost = seen.at(state).cost;
        for(uint8_t dir = 0; dir < 4; ++dir) {
            State after;
            bool order;
            if(!apply(board, state, dir, after, order))
                continue;
            back[after].push_back(state);
            auto const found = seen.find(after);
            if(found != seen.end() && found->second.cost <= cost + order)
                continue;
            seen[after] = {cost + order, state, dir};
            if(order)
                queue.push_back(after);
            else
                queue.push_front(after);
        }
    }

    std::map<State, bool> safe;
    State goal{};
    unsigned best = ~0u;
    for(auto const& [state, how] : seen) {
        bool const on = state.foot == BOARDS[board].goal;
        if(on || state.foot == WAYS[board].in) {
            safe[state] = true;
            queue.push_back(state);
        }
        if(on && how.cost < best) {
            best = how.cost;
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
    std::printf("board %d: %u orders, %zu states, %zu stuck\n", board, best, seen.size(),
                seen.size() - safe.size());
    CHECK(best == WAYS[board].orders);
    CHECK(safe.size() == seen.size());

    std::vector<uint8_t> answer;
    for(State at = goal; at != first; at = seen.at(at).before)
        answer.push_back(seen.at(at).dir);
    std::reverse(answer.begin(), answer.end());
    return answer;
}

// The cells that the traveler can walk to with nobody taking orders.
bool walks_to_goal(uint8_t board, FLAG last) {
    State const first = enter_board(board, last);
    std::vector<uint8_t> found{first.foot};
    for(std::size_t i = 0; i < found.size(); ++i)
        for(uint8_t dir = 0; dir < 4; ++dir) {
            State state = first, after;
            state.foot = found[i];
            set_state(board, state);
            bool order;
            if(apply(board, state, dir, after, order) && !order &&
               std::find(found.begin(), found.end(), after.foot) == found.end())
                found.push_back(after.foot);
        }
    return std::find(found.begin(), found.end(), BOARDS[board].goal) != found.end();
}

// Each cave can be walked into from the start, and nobody gets past its board before Sir Bertram
// comes, or before Linnet does at the strand. A board that is open stays open.
void nobody_passes_alone() {
    for(uint8_t board = 0; board < BOARD_COUNT; ++board) {
        CHECK(!walks_to_goal(board, FLAG_BERTRAM_STARTED));
        CHECK(!present(board, PIECE_BERTRAM));
        CHECK(walks_to_goal(board, OPEN[board]));
        CHECK(present(board, PIECE_BERTRAM));
    }
    CHECK(!walks_to_goal(BOARD_STRAND, FLAG_BERTRAM_THREAD));
}

void frame(uint8_t held = 0, uint8_t pressed = 0) {
    game_update(held, pressed);
    QuestNotice notice;
    while(quest_take_notice(notice)) {
    }
    quest_take_level_ups();
}

void begin(uint8_t board) {
    game_new();
    debug_start(WAYS[board].start);
    TilePos const at = tile_of(board, WAYS[board].in);
    CHECK(game.area == at.area);
    game.player = {(uint16_t)(at.x * TILE), (uint16_t)(at.y * TILE), NORTH, 0};
    update_visible_world(0, false);
    frame();
    lines.clear();
}

// Turns without a step, and gives the order. The traveler stands still until it is carried out,
// whatever is held, and whoever marches is a body in the pool that shows where they are.
void act(uint8_t board, uint8_t dir) {
    game.player.facing = (DIRECTION)dir;
    uint16_t const x = game.player.x, y = game.player.y;
    frame(0, BTN_A);
    unsigned i = 0;
    for(; i < 600 && marching(); ++i) {
        frame(BTN_LEFT);
        if(marching())
            CHECK(game.player.x == x && game.player.y == y);
    }
    CHECK(!marching());
    game.player = {x, y, (DIRECTION)dir, 0};
    frame();
    for(uint8_t piece = 0; piece < PIECE_LIMIT; ++piece)
        if(present(board, piece)) {
            TilePos const at = tile_of(board, piece_cell(board, piece));
            bool found = false;
            for(auto const& npc : game.npcs.actors)
                found |= npc.id >= NPC_MANUAL_FIRST && npc.actor.x == at.x * TILE &&
                         npc.actor.y == at.y * TILE && !npc.actor.walking;
            CHECK(found);
        }
}

// The answer of the search, played with the buttons, step by step beside the search's own states.
void play(uint8_t board, std::vector<uint8_t> const& answer) {
    begin(board);
    State state = read_state(board);
    CHECK(state.foot == WAYS[board].in);
    for(uint8_t dir : answer) {
        State expected;
        bool order;
        refresh_tile_cache();
        show(board);
        CHECK(apply(board, state, dir, expected, order));
        if(order) {
            act(board, dir);
        } else {
            TilePos const to = tile_of(board, expected.foot);
            for(unsigned i = 0;
                i < 2 * TILE && (game.player.x != to.x * TILE || game.player.y != to.y * TILE); ++i)
                frame(BUTTONS[dir]);
        }
        state = read_state(board);
        CHECK(state == expected);
    }
    CHECK(state.foot == BOARDS[board].goal && game.get_flag(OPEN[board]));
    // Bowled over once in the lesson, he says that he is fine.
    if(board == BOARD_TARN)
        CHECK(lines.size() == 2);
    else
        CHECK(lines.empty());
}

} // namespace

int main() {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    layouts_match_maps();
    for(uint8_t board = 0; board < BOARD_COUNT; ++board)
        play(board, explore(board));
    nobody_passes_alone();
    std::puts("PASS march boards");
}
