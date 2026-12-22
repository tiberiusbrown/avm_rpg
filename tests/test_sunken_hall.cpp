// The sunken hall and The Lost Explorer: the way down, the puzzles, the spiders, Jory's release and
// both ends of the quest, and the debug starts that lead to them.

#include "logic/area_sunken_hall.h"

#include "companions.h"
#include "dialog.h"
#include "encounter.h"
#include "equipment.h"
#include "logic/debug_start.h"
#include "logic/npc_logic.h"
#include "logic/story.h"
#include "npc.h"
#include "quest.h"
#include "save_areas.h"
#include "story_stub.h"
#include "world_assets.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <set>
#include <string>
#include <vector>

using namespace positions;

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if(!(condition)) {                                                                         \
            std::fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition);               \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while(0)

namespace {

// Every spoken line so far, with its speaker.
std::vector<std::string> lines;
bool answer_yes;

bool record(NPC_ID speaker, char const* words) {
    lines.push_back(std::to_string((int)speaker) + ":" + words);
    return true;
}

} // namespace

bool dialog_show(char const* words) {
    return record(NPC_NONE, words);
}

bool dialog_show(NPC_ID id, char const* words) {
    return record(id, words);
}

bool dialog_ask(char const* question) {
    record(NPC_NONE, question);
    return answer_yes;
}

bool dialog_ask(NPC_ID id, char const* question) {
    record(id, question);
    return answer_yes;
}

namespace {

namespace words = dialog::lost_explorer;

// Whether the lines so far are exactly these beats, in order.
template <class... Beats> bool spoke(Beats... beats) {
    auto const told = lines;
    lines.clear();
    (static_cast<void>(beats()), ...);
    auto const expected = lines;
    lines = told;
    return !told.empty() && told == expected;
}

constexpr uint8_t BUTTONS[] = {BTN_UP, BTN_RIGHT, BTN_DOWN, BTN_LEFT};

unsigned completions;
uint8_t completed_experience, completed_gold;

void frame(uint8_t held = 0, uint8_t pressed = 0) {
    game_update(held, pressed);
    QuestNotice notice;
    while(quest_take_notice(notice))
        if(!notice.started && notice.quest == QUEST_LOST_EXPLORER) {
            ++completions;
            completed_experience = notice.experience;
            completed_gold = notice.gold;
        }
    quest_take_level_ups();
}

void frames(unsigned count) {
    while(count--)
        frame();
}

TilePos offset(TilePos cell, int dx, int dy) {
    return {cell.area, (uint8_t)(cell.x + dx), (uint8_t)(cell.y + dy)};
}

// Moves the traveler within the area that they are in, which keeps what the visit has changed.
void stand(TilePos cell, DIRECTION facing = SOUTH) {
    CHECK(game.area == cell.area);
    game.player = {(uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE), facing, 0};
    update_visible_world(0, false);
}

void enter(TilePos cell, DIRECTION facing = SOUTH) {
    world_enter(cell.area, (uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE), facing);
    update_visible_world(0, false);
}

// Walks in one direction until the traveler's position reaches the cell's, along that axis.
void walk(DIRECTION direction, TilePos to) {
    uint16_t const x = (uint16_t)(to.x * TILE), y = (uint16_t)(to.y * TILE);
    for(unsigned i = 0; i < 40 * TILE; ++i) {
        bool const there = direction == EAST    ? game.player.x >= x
                           : direction == WEST  ? game.player.x <= x
                           : direction == SOUTH ? game.player.y >= y
                                                : game.player.y <= y;
        if(there)
            return;
        frame(BUTTONS[direction]);
    }
    CHECK(!"the traveler did not get there");
}

void talk(NPC_ID id) {
    lines.clear();
    npc_talk(id);
    frame();
}

// A new game in which Nessa's request has been made, just inside the hall.
void fresh_hall() {
    debug_start(DEBUG_START_SUNKEN_HALL);
    update_visible_world(0, false);
    lines.clear();
}

void set(std::initializer_list<FLAG> flags) {
    for(FLAG flag : flags)
        game.set_flag(flag);
}

void beat_spiders() {
    set({enemy_defeated_flag_at(SUNKEN_SPIDER_WEST_SPAWN),
         enemy_defeated_flag_at(SUNKEN_SPIDER_EAST_SPAWN)});
}

uint8_t shown(TilePos cell) {
    refresh_tile_cache();
    return cached_tile(cell);
}

// The map's own tile, which no handler has changed.
uint8_t painted(TilePos cell) {
    Area const* area = world_area(cell.area);
    return area->tiles[(unsigned)cell.y * area->width + cell.x];
}

// ---- The block chamber ----

struct Cell {
    int x, y;

    bool operator<(Cell const& o) const {
        return y != o.y ? y < o.y : x < o.x;
    }

