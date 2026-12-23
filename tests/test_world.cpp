#include "rpg.h"
#include "chunk.h"
#include "world_assets.h"
#include "cast.h"
#include "npc.h"
#include "overlay.h"
#include "runtime_workspace.h"
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

bool dialog_show(char const PROGMEM*) {
    return true;
}

bool dialog_show(NPC_ID id, char const PROGMEM* words) {
    (void)id;
    return dialog_show(words);
}

bool dialog_ask(char const PROGMEM*) {
    return true;
}

bool dialog_ask(NPC_ID id, char const PROGMEM* question) {
    (void)id;
    return dialog_ask(question);
}

#include "world_scenarios.h"

static uint8_t authored_tile(Area const& area, unsigned x, unsigned y) {
    if(x >= area.width || y >= area.height)
        return TILE_OUTSIDE;
    return area.tiles[y * area.width + x];
}

// Synthetic scenarios paint their window at the map point TestField. Positions in them are pixel
// offsets from that point's top-left corner, so no absolute map coordinates appear here.
static uint16_t field_x(unsigned dx) {
    return (uint16_t)(sites::TEST_FIELD.x * TILE + dx);
}

static uint16_t field_y(unsigned dy) {
    return (uint16_t)(sites::TEST_FIELD.y * TILE + dy);
}

static TilePos field_tile(unsigned dx, unsigned dy) {
    return TilePos{AREA_OUTDOOR, (uint8_t)(sites::TEST_FIELD.x + dx),
                   (uint8_t)(sites::TEST_FIELD.y + dy)};
}

static void window_edges() {
    static uint8_t tiles[(unsigned)MAX_MAP_WIDTH * MAX_MAP_HEIGHT];
    for(unsigned i = 0; i < sizeof(tiles); ++i)
        tiles[i] = (uint8_t)((i * 17 + i / 32) % TILE_OUTSIDE);
    unsigned widths[] = {0, 1, 7, 8, 9, 15, 16, 17, MAX_MAP_WIDTH};
    unsigned heights[] = {0, 1, 3, 4, 5, 7, 8, 9, MAX_MAP_HEIGHT};
    uint16_t cameras[] = {0, 1, 15, 16, 31, 47, 65535};
    for(unsigned width : widths) {
        for(unsigned height : heights) {
            Area area{(uint8_t)width,
                      (uint8_t)height,
                      (uint8_t)((width + 7) / 8),
                      (uint8_t)((height + 3) / 4),
                      tiles,
                      {0, 0}};
            unsigned max_x = width > DISPLAY_TILE_WIDTH ? (width - DISPLAY_TILE_WIDTH) * TILE : 0;
            unsigned max_y =
                height > DISPLAY_TILE_HEIGHT ? (height - DISPLAY_TILE_HEIGHT) * TILE : 0;
            for(uint16_t y : cameras) {
                for(uint16_t x : cameras) {
                    TileCache cache{};
                    reload_tile_window(cache, tiles, {area.width, area.height}, {x, y});
                    unsigned vx = (x < max_x ? x : max_x) / TILE;
                    unsigned vy = (y < max_y ? y : max_y) / TILE;
                    unsigned tx = vx >= CACHE_MARGIN ? vx - CACHE_MARGIN : 0;
                    unsigned ty = vy >= CACHE_MARGIN ? vy - CACHE_MARGIN : 0;
                    CHECK(cache.origin_tx == tx && cache.origin_ty == ty);
                    for(unsigned cy = 0; cy < CACHE_HEIGHT; ++cy)
                        for(unsigned cx = 0; cx < CACHE_WIDTH; ++cx)
                            CHECK(cache.tiles[cy * CACHE_WIDTH + cx] ==
                                  authored_tile(area, tx + cx, ty + cy));
                }
            }
        }
    }
}

static void terrain_footprints() {
    game_new();
    cache.origin_tx = sites::TEST_FIELD.x;
    cache.origin_ty = sites::TEST_FIELD.y;
    // Every arrangement of four solid/passable tiles, at every pixel alignment.
    // The oracle checks each foot pixel independently of the corner algorithm.
    for(unsigned mask = 0; mask < 16; ++mask) {
        memset(cache.tiles, TILE_GRASS_06, sizeof(cache.tiles));
        for(unsigned tile = 0; tile < 4; ++tile)
            cache.tiles[(2 + tile / 2) * CACHE_WIDTH + 3 + tile % 2] =
                mask & (1u << tile) ? TILE_TREE : TILE_GRASS_06;
        for(unsigned sy = 0; sy < TILE; ++sy) {
            for(unsigned sx = 0; sx < TILE; ++sx) {
                uint16_t x = field_x(3 * TILE + sx - FOOT_LEFT);
                uint16_t y = field_y(2 * TILE + sy - FOOT_TOP);
                bool expected = true;
                for(unsigned fy = FOOT_TOP; fy <= FOOT_BOTTOM; ++fy) {
                    for(unsigned fx = FOOT_LEFT; fx <= FOOT_RIGHT; ++fx) {
                        unsigned tile = (((y + fy) >> TILE_SHIFT) - sites::TEST_FIELD.y - 2) * 2 +
                                        ((x + fx) >> TILE_SHIFT) - sites::TEST_FIELD.x - 3;
                        if(mask & (1u << tile))
                            expected = false;
                    }
                }
                CHECK(terrain_clear(x, y) == expected);
            }
        }
    }
}

// Pixel p is solid when its center falls in a solid triangle. Oracle: each foot pixel checked
// against its own tile mask, without the block loop.
static bool oracle_clear(uint16_t x, uint16_t y) {
    for(unsigned fy = FOOT_TOP; fy <= FOOT_BOTTOM; ++fy) {
        for(unsigned fx = FOOT_LEFT; fx <= FOOT_RIGHT; ++fx) {
            unsigned wx = x + fx, wy = y + fy;
            uint8_t tile = cached_tile({AREA_OUTDOOR, (uint8_t)(wx >> 4), (uint8_t)(wy >> 4)});
            uint16_t mask = tile_collision(tile);
            if(mask == 0xFFFF || (mask && collision_pixel_solid(mask, wx & 15, wy & 15)))
                return false;
        }
    }
    return true;
}

