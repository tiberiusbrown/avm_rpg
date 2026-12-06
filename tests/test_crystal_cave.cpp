// The crystal cave and the environmental defeat: the obstacles' rhythm as the world shows and
// judges it, that every obstacle course can be crossed both ways with time to spare, that a strike
// is judged before blocking terrain moves the traveler, the vault and its shortcut, and that each
// attempt starts afresh from outside.
//
// The searches run over a model of the cave built from the rules' own functions: which pixel
// positions are open at each tick, and which an obstacle strikes. The model is held to the engine
// at many sampled positions, and every route it finds is walked by the engine.
#include "rpg.h"
#include "chunk.h"
#include "companions.h"
#include "dialog.h"
#include "equipment.h"
#include "hazard.h"
#include "logic/crystal_cave.h"
#include "logic/debug_start.h"
#include "logic/shockwave.h"
#include "map_positions.h"
#include "npc.h"
#include "overlay.h"
#include "quest.h"
#include "runtime_workspace.h"
#include "save_areas.h"
#include "sfx.h"
#include "story_stub.h"
#include "tile_ids.h"
#include "world_assets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <new>
#include <vector>

namespace {

// A second layout with a different area, stride, ring count and crystal count.
constexpr TileRegion TEST_FLOOR{{AREA_VILLAGE_CAVES, 8, 16}, 5, 4};
constexpr TilePos TEST_CRYSTALS[] = {{AREA_VILLAGE_CAVES, 8, 16}};
constexpr TileRegion TEST_ROCKS[] = {{{AREA_VILLAGE_CAVES, 9, 16}, 1, 1}};
using TestShockwave = Shockwave<TEST_FLOOR, 2, TEST_CRYSTALS, TEST_ROCKS>;
constexpr auto TEST_WAVES = TestShockwave::make_waves();
constexpr auto TEST_OMENS = TestShockwave::make_omens(TEST_WAVES);
constexpr auto TEST_REACH = TestShockwave::make_reach(TEST_WAVES);
constexpr TilePos DIAGONAL{AREA_VILLAGE_CAVES, 9, 17};
constexpr TilePos SHADOW{AREA_VILLAGE_CAVES, 10, 16};

static_assert(sizeof(TEST_WAVES) == 40 && sizeof(TEST_OMENS) == 20 && sizeof(TEST_REACH) == 20);
static_assert(TestShockwave::frame_at(TEST_WAVES, 0, 1, DIAGONAL) == OVERLAY_WAVE_SOUTH_EAST);
static_assert(TestShockwave::frame_at(TEST_WAVES, 0, 2, SHADOW) == OVERLAY_EMPTY);
static_assert(TestShockwave::frame_at(TEST_WAVES, 0, 1, {AREA_CRYSTAL_CAVE, 9, 17}) ==
              OVERLAY_EMPTY);
static_assert(TEST_OMENS.frames[0][6] == OVERLAY_WAVE_OMEN &&
              TEST_OMENS.frames[0][2] == OVERLAY_EMPTY);
static_assert(TestShockwave::reaches(TEST_REACH, DIAGONAL) &&
              !TestShockwave::reaches(TEST_REACH, SHADOW));

} // namespace

static unsigned checks;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

// Only the vault's chest speaks, and the story is told before a debug start, so any other words
// would be a fault. The latest of the chest's are kept.
static char const* said;

bool dialog_show(char const PROGMEM* words) {
    said = words;
    return true;
}

bool dialog_show(NPC_ID, char const PROGMEM*) {
    CHECK(false);
    return false;
}

bool dialog_ask(char const PROGMEM*) {
    CHECK(false);
    return false;
}

bool dialog_ask(NPC_ID, char const PROGMEM*) {
    CHECK(false);
    return false;
}

static constexpr uint8_t CAVE = AREA_CRYSTAL_CAVE;
static constexpr int MAP_W = CRYSTAL_CAVE_WIDTH * TILE, MAP_H = CRYSTAL_CAVE_HEIGHT * TILE;

// The sprite position that stands squarely on a tile, with the foot box inside it.
struct Spot {
    int x, y;
};

static constexpr Spot on_tile(int tx, int ty) {
    return {tx * TILE, ty * TILE - 4};
}

// ---- The model ----

// Solid pixels of the map, with every phasing stone's cell left open: the stones are judged apart.
static bool solid[MAP_H][MAP_W];

static bool is_stone(uint8_t x, uint8_t y) {
    for(TilePos stone : STEPPING_STONES)
        if(stone.x == x && stone.y == y)
            return true;
    return false;
}

static void build_solid() {
    Area const* area = world_area(CAVE);
    // The cave's collision masks are read through the window's tileset.
    cache.tileset = area_tileset(CAVE);
    for(int ty = 0; ty < CRYSTAL_CAVE_HEIGHT; ++ty) {
        for(int tx = 0; tx < CRYSTAL_CAVE_WIDTH; ++tx) {
            uint8_t const tile = area->tiles[ty * area->width + tx];
            uint16_t const mask = is_stone((uint8_t)tx, (uint8_t)ty) ? 0 : tile_collision(tile);
            for(int y = 0; y < TILE; ++y)
                for(int x = 0; x < TILE; ++x)
                    solid[ty * TILE + y][tx * TILE + x] =
                        mask && collision_pixel_solid(mask, (uint8_t)x, (uint8_t)y);
        }
    }
}

static bool overlaps(Spot p, TileRegion region) {
    return p.x + FOOT_RIGHT >= region.origin.x * TILE &&
           p.x + FOOT_LEFT < (region.origin.x + region.width) * TILE &&
           p.y + FOOT_BOTTOM >= region.origin.y * TILE &&
           p.y + FOOT_TOP < (region.origin.y + region.height) * TILE;
}

static TileRegion one(TilePos tile) {
    return {tile, 1, 1};
}

static bool centered(Spot p, TilePos tile) {
    return (p.x + FOOT_CENTER_X) / TILE == tile.x && (p.y + FOOT_CENTER_Y) / TILE == tile.y;
}

