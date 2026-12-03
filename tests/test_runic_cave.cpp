#include "logic/area_runic_cave.h"

#include "equipment.h"
#include "logic/debug_start.h"
#include "save_areas.h"
#include "story_stub.h"
#include "world_assets.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include <vector>

using namespace positions;
using namespace handler_impl::runic_cave;

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if(!(condition)) {                                                                         \
            std::fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #condition);               \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while(0)

bool dialog_show(char const* words) {
    story_stub_record_dialog(words);
    return true;
}

bool dialog_show(NPC_ID, char const*) {
    CHECK(false);
    return false;
}

bool dialog_ask(char const*) {
    CHECK(false);
    return false;
}

bool dialog_ask(NPC_ID, char const*) {
    CHECK(false);
    return false;
}

namespace {

constexpr uint8_t BUTTONS[] = {BTN_UP, BTN_RIGHT, BTN_DOWN, BTN_LEFT};

TilePos offset(TilePos cell, int8_t dx, int8_t dy) {
    return {cell.area, (uint8_t)(cell.x + dx), (uint8_t)(cell.y + dy)};
}

void stand(TilePos cell, DIRECTION facing = NORTH) {
    CHECK(game.area == cell.area);
    game.player = {(uint16_t)(cell.x * TILE), (uint16_t)(cell.y * TILE), facing, 0};
    update_visible_world(0, false);
}

void step_tile(DIRECTION direction) {
    uint16_t x = game.player.x, y = game.player.y;
    for(uint8_t frame = 0; frame < TILE; ++frame)
        game_update(BUTTONS[direction]);
    CHECK(game.player.x == x + TILE * ((direction == EAST) - (direction == WEST)));
    CHECK(game.player.y == y + TILE * ((direction == SOUTH) - (direction == NORTH)));
}

void take_passage(DIRECTION direction, uint8_t destination) {
    for(uint8_t i = 0; i <= TILE && game.area != destination; ++i)
        game_update(BUTTONS[direction]);
    CHECK(game.area == destination);
}

void fresh_cave() {
    debug_start(DEBUG_START_RUNIC_CAVE);
    update_visible_world(0, false);
    CHECK(game.player_is_on_tile(RunicCaveSpawn));
    CHECK(!area_allows_saving(game.area) && (hidden_menu_items() & 1u << PAUSE_SAVE));
    CHECK(!save_valid());
}

void sound(SFX effect, SFX then = SFX_NONE) {
    CHECK(sfx_stub_count() == 1);
    auto const& event = sfx_stub_record(0);
    CHECK(event.effect == effect && event.then == then && !event.ambient);
}

void clear_bits() {
    for(uint8_t byte : game.transient_bits.bytes)
        CHECK(!byte);
}

unsigned active_count() {
    unsigned count = 0;
    while(count < NPC_CAPACITY && game.npcs.actors[count].id)
        ++count;
    for(unsigned i = count; i < NPC_CAPACITY; ++i)
        CHECK(game.npcs.actors[i].id == NPC_NONE);
    return count;
}

void manual_actors() {
    debug_start_runic_cave();
    world_enter(AREA_OUTDOOR, BoulderA.x * TILE, (BoulderA.y + 2) * TILE, NORTH);
    CHECK(npc_find(NPC_BOULDER_A) && save_valid());
    StaticNpcSpawn pair[] = {
        {{(uint16_t)(game.player.x + 3), (uint16_t)(game.player.y - 16)}, NPC_STATIC_BOULDER},
        {{310, 430}, NPC_STATIC_BOULDER}};
    NPC_ID first = npc_static_spawn(pair, 2);
    CHECK(first >= NPC_MANUAL_FIRST);
    NPC_ID second = (NPC_ID)(first + 1);
    CHECK(npc_find(first) && npc_find(second) &&
          npc_sprite_row(*npc_find(first)) == pair[0].frame &&
          npc_sprite_row(*npc_find(second)) == pair[1].frame);
    CHECK(!scene_allows_saving() && !save_valid() && !save_restore());
    CHECK(!npc_move_to(first, 320, 480) &&
          !npc_push(first, EAST, handler_impl::one_cell(BoulderA)));
    npc_recruit(first);
    CHECK(npc_find(first));
    update_visible_world(BTN_A);
    CHECK(npc_find(first)->actor.x == pair[0].position.x);
    uint16_t boulder_x = npc_find(NPC_BOULDER_A)->actor.x;
    CHECK(npc_move_to(NPC_BOULDER_A, boulder_x + 1, BoulderA.y * TILE));
    for(uint8_t i = 0; i < TILE; ++i)
        game_update(0);
    CHECK(npc_find(NPC_BOULDER_A)->actor.x == boulder_x + 1);

    // Ordinary casts still move and are retired or recast by the policy stage. A manual actor
    // remains live outside the camera and cache, and can be moved explicitly after compaction.
    stand({AREA_OUTDOOR, 5, 12});
    npc_stage_begin();
    npc_stage_end();
    CHECK(!npc_find(NPC_BOULDER_A) && npc_find(first) && npc_find(second));
    CHECK(npc_static_retire(first));
    CHECK(npc_static_place(second, {83, 171}));
    CHECK(npc_find(second)->actor.x == 83 && npc_find(second)->actor.y == 171);
    CHECK(npc_static_retire(second) && !npc_static_retire(second));
    CHECK(!active_count() && scene_allows_saving() && save_valid() && save_restore());
    auto id = npc_static_spawn(pair[0]);
    CHECK(id && npc_find(id));
    npc_reset();
    CHECK(!active_count() && save_valid());
}

constexpr SlidingBlock LONG_BLOCKS[] = {
    {{AREA_RITUAL, 6, 5}, false, 5, 5, 8, DUNGEON_TILE_WALL, NPC_STATIC_SARCOPHAGUS_WEST},
};
constexpr SlidingBlocks LONG_BOARD = sliding_blocks(11, LONG_BLOCKS, 1);
static_assert(sliding_blocks_valid(LONG_BOARD));
static_assert(!sliding_blocks_valid(sliding_blocks(63, LONG_BLOCKS, 1)));
constexpr SlidingBlock LONG_BLOCK = LONG_BLOCKS[0];

void long_block() {
    constexpr uint8_t WIDTH = 36, HEIGHT = 14;
    static constexpr auto tiles = [] {
        std::array<uint8_t, WIDTH * HEIGHT> data{};
        data.fill(DUNGEON_TILE_FLOOR_A);
        data[5 * WIDTH + 12] = DUNGEON_TILE_WALL;
        return data;
    }();
    static Area const area{WIDTH, HEIGHT, 5, 4, tiles.data(), {6 * TILE, 4 * TILE}};
    world_area_override(AREA_RITUAL, &area);
    world_enter(AREA_RITUAL, 6 * TILE, 4 * TILE, SOUTH);
    game.transient_bits.set_flag(0);
    game.transient_bits.set_flag(RPG_TRANSIENT_BITS - 1);

    auto prepare = [](TilePos stance, DIRECTION facing) {
        stand(stance, facing);
        show_sliding_blocks<LONG_BOARD>();
        frame_pressed = BTN_A;
        sfx_stub_reset();
        LONG_BOARD.interact();
    };
    auto reject = [] {
        CHECK(LONG_BOARD.tick() == SlidingBlocks::NO_BLOCK);
        CHECK(!active_count() && !LONG_BOARD.progress());
        sound(SFX_ERROR);
    };

    prepare(offset(LONG_BLOCK.cell(6, 2), 0, -1), SOUTH);
    CHECK(frame_pressed == BTN_A && !game.can_interact);
    CHECK(LONG_BOARD.tick() == SlidingBlocks::NO_BLOCK && !sfx_stub_count());

    // Activating from in front of the selected end would move into the player's foot box.
    prepare(LONG_BLOCK.cell(11), WEST);
    reject();
    // The same rejection applies when the foot box only clips the entering cell.
    prepare(offset(LONG_BLOCK.cell(10), 0, -1), SOUTH);
    game.player.x = 11 * TILE - FOOT_RIGHT;
    game.player.y = 5 * TILE;
    reject();

    StaticNpcSpawn fillers[] = {{{4, 8}, NPC_STATIC_BOULDER},
                                {{8, 9}, NPC_STATIC_BOULDER},
                                {{7, 6}, NPC_STATIC_BOULDER},
                                {{6, 8}, NPC_STATIC_BOULDER}};
    NPC_ID filled = npc_static_spawn(fillers, 4);
    prepare(offset(LONG_BLOCK.cell(10), 0, -1), SOUTH);
    NpcPool old = game.npcs;
    CHECK(LONG_BOARD.tick() == SlidingBlocks::NO_BLOCK);
    CHECK(!std::memcmp(old.actors, game.npcs.actors, sizeof(old.actors)));
    CHECK(LONG_BOARD.axis(0, LONG_BLOCK) == 6 && !LONG_BOARD.progress());
    sound(SFX_ERROR);
    for(uint8_t i = 0; i < 4; ++i)
        CHECK(npc_static_retire((NPC_ID)(filled + i)));

    auto slide = [&](uint8_t start, int8_t direction) {
        TilePos end = LONG_BLOCK.cell(start, direction > 0 ? LONG_BLOCK.length - 1 : 0);
        prepare(offset(end, 0, -1), SOUTH);
        CHECK(frame_pressed == 0 && game.can_interact);
        uint8_t old_origin = cache.origin_tx;
        TilePos entering = offset(end, direction, 0);
        for(uint8_t phase = 1; phase <= TILE; ++phase) {
            CHECK(LONG_BOARD.tick() == (phase < TILE ? SlidingBlocks::NO_BLOCK : 0));
            refresh_tile_cache();
            show_sliding_blocks<LONG_BOARD>();
            if(phase == TILE) {
                CHECK(!active_count() && !LONG_BOARD.progress());
                break;
            }
            CHECK(active_count() == LONG_BLOCK.length && LONG_BOARD.progress() == phase);
            uint8_t floor = cached_tile(entering);
            CHECK(floor == DUNGEON_TILE_FLOOR_A || floor == TILE_OUTSIDE);
            CHECK(!npc_player_clear(entering.x * TILE, entering.y * TILE, SOUTH, false));
            for(uint8_t segment = 0; segment < LONG_BLOCK.length; ++segment) {
                Npc const& n = game.npcs.actors[segment];
                CHECK(n.actor.x == (start + segment) * TILE + direction * phase);
                CHECK(n.actor.y == end.y * TILE &&
                      npc_sprite_row(n) == LONG_BLOCK.first_frame + LONG_BLOCK.piece(segment));
                CHECK(!npc_player_clear(n.actor.x, n.actor.y, SOUTH, false));
                floor = cached_tile(LONG_BLOCK.cell(start, segment));
                CHECK(floor == DUNGEON_TILE_FLOOR_A || floor == TILE_OUTSIDE);
            }
            if(phase == 7)
                stand({AREA_RITUAL, 26, 5}); // The entire moving body leaves the cache.
            if(phase == 8)
                CHECK(cache.origin_tx != old_origin && cached_tile(end) == TILE_OUTSIDE);
            if(phase == 12)
                stand(offset(end, 0, -1), SOUTH);
        }
        sound(SFX_BOULDER_ROLL);
        CHECK(LONG_BOARD.axis(0, LONG_BLOCK) == start + direction);
        CHECK(tile_collision(cached_tile(entering)) == 0xffff);
        CHECK(!tile_solid(cached_tile(LONG_BLOCK.cell(start, direction > 0 ? 0 : 4))));
    };

    slide(6, 1);
    prepare(offset(LONG_BLOCK.cell(11), 0, -1), SOUTH);
    reject(); // Solid cave rock at the proposed east end.
    slide(7, -1);
    slide(6, -1);
    prepare(offset(LONG_BLOCK.cell(5), 0, -1), SOUTH);
    reject(); // Walkable, but outside the authored range.
    CHECK(game.transient_bits.get_flag(0) && game.transient_bits.get_flag(RPG_TRANSIENT_BITS - 1));
    world_area_override(AREA_RITUAL, nullptr);
}

void rejection_and_reset() {
    fresh_cave();
    // A's east end would move into E, even though a side stance can reach it.
    stand(offset(RunicCaveBlockA, 1, -1), SOUTH);
    sfx_stub_reset();
    game_update(0, BTN_A);
    game_update(0);
    sound(SFX_ERROR);
    clear_bits();
    CHECK(!active_count());

    auto start_e = [] {
        stand(offset(RunicCaveBlockE, -1, 0), EAST);
        game_update(0, BTN_A);
        CHECK(!active_count() && !BOARD.progress());
        for(uint8_t progress = 1; progress <= 4; ++progress) {
            game_update(0);
            CHECK(active_count() == 2 && BOARD.progress() == progress);
        }
    };

    start_e();
    for(uint8_t phase = 4; phase < TILE; ++phase)
        game_update(0);
    CHECK(BOARD.axis(4, DEFINITIONS[4]) == RunicCaveBlockE.y - 1 && !active_count());
    start_e(); // The same stance now faces the opposite end.
    stand(RunicCaveSpawn, WEST);
    CHECK(BOARD.progress() == 4); // A scene preparation or reload does not advance a slide.
    CHECK(game_update(0, BTN_A));
    CHECK(game.player_is_on_tile(RunicCaveSpawn) && !active_count());
    clear_bits();

    start_e();
    stand(RunicCaveSpawn, SOUTH);
    take_passage(SOUTH, AREA_OUTDOOR);
    CHECK(!active_count() && !game.get_flag(FLAG_RUNIC_CAVE_SOLVED));
    clear_bits();
    CHECK(game.player_is_on_tile(offset(RunicCaveEntrance, 0, 1)));
    take_passage(NORTH, AREA_RUNIC_CAVE);
    CHECK(game.player_is_on_tile(RunicCaveSpawn));
    clear_bits();
}

// The movement region and its perimeter fit in an 8x8 bitboard. Check the actual authored floor,
// then consider every orthogonal path and stance under every arrangement the player can reach.
using Cells = uint64_t;
constexpr Cells LEFT = UINT64_C(0x0101010101010101), RIGHT = LEFT << 7;
constexpr Cells TOP = 0xff, BOTTOM = TOP << 56;
constexpr Cells PERIMETER = LEFT | RIGHT | TOP | BOTTOM;
constexpr TileRegion REGION = RunicCaveBoardRegion;
constexpr uint8_t LEFT_X = REGION.origin.x - 1, TOP_Y = REGION.origin.y - 1;
static_assert(REGION.width == 6 && REGION.height == 6);

Cells cell_bit(TilePos cell) {
    CHECK(cell.x >= LEFT_X && cell.x < LEFT_X + 8 && cell.y >= TOP_Y && cell.y < TOP_Y + 8);
    return Cells{1} << (8 * (cell.y - TOP_Y) + cell.x - LEFT_X);
}

TilePos map_cell(unsigned index) {
    return {AREA_RUNIC_CAVE, (uint8_t)(LEFT_X + index % 8), (uint8_t)(TOP_Y + index / 8)};
}

Cells neighbors(Cells cells) {
    return (cells & ~LEFT) >> 1 | (cells & ~RIGHT) << 1 | cells >> 8 | cells << 8;
}

Cells reach(Cells start, Cells free) {
    for(;;) {
        Cells next = start | (neighbors(start) & free);
        if(next == start)
            return start;
        start = next;
    }
}

uint8_t authored_tile(TilePos cell) {
    Area const* area = world_area(cell.area);
    return area->tiles[area->width * cell.y + cell.x];
}

using Arrangement = std::array<uint8_t, BOARD.count>;

struct Move {
    uint8_t block;
    int8_t direction;
};

Cells footprint(SlidingBlock block, uint8_t axis) {
    Cells cells = 0;
    for(uint8_t i = 0; i < block.length; ++i)
        cells |= cell_bit(block.cell(axis, i));
    return cells;
}

Cells occupied(Arrangement const& arrangement) {
    Cells used = 0;
    for(uint8_t i = 0; i < arrangement.size(); ++i) {
        Cells block = footprint(DEFINITIONS[i], arrangement[i]);
        CHECK(!(block & (used | PERIMETER)));
        used |= block;
    }
    return used;
}

constexpr uint8_t TARGET = RunicCaveTargetRegion.origin.x;

std::vector<Move> verify_search() {
    for(unsigned tile = 0; tile < 64; ++tile)
        CHECK(!tile_solid(authored_tile(map_cell(tile))));
    CHECK(!tile_solid(authored_tile(RunicCaveSpawn)) && !tile_solid(authored_tile(RunicCaveExit)) &&
          (cell_bit(offset(RunicCaveSpawn, 0, -1)) & PERIMETER));
    CHECK(authored_tile(RunicCaveTargetRegion.origin) == CAVE_TILE_BURIAL_RUNE_WEST &&
          authored_tile(offset(RunicCaveTargetRegion.origin, 1, 0)) == CAVE_TILE_BURIAL_RUNE_EAST);

    Arrangement start{}, solved{};
    for(uint8_t i = 0; i < start.size(); ++i) {
        auto const& block = DEFINITIONS[i];
        start[i] = block.initial_axis();
        solved[i] = start[i] + SOLVED_OFFSETS[i];
        CHECK(solved[i] >= block.minimum && solved[i] <= block.maximum);
    }
    CHECK(solved[ROYAL] == TARGET && occupied(solved));

    auto key = [](Arrangement const& axes) {
        uint64_t value = 0;
        for(uint8_t i = 0; i < axes.size(); ++i)
            value |= (uint64_t)(axes[i] - DEFINITIONS[i].minimum) << (i * BOARD.position_bits);
        return value;
    };

    struct Node {
        Arrangement arrangement;
        size_t parent;
        Move move;
    };

    std::unordered_map<uint64_t, size_t> seen{{key(start), 0}};
    std::vector<Node> queue{{start, 0, {}}};
    size_t first_solved = 0;
    for(size_t at = 0; at < queue.size(); ++at) {
        auto current = queue[at].arrangement;
        if(current[ROYAL] == TARGET) {
            if(!first_solved)
                first_solved = at;
            continue; // The blocks lock on completion.
        }
        Cells used = occupied(current);
        Cells accessible = reach(PERIMETER, ~used);
        for(uint8_t i = 0; i < current.size(); ++i) {
            auto const& block = DEFINITIONS[i];
            for(int8_t direction : {-1, 1}) {
                int axis = current[i] + direction;
                if(axis < block.minimum || axis > block.maximum)
                    continue;
                Cells next_block = footprint(block, (uint8_t)axis);
                Cells others = used ^ footprint(block, current[i]);
                if(next_block & others)
                    continue;
                TilePos end = block.cell(current[i], direction > 0 ? block.length - 1 : 0);
                Cells stances = neighbors(cell_bit(end)) & accessible & ~next_block;
                if(!stances)
                    continue;
                // The reserved cell plus the moving body cover the entire final footprint.
                // During a slide the player can only walk within their final component.
                CHECK(!(stances & ~reach(PERIMETER, ~(others | next_block))));
                Arrangement next = current;
                next[i] = (uint8_t)axis;
                if(seen.emplace(key(next), queue.size()).second)
                    queue.push_back({next, at, {i, direction}});
            }
        }
    }
    CHECK(first_solved);
    std::vector<Move> solution;
    for(size_t at = first_solved; at; at = queue[at].parent)
        solution.push_back(queue[at].move);
    std::reverse(solution.begin(), solution.end());
    CHECK(solution.size() == 22);
    std::printf("RUNIC_CAVE shortest solution (%zu moves, %zu reachable arrangements):",
                solution.size(), queue.size());
    for(Move move : solution)
        std::printf(" %c%c", 'A' + move.block, move.direction > 0 ? '+' : '-');
    std::puts("");
    return solution;
}

void walk_on_board(TilePos to, Cells free) {
    constexpr int8_t DX[] = {0, 1, 0, -1}, DY[] = {-1, 0, 1, 0};
    TilePos from{game.area, (uint8_t)(game.player.x / TILE), (uint8_t)(game.player.y / TILE)};
    std::vector<Cells> layers{cell_bit(to)};
    while(!(layers.back() & cell_bit(from))) {
        Cells next = layers.back() | (neighbors(layers.back()) & free);
        CHECK(next != layers.back());
        layers.push_back(next);
    }
    while(from != to) {
        layers.pop_back();
        for(DIRECTION dir = NORTH; dir <= WEST; dir = (DIRECTION)(dir + 1)) {
            TilePos next = offset(from, DX[dir], DY[dir]);
            if(next.x < LEFT_X || next.x >= LEFT_X + 8 || next.y < TOP_Y || next.y >= TOP_Y + 8)
                continue;
            if(layers.back() & cell_bit(next)) {
                step_tile(dir);
                from = next;
                break;
            }
        }
    }
}

void solve_and_loot() {
    fresh_cave();
    auto solution = verify_search();
    Arrangement current{};
    for(uint8_t i = 0; i < current.size(); ++i)
        current[i] = DEFINITIONS[i].initial_axis();
    step_tile(NORTH);
    bool vertical[2]{}, horizontal[2]{};
    for(Move move : solution) {
        auto const& block = DEFINITIONS[move.block];
        uint8_t axis = current[move.block];
        TilePos end = block.cell(axis, move.direction > 0 ? block.length - 1 : 0);
        Cells free = ~occupied(current);
        Cells stances = neighbors(cell_bit(end)) & reach(PERIMETER, free) &
                        ~footprint(block, (uint8_t)(axis + move.direction));
        CHECK(stances);
        TilePos stance = map_cell(std::countr_zero(stances));
        walk_on_board(stance, free);
        game.player.facing = stance.x < end.x   ? EAST
                             : stance.x > end.x ? WEST
                             : stance.y < end.y ? SOUTH
                                                : NORTH;
        game_update(0, BTN_A);
        CHECK(!active_count() && !BOARD.progress());
        sfx_stub_reset();
        for(uint8_t progress = 1; progress <= TILE; ++progress) {
            CHECK(!game.get_flag(FLAG_RUNIC_CAVE_SOLVED));
            game_update(0);
            CHECK(active_count() == (progress < TILE ? block.length : 0));
            CHECK(BOARD.progress() == progress % TILE);
        }
        auto const& roll = sfx_stub_record(0);
        CHECK(roll.effect == SFX_BOULDER_ROLL && roll.then == SFX_NONE);
        if(move.block == ROYAL && axis + move.direction == TARGET) {
            CHECK(sfx_stub_count() == 2);
            auto const& activation = sfx_stub_record(1);
            CHECK(activation.effect == SFX_ORB_LIGHT && activation.then == SFX_GRIND_OPEN);
        } else {
            CHECK(sfx_stub_count() == 1);
        }
        current[move.block] += move.direction;
        CHECK(BOARD.axis(move.block, block) == current[move.block]);
        (block.vertical ? vertical : horizontal)[move.direction > 0] = true;
    }
    CHECK(vertical[0] && vertical[1] && horizontal[0] && horizontal[1]);
    CHECK(game.get_flag(FLAG_RUNIC_CAVE_SOLVED));
    game_update(0, BTN_A);
    game_update(0);
    CHECK(BOARD.axis(ROYAL, ROYAL_BLOCK) == TARGET && !active_count());

    walk_on_board(offset(RunicCaveGate, 0, 2), ~occupied(current));
    CHECK(cached_tile(RunicCaveGate) == CAVE_TILE_GATE_FRONT_OPEN);
    for(int i = 0; i < 3; ++i)
        step_tile(NORTH);
    CHECK(cached_tile(RunicCaveChest) == CAVE_TILE_CHEST_CLOSED);
    uint16_t gold = game.gold;
    game_update(0, BTN_A);
    game_update(0);
    CHECK(game.get_flag(FLAG_RUNIC_CAVE_LOOTED) && equipment_owned(ITEM_STONEBREAKER));
    CHECK(game.gold == gold + 20 && cached_tile(RunicCaveChest) == CAVE_TILE_CHEST_OPEN);
    game_update(0, BTN_A);
    CHECK(game.gold == gold + 20);

    // Leave from the reset alcove. A solved chamber ignores the lever and a new visit uses its
    // canonical arrangement, even when the arrangement that solved it has been discarded.
    stand(RunicCaveSpawn, WEST);
    game_update(0, BTN_A);
    CHECK(game.transient_bits.get_flag(SOLVED_THIS_VISIT));
    take_passage(SOUTH, AREA_OUTDOOR);
    CHECK(save_valid() && save_restore());
    update_visible_world(0, false);
    take_passage(NORTH, AREA_RUNIC_CAVE);
    clear_bits();
    stand(offset(RunicCaveTargetRegion.origin, -1, 0), EAST);
    CHECK(cached_tile(RunicCaveTargetRegion.origin) == CAVE_TILE_ROYAL_SARCOPHAGUS_WEST &&
          cached_tile(offset(RunicCaveTargetRegion.origin, 1, 0)) ==
              CAVE_TILE_ROYAL_SARCOPHAGUS_EAST);
    stand(offset(RunicCaveChest, 0, 1), NORTH);
    CHECK(cached_tile(RunicCaveGate) == CAVE_TILE_GATE_FRONT_OPEN &&
          cached_tile(RunicCaveChest) == CAVE_TILE_CHEST_OPEN);
    game_update(0, BTN_A);
    CHECK(game.gold == gold + 20 && equipment_owned(ITEM_STONEBREAKER));
}

} // namespace

int main() {
    manual_actors();
    long_block();
    rejection_and_reset();
    solve_and_loot();
}