// NPCs treat any collision as a solid tile.
static bool oracle_any_solid(uint16_t x, uint16_t y) {
    for(unsigned fy = FOOT_TOP; fy <= FOOT_BOTTOM; ++fy) {
        for(unsigned fx = FOOT_LEFT; fx <= FOOT_RIGHT; ++fx) {
            unsigned wx = x + fx, wy = y + fy;
            if(tile_solid(cached_tile({AREA_OUTDOOR, (uint8_t)(wx >> 4), (uint8_t)(wy >> 4)})))
                return false;
        }
    }
    return true;
}

static void collision_triangles() {
    // Each pixel lies in one triangle, or on the shared edge of two on a quadrant diagonal.
    for(unsigned y = 0; y < TILE; ++y) {
        for(unsigned x = 0; x < TILE; ++x) {
            unsigned hits = 0;
            for(unsigned bit = 0; bit < 16; ++bit)
                hits += (unsigned)collision_pixel_solid(1u << bit, x, y);
            bool diagonal =
                (2 * (x & 7) - 7 == 2 * (y & 7) - 7) || (2 * (x & 7) - 7 == -(2 * (y & 7) - 7));
            CHECK(hits == (diagonal ? 2u : 1u));
            CHECK(collision_pixel_solid(0xFFFF, x, y));
            CHECK(!collision_pixel_solid(0, x, y));
            // Top half is the top two quadrants; bottom-right corner is one whole quadrant.
            CHECK(collision_pixel_solid(0x00FF, x, y) == (y < 8));
            CHECK(collision_pixel_solid(0xF000, x, y) == (x >= 8 && y >= 8));
        }
    }
    // Quadrant bits: top-left north triangle contains the top-left edge center.
    CHECK(collision_pixel_solid(0x0001, 4, 0) && !collision_pixel_solid(0x0001, 0, 4));
    CHECK(collision_pixel_solid(0x0010, 12, 0) && !collision_pixel_solid(0x0010, 15, 4));
    CHECK(collision_pixel_solid(0x0600, 0, 15) && collision_pixel_solid(0x0600, 7, 12));
    CHECK(!collision_pixel_solid(0x0600, 0, 12) && !collision_pixel_solid(0x0600, 3, 8));
}

static void player_shapes() {
    game_new();
    // Paint an open window at TestField, so the scenario does not depend on the map around it.
    cache.origin_tx = sites::TEST_FIELD.x;
    cache.origin_ty = sites::TEST_FIELD.y;
    memset(cache.tiles, TILE_GRASS_06, sizeof(cache.tiles));
    constexpr uint8_t SLOPE_TILE = TILE_ATLAS_40;
    // A 45 degree slope in the grass: solid bottom-right, half of the bottom-left quadrant.
    constexpr uint16_t SLOPE = 0xF600;
    set_tile(field_tile(7, 2), SLOPE_TILE);
    CHECK(cached_tile(field_tile(7, 2)) == SLOPE_TILE);
    tile_collision_override(SLOPE_TILE, SLOPE);

    // Player feet test each pixel. NPCs still treat the whole tile as solid.
    for(unsigned y = 20; y <= 40; ++y) {
        for(unsigned x = 88; x <= 118; ++x) {
            CHECK(player_terrain_clear(field_x(x), field_y(y)) == oracle_clear(field_x(x), field_y(y)));
            CHECK(terrain_clear(field_x(x), field_y(y)) == oracle_any_solid(field_x(x), field_y(y)));
        }
    }

    // Holding east climbs the slope one orthogonal pixel at a time.
    game.player.x = field_x(100);
    game.player.y = field_y(32);
    static uint16_t const UP_SLIDE[][2] = {
        {100, 31}, {101, 31}, {101, 30}, {102, 30}, {102, 29}, {103, 29}, {103, 28}, {104, 28},
    };
    for(auto const& p : UP_SLIDE) {
        CHECK(actor_move(&game.player, EAST, 1));
        CHECK(game.player.x == field_x(p[0]) && game.player.y == field_y(p[1]));
    }
    CHECK(player_terrain_clear(game.player.x, game.player.y));
    // The climb continues across the tile without stalling on any step.
    for(unsigned step = 0; step < 36; ++step) {
        uint16_t x = game.player.x, y = game.player.y;
        CHECK(actor_move(&game.player, EAST, 1));
        CHECK((game.player.x == x + 1 && game.player.y == y) ||
              (game.player.x == x && game.player.y == y - 1));
    }
    CHECK(game.player.y < field_y(28) && player_terrain_clear(game.player.x, game.player.y));

    // The mirrored slope alternates eastward steps with steps down.
    tile_collision_override(SLOPE_TILE, 0x30F3);
    game.player.x = field_x(100);
    game.player.y = field_y(32);
    int slides = 0;
    for(unsigned step = 0; step < 16; ++step) {
        uint16_t x = game.player.x, y = game.player.y;
        CHECK(actor_move(&game.player, EAST, 1));
        CHECK((game.player.x == x + 1 && game.player.y == y) ||
              (game.player.x == x && game.player.y == y + 1));
        slides += game.player.y == y + 1;
    }
    CHECK(slides > 0 && player_terrain_clear(game.player.x, game.player.y));

    // Vertical steps slide sideways along the same slope.
    tile_collision_override(SLOPE_TILE, SLOPE);
    game.player.x = field_x(108);
    game.player.y = field_y(23);
    slides = 0;
    for(unsigned step = 0; step < 16; ++step) {
        uint16_t x = game.player.x, y = game.player.y;
        CHECK(actor_move(&game.player, SOUTH, 1));
        CHECK((game.player.x == x && game.player.y == y + 1) ||
              (game.player.x == x - 1 && game.player.y == y));
        slides += game.player.x == x - 1;
    }
    CHECK(slides > 0 && player_terrain_clear(game.player.x, game.player.y));

    // A full overlap of the foot box never slides.
    tile_collision_override(SLOPE_TILE, 0xFFFF);
    game.player.x = field_x(100);
    game.player.y = field_y(32);
    CHECK(!actor_move(&game.player, EAST, 1));
    CHECK(game.player.x == field_x(100) && game.player.y == field_y(32));
    tile_collision_reset();
}