    bool operator==(Cell const&) const = default;
};

constexpr int DX[] = {0, 1, 0, -1}, DY[] = {-1, 0, 1, 0};
using Blocks = std::array<Cell, sunken_hall::BLOCK_COUNT>;

struct Push {
    Cell block;
    DIRECTION way;
};

Cell cell_of(TilePos pos) {
    return {pos.x, pos.y};
}

// The ground as the map paints it, which every closed gate stands on.
bool open_ground(Cell c) {
    Area const* area = world_area(AREA_SUNKEN_HALL);
    if(c.x < 0 || c.y < 0 || c.x >= area->width || c.y >= area->height)
        return false;
    // Jory's key opens the gate past the antechamber before anything beyond it is reached.
    if(c == cell_of(SunkenKeyGate))
        return true;
    return !tile_solid(painted({AREA_SUNKEN_HALL, (uint8_t)c.x, (uint8_t)c.y}));
}

std::set<Cell> reach(Cell from, std::set<Cell> const& stones) {
    std::set<Cell> seen{from};
    std::vector<Cell> next{from};
    while(!next.empty()) {
        Cell const c = next.back();
        next.pop_back();
        for(int d = 0; d < 4; ++d) {
            Cell const n{c.x + DX[d], c.y + DY[d]};
            if(open_ground(n) && !stones.count(n) && seen.insert(n).second)
                next.push_back(n);
        }
    }
    return seen;
}

// Whether the rules of advance_push let a stone move onto the cell.
bool takes_stone(Cell c, std::set<Cell> const& stones) {
    TilePos const pos{AREA_SUNKEN_HALL, (uint8_t)c.x, (uint8_t)c.y};
    if(!SunkenBlockBoardRegion.contains(pos) || !open_ground(c) || stones.count(c))
        return false;
    uint8_t const tile = painted(pos);
    return !tile_portal(tile) && tile != DUNGEON_TILE_FLOOR_GRATE;
}

// Searches every arrangement that play can reach. Returns a shortest solution, and requires that no
// arrangement shuts the traveler away from the way out.
std::vector<Push> solve_blocks() {
    struct State {
        Blocks blocks;
        Cell player;
        std::vector<Push> pushes;
    };

    auto stones_of = [](Blocks const& b) { return std::set<Cell>(b.begin(), b.end()); };
    auto key = [&](Blocks b, Cell player) {
        std::sort(b.begin(), b.end());
        Cell const least = *reach(player, stones_of(b)).begin();
        std::vector<int> out;
        for(Cell c : b) {
            out.push_back(c.x);
            out.push_back(c.y);
        }
        out.push_back(least.x);
        out.push_back(least.y);
        return out;
    };
    Cell const way_out = cell_of(SunkenHallExit);
    std::set<Cell> seals;
    for(uint8_t i = 0; i < SunkenSealsRegion.width; ++i)
        seals.insert({SunkenSealsRegion.origin.x + i, SunkenSealsRegion.origin.y});

    State start{{cell_of(SunkenBlockA), cell_of(SunkenBlockB), cell_of(SunkenBlockC)},
                cell_of(SunkenHallSpawn),
                {}};
    std::deque<State> queue{start};
    std::set<std::vector<int>> seen{key(start.blocks, start.player)};
    std::vector<Push> solution;
    while(!queue.empty()) {
        State const state = queue.front();
        queue.pop_front();
        std::set<Cell> const stones = stones_of(state.blocks);
        std::set<Cell> const floor = reach(state.player, stones);
        CHECK(floor.count(way_out));
        if(stones == seals) {
            // The solved chamber takes no more pushes.
            if(solution.empty())
                solution = state.pushes;
            continue;
        }
        for(unsigned i = 0; i < state.blocks.size(); ++i)
            for(int d = 0; d < 4; ++d) {
                Cell const block = state.blocks[i];
                Cell const behind{block.x - DX[d], block.y - DY[d]};
                Cell const ahead{block.x + DX[d], block.y + DY[d]};
                if(!floor.count(behind) || !takes_stone(ahead, stones))
                    continue;
                State next = state;
                next.blocks[i] = ahead;
                next.player = behind;
                next.pushes.push_back({block, (DIRECTION)d});
                if(seen.insert(key(next.blocks, next.player)).second)
                    queue.push_back(next);
            }
    }
    return solution;
}

// Faces a cell from beside it, presses A, and lets what follows play out.
void work(TilePos target, DIRECTION facing) {
    stand(offset(target, -DX[facing], -DY[facing]), facing);
    frame(0, BTN_A);
    frames(TILE + 4);
}

unsigned stones_at(TilePos cell) {
    unsigned count = 0;
    for(uint8_t i = 0; i < sunken_hall::BLOCK_COUNT; ++i)
        count += sunken_hall::piece_pos(i) == cell;
    return count;
}

void blocks() {
    fresh_hall();
    CHECK(!area_allows_saving(AREA_SUNKEN_HALL) && (hidden_menu_items() & 1u << PAUSE_SAVE));
    std::vector<Push> const solution = solve_blocks();
    // Long enough to take thought.
    CHECK(solution.size() >= 20);

    // A visit's pushes are undone by leaving and coming back.
    Push const first = solution.front();
    TilePos const block{AREA_SUNKEN_HALL, (uint8_t)first.block.x, (uint8_t)first.block.y};
    work(block, first.way);
    CHECK(!stones_at(block));
    enter(SunkenHallSpawn);
    CHECK(stones_at(block) == 1);

    TilePos const gate = SunkenBlockGate;
    CHECK(tile_solid(shown(gate)));
    for(unsigned i = 0; i < solution.size(); ++i) {
        Push const push = solution[i];
        TilePos const from{AREA_SUNKEN_HALL, (uint8_t)push.block.x, (uint8_t)push.block.y};
        TilePos const to = offset(from, DX[push.way], DY[push.way]);
        CHECK(!game.get_flag(FLAG_SUNKEN_BLOCKS_SOLVED) && stones_at(from) == 1);
        sfx_stub_reset();
        work(from, push.way);
        CHECK(sfx_stub_count() >= 1 && sfx_stub_record(0).effect == SFX_BOULDER_ROLL);
        if(i + 1 < solution.size())
            CHECK(stones_at(to) == 1 && !stones_at(from));
    }
    CHECK(game.get_flag(FLAG_SUNKEN_BLOCKS_SOLVED));
    stand(offset(gate, -2, 0), EAST);
    CHECK(shown(gate) == DUNGEON_TILE_GATE_SIDE_OPEN);

    // The stones stay on their seals for good, and take no more pushes.
    enter(SunkenHallSpawn);
    for(uint8_t i = 0; i < SunkenSealsRegion.width; ++i) {
        TilePos const seal = offset(SunkenSealsRegion.origin, i, 0);
        stand(offset(seal, 0, 1), NORTH);
        CHECK(shown(seal) == DUNGEON_TILE_STONE_BLOCK_SET);
        sfx_stub_reset();
        frame(0, BTN_A);
        frames(TILE + 4);
        CHECK(!sfx_stub_count() && !game.can_interact);
    }
}

// ---- The spiders ----

void spiders() {
    story_stub_reset(BATTLE_VICTORY);
    fresh_hall();
    set({FLAG_SUNKEN_BLOCKS_SOLVED});
    stand(offset(SunkenWebArch, 0, 2), NORTH);
    CHECK(tile_solid(shown(SunkenWebArch)));

    // Meeting either spider brings both into one fight.
    stand(offset(SunkenBlockGate, -1, 0), EAST);
    for(unsigned i = 0; i < 20 * TILE && !story_stub_battles(); ++i) {
        frame(BTN_RIGHT);
        CHECK(encounter_run() == PLAY_CONTINUE);
    }
    CHECK(story_stub_battles() == 1);
    CHECK(sunken_spiders_beaten() &&
          game.get_flag(enemy_defeated_flag_at(SUNKEN_SPIDER_EAST_SPAWN)));
    stand(offset(SunkenWebArch, 0, 2), NORTH);
    CHECK(shown(SunkenWebArch) == DUNGEON_TILE_ARCHWAY);
}

// ---- The light chamber ----

void light() {
    fresh_hall();
    set({FLAG_SUNKEN_BLOCKS_SOLVED});
    beat_spiders();
    stand(SunkenHallSpawn);

    // Wherever the sliding pieces stand, every other cell of the floor can still be walked to from
    // the way in, so no push shuts anyone in.
    TileRegion const rails[] = {SunkenMirrorRailRegion, SunkenShutterRailWestRegion,
                                SunkenShutterRailNorthRegion};
    for(uint8_t m = 0; m < 3; ++m)
        for(uint8_t w = 0; w < 2; ++w)
            for(uint8_t n = 0; n < 2; ++n) {
                std::set<Cell> const pieces{cell_of(offset(rails[0].origin, m, 0)),
                                            cell_of(offset(rails[1].origin, w, 0)),
                                            cell_of(offset(rails[2].origin, 0, n))};
                std::set<Cell> const floor = reach(cell_of(offset(SunkenWebArch, 0, -1)), pieces);
                for(uint8_t y = 0; y < SunkenLightFloorRegion.height; ++y)
                    for(uint8_t x = 0; x < SunkenLightFloorRegion.width; ++x) {
                        Cell const c = cell_of(offset(SunkenLightFloorRegion.origin, x, y));
                        if(open_ground(c) && !pieces.count(c))
                            CHECK(floor.count(c));
                    }
            }

    stand(offset(SunkenLightGate, 2, 0), WEST);
    CHECK(tile_solid(shown(SunkenLightGate)));

    // The one arrangement that holds both crystals: the sliding mirror west, the north shutter
    // south, and every turning mirror turned. Nothing short of all of it solves the chamber.
    work(SunkenSlidingMirror, WEST);
    CHECK(sunken_hall::piece_pos(sunken_hall::BLOCK_COUNT) == offset(SunkenSlidingMirror, -1, 0));
    work(SunkenShutterNorth, SOUTH);
    CHECK(sunken_hall::piece_pos(sunken_hall::BLOCK_COUNT + 2) == offset(SunkenShutterNorth, 0, 1));
    for(uint8_t i = 0; i < sunken_hall::MIRROR_COUNT; ++i) {
        CHECK(!game.get_flag(FLAG_SUNKEN_LIGHT_SOLVED));
        stand(offset(sunken_hall::TURNING[i].pos, 0, 1), NORTH);
        frame(0, BTN_A);
        frame();
    }
    CHECK(game.get_flag(FLAG_SUNKEN_LIGHT_SOLVED));
    stand(offset(SunkenLightGate, 2, 0), WEST);
    CHECK(shown(SunkenLightGate) == DUNGEON_TILE_GATE_SIDE_OPEN);

    // The solved chamber is fixed, on this visit and every later one.
    uint8_t const solved = sunken_hall::light_state();
    stand(offset(sunken_hall::TURNING[0].pos, 0, 1), NORTH);
    frame(0, BTN_A);
    CHECK(sunken_hall::light_state() == solved);
    enter(SunkenHallSpawn);
    CHECK(sunken_hall::light_state() == solved);
    CHECK(sunken_hall::piece_pos(sunken_hall::BLOCK_COUNT) == offset(SunkenSlidingMirror, -1, 0));
}

// ---- The cell ----

// At the cell's hall with every earlier chamber behind.
void at_the_plates() {
    fresh_hall();
    set({FLAG_SUNKEN_BLOCKS_SOLVED, FLAG_SUNKEN_LIGHT_SOLVED});
    beat_spiders();
    enter(offset(SunkenPlatesRegion.origin, 4, 0), WEST);
    lines.clear();
}

// Walks over all of the plates but the middle one, once each.
void light_the_ring() {
    TilePos const corner = SunkenPlatesRegion.origin;
    walk(WEST, offset(corner, 2, 0));
    walk(WEST, offset(corner, 0, 0));
    walk(SOUTH, offset(corner, 0, 2));
    walk(EAST, offset(corner, 2, 2));
    for(unsigned i = 0; i < 2 * TILE && !game.get_flag(FLAG_EXPLORER_FREED); ++i)
        frame(BTN_UP);
}

void plates_and_bars() {
    at_the_plates();
    TilePos const middle = offset(SunkenPlatesRegion.origin, 1, 1);

    // A traveler who walks up to the bars is close enough to speak through them. The scene is
    // prepared afresh here, which casts Jory behind them.
    enter(offset(SunkenCellGate, 1, 0), WEST);
    CHECK(npc_find(NPC_JORY));
    for(unsigned i = 0; i < 2 * TILE; ++i)
        frame(BTN_LEFT);
    CHECK(game.player.x > SunkenCellGate.x * TILE);
    lines.clear();
    frame(0, BTN_A);
    CHECK(spoke(words::bars));

    // A step lights a plate and the next step onto it darkens it. Standing does neither.
    stand(offset(middle, 0, -2), SOUTH);
    walk(SOUTH, offset(middle, 0, -1));
    CHECK(sunken_hall::plate_lit(1) && !sunken_hall::plate_lit(4));
    // Each plate shows its state.
    for(uint8_t plate = 0; plate < sunken_hall::PLATE_COUNT; ++plate)
        CHECK(shown(sunken_hall::cell_at(SunkenPlatesRegion, plate)) ==
              (sunken_hall::plate_lit(plate) ? DUNGEON_TILE_PRESSURE_PLATE_DOWN
                                             : DUNGEON_TILE_PRESSURE_PLATE));
    frames(8);
    CHECK(sunken_hall::plate_lit(1));
    walk(NORTH, offset(middle, 0, -2));
    walk(SOUTH, offset(middle, 0, -1));
    CHECK(!sunken_hall::plate_lit(1));

    // The ring with the middle dark opens the cell and both ends of the way back.
    stand(offset(SunkenPlatesRegion.origin, 4, 0), WEST);
    CHECK(tile_solid(shown(SunkenCellGate)));
    light_the_ring();
    CHECK(game.get_flag(FLAG_EXPLORER_FREED));
    for(uint8_t plate = 0; plate < sunken_hall::PLATE_COUNT; ++plate)
        CHECK(sunken_hall::plate_lit(plate) == (plate != 4));
    stand(offset(SunkenPlatesRegion.origin, 4, 1), WEST);
    for(uint8_t plate = 0; plate < sunken_hall::PLATE_COUNT; ++plate)
        CHECK(shown(sunken_hall::cell_at(SunkenPlatesRegion, plate)) ==
              (plate != 4 ? DUNGEON_TILE_PRESSURE_PLATE_DOWN : DUNGEON_TILE_PRESSURE_PLATE));
    stand(offset(SunkenCellGate, 1, 0), WEST);
    CHECK(shown(SunkenCellGate) == DUNGEON_TILE_GATE_SIDE_OPEN);
    stand(offset(SunkenReturnTopGate, 2, 0), WEST);
    CHECK(shown(SunkenReturnTopGate) == DUNGEON_TILE_GATE_SIDE_OPEN);
}

// From the far side of the board the cell is out of view, and Jory calls out once the traveler
// turns back toward it.
void turn_to_the_cell() {
    for(unsigned i = 0; i < 4 * TILE && lines.empty(); ++i)
        frame(BTN_LEFT);
    CHECK(!lines.empty() && npc_find(NPC_JORY) && npc_find(NPC_JORY)->behavior == NPC_TARGET);
}

// Opens the cell and waits for Jory to walk over and have their say.
void free_jory(bool accept) {
    at_the_plates();
    answer_yes = accept;
    lines.clear();
    light_the_ring();
    CHECK(game.get_flag(FLAG_EXPLORER_FREED));
    turn_to_the_cell();
    unsigned waited = 0;
    for(; waited < 40 * TILE && !game.get_flag(FLAG_EXPLORER_THANKED); ++waited)
        frame();
    CHECK(game.get_flag(FLAG_EXPLORER_THANKED) && waited > TILE);
}

// Nothing holds the traveler while Jory walks over. One who walks off hears them on coming back.
void jory_waits_to_be_seen() {
    at_the_plates();
    answer_yes = false;
    lines.clear();
    light_the_ring();
    turn_to_the_cell();
    lines.clear();
    // Off along the passage that leads back to the light chamber.
    walk(NORTH, offset(SunkenPlatesRegion.origin, 0, 0));
    walk(EAST, offset(SunkenPlatesRegion.origin, 9, 0));
    frames(40 * TILE);
    Npc const* jory = npc_find(NPC_JORY);
    CHECK(jory && !npc_visible(jory->actor.x, jory->actor.y));
    CHECK(lines.empty() && !game.get_flag(FLAG_EXPLORER_THANKED));
    for(unsigned i = 0; i < 10 * TILE && lines.empty(); ++i)
        frame(BTN_LEFT);
    CHECK(spoke(words::thanks, words::offer, words::decline));
}

void jory_joins_or_leaves() {
    fresh_hall();
    uint8_t const party = game.party.count;
    free_jory(true);
    CHECK(spoke(words::freed, words::thanks, words::offer, words::join));
    CHECK(game.party.count == party + 1 && !npc_find(NPC_JORY));

    free_jory(false);
    CHECK(spoke(words::freed, words::thanks, words::offer, words::decline));
    CHECK(game.party.count == party);
    // Jory stays put for as long as the traveler stays, and says to go on without them.
    CHECK(npc_find(NPC_JORY));
    Actor const stood = npc_find(NPC_JORY)->actor;
    frames(20 * TILE);
    CHECK(npc_find(NPC_JORY) && npc_find(NPC_JORY)->actor.x == stood.x &&
          npc_find(NPC_JORY)->actor.y == stood.y);
    talk(NPC_JORY);
    CHECK(spoke(words::leaving));
    // Walking on leaves Jory out of sight, and only then are they gone.
    bool seen = true;
    auto go_to = [&](DIRECTION direction, TilePos to) {
        for(unsigned i = 0; i < 40 * TILE; ++i) {
            if(direction == SOUTH ? game.player.y >= to.y * TILE : game.player.x >= to.x * TILE)
                return;
            if(Npc const* jory = npc_find(NPC_JORY))
                seen = npc_visible(jory->actor.x, jory->actor.y);
            frame(BUTTONS[direction]);
        }
    };
    go_to(SOUTH, offset(SunkenPlatesRegion.origin, 0, 4));
    go_to(EAST, offset(SunkenPlatesRegion.origin, 5, 4));
    CHECK(!npc_find(NPC_JORY) && !seen);

    // Jory is at home from then on, and can still be asked along.
    enter(offset(JoryHomeSite, 0, 1), NORTH);
    CHECK(npc_find(NPC_JORY));
    answer_yes = true;
    talk(NPC_JORY);
    CHECK(spoke(words::home, words::offer, words::join));
    CHECK(game.party.count == party + 1);

    // A full company takes nobody on.
    at_the_plates();
    CHECK(party_add(party_new_member(NPC_GARRICK, MOVEMENT_CHARGE, ATTACK_REACH)) &&
          party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT)) &&
          party_add(party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT)));
    CHECK(game.party.count == PARTY_CAPACITY);
    answer_yes = true;
    set({FLAG_EXPLORER_FREED});
    enter(offset(SunkenCellGate, 1, 0), WEST);
    talk(NPC_JORY);
    CHECK(spoke(words::thanks, words::full));
    CHECK(game.party.count == PARTY_CAPACITY);
}