static bool open_at(Spot p, uint16_t tick) {
    if(p.x < 0 || p.y < 0 || p.x > MAP_W - TILE || p.y > MAP_H - TILE)
        return false;
    for(int y = p.y + FOOT_TOP; y <= p.y + FOOT_BOTTOM; ++y)
        for(int x = p.x + FOOT_LEFT; x <= p.x + FOOT_RIGHT; ++x)
            if(solid[y][x])
                return false;
    for(uint8_t i = 0; i < STEPPING_STONE_COUNT; ++i)
        if(!stone_holds(stone_state(crystal_cave_clock(tick, stone_delay(i)))) &&
           overlaps(p, one(STEPPING_STONES[i])))
            return false;
    return true;
}

static bool struck_at(Spot p, uint16_t tick) {
    for(uint8_t i = 0; i < SPIKE_FIELD_COUNT; ++i)
        if(spike_state(crystal_cave_clock(tick, SPIKE_DELAYS[i])) == SPIKE_RAISED &&
           overlaps(p, SPIKE_FIELDS[i]))
            return true;
    for(uint8_t c = 0; c < PULSE_CRYSTAL_COUNT; ++c) {
        uint8_t const ring = wave_ring(crystal_cave_clock(tick, PULSE_DELAYS[c]));
        for(uint8_t y = (uint8_t)((p.y + FOOT_TOP) / TILE); y <= (p.y + FOOT_BOTTOM) / TILE; ++y)
            for(uint8_t x = (uint8_t)((p.x + FOOT_LEFT) / TILE); x <= (p.x + FOOT_RIGHT) / TILE;
                ++x)
                if(shockwave_frame(c, ring, {CAVE, x, y}) != OVERLAY_EMPTY)
                    return true;
    }
    for(uint8_t i = 0; i < STEPPING_STONE_COUNT; ++i)
        if(centered(p, STEPPING_STONES[i]) &&
           !stone_holds(stone_state(crystal_cave_clock(tick, stone_delay(i)))))
            return true;
    return false;
}

static bool ever_struck(Spot p) {
    for(uint16_t tick = 0; tick < 256; ++tick)
        if(struck_at(p, tick))
            return true;
    return false;
}

// The positions that something strikes at some tick, from where the obstacles reach: much quicker
// than trying every tick, and held to ever_struck() by courses().
static bool reached(Spot p) {
    for(TileRegion field : SPIKE_FIELDS)
        if(overlaps(p, field))
            return true;
    for(uint8_t y = (uint8_t)((p.y + FOOT_TOP) / TILE); y <= (p.y + FOOT_BOTTOM) / TILE; ++y)
        for(uint8_t x = (uint8_t)((p.x + FOOT_LEFT) / TILE); x <= (p.x + FOOT_RIGHT) / TILE; ++x)
            if(shockwave_reaches({CAVE, x, y}))
                return true;
    for(TilePos stone : STEPPING_STONES)
        if(centered(p, stone))
            return true;
    return false;
}

// ---- Searches over the model ----

// A box of sprite positions, searched as bit rows. Positions outside it are not walked.
struct Box {
    int left, top, width, height, words;

    // The tiles about two spots, with a margin of tiles.
    static Box about(Spot a, Spot b, int margin) {
        int const left = (a.x < b.x ? a.x : b.x) - margin * TILE,
                  right = (a.x > b.x ? a.x : b.x) + margin * TILE,
                  top = (a.y < b.y ? a.y : b.y) - margin * TILE,
                  bottom = (a.y > b.y ? a.y : b.y) + margin * TILE;
        Box box{left < 0 ? 0 : left, top < 0 ? 0 : top, 0, 0, 0};
        box.width = (right > MAP_W - TILE ? MAP_W - TILE : right) - box.left + 1;
        box.height = (bottom > MAP_H - TILE ? MAP_H - TILE : bottom) - box.top + 1;
        box.words = (box.width + 63) / 64;
        return box;
    }

    bool holds(Spot p) const {
        return p.x >= left && p.y >= top && p.x < left + width && p.y < top + height;
    }
};

using Bits = std::vector<uint64_t>;

static bool get(Box const& box, Bits const& bits, Spot p) {
    if(!box.holds(p))
        return false;
    int const x = p.x - box.left, y = p.y - box.top;
    return bits[(size_t)(y * box.words + x / 64)] >> (x % 64) & 1;
}

static void put(Box const& box, Bits& bits, Spot p) {
    int const x = p.x - box.left, y = p.y - box.top;
    bits[(size_t)(y * box.words + x / 64)] |= (uint64_t)1 << (x % 64);
}

// The positions of a box that `test` accepts.
template <typename Test> static Bits positions_where(Box const& box, Test test) {
    Bits bits((size_t)(box.words * box.height));
    for(int y = box.top; y < box.top + box.height; ++y)
        for(int x = box.left; x < box.left + box.width; ++x)
            if(test(Spot{x, y}))
                put(box, bits, {x, y});
    return bits;
}

// Which positions of a box the traveler can occupy and live through at each tick of the cycle.
// A tick's positions follow from what its obstacles do, so ticks alike share one computation.
struct Rhythm {
    Box box;
    std::vector<Bits> open, live;