static void corner_assist() {
    game_new();
    // Paint an open window at TestField. The wall sits two tiles down, so the window covers both
    // sides of it.
    cache.origin_tx = sites::TEST_FIELD.x;
    cache.origin_ty = sites::TEST_FIELD.y;
    memset(cache.tiles, TILE_GRASS_06, sizeof(cache.tiles));
    constexpr uint8_t WALL_TILE = TILE_ATLAS_40;
    set_tile(field_tile(7, 2), WALL_TILE);
    tile_collision_override(WALL_TILE, 0xFFFF);

    // Two pixels of the foot box below the wall's top edge: two sidesteps up, then the step.
    game.player.x = field_x(100);
    game.player.y = field_y(18);
    CHECK(actor_move(&game.player, EAST, 2));
    CHECK(game.player.x == field_x(100) && game.player.y == field_y(16));
    CHECK(actor_move(&game.player, EAST, 1));
    CHECK(game.player.x == field_x(101) && game.player.y == field_y(16));

    // One pixel of walking near the corner is one pixel of sidestep, with no jump and
    // the facing unchanged.
    game.player.x = field_x(100);
    game.player.y = field_y(18);
    CHECK(actor_move(&game.player, EAST, 1));
    CHECK(game.player.x == field_x(100) && game.player.y == field_y(17) && game.player.facing == EAST);

    // Two pixels above the wall's bottom edge: the sidesteps go down instead.
    game.player.x = field_x(100);
    game.player.y = field_y(38);
    CHECK(actor_move(&game.player, EAST, 2));
    CHECK(game.player.x == field_x(100) && game.player.y == field_y(40));
    CHECK(actor_move(&game.player, EAST, 1));
    CHECK(game.player.x == field_x(101) && game.player.y == field_y(40));

    // One pixel more overlap than the assist can clear, so the step stays blocked. The wall's
    // top edge is 32 pixels into the window, so the foot box overlaps (y - field_y(16)) rows.
    uint16_t deep = field_y(16 + CORNER_ASSIST_PIXELS + 1);
    game.player.x = field_x(100);
    game.player.y = deep;
    CHECK(!actor_move(&game.player, EAST, 1));
    CHECK(game.player.x == field_x(100) && game.player.y == deep);
    tile_collision_reset();
}

// Solid for the player at one world pixel in its tile's mask.
static bool oracle_pixel_blocked(uint16_t wx, uint16_t wy) {
    uint16_t mask =
        tile_collision(cached_tile({AREA_OUTDOOR, (uint8_t)(wx >> 4), (uint8_t)(wy >> 4)}));
    if(mask == 0xFFFF)
        return true;
    return mask != 0 && collision_pixel_solid(mask, wx & 15, wy & 15);
}

// The line that a one-pixel step to (x, y) newly covers, pixel by pixel.
static uint8_t oracle_step_edge(uint16_t x, uint16_t y, DIRECTION dir) {
    bool column = dir == EAST || dir == WEST;
    uint8_t bits = 0;
    for(unsigned i = 0; i < 8; ++i) {
        unsigned wx = column ? x + (dir == EAST ? FOOT_RIGHT : FOOT_LEFT) : x + FOOT_LEFT + i;
        unsigned wy = column ? y + FOOT_TOP + i : y + (dir == SOUTH ? FOOT_BOTTOM : FOOT_TOP);
        if(oracle_pixel_blocked((uint16_t)wx, (uint16_t)wy))
            bits = (uint8_t)(bits | (1u << i));
    }
    return bits;
}

// Random partial masks: the foot-box test and the step-line probe agree with per-pixel
// oracles, so the table-driven tests cannot drift from the triangle rule.
static void random_masks() {
    game_new();
    // Paint an open window at TestField, with the shaped tile inside the sampled pixels below.
    cache.origin_tx = sites::TEST_FIELD.x;
    cache.origin_ty = sites::TEST_FIELD.y;
    memset(cache.tiles, TILE_GRASS_06, sizeof(cache.tiles));
    constexpr uint8_t SHAPE = TILE_ATLAS_40;
    set_tile(field_tile(2, 1), SHAPE);
    uint32_t seed = 2026;
    for(unsigned trial = 0; trial < 200; ++trial) {
        seed = seed * 1664525u + 1013904223u;
        tile_collision_override(SHAPE, (uint16_t)(seed >> 16));
        for(unsigned ry = 4; ry <= 24; ++ry) {
            for(unsigned rx = 16; rx <= 40; ++rx) {
                unsigned x = field_x(rx), y = field_y(ry);
                CHECK(player_terrain_clear(x, y) == oracle_clear(x, y));
                for(DIRECTION dir = NORTH; dir <= WEST; dir = (DIRECTION)(dir + 1))
                    CHECK(player_step_edge((uint16_t)x, (uint16_t)y, dir) ==
                          oracle_step_edge((uint16_t)x, (uint16_t)y, dir));
            }
        }
    }
    tile_collision_reset();
}