// Whether followers may stand where an actor does.
bool open_to_followers(Actor const& actor) {
    return !companion_excluded({game.area, (uint8_t)((actor.x + FOOT_CENTER_X) >> TILE_SHIFT),
                                (uint8_t)((actor.y + FOOT_CENTER_Y) >> TILE_SHIFT)});
}

// Whichever plate is set last, and from whichever side, Jory walks out without setting foot on the
// plates, and having joined follows the traveler from there.
void jory_follows() {
    struct Last {
        // The plate of the board, and the way that the traveler steps onto it from beside it.
        int x, y;
        DIRECTION step;
        // The cell off the board to come back to on the way to the hall's south side.
        int back_x, back_y;
    };

    static constexpr Last LAST[] = {
        {0, 0, EAST, -1, 0}, {0, 1, EAST, -1, 1},  {0, 2, EAST, -1, 2}, {2, 0, WEST, 3, 0},
        {2, 1, WEST, 3, 1},  {2, 2, WEST, 3, 2},   {0, 2, NORTH, 0, 3}, {1, 2, NORTH, 1, 3},
        {2, 2, NORTH, 2, 3}, {1, 0, SOUTH, 1, -1},
    };
    TilePos const corner = SunkenPlatesRegion.origin;
    auto set_the_last = [&](Last const& last, bool accept) {
        at_the_plates();
        TilePos const plate = offset(corner, last.x, last.y);
        enter(offset(plate,
                     last.step == EAST   ? -1
                     : last.step == WEST ? 1
                                         : 0,
                     last.step == SOUTH   ? -1
                     : last.step == NORTH ? 1
                                          : 0),
              last.step);
        for(uint8_t i = 0; i < sunken_hall::PLATE_COUNT; ++i)
            if((sunken_hall::PLATE_PATTERN >> i & 1) && i != 3 * last.y + last.x)
                game.transient_bits.set_flag((uint16_t)(sunken_hall::PLATE_BIT + i));
        answer_yes = accept;
        for(unsigned i = 0; i < 2 * TILE && !game.get_flag(FLAG_EXPLORER_FREED); ++i)
            frame(BUTTONS[last.step]);
        CHECK(game.get_flag(FLAG_EXPLORER_FREED));
        frame();
        if(lines.empty())
            turn_to_the_cell();
        for(unsigned i = 0; i < 40 * TILE && !game.get_flag(FLAG_EXPLORER_THANKED); ++i) {
            if(Npc const* jory = npc_find(NPC_JORY))
                CHECK(open_to_followers(jory->actor));
            frame();
        }
        CHECK(game.get_flag(FLAG_EXPLORER_THANKED));
    };
    for(Last const& last : LAST) {
        // Jory joins the traveler, who set out alone.
        set_the_last(last, true);
        CHECK(game.party.count == 2);
        uint8_t const index = (uint8_t)(companion_count() - 1);
        Actor const joined = companion_actor(index);
        CHECK(open_to_followers(joined));

        // Off the plates the way that was least far, around them, and along the hall's south side.
        TilePos const back = offset(corner, last.back_x, last.back_y);
        if(last.step == EAST)
            walk(WEST, back);
        else if(last.step == WEST)
            walk(EAST, back);
        else if(last.step == SOUTH)
            walk(NORTH, back);
        else
            walk(SOUTH, back);
        if(last.step == SOUTH) {
            walk(EAST, offset(corner, 3, -1));
            walk(SOUTH, offset(corner, 3, 4));
        } else {
            walk(SOUTH, offset(back, 0, 4 - last.back_y));
        }
        TilePos const rest = offset(corner, 2, 4);
        walk(game.player.x < rest.x * TILE ? EAST : WEST, rest);
        frames(10 * TILE);

        Actor const& jory = companion_actor(index);
        CHECK(jory.x != joined.x || jory.y != joined.y);
        CHECK(std::abs((int)jory.x - (int)game.player.x) +
                  std::abs((int)jory.y - (int)game.player.y) <=
              3 * TILE);

        // Turned down, Jory stays, and leaves the way into the cell open: along the door's row
        // from the plates, and on to the chest.
        set_the_last(last, false);
        CHECK(npc_find(NPC_JORY));
        TilePos const door = SunkenCellGate;
        TilePos const before = offset(corner, 0, door.y - corner.y);
        walk(game.player.x < before.x * TILE ? EAST : WEST, before);
        walk(game.player.y < before.y * TILE ? SOUTH : NORTH, before);
        walk(WEST, offset(SunkenChest, 0, 2));
        walk(NORTH, offset(SunkenChest, 0, 1));
        frame(0, BTN_A);
        CHECK(game.get_flag(FLAG_SUNKEN_CHEST_LOOTED));
    }
}