    explicit Rhythm(Box b, Bits const* avoid = nullptr) : box(b), open(256), live(256) {
        Bits const ground = positions_where(box, [](Spot p) {
            for(int y = p.y + FOOT_TOP; y <= p.y + FOOT_BOTTOM; ++y)
                for(int x = p.x + FOOT_LEFT; x <= p.x + FOOT_RIGHT; ++x)
                    if(solid[y][x])
                        return false;
            return true;
        });
        std::vector<Bits> stone_boxes, stone_centers, fields, rings;
        for(TilePos stone : STEPPING_STONES) {
            stone_boxes.push_back(
                positions_where(box, [&](Spot p) { return overlaps(p, one(stone)); }));
            stone_centers.push_back(
                positions_where(box, [&](Spot p) { return centered(p, stone); }));
        }
        for(TileRegion field : SPIKE_FIELDS)
            fields.push_back(positions_where(box, [&](Spot p) { return overlaps(p, field); }));
        for(uint8_t c = 0; c < PULSE_CRYSTAL_COUNT; ++c)
            for(uint8_t ring = 1; ring <= WAVE_RADIUS; ++ring)
                rings.push_back(positions_where(box, [&](Spot p) {
                    for(int y = (p.y + FOOT_TOP) / TILE; y <= (p.y + FOOT_BOTTOM) / TILE; ++y)
                        for(int x = (p.x + FOOT_LEFT) / TILE; x <= (p.x + FOOT_RIGHT) / TILE; ++x)
                            if(shockwave_frame(c, ring, {CAVE, (uint8_t)x, (uint8_t)y}) !=
                               OVERLAY_EMPTY)
                                return true;
                    return false;
                }));
        for(uint16_t tick = 0; tick < 256; ++tick) {
            Bits& walk = open[tick];
            walk = ground;
            Bits strike((size_t)(box.words * box.height));
            for(uint8_t i = 0; i < STEPPING_STONE_COUNT; ++i) {
                if(stone_holds(stone_state(crystal_cave_clock(tick, stone_delay(i)))))
                    continue;
                for(size_t w = 0; w < walk.size(); ++w) {
                    walk[w] &= ~stone_boxes[i][w];
                    strike[w] |= stone_centers[i][w];
                }
            }
            for(uint8_t f = 0; f < SPIKE_FIELD_COUNT; ++f)
                if(spike_state(crystal_cave_clock(tick, SPIKE_DELAYS[f])) == SPIKE_RAISED)
                    for(size_t w = 0; w < walk.size(); ++w)
                        strike[w] |= fields[f][w];
            for(uint8_t c = 0; c < PULSE_CRYSTAL_COUNT; ++c) {
                uint8_t const ring = wave_ring(crystal_cave_clock(tick, PULSE_DELAYS[c]));
                if(ring)
                    for(size_t w = 0; w < walk.size(); ++w)
                        strike[w] |= rings[(size_t)(c * WAVE_RADIUS + ring - 1)][w];
            }
            live[tick] = walk;
            for(size_t w = 0; w < walk.size(); ++w)
                live[tick][w] &= ~strike[w] & (avoid ? ~(*avoid)[w] : ~(uint64_t)0);
        }
    }

    // One frame of walking: every living position stays or steps a pixel onto open ground.
    Bits step(Bits const& alive, uint16_t tick) const {
        Bits next = alive;
        Bits const& walk = open[tick & 255];
        int const words = box.words;
        for(int y = 0; y < box.height; ++y) {
            for(int w = 0; w < words; ++w) {
                size_t const at = (size_t)(y * words + w);
                uint64_t from = alive[at] << 1 | alive[at] >> 1;
                if(w)
                    from |= alive[at - 1] >> 63;
                if(w + 1 < words)
                    from |= alive[at + 1] << 63;
                if(y)
                    from |= alive[at - (size_t)words];
                if(y + 1 < box.height)
                    from |= alive[at + (size_t)words];
                next[at] |= from & walk[at];
            }
        }
        return next;
    }
};

// A route: the buttons of each frame, from a start tick.
using Route = std::vector<uint8_t>;

// The fewest frames from `from` at tick `start` until the traveler lives at a goal position,
// within `limit` frames. With `route`, also the buttons that walk there and the end reached.
static int search(Rhythm const& rhythm, Spot from, uint16_t start, Spot goal, int limit,
                  Route* route = nullptr, Spot* reached = nullptr) {
    Box const& box = rhythm.box;
    Bits goals((size_t)(box.words * box.height));
    for(int y = goal.y - 4; y <= goal.y + 4; ++y)
        for(int x = goal.x - 4; x <= goal.x + 4; ++x)
            if(box.holds({x, y}))
                put(box, goals, {x, y});
    Bits reach((size_t)(box.words * box.height));
    CHECK(box.holds(from));
    put(box, reach, from);
    std::vector<Bits> history;
    for(int frame = 0; frame <= limit; ++frame) {
        Bits const& live = rhythm.live[(start + frame) & 255];
        uint64_t any = 0, found = 0;
        for(size_t w = 0; w < reach.size(); ++w) {
            reach[w] &= live[w];
            any |= reach[w];
            found |= reach[w] & goals[w];
        }
        if(!any)
            return -1;
        if(route)
            history.push_back(reach);
        if(found) {
            if(!route)
                return frame;
            Spot at{};
            for(int y = box.top; y < box.top + box.height; ++y)
                for(int x = box.left; x < box.left + box.width; ++x)
                    if(get(box, reach, {x, y}) && get(box, goals, {x, y}))
                        at = {x, y};
            *reached = at;
            route->assign((size_t)frame, 0);
            for(int back = frame - 1; back >= 0; --back) {
                // The position a frame earlier stayed here or stepped here.
                constexpr struct {
                    int dx, dy;
                    uint8_t button;
                } MOVES[] = {{0, 0, 0},
                             {1, 0, BTN_RIGHT},
                             {-1, 0, BTN_LEFT},
                             {0, 1, BTN_DOWN},
                             {0, -1, BTN_UP}};

                bool traced = false;
                for(auto const& move : MOVES) {
                    Spot const before{at.x - move.dx, at.y - move.dy};
                    if(get(box, history[(size_t)back], before) &&
                       (!move.button || get(box, rhythm.open[(start + back) & 255], at))) {
                        (*route)[(size_t)back] = move.button;
                        at = before;
                        traced = true;
                        break;
                    }
                }
                CHECK(traced);
            }
            CHECK(at.x == from.x && at.y == from.y);
            return frame;
        }
        reach = rhythm.step(reach, (uint16_t)(start + frame));
    }
    return -1;
}

// ---- The engine ----

// A debug start in the cave, with the traveler at a position and the clock at a tick, and the
// window and obstacles of that tick shown without judging them.
static void stand_at(Spot p, uint16_t tick, DIRECTION facing = SOUTH) {
    debug_start_crystal_cave();
    game.player = {(uint16_t)p.x, (uint16_t)p.y, facing, 0};
    game.ticks = tick;
    update_visible_world(0, false);
}

// One frame judged by the engine where the traveler stands.
static bool judged(Spot p, uint16_t tick) {
    game.player = {(uint16_t)p.x, (uint16_t)p.y, SOUTH, 0};
    game.ticks = tick;
    update_visible_world(0, true);
    return player_defeated();
}

static bool player_at(Spot p) {
    return game.player.x == p.x && game.player.y == p.y;
}