// Every prefix, suffix and full foot span against each individual triangle.
// Checking one bit at a time covers every table bit; combined masks use their union.
static void foot_triangle_windows() {
    game_new();
    cache.origin_tx = sites::TEST_FIELD.x;
    cache.origin_ty = sites::TEST_FIELD.y;
    memset(cache.tiles, TILE_GRASS_06, sizeof(cache.tiles));
    constexpr uint8_t SHAPE = TILE_ATLAS_40;
    set_tile(field_tile(2, 1), SHAPE);
    for(uint8_t bit = 0; bit < 16; ++bit) {
        tile_collision_override(SHAPE, (uint16_t)(1u << bit));
        for(int16_t y = 1 - FOOT_HEIGHT; y < TILE; ++y) {
            for(int16_t x = 1 - FOOT_WIDTH; x < TILE; ++x) {
                uint16_t px = field_x(2 * TILE + x - FOOT_LEFT);
                uint16_t py = field_y(TILE + y - FOOT_TOP);
                CHECK(player_terrain_clear(px, py) == oracle_clear(px, py));
            }
        }
    }
    tile_collision_reset();
}

// Every position that a step can name on small maps, up to their far corners.
static void step_edge_boundaries() {
    game_new();
    cache.origin_tx = cache.origin_ty = 0;
    constexpr uint8_t SHAPE = TILE_ATLAS_40;
    memset(cache.tiles, SHAPE, sizeof(cache.tiles));
    constexpr MapDimensions DIMENSIONS[] = {{1, 1}, {3, 2}, {2, 3}};
    uint32_t seed = 451;
    for(unsigned trial = 0; trial < 32; ++trial) {
        seed = seed * 1664525u + 1013904223u;
        tile_collision_override(SHAPE, (uint16_t)(seed >> 16));
        for(MapDimensions dimensions : DIMENSIONS) {
            game.dimensions = dimensions;
            for(uint16_t y = 0; y <= (dimensions.height_tiles - 1) * TILE; ++y)
                for(uint16_t x = 0; x <= (dimensions.width_tiles - 1) * TILE; ++x)
                    for(DIRECTION dir = NORTH; dir <= WEST; dir = (DIRECTION)(dir + 1))
                        CHECK(player_step_edge(x, y, dir) == oracle_step_edge(x, y, dir));
        }
    }
    tile_collision_reset();
}

// The player's movement stated over whole foot boxes. The engine reads only the line that each
// pixel newly covers, and what an earlier read of the same frame already told it.
static bool box_next(DIRECTION dir, uint16_t& x, uint16_t& y) {
    x = game.player.x;
    y = game.player.y;
    if((dir == NORTH && !y) || (dir == WEST && !x))
        return false;
    x = (uint16_t)(x + (dir == EAST) - (dir == WEST));
    y = (uint16_t)(y + (dir == SOUTH) - (dir == NORTH));
    return true;
}

static bool box_walk(DIRECTION dir) {
    uint16_t x, y;
    if(!box_next(dir, x, y) || !player_terrain_clear(x, y) || !npc_player_clear(x, y, dir))
        return false;
    game.player.x = x;
    game.player.y = y;
    return true;
}

static bool box_sidestep(DIRECTION dir) {
    uint16_t fx, fy;
    if(!box_next(dir, fx, fy) || player_terrain_clear(fx, fy))
        return false;
    bool horizontal = dir == EAST || dir == WEST;
    bool closed[2] = {};
    for(int shift = 1; shift <= CORNER_ASSIST_PIXELS; ++shift) {
        for(unsigned side = 0; side < 2; ++side) {
            int offset = side ? shift : -shift;
            if(closed[side] || !player_terrain_clear((uint16_t)(horizontal ? fx : fx + offset),
                                                     (uint16_t)(horizontal ? fy + offset : fy)))
                continue;
            DIRECTION aside = horizontal ? (side ? SOUTH : NORTH) : (side ? EAST : WEST);
            uint16_t x, y;
            if(!box_next(aside, x, y) || !player_terrain_clear(x, y) ||
               !npc_player_clear(x, y, aside, false)) {
                closed[side] = true;
                continue;
            }
            game.player.x = x;
            game.player.y = y;
            return true;
        }
    }
    return false;
}

static void box_move(DIRECTION dir, unsigned pixels) {
    game.player.facing = dir;
    bool moved = false;
    while(pixels--) {
        if(!box_walk(dir) && !box_sidestep(dir))
            break;
        game.discover_player_chunks();
        moved = true;
    }
    game.player.walking = moved;
}