void chest() {
    free_jory(false);
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_FIRSTSTRIKE_SWORD));
    stand(offset(SunkenChest, 0, 1), NORTH);
    frame(0, BTN_A);
    CHECK(game.get_flag(FLAG_SUNKEN_CHEST_LOOTED) && game.gold == gold + 30 &&
          equipment_owned(ITEM_FIRSTSTRIKE_SWORD));
    frame(0, BTN_A);
    CHECK(game.gold == gold + 30);
}

// ---- The two ends of the quest ----

void barn() {
    debug_start(DEBUG_START_EXPLORER_OFFER);
    update_visible_world(0, false);
    lines.clear();
    CHECK(quest_status(QUEST_LOST_EXPLORER) == QUEST_NOT_STARTED);
    // Nessa paces up and down before the barn, and goes nowhere else.
    Npc const* nessa = npc_find(NPC_NESSA);
    CHECK(nessa && nessa->behavior == NPC_WANDER);
    uint16_t north = nessa->actor.y, south = nessa->actor.y;
    for(unsigned i = 0; i < 3000; ++i) {
        frame();
        nessa = npc_find(NPC_NESSA);
        CHECK(nessa && nessa->actor.x == NessaPost.x * TILE);
        north = std::min(north, nessa->actor.y);
        south = std::max(south, nessa->actor.y);
    }
    CHECK(north >= (NessaPost.y - 1) * TILE && south <= (NessaPost.y + 1) * TILE);
    CHECK(south - north >= TILE);

    enter(offset(NessaPost, 0, 3), NORTH);
    QUEST_ID const tracked = quest_selected();
    talk(NPC_NESSA);
    CHECK(spoke(words::barn, words::request));
    CHECK(game.get_flag(FLAG_EXPLORER_STARTED) &&
          quest_status(QUEST_LOST_EXPLORER) == QUEST_ACTIVE &&
          quest_selected() == tracked);
    talk(NPC_NESSA);
    CHECK(spoke(words::waiting));

    enter(offset(SunkenHallEntrance, 0, 1), NORTH);
    for(unsigned i = 0; i < 2 * TILE && game.area == AREA_OUTDOOR; ++i)
        frame(BTN_UP);
    CHECK(game.area == AREA_SUNKEN_HALL);
}