static unsigned sounds_of(SFX effect) {
    unsigned count = 0;
    for(unsigned i = 0; i < sfx_stub_count() && i < SFX_LOG_CAPACITY; ++i)
        count += sfx_stub_record(i).effect == effect;
    return count;
}

// The model strikes exactly where the engine does, at positions open at the tick.
static void model_matches_engine() {
    debug_start_crystal_cave();
    update_visible_world(0, false);
    uint32_t seed = 0x1234567;
    unsigned struck = 0, sampled = 0;
    while(sampled < 20000) {
        seed = seed * 1103515245 + 12345;
        Spot const p{(int)((seed >> 8) % (MAP_W - TILE)), (int)((seed >> 18) % (MAP_H - TILE))};
        uint16_t const tick = (uint16_t)(seed % 997);
        if(!open_at(p, tick) && !struck_at(p, tick))
            continue;
        // The gameplay stage runs the window about the traveler, which the camera follows.
        bool const defeated = judged(p, tick);
        CHECK(defeated == struck_at(p, tick));
        if(defeated)
            CHECK(player_at(p) && game.ticks == tick);
        struck += defeated;
        ++sampled;
    }
    CHECK(struck > 1000);
}

static void spikes() {
    // A field's tiles follow its clock: standing, at rest and rattling.
    TilePos const field_tile = positions::CrystalCaveSpikesARegion.tile_at(0, 0);
    Spot const strip = on_tile(26, 22);
    stand_at(strip, 0);
    CHECK(cached_tile(field_tile) == CAVE_TILE_SPIKES_UP);
    stand_at(strip, SPIKE_RAISED_TICKS);
    CHECK(cached_tile(field_tile) == CAVE_TILE_SPIKES_DOWN);
    stand_at(strip, 255 - SPIKE_WARNING_TICKS);
    CHECK(cached_tile(field_tile) == CAVE_TILE_SPIKES_DOWN);
    stand_at(strip, 256 - SPIKE_WARNING_TICKS);
    CHECK(cached_tile(field_tile) == CAVE_TILE_SPIKES_WARNING);
    // Neighboring fields keep opposite halves of the cycle apart.
    CHECK(spike_state(crystal_cave_clock(0, SPIKE_DELAYS[0])) == SPIKE_RAISED &&
          spike_state(crystal_cave_clock(0, SPIKE_DELAYS[1])) != SPIKE_RAISED);

    // Spikes that rise beneath the traveler take them on the tick they rise, not before, and the
    // traveler is left where they stood with the clock held.
    Spot const middle = on_tile(28, 22);
    stand_at(middle, 256 - 3);
    for(int i = 0; i < 3; ++i) {
        game_update(0);
        CHECK(!player_defeated());
    }
    CHECK(game.ticks == 256);
    sfx_stub_reset();
    game_update(0);
    CHECK(player_defeated() && player_at(middle) && game.ticks == 256);
    CHECK(sounds_of(SFX_SPIKE_THRUST) == 1);
    CHECK(cached_tile(field_tile) == CAVE_TILE_SPIKES_UP);
    // A defeat holds the world: another frame takes no step either, though a button is held.
    game_update(BTN_LEFT);
    CHECK(player_defeated() && player_at(middle) && game.ticks == 256);

    // Walking into standing spikes is caught at the first pixel of the foot box on the field.
    TileRegion const field = SPIKE_FIELDS[1];
    uint16_t const raised = (uint16_t)(SPIKE_DELAYS[1] + 4);
    stand_at(on_tile(30, 22), raised, EAST);
    unsigned frames = 0;
    for(; frames < 64 && !player_defeated(); ++frames)
        game_update(BTN_RIGHT);
    CHECK(player_defeated() && game.player.x + FOOT_RIGHT == field.origin.x * TILE);

    // The rattle warns a traveler near the field, and nobody far from it.
    stand_at(on_tile(26, 22), 255 - SPIKE_WARNING_TICKS);
    sfx_stub_reset();
    game_update(0);
    game_update(0);
    CHECK(sounds_of(SFX_SPIKE_RATTLE) == 1);
    stand_at(on_tile(5, 12), 255 - SPIKE_WARNING_TICKS);
    sfx_stub_reset();
    game_update(0);
    game_update(0);
    CHECK(!sounds_of(SFX_SPIKE_RATTLE));
}

static void stones() {
    TilePos const stone = positions::CrystalCaveStoneA;
    uint8_t const delay = stone_delay(0);
    Spot const on = on_tile(stone.x, stone.y), rest = on_tile(23, 2);

    // The stone is real terrain: laid over the chasm while it stands, and chasm while gone.
    struct Phase {
        uint8_t clock, tile;
        bool open;
    };

    for(Phase const& phase :
        {Phase{0, CAVE_TILE_STONE_PHASING, true},
         Phase{STONE_STANDING_TICKS - STONE_CRACKING_TICKS, CAVE_TILE_STONE_CRACKING, true},
         Phase{STONE_STANDING_TICKS - 1, CAVE_TILE_STONE_CRACKING, true},
         Phase{STONE_STANDING_TICKS, CAVE_TILE_CHASM_RIGHT, false},
         Phase{256 - STONE_FORMING_TICKS, CAVE_TILE_STONE_FORMING, false}}) {
        stand_at(on_tile(26, 3), (uint16_t)(delay + phase.clock));
        CHECK(cached_tile(stone) == phase.tile);
        CHECK(player_terrain_clear((uint16_t)on.x, (uint16_t)on.y) == phase.open);
        // Walking onto a stone that is not there is stopped like walking into any chasm.
        for(unsigned i = 0; i < 12; ++i)
            game_update(BTN_LEFT);
        if(!phase.open)
            CHECK(game.player.x + FOOT_LEFT >= (stone.x + 1) * TILE && !player_defeated());
    }

    // A stone that vanishes beneath the traveler takes them on that frame, where they stood.
    uint16_t const vanish = (uint16_t)(delay + STONE_STANDING_TICKS);
    stand_at(on, (uint16_t)(vanish - 2));
    game_update(0);
    game_update(0);
    CHECK(!player_defeated() && player_at(on) && game.ticks == vanish);
    game_update(0);
    CHECK(player_defeated() && player_at(on));
    CHECK(cached_tile(stone) == CAVE_TILE_CHASM_RIGHT);
    // The strike comes before the overlap repair, which would otherwise have moved them: a scene
    // that is only prepared is never judged, and there the repair does move them off the chasm.
    update_visible_world(0, false);
    CHECK(!player_defeated() && !player_at(on));
    CHECK(player_terrain_clear(game.player.x, game.player.y));

    // The cracking stone is heard underfoot as it starts to crack.
    stand_at(on, (uint16_t)(delay + STONE_STANDING_TICKS - STONE_CRACKING_TICKS - 1));
    sfx_stub_reset();
    game_update(0);
    CHECK(!sounds_of(SFX_STONE_CRACK));
    game_update(0);
    CHECK(sounds_of(SFX_STONE_CRACK) == 1 && !player_defeated());

    // The foot center decides: standing on the permanent stone with the foot box over a vanishing
    // one, the traveler lives and is nudged back onto their stone.
    CHECK(positions::CrystalCaveStoneC.x == 24 && positions::CrystalCaveStoneC.y == 2);
    Spot const straddle{rest.x + 6, rest.y};
    stand_at(straddle, (uint16_t)(stone_delay(2) + STONE_STANDING_TICKS - 1));
    game_update(0);
    CHECK(player_at(straddle));
    game_update(0);
    CHECK(!player_defeated() && game.player.x == rest.x + TILE - 1 - FOOT_RIGHT &&
          game.player.y == rest.y);
}