// Random terrain shapes, resting and sliding objects and characters around a player who stands
// clear of terrain: the engine and the whole-box rules leave the same game.
static void movement_follows_whole_boxes() {
    game_new();
    cache.origin_tx = sites::TEST_FIELD.x;
    cache.origin_ty = sites::TEST_FIELD.y;
    // Tile IDs whose collision this test chooses.
    constexpr uint8_t SHAPES[] = {100, 101, 102, 103, 104, 105};
    uint32_t seed = 977;
    auto random = [&seed](unsigned bound) {
        seed = seed * 1664525u + 1013904223u;
        return (unsigned)(seed >> 16) % bound;
    };
    unsigned moves = 0, sidesteps = 0, refusals = 0, npc_refusals = 0;
    Game const start = game;
    for(unsigned trial = 0; trial < 200000; ++trial) {
        game = start;
        if(!(trial % 64)) {
            for(uint8_t shape : SHAPES) {
                uint16_t mask = (uint16_t)(random(0x10000));
                // Mostly sparse shapes and whole blocks, which leave corners to slide past.
                if(random(3))
                    mask &= (uint16_t)random(0x10000);
                tile_collision_override(shape, random(4) ? mask : 0xFFFF);
            }
            for(uint8_t& tile : cache.tiles)
                tile = random(2) ? TILE_GRASS_06 : SHAPES[random(6)];
            note_tile_edit();
        }
        // Mostly positions whose step meets terrain, where the two ways could differ.
        DIRECTION const dir = (DIRECTION)random(4);
        uint16_t ahead_x, ahead_y;
        do {
            game.player.x = field_x(24 + random(7 * TILE));
            game.player.y = field_y(12 + random(4 * TILE));
        } while(!player_terrain_clear(game.player.x, game.player.y) ||
                (box_next(dir, ahead_x, ahead_y) && player_terrain_clear(ahead_x, ahead_y) &&
                 random(8)));
        memset(&game.npcs.actors, 0, sizeof(game.npcs.actors));
        unsigned count = random(5);
        for(unsigned i = 0; i < count; ++i) {
            Npc& n = game.npcs.actors[i];
            bool object = random(3) != 0;
            n.id = i & 1 ? NPC_WANDERER : NPC_VILLAGER;
            if(i > 1)
                n.id = (NPC_ID)(NPC_ARCHER + i - 2);
            n.policy_pending = object ? NPC_FLAG_STATIC | NPC_FLAG_IMMOVABLE : 0;
            n.actor.x = (uint16_t)(game.player.x + random(49) - 24);
            n.actor.y = (uint16_t)(game.player.y + random(49) - 24);
            if(object && !random(3)) {
                n.behavior = NPC_TARGET;
                n.target = {n.actor.x, n.actor.y};
                (random(2) ? n.target.x : n.target.y) += random(2) ? TILE : -TILE;
            }
            if(!object) {
                n.push = (uint8_t)random(40);
                n.state = random(4) ? NPC_STATE_NONE : NPC_CAN_DETOUR;
            }
        }
        unsigned pixels = random(8) ? 1 : 1 + random(4);
        Game const before = game;
        actor_move(&game.player, dir, (uint8_t)pixels);
        Game const engine = game;
        game = before;
        box_move(dir, pixels);
        CHECK(!memcmp(&engine, &game, sizeof(Game)));
        bool forward = dir == EAST || dir == WEST ? engine.player.x != before.player.x
                                                  : engine.player.y != before.player.y;
        bool aside = dir == EAST || dir == WEST ? engine.player.y != before.player.y
                                                : engine.player.x != before.player.x;
        moves += forward;
        sidesteps += aside;
        refusals += !forward && !aside;
        npc_refusals += !forward && !aside && box_next(dir, ahead_x, ahead_y) &&
                        player_terrain_clear(ahead_x, ahead_y);
    }
    // The shapes reach every outcome, so the comparison covers each of them.
    CHECK(moves > 50000 && sidesteps > 5000 && refusals > 20000 && npc_refusals > 1000);
    tile_collision_reset();
}

// Tile edits last only until the next frame's reload. An edit that nothing reapplies resets
// by itself, even when the camera does not move.
static void tile_edits_reset_each_frame() {
    game_new();
    // Open road just east of the spawn, inside the cache window.
    TilePos pos = {AREA_OUTDOOR, (uint8_t)(sites::PLAYER_START.x + 1), sites::PLAYER_START.y};
    uint8_t authored = cached_tile(pos);
    uint8_t origin_x = cache.origin_tx, origin_y = cache.origin_ty;
    CHECK(authored != TILE_TREE);
    set_tile(pos, TILE_TREE);
    CHECK(cached_tile(pos) == TILE_TREE);
    update_visible_world(0, false);
    CHECK(cached_tile(pos) == authored);
    CHECK(cache.origin_tx == origin_x && cache.origin_ty == origin_y);
    // With no edit, the cache keeps matching the map frame after frame.
    update_visible_world(0, false);
    CHECK(cached_tile(pos) == authored);
}

// A battle overwrites the runtime workspace, which holds the view, the camera and the cached foot
// answers. Reclaiming it rebuilds the view from the world and the flags, so a persistent tile change
// (the gate open by its flag) comes back, and no cached collision answer survives.
static void battle_reclaim() {
    game_new();
    game.player = {field_x(20), field_y(20), SOUTH, 0};
    update_visible_world(0, false);
    TileCache const view = cache;
    Camera const shown = camera;

    memset(&runtime_workspace, 0xA5, sizeof(runtime_workspace));
    world_reclaim_workspace();
    CHECK(!memcmp(&cache, &view, sizeof(view)));
    CHECK(camera.x == shown.x && camera.y == shown.y);
    // The reclaimed view has no cached collision or framebuffer state.
    CHECK(!foot_cache.known);
    CHECK(!exploration_buffer_clear);
    CHECK(game.npcs.terrain_dirty);

    // The next frame rebuilds the same view, so the reclaimed workspace matches an unbroken one.
    update_visible_world(0, false);
    CHECK(!memcmp(&cache, &view, sizeof(view)) && camera.x == shown.x && camera.y == shown.y);
}

// A window takes the tileset of the player's area, even where the next area's window sits at the
// same origin, and a reclaimed workspace gets it back.
static void window_tileset() {
    game_new();
    for(uint8_t area = 1; area <= NUM_AREAS; ++area) {
        exploration_buffer_clear = true;
        CHECK(world_place(area, 0, 0, SOUTH));
        CHECK(!exploration_buffer_clear);
        refresh_tile_cache();
        CHECK(cache.tileset == area_tileset(area));
        uint8_t const next = (uint8_t)(area % NUM_AREAS + 1);
        // As a teleport changes areas, without starting the world over.
        Area const& map = *world_area(next);
        game.area = next;
        game.dimensions = {map.width, map.height};
        refresh_tile_cache();
        CHECK(cache.tileset == area_tileset(next));
        memset(&runtime_workspace, 0xA5, sizeof(runtime_workspace));
        world_reclaim_workspace();
        CHECK(cache.tileset == area_tileset(next));
    }
}

// A number that names no area has no chunks to run.
static void unknown_areas() {
    game_new();
    uint8_t const areas[] = {0, NUM_AREAS + 1, UINT8_MAX};
    for(uint8_t area : areas) {
        game.area = area;
        for(uint8_t stage = 0; stage < 4; ++stage)
            chunk_trace_count[stage] = feature_trace_count[stage] = 0;
        process_all_chunks<STAGE_GAMEPLAY>();
        process_all_chunks<STAGE_TILES>();
        process_all_chunks<STAGE_NPCS>();
        process_all_chunks<STAGE_DIALOG>();
        run_chunk<STAGE_TILES>(area, 0, 0);
        for(uint8_t stage = 0; stage < 4; ++stage)
            CHECK(!chunk_trace_count[stage] && !feature_trace_count[stage]);
    }
}