// Anyone can climb down. The gate past the antechamber is locked, and Jory's note beside it sends
// a traveler whom Nessa has not asked to them for the key.
void antechamber() {
    debug_start(DEBUG_START_EXPLORER_OFFER);
    update_visible_world(0, false);
    lines.clear();
    enter(offset(SunkenHallEntrance, 0, 1), NORTH);
    for(unsigned i = 0; i < 2 * TILE && game.area == AREA_OUTDOOR; ++i)
        frame(BTN_UP);
    CHECK(game.area == AREA_SUNKEN_HALL);

    stand(offset(SunkenKeyGate, 0, 1), NORTH);
    lines.clear();
    frame(0, BTN_A);
    CHECK(spoke(words::gate_locked));
    CHECK(tile_solid(shown(SunkenKeyGate)) && !game.get_flag(FLAG_EXPLORER_GATE) &&
          quest_status(QUEST_LOST_EXPLORER) == QUEST_NOT_STARTED);

    stand(offset(JoryNote, 0, 1), NORTH);
    lines.clear();
    frame(0, BTN_A);
    CHECK(spoke(words::note));
    CHECK(quest_status(QUEST_LOST_EXPLORER) == QUEST_ACTIVE &&
          !game.get_flag(FLAG_EXPLORER_STARTED));
    CHECK(!std::strcmp(quest_objective(QUEST_LOST_EXPLORER), words::objective_key()));
    lines.clear();
    frame(0, BTN_A);
    CHECK(spoke(words::note) && !game.get_flag(FLAG_EXPLORER_STARTED));

    enter(offset(NessaPost, 0, 3), NORTH);
    CHECK(save_valid()); // The note alone is a state that saves.
    talk(NPC_NESSA);
    CHECK(spoke(words::key_asked));
    CHECK(game.get_flag(FLAG_EXPLORER_STARTED));
    CHECK(!std::strcmp(quest_objective(QUEST_LOST_EXPLORER), words::objective_find()));
    talk(NPC_NESSA);
    CHECK(spoke(words::waiting));

    enter(SunkenHallSpawn);
    stand(offset(SunkenKeyGate, 0, 1), NORTH);
    lines.clear();
    frame(0, BTN_A);
    CHECK(spoke(words::gate_unlocked) && game.get_flag(FLAG_EXPLORER_GATE));
    CHECK(!tile_solid(shown(SunkenKeyGate)));
    lines.clear();
    frame(0, BTN_A);
    CHECK(lines.empty());
}