static void shockwaves() {
    // The crystal flashes while it charges.
    TilePos const crystal = positions::CrystalCavePulseA;
    Spot const near = on_tile(40, 11);
    stand_at(near, (uint16_t)(PULSE_DELAYS[0] + 256 - PULSE_CHARGE_TICKS - 1));
    CHECK(cached_tile(crystal) == CAVE_TILE_PULSE_CRYSTAL);
    stand_at(near, (uint16_t)(PULSE_DELAYS[0] + 256 - PULSE_CHARGE_TICKS));
    CHECK(cached_tile(crystal) == CAVE_TILE_PULSE_CRYSTAL_CHARGING);

    // Each ring shows on the overlay exactly where it strikes, over the view.
    for(uint8_t ring = 1; ring <= WAVE_RADIUS; ++ring) {
        stand_at(near, (uint16_t)(PULSE_DELAYS[0] + (ring - 1) * WAVE_STEP_TICKS));
        unsigned shown = 0;
        for(uint8_t y = 0; y < VIEW_SPAN_HEIGHT; ++y) {
            for(uint8_t x = 0; x < VIEW_SPAN_WIDTH; ++x) {
                TilePos const tile{CAVE, (uint8_t)(tile_overlay.left + x),
                                   (uint8_t)(tile_overlay.top + y)};
                uint8_t const frame = tile_overlay.frames[y * VIEW_SPAN_WIDTH + x];
                if(tile_overlay.used)
                    CHECK(frame == shockwave_frame(0, ring, tile));
                shown += tile_overlay.used && frame != OVERLAY_EMPTY;
            }
        }
        CHECK(shown || ring > 5);
    }
    // While a crystal charges, motes rise from every tile that its wave will cross, and nowhere
    // else, and they harm nobody.
    for(uint8_t c = 0; c < PULSE_CRYSTAL_COUNT; ++c) {
        stand_at(near, (uint16_t)(PULSE_DELAYS[c] + 256 - PULSE_CHARGE_TICKS));
        unsigned motes = 0;
        for(uint8_t y = 0; y < VIEW_SPAN_HEIGHT; ++y) {
            for(uint8_t x = 0; x < VIEW_SPAN_WIDTH; ++x) {
                TilePos const tile{CAVE, (uint8_t)(camera.x / TILE + x),
                                   (uint8_t)(camera.y / TILE + y)};
                bool crossed = false;
                for(uint8_t ring = 1; ring <= WAVE_RADIUS; ++ring)
                    crossed = crossed || shockwave_frame(c, ring, tile) != OVERLAY_EMPTY;
                uint8_t const frame = tile_overlay.used
                                          ? tile_overlay.frames[y * VIEW_SPAN_WIDTH + x]
                                          : OVERLAY_EMPTY;
                CHECK(frame == (crossed ? OVERLAY_WAVE_OMEN : OVERLAY_EMPTY));
                motes += crossed;
            }
        }
        CHECK(c || motes);
    }
    for(unsigned i = 0; i < PULSE_CHARGE_TICKS - 1; ++i)
        game_update(0);
    CHECK(!player_defeated());
    // Between a wave and the next charge the overlay holds nothing.
    stand_at(near, WAVE_RADIUS * WAVE_STEP_TICKS);
    CHECK(!tile_overlay.used);

    // A ring reaches a traveler in its way on the tick it reaches their tile.
    TilePos const open{CAVE, (uint8_t)(crystal.x - 3), crystal.y};
    CHECK(shockwave_frame(0, 3, open) != OVERLAY_EMPTY);
    Spot const exposed = on_tile(open.x, open.y);
    uint16_t const arrives = (uint16_t)(PULSE_DELAYS[0] + 2 * WAVE_STEP_TICKS);
    stand_at(exposed, (uint16_t)(arrives - 2));
    game_update(0);
    game_update(0);
    CHECK(!player_defeated());
    game_update(0);
    CHECK(player_defeated() && game.ticks == arrives && player_at(exposed));

    // Rock shelters: behind it no wave ever strikes.
    for(Spot shelter : {on_tile(40, 10), on_tile(34, 9), on_tile(27, 9), on_tile(41, 14)}) {
        CHECK(!ever_struck(shelter));
        stand_at(shelter, 0);
        for(unsigned i = 0; i < 512; ++i)
            game_update(0);
        CHECK(!player_defeated());
    }

    // The charge is heard to gather and the wave to burst, nearby.
    stand_at(on_tile(40, 10), (uint16_t)(256 - PULSE_CHARGE_TICKS - 1));
    sfx_stub_reset();
    game_update(0);
    game_update(0);
    CHECK(sounds_of(SFX_CRYSTAL_CHARGE) == 1);
    stand_at(on_tile(40, 10), 255);
    sfx_stub_reset();
    game_update(0);
    game_update(0);
    CHECK(sounds_of(SFX_CRYSTAL_PULSE) == 1);
}