// Whether the overlay holds exactly `wanted` at each tile of its view, given by view offsets.
template <class F> static bool overlay_holds(F wanted) {
    for(unsigned row = 0; row < VIEW_SPAN_HEIGHT; ++row)
        for(unsigned column = 0; column < VIEW_SPAN_WIDTH; ++column)
            if(tile_overlay.frames[row * VIEW_SPAN_WIDTH + column] != wanted(column, row))
                return false;
    return true;
}

static uint8_t no_frame(unsigned, unsigned) {
    return OVERLAY_EMPTY;
}

// The overlay lies on the view, takes frames by world tile, clipped to the view, and is drawn only
// when it holds one. The tile pass rebuilds it, and nothing else reads it.
static void overlay_layer() {
    game_new();
    game.player = {field_x(3 * TILE), field_y(8 * TILE), SOUTH, 0};
    update_visible_world(0, false);
    uint8_t const left = (uint8_t)(camera.x >> TILE_SHIFT), top = (uint8_t)(camera.y >> TILE_SHIFT);
    CHECK(left > 2 && top > 2);
    CHECK(!tile_overlay.used && overlay_holds(no_frame));
    auto at = [&](int column, int row) {
        return TilePos{AREA_OUTDOOR, (uint8_t)(left + column), (uint8_t)(top + row)};
    };

    // Tiles beyond any side of the view, or of another area, are ignored, and an empty entry alone
    // leaves the layer undrawn.
    for(TilePos outside : {at(-1, 0), at(0, -1), at(VIEW_SPAN_WIDTH, 0), at(0, VIEW_SPAN_HEIGHT),
                           TilePos{(uint8_t)(AREA_OUTDOOR + 1), left, top}})
        set_overlay(outside, 3);
    set_overlay(at(1, 1), OVERLAY_EMPTY);
    CHECK(!tile_overlay.used && overlay_holds(no_frame));

    // The view's corners take their frames, and the last frame set on a tile wins.
    set_overlay(at(0, 0), 1);
    set_overlay(at(VIEW_SPAN_WIDTH - 1, VIEW_SPAN_HEIGHT - 1), 2);
    set_overlay(at(0, 0), 4);
    CHECK(tile_overlay.used && tile_overlay.left == left && tile_overlay.top == top);
    CHECK(overlay_holds([](unsigned column, unsigned row) -> uint8_t {
        if(!column && !row)
            return 4;
        return column == VIEW_SPAN_WIDTH - 1 && row == VIEW_SPAN_HEIGHT - 1 ? 2 : OVERLAY_EMPTY;
    }));

    // A picture copied past the view's north-west corner keeps its rows and columns in step with
    // the tiles, whatever the stride.
    static constexpr unsigned STRIDE = 7;
    static uint8_t picture[STRIDE * 8];
    for(unsigned i = 0; i < sizeof(picture); ++i)
        picture[i] = (uint8_t)(i + 10);
    overlay_clear();
    overlay_copy({at(-2, -1), 5, 3}, picture, STRIDE);
    CHECK(tile_overlay.used);
    CHECK(overlay_holds([](unsigned column, unsigned row) -> uint8_t {
        return column < 3 && row < 2 ? picture[(row + 1) * STRIDE + column + 2] : OVERLAY_EMPTY;
    }));
    // And past its south-east corner.
    overlay_clear();
    overlay_copy({at(VIEW_SPAN_WIDTH - 2, VIEW_SPAN_HEIGHT - 2), 6, 6}, picture, STRIDE);
    CHECK(overlay_holds([](unsigned column, unsigned row) -> uint8_t {
        if(column < VIEW_SPAN_WIDTH - 2 || row < VIEW_SPAN_HEIGHT - 2)
            return OVERLAY_EMPTY;
        return picture[(row - (VIEW_SPAN_HEIGHT - 2)) * STRIDE + column - (VIEW_SPAN_WIDTH - 2)];
    }));
    // A region outside the view or of another area changes nothing, and one of empty entries leaves
    // the layer undrawn.
    overlay_clear();
    overlay_copy({at(VIEW_SPAN_WIDTH, 0), 3, 3}, picture, STRIDE);
    overlay_copy({{(uint8_t)(AREA_OUTDOOR + 1), left, top}, 3, 3}, picture, STRIDE);
    static uint8_t blank[STRIDE * 8];
    memset(blank, OVERLAY_EMPTY, sizeof(blank));
    overlay_copy({at(0, 0), 7, 5}, blank, STRIDE);
    CHECK(!tile_overlay.used && overlay_holds(no_frame));

    // The same picture held as shared rows is clipped alike: each of the region's rows is the one
    // that the order names, taken in step with the tiles past the view's north-west corner.
    static constexpr uint8_t ORDER[] = {2, 0, 3, 0};
    overlay_copy_rows({at(-2, -1), STRIDE, 4}, ORDER, picture);
    CHECK(tile_overlay.used);
    CHECK(overlay_holds([](unsigned column, unsigned row) -> uint8_t {
        return column < STRIDE - 2 && row < 3 ? picture[ORDER[row + 1] * STRIDE + column + 2]
                                              : OVERLAY_EMPTY;
    }));
    overlay_clear();
    overlay_copy_rows({at(VIEW_SPAN_WIDTH, 0), STRIDE, 4}, ORDER, picture);
    overlay_copy_rows({{(uint8_t)(AREA_OUTDOOR + 1), left, top}, STRIDE, 4}, ORDER, picture);
    overlay_copy_rows({at(0, 0), STRIDE, 4}, ORDER, blank);
    CHECK(!tile_overlay.used && overlay_holds(no_frame));

    // One part of a large region leads: the one that holds the region's first tile in view.
    TileRegion const region{at(-2, 1), 12, 8};
    CHECK(overlay_first_in(region, {at(-2, 1), 6, 4}));
    CHECK(!overlay_first_in(region, {at(4, 1), 6, 4}));
    CHECK(!overlay_first_in(region, {at(-2, 5), 6, 4}));
    CHECK(!overlay_first_in({{(uint8_t)(AREA_OUTDOOR + 1), left, top}, 3, 3}, region));

    // The layer is only a picture: collision and cached tiles are as before.
    TileCache const view = cache;
    bool const clear = terrain_clear(game.player.x, game.player.y);
    for(unsigned row = 0; row < VIEW_SPAN_HEIGHT; ++row)
        for(unsigned column = 0; column < VIEW_SPAN_WIDTH; ++column)
            set_overlay(at((int)column, (int)row), 0);
    CHECK(!memcmp(&cache, &view, sizeof(view)));
    CHECK(terrain_clear(game.player.x, game.player.y) == clear);

    // Every refresh of the visible world rebuilds it: a frame, a move of the camera, and the
    // reclaim after a battle, which overwrites the workspace that holds it. A frame set after the
    // camera moved lies on the new view.
    update_visible_world(0, false);
    CHECK(!tile_overlay.used && overlay_holds(no_frame));
    set_overlay(at(2, 2), 5);
    game.player.x = (uint16_t)(game.player.x + 3 * TILE);
    update_visible_world(0, false);
    CHECK(!tile_overlay.used && overlay_holds(no_frame));
    set_overlay(at(3, 0), 6);
    CHECK(tile_overlay.used && tile_overlay.left == left + 3 && tile_overlay.frames[0] == 6);
    // Garbage that claims to be unused is emptied too.
    for(uint8_t garbage : {(uint8_t)0xA5, (uint8_t)0}) {
        memset(&runtime_workspace, garbage, sizeof(runtime_workspace));
        world_reclaim_workspace();
        CHECK(!tile_overlay.used && overlay_holds(no_frame));
    }
    memset(&runtime_workspace, 0, sizeof(runtime_workspace));
    world_enter(AREA_OUTDOOR, game.player.x, game.player.y, SOUTH);
    CHECK(!tile_overlay.used && overlay_holds(no_frame));
}