// Back from the south, Nessa waits just inside the village, calls out as the traveler comes up from
// the bridge, asks from where they stand, and then goes back to the barn.
void by_the_road() {
    debug_start(DEBUG_START_EXPLORER_RETURN);
    update_visible_world(0, false);
    lines.clear();
    frames(4);
    CHECK(lines.empty() && quest_status(QUEST_LOST_EXPLORER) == QUEST_NOT_STARTED);
    QUEST_ID const tracked = quest_selected();

    for(TilePos neighbor : {offset(NessaCaller, -1, 0), offset(NessaCaller, 1, 0),
                            offset(NessaCaller, 0, -1), offset(NessaCaller, 0, 1)}) {
        stand(neighbor);
        frame();
        CHECK(lines.empty() && quest_status(QUEST_LOST_EXPLORER) == QUEST_NOT_STARTED);
    }
    stand(offset(BramPost, 0, 2), NORTH);
    for(unsigned i = 0; i < 10 * TILE && lines.empty(); ++i)
        frame(BTN_UP);
    CHECK(spoke(words::call, words::returned, words::request));
    CHECK(game.player_is_on_tile(NessaCaller));
    CHECK(game.get_flag(FLAG_EXPLORER_STARTED) && quest_selected() == tracked);
    Npc const* nessa = npc_find(NPC_NESSA);
    CHECK(nessa && nessa->actor.x == NessaByRoad.x * TILE &&
          nessa->actor.y == NessaByRoad.y * TILE);
    CHECK(npc_visible(nessa->actor.x, nessa->actor.y));

    // Nothing holds the traveler, and nobody calls twice.
    lines.clear();
    uint16_t const y = game.player.y;
    for(unsigned i = 0; i < TILE; ++i)
        frame(BTN_UP);
    CHECK(game.player.y < y && lines.empty());

    // Watched all the way, Nessa gets home and paces again.
    for(unsigned i = 0; i < 40 * TILE; ++i) {
        frame();
        nessa = npc_find(NPC_NESSA);
        if(!nessa || nessa->behavior == NPC_WANDER)
            break;
    }
    CHECK(!nessa || nessa->behavior == NPC_WANDER);
    stand(offset(NessaPost, 0, 3), NORTH);
    frames(8);
    nessa = npc_find(NPC_NESSA);
    CHECK(nessa && nessa->behavior == NPC_WANDER && nessa->assigned_site == NessaPost);
    CHECK(nessa->actor.x == NessaPost.x * TILE);
}

