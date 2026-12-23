// The showman's practice hats (src/logic/trade_board.h): the boards agree with the maps, every
// arrangement of every board leaves a way on and a way back, nobody gets anywhere without the silk
// rose, and the shortest answer to each board plays through in the game itself.

#include "logic/trade_board.h"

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

using namespace trade_board;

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

// Where each board is entered and left, and the cell that it guards.
struct Way {
    DEBUG_START_POINT start;
    uint8_t in, on;
    unsigned actions; // The fewest hats and pushes that lead there.
};

constexpr Way WAYS[BOARD_COUNT] = {
    {DEBUG_START_OLD_FOLD, 0xC2, 0x07, 16},
    {DEBUG_START_ROSE_RIVER, 0x30, 0x3D, 12},
    {DEBUG_START_HALL_OF_CABINETS, 0x51, 0x09, 16},
    {DEBUG_START_ROSE_HALL_TWO, 0x71, 0x0A, 20},
};

struct State {
    uint8_t foot = 0;
    std::array<uint8_t, PIECE_LIMIT> pieces{};

    auto operator<=>(State const&) const = default;
};

struct Move {
    DIRECTION dir;
    bool act; // Press A on what stands there, rather than walk.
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

// The board's part of the saved visit, as the module keeps it.
void set_state(uint8_t board, State const& state) {
    for(uint8_t i = 0; i < BOARDS[board].pieces; ++i)
        game.transient_bits.write_byte((uint8_t)(3 + i),
                                       (uint8_t)(state.pieces[i] ^ BOARDS[board].start[i]));
    game.transient_bits.write_byte(6, 0);
    game.transient_bits.write_byte(7, (uint8_t)(board << 6));
    TilePos const at = tile_of(board, state.foot);
    game.player.x = (uint16_t)(at.x * TILE);
    game.player.y = (uint16_t)(at.y * TILE);
}

State read_state(uint8_t board) {
    State state;
    TilePos const origin = REGIONS[board].origin;
    CHECK(game.area == origin.area);
    state.foot =
        (uint8_t)((game.player.y / TILE - origin.y) << 4 | (game.player.x / TILE - origin.x));
    for(uint8_t i = 0; i < BOARDS[board].pieces; ++i)
        state.pieces[i] = piece_cell(board, i);
    return state;
}

uint8_t piece_at(uint8_t board, State const& state, uint8_t cell) {
    for(uint8_t i = 0; i < BOARDS[board].pieces; ++i)
        if(state.pieces[i] == cell)
            return i;
    return PIECE_LIMIT;
}

// Whether the map leaves a cell to the traveler, gates aside.
bool open_ground(uint8_t cell, uint8_t board) {
    uint8_t const tile = painted(tile_of(board, cell));
    return !tile_solid(tile);
}

// What one move does in the state that is set, by the module's own rules, or false for nothing.
bool apply(uint8_t board, State const& state, Move move, State& after) {
    Board const& rules = BOARDS[board];
    uint8_t const cell = next_cell(board, state.foot, move.dir);
    if(cell == NO_CELL)
        return false;
    after = state;
    uint8_t const piece = piece_at(board, state, cell);
    if(move.act) {
        for(uint8_t i = 0; i < POST_LIMIT; ++i)
            if(rules.post[i] == cell) {
                if(!marked(rules.rest, state.foot))
                    return false;
                after.foot = state.pieces[rules.post_piece[i]];
                after.pieces[rules.post_piece[i]] = state.foot;
                return true;
            }
        if(piece == PIECE_LIMIT)
            return false;
        uint8_t const to = landing(board, cell, (DIRECTION)move.dir);
        if(to == NO_CELL || to == state.foot)
            return false;
        after.pieces[piece] = to;
        return true;
    }
    if(piece != PIECE_LIMIT)
        return false;
    after.foot = cell;
    for(uint8_t i = 0; i < GATE_LIMIT; ++i)
        if(rules.gate[i] == cell)
            return plate_held(board, rules.gate_plate[i]);
    return open_ground(cell, board);
}

// Loads a board's area, whose tileset says what is solid.
void enter_area(uint8_t board) {
    TilePos const at = tile_of(board, WAYS[board].in);
    world_enter(at.area, (uint16_t)(at.x * TILE), (uint16_t)(at.y * TILE), NORTH);
    update_visible_world(0, false);
}

// Each kind of cell of the layout stands on the tile that the map paints for it, and everything
// else that the traveler could stand on takes no scarecrow and says so.
void layouts_match_maps() {
    for(uint8_t board = 0; board < BOARD_COUNT; ++board) {
        Board const& rules = BOARDS[board];
        enter_area(board);
        bool const river = board == BOARD_RIVER;
        for(uint8_t y = 0; y < REGIONS[board].height; ++y)
            for(uint8_t x = 0; x < REGIONS[board].width; ++x) {
                uint8_t const cell = (uint8_t)(y << 4 | x), tile = painted(tile_of(board, cell));
                if(marked(rules.rest, cell))
                    CHECK(!tile_solid(tile));
                CHECK(marked(rules.creep, cell) == (!river && tile == DUNGEON_TILE_CABINET_HOLLOW));
                if(marked(rules.south, cell))
                    CHECK(river && tile_solid(tile));
                CHECK(marked(rules.east, cell) ==
                      (river && (tile == TILE_SHOAL_WEST || tile == TILE_SHOAL_EAST)));
                bool const post =
                    std::find(rules.post, rules.post + POST_LIMIT, cell) != rules.post + POST_LIMIT;
                bool const hat = river ? tile == TILE_HAT_POST_A || tile == TILE_HAT_POST_B
                                       : tile == DUNGEON_TILE_HAT_POST_A ||
                                             tile == DUNGEON_TILE_HAT_POST_B ||
                                             tile == DUNGEON_TILE_HAT_POST_C;
                CHECK(post == hat);
            }
        for(uint8_t i = 0; i < POST_LIMIT; ++i)
            if(rules.post[i] != NO_CELL) {
                constexpr uint8_t INDOORS[] = {DUNGEON_TILE_HAT_POST_A, DUNGEON_TILE_HAT_POST_B,
                                               DUNGEON_TILE_HAT_POST_C};
                constexpr uint8_t OUTDOORS[] = {TILE_HAT_POST_A, TILE_HAT_POST_B};
                CHECK(rules.post_piece[i] < rules.pieces);
                CHECK(painted(tile_of(board, rules.post[i])) ==
                      (river ? OUTDOORS : INDOORS)[rules.post_piece[i]]);
            }
        for(uint8_t cell : rules.plate)
            CHECK(cell == NO_CELL || painted(tile_of(board, cell)) == DUNGEON_TILE_PRESSURE_PLATE);
        for(uint8_t cell : rules.gate) {
            uint8_t const tile =
                cell == NO_CELL ? (uint8_t)DUNGEON_TILE_GATE_SIDE : painted(tile_of(board, cell));
            CHECK(tile == DUNGEON_TILE_GATE_SIDE || tile == DUNGEON_TILE_GATE_FRONT);
        }
        for(uint8_t i = 0; i < rules.pieces; ++i)
            CHECK(marked(rules.rest, rules.start[i]));
        CHECK(open_ground(WAYS[board].in, board) && open_ground(WAYS[board].on, board));
    }
}

// Every arrangement that can be reached, from which each leads on to the goal or back to the way
// in, and the shortest way on: fewest hats and pushes, whatever the walk between them.
std::vector<Move> explore(uint8_t board) {
    enter_area(board);
    Way const& way = WAYS[board];
    State first{way.in, {}};
    for(uint8_t i = 0; i < BOARDS[board].pieces; ++i)
        first.pieces[i] = BOARDS[board].start[i];

    struct Seen {
        unsigned cost;
        State before;
        Move move;
    };

    std::map<State, Seen> seen{{first, {0, first, {}}}};
    std::map<State, std::vector<State>> back;
    std::deque<State> queue{first};
    std::vector<State> ends;
    while(!queue.empty()) {
        State const state = queue.front();
        queue.pop_front();
        set_state(board, state);
        unsigned const cost = seen.at(state).cost;
        for(unsigned dir = 0; dir < 4; ++dir)
            for(bool act : {false, true}) {
                Move const move{(DIRECTION)dir, act};
                State after;
                if(!apply(board, state, move, after))
                    continue;
                back[after].push_back(state);
                auto const found = seen.find(after);
                if(found != seen.end() && found->second.cost <= cost + act)
                    continue;
                seen[after] = {cost + act, state, move};
                if(act)
                    queue.push_back(after);
                else
                    queue.push_front(after);
            }
    }

    // Everything from which the goal or the way in can be reached.
    std::map<State, bool> safe;
    State goal{};
    unsigned best = ~0u;
    for(auto const& [state, how] : seen) {
        if(state.foot == way.in || state.foot == way.on) {
            safe[state] = true;
            queue.push_back(state);
        }
        if(state.foot == way.on && how.cost < best) {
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
    if(best != way.actions)
        std::fprintf(stderr, "board %d: %u actions, %zu states\n", board, best, seen.size());
    CHECK(best == way.actions);
    CHECK(safe.size() == seen.size());

    std::vector<Move> answer;
    for(State at = goal; at != first; at = seen.at(at).before)
        answer.push_back(seen.at(at).move);
    std::reverse(answer.begin(), answer.end());
    return answer;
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

// Turns without a step, since what stands there is solid or the press comes first.
void act(DIRECTION dir) {
    game.player.facing = dir;
    frame(0, BTN_A);
    for(unsigned i = 0; i < 12 * TILE && pushing(); ++i)
        frame();
    CHECK(!pushing());
    frame();
}

// The answer of the search, played with the buttons, step by step beside the search's own states.
void play(uint8_t board, std::vector<Move> const& answer) {
    begin(board);
    State state = read_state(board);
    CHECK(state.foot == WAYS[board].in);
    for(Move move : answer) {
        State expected;
        CHECK(apply(board, state, move, expected));
        if(move.act) {
            act(move.dir);
        } else {
            TilePos const to = tile_of(board, expected.foot);
            for(unsigned i = 0;
                i < 2 * TILE && (game.player.x != to.x * TILE || game.player.y != to.y * TILE); ++i)
                frame(BUTTONS[move.dir]);
        }
        state = read_state(board);
        CHECK(state == expected);
        // The scarecrows are drawn, solid, where the state has them.
        refresh_tile_cache();
        for(uint8_t i = 0; i < BOARDS[board].pieces; ++i)
            if(TilePos const at = tile_of(board, state.pieces[i]); cached_tile(at) != TILE_OUTSIDE)
                CHECK(tile_solid(cached_tile(at)));
    }
    CHECK(state.foot == WAYS[board].on && lines.empty());
    if(board == BOARD_HALL_ONE)
        CHECK(game.get_flag(FLAG_ROSE_HALL_ONE));
    if(board == BOARD_HALL_TWO)
        CHECK(game.get_flag(FLAG_ROSE_HALL_TWO));
    // The scarecrows are back when the traveler comes again.
    world_enter(game.area, game.player.x, game.player.y, NORTH);
    update_visible_world(0, false);
    for(uint8_t i = 0; i < BOARDS[board].pieces; ++i)
        CHECK(piece_cell(board, i) == BOARDS[board].start[i]);
}

// Without the silk rose a hat is only a hat and a scarecrow stands fast, and each says so.
void nothing_without_the_rose() {
    begin(BOARD_RIVER);
    for(uint16_t flag = FLAG_ROSE_STARTED; flag <= FLAG_ROSE_REPORTED; ++flag)
        game.clear_flag((FLAG)flag);
    auto beside = [](uint8_t cell) {
        TilePos const at = tile_of(BOARD_RIVER, cell);
        game.player = {(uint16_t)(at.x * TILE), (uint16_t)((at.y + 1) * TILE), NORTH, 0};
        update_visible_world(0, false);
        lines.clear();
    };
    State const before = read_state(BOARD_RIVER);
    beside(BOARDS[BOARD_RIVER].post[1]);
    uint8_t west = NO_CELL;
    for(uint8_t cell : BOARDS[BOARD_RIVER].post)
        if(cell != NO_CELL && (cell & 15) < 4)
            west = cell;
    CHECK(west != NO_CELL);
    beside(west);
    frame(0, BTN_A);
    CHECK(lines.size() == 1 && lines[0] == dialog::vanishing_act::hat_quiet());
    beside(BOARDS[BOARD_RIVER].start[0]);
    frame(0, BTN_A);
    CHECK(lines.size() == 1 && lines[0] == dialog::vanishing_act::scarecrow_quiet());
    CHECK(!pushing() && read_state(BOARD_RIVER).pieces == before.pieces);
    // The same hat answers to the rose.
    for(FLAG flag : {FLAG_ROSE_STARTED, FLAG_ROSE_HOUSE})
        game.set_flag(flag);
    beside(west);
    frame(0, BTN_A);
    CHECK(lines.empty() && read_state(BOARD_RIVER).pieces != before.pieces);
}

} // namespace

int main() {
    story_stub_reset(BATTLE_VICTORY);
    game_new();
    layouts_match_maps();
    for(uint8_t board = 0; board < BOARD_COUNT; ++board)
        play(board, explore(board));
    nothing_without_the_rose();
    std::puts("PASS trade boards");
}