static void camera_look_ahead() {
    game_new();
    uint16_t const start_x = (sites::FAR_ROOM.x + 4) * TILE;
    uint16_t const start_y = sites::FAR_ROOM.y * TILE;
    world_enter(AREA_VILLAGE_INTERIORS, start_x, start_y, EAST);
    auto x_offset = [] { return (int)game_camera().x - game.player.x + 56; };

    game_update(BTN_RIGHT);
    CHECK(game.player.x == start_x + 1 && x_offset() == 0);
    game_update(BTN_LEFT);
    CHECK(game.player.x == start_x && x_offset() == 0);
    game_update(0);

    // Track the displayed camera, whose tile window is selected before movement.
    int peak = 0;
    bool braking = false, boosted_last_frame = false;
    for(unsigned i = 0; i < 72; ++i) {
        Camera before = camera;
        int speed_before = camera_follow.x.velocity;
        game_update(BTN_RIGHT);
        CHECK(camera.x >= before.x && camera.x - before.x <= 2 && camera.y == before.y);
        CHECK(cache.origin_tx == camera.x / TILE - CACHE_MARGIN);
        bool boosted = camera.x - before.x == 2;
        CHECK(!boosted || !boosted_last_frame);
        boosted_last_frame = boosted;

        int speed = camera_follow.x.velocity;
        CHECK(speed >= 0 && abs(speed - speed_before) <= 3);
        if(speed > peak)
            peak = speed;
        if(speed > 0 && speed < peak)
            braking = true;
        if(i < 3)
            CHECK(x_offset() == 0);
    }
    CHECK(peak > 0 && peak <= 24 && braking);
    CHECK(x_offset() == 16 && camera_follow.x.velocity == 0);
    CHECK(game_camera(33).x == game_camera().x);

    bool centered = false;
    for(unsigned i = 0; i < 115; ++i) {
        int before = x_offset();
        int speed_before = camera_follow.x.velocity;
        game_update(BTN_LEFT);
        int now = x_offset();
        CHECK(now <= before && before - now <= 1);
        CHECK(abs(camera_follow.x.velocity - speed_before) <= 3);
        centered |= now == 0;
    }
    CHECK(centered && x_offset() == -16);

    for(unsigned i = 0; i < 36; ++i) {
        game_update(0);
        CHECK(x_offset() == -16);
    }
    for(unsigned i = 0; i < 96; ++i) {
        int before = x_offset();
        game_update(0);
        int now = x_offset();
        CHECK(now >= before && now - before <= 1);
        CHECK(camera_follow.x.velocity >= 0 && camera_follow.x.velocity <= 16);
    }
    CHECK(camera_follow.x.offset == 0 && camera_follow.x.velocity == 0);

    for(unsigned i = 0; i < 20; ++i)
        game_update(BTN_RIGHT);
    CHECK(camera_follow.x.velocity > 0);
    for(unsigned i = 0; i < 16; ++i) {
        int before = camera_follow.x.velocity;
        game_update(BTN_LEFT);
        CHECK(abs(camera_follow.x.velocity - before) <= 3);
    }
    CHECK(camera_follow.x.velocity < 0);

    // Releasing the direction mid-pan brakes from the current speed.
    for(unsigned i = 0; i < 18; ++i)
        game_update(BTN_DOWN);
    int speed = camera_follow.y.velocity;
    CHECK(speed > 3);
    for(unsigned i = 0; i < 8; ++i) {
        game_update(0);
        int next = camera_follow.y.velocity;
        CHECK(next >= 0 && next <= speed && speed - next <= 3);
        speed = next;
    }
    CHECK(speed == 0);

    for(unsigned i = 0; i < 24; ++i)
        game_update(BTN_DOWN);
    Camera view = game_camera(), panel_view = game_camera(33);
    CHECK(view.y == game.player.y - 24 + 8);
    CHECK(panel_view.y <= game.player.y && game.player.y + TILE <= panel_view.y + 33);

    // Reclaim after battle/cutscene, then enter at a map edge and hold into it.
    world_reclaim_workspace();
    CHECK(game_camera().y == game.player.y - 24);
    world_enter(AREA_VILLAGE_INTERIORS, start_x, 2 * TILE, NORTH);
    for(unsigned i = 0; i < 140; ++i) {
        Camera before = camera;
        game_update(BTN_UP);
        CHECK(camera.y <= before.y && before.y - camera.y <= 2);
    }
    CHECK(game.player.y == 0 && camera.y == 0 && camera_follow.y.offset == 0);
}