// Whom the traveler passed at the barn before the report is at the bridge for the call all the
// same, however recently they were seen.
void seen_at_the_barn() {
    debug_start(DEBUG_START_EXPLORER_RETURN);
    game.clear_flag(FLAG_WATCHMAN_REPORTED);
    enter(offset(NessaPost, 0, 3), NORTH);
    frames(8);
    CHECK(npc_find(NPC_NESSA));
    stand(offset(BramPost, 0, 2), NORTH);
    frames(8);
    game.set_flag(FLAG_WATCHMAN_REPORTED);
    lines.clear();
    for(unsigned i = 0; i < 10 * TILE && lines.empty(); ++i)
        frame(BTN_UP);
    CHECK(spoke(words::call, words::returned, words::request));
}

void report() {
    free_jory(false);
    enter(offset(NessaPost, 0, 3), NORTH);
    uint16_t const gold = game.gold;
    unsigned const before = completions;
    talk(NPC_NESSA);
    CHECK(spoke(words::report, words::farewell));
    frame();
    CHECK(quest_status(QUEST_LOST_EXPLORER) == QUEST_COMPLETED && game.gold == gold + 30);
    CHECK(completions == before + 1 && completed_experience == 20 && completed_gold == 30);
    talk(NPC_NESSA);
    CHECK(spoke(words::farewell));
}