// The way through, as spots where no obstacle ever strikes, each leg of which is one obstacle's
// step or a walk between chambers.
static constexpr Spot WAY[] = {
    {5 * TILE, 14 * TILE},                                                    // the arrival
    on_tile(16, 18),                                                          // the small cavern
    on_tile(26, 22),       on_tile(30, 22), on_tile(34, 22), on_tile(38, 22), // the spike gallery
    on_tile(42, 22),       on_tile(41, 14),                 // up to the grotto's entry
    on_tile(40, 10),       on_tile(34, 9),  on_tile(27, 9), // its shelters
    on_tile(27, 3),        on_tile(23, 2),  on_tile(20, 1),  on_tile(17, 2), // the chasm
    on_tile(13, 2),        on_tile(4, 2),                                    // the vault's chest
};
static constexpr unsigned WAY_SPOTS = sizeof(WAY) / sizeof(WAY[0]);

// Whether a leg crosses an obstacle, whose timing it measures.
static constexpr bool obstacle_leg(unsigned leg) {
    return (leg >= 2 && leg <= 5) || (leg >= 7 && leg <= 9) || (leg >= 11 && leg <= 14);
}

// Every obstacle can be crossed from either side, whenever the traveler arrives at it, and with a
// window of well over a second in which setting out gets across without waiting on the way.
static void courses() {
    for(Spot spot : WAY)
        CHECK(!ever_struck(spot));
    for(unsigned leg = 0; leg + 1 < WAY_SPOTS; ++leg) {
        Rhythm const rhythm(Box::about(WAY[leg], WAY[leg + 1], 3));
        for(int back = 0; back < 2; ++back) {
            Spot const from = WAY[leg + back], to = WAY[leg + 1 - back];
            // The walk with every obstacle held off: the way's length in frames.
            int fewest = 1 << 20;
            for(uint16_t start = 0; start < 256; start += 4) {
                int const frames = search(rhythm, from, start, to, 1024);
                // No tick of arrival leaves the traveler unable to go on.
                CHECK(frames >= 0);
                if(frames < fewest)
                    fewest = frames;
            }
            if(!obstacle_leg(leg))
                continue;
            unsigned run = 0, widest = 0;
            for(uint16_t start = 0; start < 512; start += 4) {
                bool const direct =
                    search(rhythm, from, (uint16_t)(start & 255), to, fewest + 16) >= 0;
                run = direct ? run + 4 : 0;
                if(run > widest)
                    widest = run;
            }
            if(widest < 56) {
                fprintf(stderr, "leg %u back %d: window of only %u ticks\n", leg, back, widest);
                CHECK(false);
            }
        }
    }

    // The quick test of where anything ever strikes agrees with trying every tick.
    for(int y = 0; y < MAP_H - TILE; y += 5)
        for(int x = 0; x < MAP_W - TILE; x += 5)
            CHECK(reached({x, y}) == ever_struck({x, y}));

    // No obstacle can be walked around: avoiding all that ever strikes, none is passed.
    struct Course {
        Spot from, to;
    };

    for(Course const& course :
        {Course{WAY[2], WAY[6]}, Course{WAY[7], on_tile(27, 8)}, Course{WAY[11], WAY[15]}}) {
        Box const box = Box::about(course.from, course.to, 4);
        Bits const struck = positions_where(box, reached);
        Rhythm const rhythm(box, &struck);
        CHECK(search(rhythm, course.from, 0, course.to, 2000) < 0);
    }
}

// The engine walks each route that the searches find, the whole way to the vault and back again
// through the obstacles, from several moments, and never takes the traveler.
static void check_follower_distance(int tiles) {
    for(uint8_t i = 0; i < companion_count(); ++i) {
        Actor const& follower = companion_actor(i);
        int const distance = abs((int)game.player.x - follower.x) +
                             abs((int)game.player.y - follower.y);
        if(distance > tiles * TILE)
            fprintf(stderr, "slot %u at %u,%u, player at %u,%u\n", i, follower.x, follower.y,
                    game.player.x, game.player.y);
        CHECK(distance <= tiles * TILE);
    }
}

static bool check_follower_step(Actor const& before, uint8_t index) {
    Actor const& after = companion_actor(index);
    unsigned const distance = abs((int)after.x - before.x) + abs((int)after.y - before.y);
    if(distance > PLAYER_PIXELS_PER_FRAME) {
        CHECK(!after.walking && !npc_visible(before.x, before.y) && !npc_visible(after.x, after.y));
        return true;
    }
    return false;
}

static void walk_through(uint16_t start, bool with_party = false, FILE* replay = nullptr) {
    debug_start_crystal_cave();
    update_visible_world(0, false);
    CHECK(player_at(WAY[0]));
    if(with_party) {
        CHECK(party_recruit(NPC_GARRICK));
        // Garrick is the only authored recruit. Fill the other two slots to test the formation.
        CHECK(party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_STRIKE)));
        CHECK(party_add(party_new_member(NPC_BRAM, MOVEMENT_STEP, ATTACK_STRIKE)));
    }
    game.ticks = start;
    unsigned arrivals = 0;
    Spot at = WAY[0];
    for(unsigned step = 1; step < 2 * WAY_SPOTS - 1; ++step) {
        unsigned const target = step < WAY_SPOTS ? step : 2 * WAY_SPOTS - 2 - step;
        Rhythm const rhythm(Box::about(at, WAY[target], 3));
        Route route;
        Spot reached{};
        CHECK(search(rhythm, at, game.ticks, WAY[target], 1024, &route, &reached) >= 0);
        for(uint8_t held : route) {
            if(replay)
                CHECK(fputc(held, replay) != EOF);
            Actor before[COMPANION_CAPACITY];
            for(uint8_t i = 0; i < companion_count(); ++i)
                before[i] = companion_actor(i);
            game_update(held);
            CHECK(!player_defeated());
            if(with_party)
                for(uint8_t i = 0; i < companion_count(); ++i) {
                    arrivals += check_follower_step(before[i], i);
                    Actor const& follower = companion_actor(i);
                    TilePos const foot{CAVE, (uint8_t)((follower.x + FOOT_CENTER_X) >> TILE_SHIFT),
                                       (uint8_t)((follower.y + FOOT_CENTER_Y) >> TILE_SHIFT)};
                    CHECK(!companion_excluded(foot));
                }
        }
        CHECK(player_at(reached) && game.area == CAVE);
        at = reached;
    }
    if(with_party)
        CHECK(arrivals >= COMPANION_CAPACITY);
}