static void camera_right_angle_turns() {
    game_new();
    world_enter(AREA_VILLAGE_INTERIORS, (sites::FAR_ROOM.x + 3) * TILE,
                (sites::FAR_ROOM.y + 1) * TILE, EAST);
    for(unsigned i = 0; i < 72; ++i)
        game_update(BTN_RIGHT);

    Camera const east = game_camera();
    CHECK(east.x == game.player.x - 56 + 16);
    for(unsigned i = 0; i < 36; ++i) {
        game_update(BTN_UP);
        CHECK(game_camera().x == east.x);
    }
    CHECK(game_camera().y == game.player.y - 24 - 8);
    for(unsigned i = 0; i < 16; ++i)
        game_update(BTN_UP);

    Camera const north = game_camera();
    int const north_x_offset = (int)north.x - game.player.x;
    CHECK(north.x < east.x);
    for(unsigned i = 0; i < 36; ++i) {
        game_update(BTN_LEFT);
        CHECK(game_camera().y == north.y);
    }
    CHECK((int)game_camera().x - game.player.x < north_x_offset);
    for(unsigned i = 0; i < 16; ++i)
        game_update(BTN_LEFT);
    CHECK(game_camera().y > north.y);
}

int main() {
    run_world_scenarios();
    overlay_layer();
    battle_reclaim();
    window_tileset();
    unknown_areas();
    window_edges();
    camera_look_ahead();
    camera_right_angle_turns();
    terrain_footprints();
    foot_triangle_windows();
    collision_triangles();
    player_shapes();
    corner_assist();
    random_masks();
    step_edge_boundaries();
    movement_follows_whole_boxes();
    tile_edits_reset_each_frame();
    game_new();
    Area const& area = *world_area(AREA_OUTDOOR);
    for(unsigned y = 0; y <= 128; y += 3) {
        for(unsigned x = 0; x <= 160; x += 5) {
            reload_tile_window(cache, area.tiles, {area.width, area.height},
                               {(uint16_t)x, (uint16_t)y});
            unsigned ox = x / TILE >= CACHE_MARGIN ? x / TILE - CACHE_MARGIN : 0;
            unsigned oy = y / TILE >= CACHE_MARGIN ? y / TILE - CACHE_MARGIN : 0;
            CHECK(cache.origin_tx == ox && cache.origin_ty == oy);
            for(unsigned cy = 0; cy < CACHE_HEIGHT; ++cy)
                for(unsigned cx = 0; cx < CACHE_WIDTH; ++cx)
                    CHECK(cache.tiles[cy * CACHE_WIDTH + cx] ==
                          authored_tile(area, ox + cx, oy + cy));
        }
    }
    // The 11x7 window intersects at most nine 8x4 chunks. The trace records each chunk's index in
    // the map's chunk grid, in row-major order.
    world_enter(AREA_OUTDOOR, sites::TEST_FIELD.x * TILE, sites::TEST_FIELD.y * TILE, SOUTH);
    Area const& map = *world_area(AREA_OUTDOOR);
    Camera view = game_camera();
    unsigned left = view.x >> TILE_SHIFT, top = view.y >> TILE_SHIFT;
    left = left >= CACHE_MARGIN ? left - CACHE_MARGIN : 0;
    top = top >= CACHE_MARGIN ? top - CACHE_MARGIN : 0;
    unsigned right = left + CACHE_WIDTH - 1, bottom = top + CACHE_HEIGHT - 1;
    if(right >= game.dimensions.width_tiles)
        right = game.dimensions.width_tiles - 1;
    if(bottom >= game.dimensions.height_tiles)
        bottom = game.dimensions.height_tiles - 1;
    uint16_t expected[CHUNK_TRACE_CAPACITY];
    unsigned chunks = 0;
    for(unsigned cy = top / CHUNK_HEIGHT; cy <= bottom / CHUNK_HEIGHT; ++cy)
        for(unsigned cx = left / CHUNK_WIDTH; cx <= right / CHUNK_WIDTH; ++cx)
            expected[chunks++] = (uint16_t)(cy * map.chunk_columns + cx);
    HandlerStage stages[] = {STAGE_GAMEPLAY, STAGE_TILES, STAGE_DIALOG, STAGE_NPCS};
    for(HandlerStage stage : stages) {
        CHECK(chunk_trace_count[stage] == chunks);
        for(unsigned i = 0; i < chunks; ++i)
            CHECK(chunk_trace[stage][i] == expected[i]);
    }
    CHECK(!terrain_clear(camera.x + CACHE_WIDTH * TILE, game.player.y));
    TilePos beyond{AREA_OUTDOOR, (uint8_t)((view.x >> TILE_SHIFT) + CACHE_WIDTH),
                   (uint8_t)(view.y >> TILE_SHIFT)};
    CHECK(cached_tile(beyond) == TILE_OUTSIDE); // Just past the window
    printf("PASS chunk/cache world: %u checks\n", checks);
}