void debug_starts() {
    struct Start {
        DEBUG_START_POINT point;
        TilePos at;
        QUEST_STATUS status;
    };

    for(Start const& start :
        {Start{DEBUG_START_EXPLORER_OFFER, offset(NessaPost, 0, 3), QUEST_NOT_STARTED},
         Start{DEBUG_START_EXPLORER_RETURN, offset(BramPost, 0, 2), QUEST_NOT_STARTED},
         Start{DEBUG_START_EXPLORER_ENTRANCE, offset(SunkenHallEntrance, 0, 2), QUEST_ACTIVE},
         Start{DEBUG_START_SUNKEN_HALL, SunkenHallSpawn, QUEST_ACTIVE}}) {
        debug_start(start.point);
        update_visible_world(0, false);
        lines.clear();
        CHECK(game.area == start.at.area && player_terrain_clear(game.player.x, game.player.y));
        if(start.point != DEBUG_START_SUNKEN_HALL)
            CHECK(game.player_is_on_tile(start.at));
        CHECK(quest_status(QUEST_LOST_EXPLORER) == start.status);
        frames(8);
        CHECK(lines.empty() && game.area == start.at.area);
    }
}

} // namespace

int main() {
    story_stub_reset(BATTLE_VICTORY);
    debug_starts();
    antechamber();
    barn();
    by_the_road();
    seen_at_the_barn();
    blocks();
    spiders();
    light();
    plates_and_bars();
    jory_joins_or_leaves();
    jory_waits_to_be_seen();
    jory_follows();
    chest();
    report();
    std::puts("sunken hall: ok");
}