static void recruiting_and_dismissing() {
    debug_start(DEBUG_START_GARRICK_HOME);
    update_visible_world(0, false);
    Npc const* resident = npc_find(NPC_GARRICK);
    CHECK(resident && game.party.count == 1);
    Actor const before = resident->actor;
    CHECK(party_recruit(NPC_GARRICK));
    CHECK(!npc_find(NPC_GARRICK) && game.party.count == 2);
    CHECK(companion_actor(0).x == before.x && companion_actor(0).y == before.y);

    CHECK(party_dismiss(1) && game.party.count == 1);
    world_enter(positions::GarrickHomeSite.area, game.player.x, game.player.y, NORTH);
    CHECK(npc_find(NPC_GARRICK));
}

static void open_formation() {
    debug_start_crystal_cave();
    CHECK(party_recruit(NPC_GARRICK));
    CHECK(party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_STRIKE)));
    CHECK(party_add(party_new_member(NPC_BRAM, MOVEMENT_STEP, ATTACK_STRIKE)));
    TilePos const chest = positions::CrystalCaveChest;
    world_enter(CAVE, (chest.x + 6) * TILE, (chest.y + 1) * TILE, EAST);
    for(uint8_t i = 0; i < 2 * TILE; ++i)
        game_update(BTN_RIGHT);
    for(uint8_t i = 0; i < 3 * TILE; ++i)
        game_update(0);
    CHECK(companion_count() == 3);
    CHECK(companion_actor(0).y < game.player.y && companion_actor(1).y > game.player.y);
    CHECK(companion_actor(2).x < companion_actor(0).x &&
          companion_actor(2).x < companion_actor(1).x);
    check_follower_distance(3);

    unsigned walking_frames = 0;
    for(unsigned frame = 0; frame < 400; ++frame) {
        game_update(0);
        bool walking = false;
        for(uint8_t i = 0; i < companion_count(); ++i) {
            Actor const& actor = companion_actor(i);
            walking |= actor.walking;
            for(uint8_t j = 0; j < i; ++j) {
                Actor const& other = companion_actor(j);
                CHECK(!npc_overlap(actor.x, actor.y, other.x, other.y));
            }
        }
        walking_frames += walking;
    }
    CHECK(walking_frames > 0 && walking_frames < 100);

    Actor before[COMPANION_CAPACITY];
    for(uint8_t i = 0; i < companion_count(); ++i)
        before[i] = companion_actor(i);
    // A cutscene reuses exploration RAM. Reclaiming it discards the old routing while preserving
    // the followers drawn on either side of the fade.
    auto& stage = *::new (&runtime_workspace.cutscene) CutsceneStage;
    stage_reset(stage, {});
    resume_exploration_workspace();
    quest_resume_after_battle();
    world_reclaim_workspace();
    for(uint8_t i = 0; i < companion_count(); ++i) {
        Actor const& after = companion_actor(i);
        CHECK(after.x == before[i].x && after.y == before[i].y && after.facing == before[i].facing);
    }
    for(uint8_t frame = 0; frame < TILE; ++frame) {
        for(uint8_t i = 0; i < companion_count(); ++i)
            before[i] = companion_actor(i);
        game_update(BTN_RIGHT);
        for(uint8_t i = 0; i < companion_count(); ++i)
            CHECK(!check_follower_step(before[i], i));
    }
}

static void offscreen_arrival_and_vault_idle() {
    debug_start_crystal_cave();
    CHECK(party_recruit(NPC_GARRICK));
    TilePos const chest = positions::CrystalCaveChest;
    world_enter(CAVE, (chest.x + 9) * TILE, (chest.y + 1) * TILE, WEST);
    // Leave Garrick east of the cache without entering a passage or finishing a crossing.
    game.player.x = (chest.x + 1) * TILE;
    bool arrived = false, visible_after_arrival = false;
    for(uint8_t frame = 0; frame < 4 * TILE; ++frame) {
        Actor const before = companion_actor(0);
        game_update(0);
        Actor const& after = companion_actor(0);
        if(check_follower_step(before, 0)) {
            CHECK(!arrived && after.x < before.x);
            CHECK(after.x >= camera.x + DISPLAY_TILE_WIDTH * TILE);
            arrived = true;
        }
        visible_after_arrival |= arrived && npc_visible(after.x, after.y);
    }
    CHECK(arrived && visible_after_arrival);

    // Alden stops below the vault chest, with Garrick initially on the lower right.
    world_enter(CAVE, (chest.x + 3) * TILE, (chest.y + 2) * TILE, NORTH);
    game.player.x = (chest.x + 1) * TILE;
    game.player.y = chest.y * TILE + TILE / 2;
    int previous_direction = 0;
    unsigned reversals = 0;
    for(unsigned frame = 0; frame < 12 * TILE; ++frame) {
        uint16_t const y = companion_actor(0).y;
        game_update(0);
        uint16_t const next = companion_actor(0).y;
        if(next == y)
            continue;
        int const direction = next > y ? 1 : -1;
        if(frame >= 4 * TILE && previous_direction && direction != previous_direction)
            ++reversals;
        previous_direction = direction;
    }
    CHECK(reversals <= 2);
}

// Walks one way until the traveler stops, or passes into another area.
static void walk(uint8_t held) {
    uint8_t const area = game.area;
    for(unsigned i = 0; i < 20 * TILE && game.area == area; ++i) {
        auto const before = game.player;
        game_update(held);
        CHECK(!player_defeated());
        if(game.player.x == before.x && game.player.y == before.y)
            return;
    }
}

static void vault_and_shortcut() {
    TilePos const chest = positions::CrystalCaveChest, plate = positions::CrystalCavePlate,
                  gate = positions::CrystalCaveShortcut;

    // From the first chamber the shut gate bars the passage to the vault.
    debug_start_crystal_cave();
    update_visible_world(0, false);
    walk(BTN_UP);
    CHECK(game.area == CAVE && game.player.y + FOOT_TOP == (gate.y + 1) * TILE);
    CHECK(cached_tile(gate) == CAVE_TILE_GATE_FRONT && !game.get_flag(FLAG_CRYSTAL_CAVE_SHORTCUT));

    // The chest pays once.
    stand_at(on_tile(chest.x, chest.y + 1), 0, NORTH);
    uint16_t const gold = game.gold;
    CHECK(!equipment_owned(ITEM_SCOUT_SANDALS) && cached_tile(chest) == CAVE_TILE_CHEST_CLOSED);
    said = nullptr;
    game_update(0, BTN_A);
    CHECK(said && strstr(said, "35 G") && strstr(said, "Scout Sandals"));
    CHECK(game.gold == gold + 35 && equipment_owned(ITEM_SCOUT_SANDALS));
    CHECK(game.get_flag(FLAG_CRYSTAL_CAVE_LOOTED));
    game_update(0);
    CHECK(cached_tile(chest) == CAVE_TILE_CHEST_OPEN);
    game_update(0, BTN_A);
    CHECK(strstr(said, "empty") && game.gold == gold + 35);

    // Stepping on the plate on the way down opens the gate for good, and the passage leads
    // straight to the first chamber and out.
    stand_at(on_tile(plate.x, plate.y - 1), 0);
    game.set_flag(FLAG_CRYSTAL_CAVE_LOOTED);
    CHECK(cached_tile(plate) == CAVE_TILE_PRESSURE_PLATE &&
          cached_tile(gate) == CAVE_TILE_GATE_FRONT);
    sfx_stub_reset();
    walk(BTN_DOWN);
    CHECK(game.get_flag(FLAG_CRYSTAL_CAVE_SHORTCUT));
    CHECK(sounds_of(SFX_PLATE_DOWN) == 1);
    CHECK(game.area == AREA_OUTDOOR);

    // A save keeps the shortcut open, to walk either way.
    Game const saved = game;
    game_new();
    game = saved;
    CHECK(save_restore());
    update_visible_world(0, false);
    walk(BTN_UP);
    CHECK(game.area == CAVE);
    for(unsigned i = 0; i < 12 * TILE && game.player.y >= plate.y * TILE; ++i)
        game_update(BTN_UP);
    CHECK(game.player.y < plate.y * TILE);
    CHECK(cached_tile(gate) == CAVE_TILE_GATE_FRONT_OPEN &&
          cached_tile(plate) == CAVE_TILE_PRESSURE_PLATE_DOWN);
}

static void passages() {
    // The cave mouth in the northern cliffs leads in, and the way out leads back below it.
    debug_start_crystal_cave();
    update_visible_world(0, false);
    CHECK(game.area == CAVE && game.player.facing == NORTH);
    for(unsigned i = 0; i < 2 * TILE && game.area == CAVE; ++i)
        game_update(BTN_DOWN);
    CHECK(game.area == AREA_OUTDOOR && game.player.facing == SOUTH);
    CHECK(game.player.x == positions::CrystalCaveEntrance.x * TILE &&
          game.player.y == (positions::CrystalCaveEntrance.y + 1) * TILE);
    for(unsigned i = 0; i < 2 * TILE && game.area == AREA_OUTDOOR; ++i)
        game_update(BTN_UP);
    CHECK(game.area == CAVE && player_at(WAY[0]));
}

// No area with obstacles offers Save, so every attempt starts from a save made outside, and one
// that ends in defeat leaves nothing behind.
static void attempts() {
    // The way out leads to the ground below the cave mouth, where the game can be saved.
    debug_start_crystal_cave();
    update_visible_world(0, false);
    CHECK(!area_allows_saving(game.area) && (hidden_menu_items() & 1u << PAUSE_SAVE));
    walk(BTN_DOWN);
    CHECK(game.area == AREA_OUTDOOR && area_allows_saving(game.area));
    CHECK(!(hidden_menu_items() & 1u << PAUSE_SAVE));
    Game const saved = game;

    // Each load resumes that save, and the next attempt is the same.
    Spot const gallery = on_tile(26, 22);
    unsigned first = 0;
    for(unsigned attempt = 0; attempt < 3; ++attempt) {
        game = saved;
        CHECK(save_restore());
        update_visible_world(0, false);
        CHECK(game.area == AREA_OUTDOOR && !player_defeated());
        walk(BTN_UP);
        CHECK(game.area == CAVE && player_at(WAY[0]));
        game.player = {(uint16_t)gallery.x, (uint16_t)gallery.y, EAST, 0};
        game.ticks = 100;
        refresh_tile_cache();
        unsigned frames = 0;
        while(!player_defeated()) {
            CHECK(++frames < 600);
            game_update(BTN_RIGHT);
        }
        if(!attempt)
            first = frames;
        CHECK(frames == first);
        CHECK(!memcmp(&game.flags, &saved.flags, sizeof(game.flags)) && game.gold == saved.gold &&
              !memcmp(&game.party, &saved.party, sizeof(game.party)));
        // A new game, as the title can start instead, begins with the traveler standing.
        game_new();
        CHECK(!player_defeated() && game.area == AREA_OUTDOOR);
    }
}

int main(int argc, char** argv) {
    build_solid();
    if((argc == 3 || argc == 4) && !strcmp(argv[1], "--companion-replay")) {
        unsigned long start = 64;
        if(argc == 4) {
            char* end;
            start = strtoul(argv[3], &end, 10);
            CHECK(end != argv[3] && !*end && start <= UINT8_MAX);
        }
        FILE* replay = fopen(argv[2], "wb");
        CHECK(replay);
        CHECK(fputc((int)start, replay) != EOF);
        walk_through((uint16_t)start, true, replay);
        CHECK(fclose(replay) == 0);
        return 0;
    }
    CHECK(argc == 1);
    model_matches_engine();
    spikes();
    stones();
    shockwaves();
    courses();
    for(uint16_t start : {0, 64, 150, 201})
        walk_through(start);
    walk_through(64, true);
    recruiting_and_dismissing();
    open_formation();
    offscreen_arrival_and_vault_idle();
    passages();
    vault_and_shortcut();
    attempts();
    printf("PASS crystal cave: %u checks\n", checks);
}
