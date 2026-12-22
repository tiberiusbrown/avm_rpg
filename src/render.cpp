#include "rpg.h"
#include "battle.h"
#include "class_choice.h"
#include "tile_ids.h"
#include "npc.h"
#include "runtime_workspace.h"
#include "actor_draw_order.h"
#include "ambient.h"
#include "journal.h"
#include "jukebox.h"
#include "music_catalog.h"
#include "party_ui.h"
#include "pause_menu.h"
#include "supplies_ui.h"
#include "shop_ui.h"
#include "quest.h"
#include "quest_arrow.h"
#include "logic/seal.h"
#include "logic/story.h"
#include "quests/serpent_ford.h"
#include "title.h"
#include "world_assets.h"
#include "world_map.h"
#include "map_positions.h"
#include "logic/madness.h"

#include <avm.h>
#include <string.h>

static constexpr uint16_t DISPLAY_WIDTH = 128, DISPLAY_HEIGHT = 64;

static uint8_t quest_arrow_bob() {
    uint8_t phase = (game.ticks / 4) & 7;
    return phase < 4 ? phase : 7 - phase;
}

// Keep the projection's frame off the stack while resolving the quest marker.
RPG_NOINLINE static void draw_quest_edge(int16_t world_x, int16_t world_y) {
    int16_t player_x = (int16_t)game.player.x;
    int16_t player_y = (int16_t)game.player.y;
    int16_t dx = world_x - player_x;
    int16_t dy = world_y - player_y;
    if(!dx && !dy)
        return;

    QuestArrowPlacement arrow = quest_arrow_at_edge(
        player_x - (int16_t)camera.x, player_y - (int16_t)camera.y, dx, dy, 2 + quest_arrow_bob());
    avm_draw_sprite_plus_mask(arrow.x, arrow.y, QUEST_ARROW_SPRITES, arrow.frame);
}

RPG_NOINLINE static void draw_quest_arrow() {
    TilePos objective;
    if(!quest_exploration_marker(objective))
        return;

    constexpr int16_t HEIGHT = 64;
    constexpr uint8_t DOWN_FRAME = 6;
    int16_t world_x = objective.x * TILE, world_y = objective.y * TILE;
    int16_t x = world_x - (int16_t)camera.x, y = world_y - (int16_t)camera.y;
    if(x > -TILE && x < (int16_t)DISPLAY_WIDTH && y > -TILE && y < HEIGHT) {
        // Keep the whole sprite visible when the objective approaches the display boundary.
        x += TILE / 2 - QUEST_ARROW_SIZE / 2;
        constexpr int16_t RIGHT = DISPLAY_WIDTH - QUEST_ARROW_SIZE;
        x = x < 0 ? 0 : (x > RIGHT ? RIGHT : x);
        constexpr int16_t MIN_Y = 3;
        y -= (QUEST_ARROW_SIZE - 2);
        y = (y < MIN_Y ? MIN_Y : y) + quest_arrow_bob();
        avm_draw_sprite_plus_mask(x, y, QUEST_ARROW_SPRITES, DOWN_FRAME);
        return;
    }

    draw_quest_edge(world_x, world_y);
}

// Breathing crosshair: opaque black halo around every white arm, open target center.
static constexpr auto MAP_CURSOR PROGMEM = [] {
    struct Sprite {
        uint8_t width, height;
        uint8_t frames[2][44];
    } sprite{11, 16, {}};
    for(uint8_t phase = 0; phase < 2; ++phase) {
        for(int8_t y = 0; y < 11; ++y) {
            for(int8_t x = 0; x < 11; ++x) {
                bool white = false, opaque = false;
                for(int8_t dy = -1; dy <= 1; ++dy) {
                    for(int8_t dx = -1; dx <= 1; ++dx) {
                        int8_t ax = x - 5 + dx, ay = y - 5 + dy;
                        int8_t distance = ax < 0 ? -ax : ax;
                        if(!ax)
                            distance = ay < 0 ? -ay : ay;
                        bool arm = (!ax || !ay) && distance >= 2 && distance <= 3 + phase;
                        opaque |= arm;
                        if(!dx && !dy)
                            white = arm;
                    }
                }
                uint8_t offset = ((y / 8) * 11 + x) * 2;
                if(white)
                    sprite.frames[phase][offset] |= (uint8_t)(1 << (y % 8));
                if(opaque)
                    sprite.frames[phase][offset + 1] |= (uint8_t)(1 << (y % 8));
            }
        }
    }
    return sprite;
}();

// A black-edged white diamond, centered on the map's marker. Its rows are the black outline
// (radius 3) and the white fill (radius 2), so it needs no sprite asset.
static void draw_quest_marker(int16_t x, int16_t y) {
    for(int8_t dy = -3; dy <= 3; ++dy) {
        int8_t reach = (int8_t)(3 - (dy < 0 ? -dy : dy));
        avm_draw_filled_rect_black(x - reach, y + dy, 2 * reach + 1, 1);
    }
    for(int8_t dy = -2; dy <= 2; ++dy) {
        int8_t reach = (int8_t)(2 - (dy < 0 ? -dy : dy));
        avm_draw_filled_rect_white(x - reach, y + dy, 2 * reach + 1, 1);
    }
}

// The Map screen draws one tile for each explore chunk: the printed map of a charted chunk, or
// cloud whose edge faces the charted chunks around it.
static_assert(EXPLORE_CHUNK_WIDTH * WORLD_MAP_SCALE == WORLD_MAP_TILE_SIZE &&
                  EXPLORE_CHUNK_HEIGHT * WORLD_MAP_SCALE == WORLD_MAP_TILE_SIZE &&
                  EXPLORE_COLUMNS == 16,
              "the Map screen's tiles are the explore chunks, a 16-bit row of them at a time");

// The explored chunks of a row, one bit a column.
static uint16_t explored_row(uint8_t row) {
    return (uint16_t)(game.explored.bytes[2 * row] | game.explored.bytes[2 * row + 1] << 8);
}

static void draw_world_map_terrain(WorldMapView const& view) {
    constexpr uint8_t SIZE = WORLD_MAP_TILE_SIZE;
    // A camera between two tiles shows parts of one more than fill the display.
    constexpr uint8_t COLUMNS = MAP_DISPLAY_WIDTH / SIZE + 1;
    uint8_t const first_column = (uint8_t)((uint16_t)view.camera_x / SIZE);
    int16_t const left = -(view.camera_x % SIZE);
    uint8_t const columns = (uint8_t)(EXPLORE_COLUMNS - first_column) < COLUMNS
                                ? (uint8_t)(EXPLORE_COLUMNS - first_column)
                                : COLUMNS;
    uint8_t row = (uint8_t)((uint16_t)view.camera_y / SIZE);
    int16_t y = -(view.camera_y % SIZE);
    // Each row's bits shift so that bit 0 is the column west of the chunk being looked at.
    auto from_west = [first_column](uint16_t bits) {
        return first_column ? (uint16_t)(bits >> (first_column - 1)) : (uint16_t)(bits << 1);
    };
    uint16_t above = row ? explored_row(row - 1) : 0;
    uint16_t here = explored_row(row);

    avm_set_sprite(WORLD_MAP_SPRITE);
    for(; row < EXPLORE_ROWS && y < MAP_DISPLAY_HEIGHT; ++row, y += SIZE) {
        uint16_t const below = row + 1 < EXPLORE_ROWS ? explored_row(row + 1) : 0;
        uint16_t north = from_west(above), middle = from_west(here), south = from_west(below);
        uint16_t frames[COLUMNS];
        uint16_t const first = (uint16_t)(row * EXPLORE_COLUMNS + first_column);
        for(uint8_t i = 0; i < columns; ++i) {
            if(middle & 2) {
                frames[i] = first + i;
            } else {
                // The charted neighbors, in the order the generator lists them.
                uint8_t const around = (uint8_t)((north & 7) | (south & 7) << 3 |
                                                 (middle & 1) << 6 | (middle & 4) << 5);
                frames[i] = EXPLORE_CHUNK_COUNT + (around ? WORLD_MAP_FOG_TILES[around] : 0);
            }
            north >>= 1;
            middle >>= 1;
            south >>= 1;
        }
        avm_draw_tilemap_overwrite(left, y, frames, columns, 1, columns);
        above = here;
        here = below;
    }
}

void render_world_map(WorldMapView const& view, uint8_t ticks, bool markers) {
    draw_world_map_terrain(view);
    // The printed map shows the finished road. Restore the river's stipple and banks over the
    // missing sections, where their chunk is charted.
    constexpr TileRegion deck = positions::BridgeDeckRegion;
    static_assert(WORLD_MAP_SCALE == 2 && deck.width == 3);
    constexpr uint8_t DECK_COLUMN = deck.origin.x / EXPLORE_CHUNK_WIDTH;
    constexpr uint8_t DECK_ROW = deck.origin.y / EXPLORE_CHUNK_HEIGHT;
    static_assert((deck.origin.x + deck.width - 1) / EXPLORE_CHUNK_WIDTH == DECK_COLUMN,
                  "one chunk's exploration covers the drawn deck");
    int16_t const x = world_map_pixel(deck.origin.x) - view.camera_x;
    int16_t const y = world_map_pixel(deck.origin.y) - view.camera_y;
    if(x > -6 && x < MAP_DISPLAY_WIDTH && y > -2 && y < MAP_DISPLAY_HEIGHT &&
       game.explored.get_flag(explore_chunk_index(DECK_COLUMN, DECK_ROW))) {
        uint8_t const missing = deck.width - game.flags.read_bits(FLAG_DECK_LENGTH, 2);
        if(missing) {
            avm_draw_filled_rect_black(x + 1, y, 2 * missing - 1, 2);
            for(uint8_t i = 1; i < missing; ++i)
                avm_draw_filled_rect_white(x + 2 * i, y, 1, 1);
            if(missing == deck.width)
                avm_draw_filled_rect_white(x + 2 * deck.width - 1, y, 1, 2);
        }
    }
    if(!markers)
        return;
    int16_t player_x = world_map_pixel((game.player.x + FOOT_CENTER_X) / TILE) - view.camera_x;
    int16_t player_y = world_map_pixel((game.player.y + FOOT_CENTER_Y) / TILE) - view.camera_y;
    if(!(ticks & 16)) {
        avm_draw_filled_rect_black(player_x - 2, player_y - 2, 5, 5);
        avm_draw_filled_rect_white(player_x - 1, player_y - 1, 3, 3);
    }
    uint8_t phase = (ticks / 8) % 4;
    avm_draw_sprite_plus_mask(map_pixel(view.x) - view.camera_x - 5,
                              map_pixel(view.y) - view.camera_y - 5, &MAP_CURSOR,
                              phase == 1 || phase == 2);
    // One marker shows, the player's own or the tracked quest's. It blinks opposite the player's
    // square, over the cursor: under it, the crosshair's black edge would hide a marker that the
    // cursor rests on, such as one just placed.
    TilePos objective;
    int16_t objective_x, objective_y;
    if((ticks & 16) && quest_map_marker(AREA_OUTDOOR, objective) &&
       map_tile_on_screen(objective, view, objective_x, objective_y))
        draw_quest_marker(objective_x, objective_y);
}

// Eight 20 ms steps per half of the transition. Seven intermediate erase masks live in flash;
// the endpoints need no sprite. A 16x64 strip repeats eight times across the framebuffer, keeping
// the asset under 1 KiB while letting the native sprite service do all the pixel work.
static constexpr auto FADE_SPRITE PROGMEM = [] {
    struct Sprite {
        uint8_t width, height;
        uint8_t pixels[FADE_STEPS - 1][16 * 8];
    } sprite{16, 64, {}};
    constexpr uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    for(uint8_t frame = 0; frame < FADE_STEPS - 1; ++frame) {
        for(uint8_t page = 0; page < 8; ++page) {
            for(uint8_t x = 0; x < 16; ++x) {
                uint8_t mask = 0;
                for(uint8_t bit = 0; bit < 8; ++bit) {
                    if(BAYER[bit % 4][x % 4] < (frame + 1) * 2)
                        mask |= (uint8_t)(1 << bit);
                }
                sprite.pixels[frame][page * 16 + x] = mask;
            }
        }
    }
    return sprite;
}();

// Apply black coverage without presenting, so an overlay can remain bright above the world.
void draw_fade(uint8_t step) {
    if(step >= FADE_STEPS) {
        avm_draw_filled_rect_black(0, 0, DISPLAY_WIDTH, 64);
    } else if(step) {
        avm_set_sprite(&FADE_SPRITE);
        for(uint8_t x = 0; x < DISPLAY_WIDTH; x += 16)
            avm_draw_erase(x, 0, step - 1);
    }
}

// Entry starts at the menu's half-dimmed world (240 ms). Exit restores the fully
// visible world (320 ms). Rebuild frames without advancing gameplay or adding a second buffer.
__attribute__((noinline)) void transition_world_map(WorldMapView const& view, uint8_t ticks,
                                                    bool closing) {
    uint8_t first = closing ? 1 : FADE_STEPS / 2 + 1;
    for(uint8_t step = first; step <= FADE_STEPS; ++step) {
        input_wait_frame();
        if(closing)
            render_world_map(view, ticks);
        else
            rpg_render_world();
        draw_fade(step);
        avm_display(true);
    }

    for(int8_t step = FADE_STEPS - 1; step >= 0; --step) {
        input_wait_frame();
        if(closing)
            rpg_render_world();
        else
            render_world_map(view, ticks, step == 0);
        draw_fade((uint8_t)step);
        avm_display(true);
    }
}

// Preserve the framebuffer; fade-out accumulates masks without redrawing the outgoing scene.
void show_fade(uint8_t step) {
    draw_fade(step);
    input_wait_frame();
    avm_display(false);
}

void fade_to_black() {
    for(uint8_t step = 1; step <= FADE_STEPS; ++step)
        show_fade(step);
}

// The view's first cache entry, its world tile and its screen position.
struct View {
    uint8_t const* tiles;
    uint8_t tx, ty;
    int16_t left, top;
};

static View world_view(Camera camera) {
    uint8_t tx = (uint8_t)(camera.x >> TILE_SHIFT), ty = (uint8_t)(camera.y >> TILE_SHIFT);
    // The cache trails the view by its margin, so the view starts inside the window.
    return {cache.tiles + (uint8_t)(ty - cache.origin_ty) * CACHE_WIDTH +
                (uint8_t)(tx - cache.origin_tx),
            tx, ty, (int16_t) - (int16_t)(camera.x & (TILE - 1)),
            (int16_t) - (int16_t)(camera.y & (TILE - 1))};
}

static constexpr uint8_t GUST_VISIBLE_LINES = [] {
    uint8_t maximum = 0;
    for(uint8_t origin = 0; origin < GUST_SPACING; ++origin) {
        uint8_t count = 0;
        for(GustBand band : GUST_BANDS)
            for(uint8_t line = 0; line < band.width; ++line)
                if(((origin - band.behind - line) & (GUST_SPACING - 1)) <=
                   VIEW_SPAN_WIDTH + VIEW_SPAN_HEIGHT - 2)
                    ++count;
        if(count > maximum)
            maximum = count;
    }
    return maximum;
}();

struct GustLine {
    uint8_t position, count;
};

struct GustPlan {
    uint8_t count;
    GustLine lines[GUST_VISIBLE_LINES];
};

static_assert(VIEW_SPAN_WIDTH <= 16 && VIEW_SPAN_HEIGHT <= 16,
              "gust positions pack a row and column into one byte");

// For every front position, retain only the diagonals intersecting the view and
// their visible runs, in the original band/line/row order.
static constexpr auto GUST_PLANS PROGMEM = [] {
    struct Plans {
        GustPlan front[GUST_SPACING];
    } plans{};
    for(uint8_t origin = 0; origin < GUST_SPACING; ++origin) {
        GustPlan& plan = plans.front[origin];
        for(GustBand band : GUST_BANDS) {
            for(uint8_t line = 0; line < band.width; ++line) {
                uint8_t diagonal = (uint8_t)((origin - band.behind - line) & (GUST_SPACING - 1));
                if(diagonal > VIEW_SPAN_WIDTH + VIEW_SPAN_HEIGHT - 2)
                    continue;
                uint8_t row = diagonal < VIEW_SPAN_WIDTH ? 0 : diagonal - VIEW_SPAN_WIDTH + 1;
                uint8_t last_row = diagonal < VIEW_SPAN_HEIGHT ? diagonal : VIEW_SPAN_HEIGHT - 1;
                plan.lines[plan.count++] = {(uint8_t)((row << 4) | (diagonal - row)),
                                            (uint8_t)(last_row - row + 1)};
            }
        }
    }
    return plans;
}();

// How far the view's top-left tile lies behind the gust front.
static uint8_t gust_origin(Camera camera) {
    return gust_distance(gust_front(game.ticks), (uint8_t)(camera.x >> TILE_SHIFT),
                         (uint8_t)(camera.y >> TILE_SHIFT));
}

// Redraw the tiles under a gust with wind frames from the selected terrain sheet.
RPG_NOINLINE static void draw_gusts(Camera camera, uint8_t height, uint8_t origin) {
    uint8_t tileset = cache.tileset;
    uint16_t const wind_base = tile_wind_base(tileset);
    auto const* const variants = &TILE_WIND_VARIANT[(uint16_t)tileset << 8];
    View view = world_view(camera);
    uint8_t rows = (uint8_t)((height + (camera.y & (TILE - 1)) + TILE - 1) >> TILE_SHIFT);
    GustPlan plan;
    uint16_t offset = (uint16_t)(origin * sizeof(GustPlan));
    memcpy_P(&plan, reinterpret_cast<uint8_t const PROGMEM*>(&GUST_PLANS) + offset, sizeof(plan));
    for(uint8_t index = 0; index < plan.count; ++index) {
        GustLine line = plan.lines[index];
        uint8_t row = line.position >> 4, column = line.position & 15;
        if(row >= rows)
            continue;
        if(row + line.count > rows)
            line.count = rows - row;
        uint8_t tile_offset = row * CACHE_WIDTH + column;
        int16_t x = view.left + column * TILE, y = view.top + row * TILE;
        for(uint8_t count = line.count; count; --count) {
            if(uint8_t variant = variants[view.tiles[tile_offset]])
                avm_draw_overwrite(x, y, wind_base + variant - 1);
            tile_offset += CACHE_WIDTH - 1;
            x -= TILE;
            y += TILE;
        }
    }
}

// One slot whose tile is in view, at a column and row of the view packed into one byte: looks up
// the tile's class and draws what the slot shows there. Out of line and with few arguments, so
// that little is on the stack unless a slot's tile is in view.
RPG_NOINLINE static void draw_ambient_effect(View const& view, uint8_t position, uint16_t seed,
                                             uint16_t pick) {
    uint8_t column = position & 15, row = position >> 4;
    uint8_t ambient_class = tile_ambient(view.tiles[row * CACHE_WIDTH + column]);
    if(ambient_class == AMBIENT_NONE)
        return;
    AmbientSprite sprite =
        ambient_sprite(ambient_class, ambient_slot_of(seed, pick, game.ticks), game.ticks);
    if(sprite.visible)
        avm_draw_sprite_plus_mask(view.left + column * TILE + sprite.dx,
                                  view.top + row * TILE + sprite.dy, AMBIENT_SPRITES,
                                  sprite.frame);
}

// A creature or a small effect on the tile that the slot of each chunk in view picked. The loop
// only finds the picked tile; a chunk whose tile is out of view costs nothing more.
RPG_NOINLINE static void draw_ambient_tiles(Camera camera, uint8_t height) {
    View view = world_view(camera);
    uint8_t rows = (uint8_t)((height - view.top + TILE - 1) >> TILE_SHIFT);
    uint8_t chunk_x = view.tx / CHUNK_WIDTH, chunk_y = view.ty / CHUNK_HEIGHT;
    // The first chunk's first tile, as a column and row of the view: zero or negative.
    uint8_t first_column = (uint8_t)(chunk_x * CHUNK_WIDTH - view.tx);
    uint8_t row = (uint8_t)(chunk_y * CHUNK_HEIGHT - view.ty);
    uint16_t row_seed = ambient_seed(chunk_x, chunk_y);
    // The ambient span is always two chunks wide, with a second row only if visible.
    static_assert(VIEW_SPAN_WIDTH == CHUNK_WIDTH + 1 && VIEW_SPAN_HEIGHT <= CHUNK_HEIGHT + 1);
    do {
        uint16_t seed = row_seed;
        uint8_t column = first_column;
        for(uint8_t chunk = 0; chunk < 2; ++chunk) {
            uint16_t pick = ambient_pick(seed, game.ticks);
            uint8_t tile_column = (uint8_t)(column + (pick & (CHUNK_WIDTH - 1)));
            uint8_t tile_row = (uint8_t)(row + ((pick >> 3) & (CHUNK_HEIGHT - 1)));
            if(tile_column < VIEW_SPAN_WIDTH && tile_row < rows)
                draw_ambient_effect(view, (uint8_t)(tile_row << 4 | tile_column), seed, pick);
            seed += AMBIENT_SEED_X;
            column += CHUNK_WIDTH;
        }
        row_seed += AMBIENT_SEED_Y;
        row += CHUNK_HEIGHT;
    } while(row < rows);
}

// Birds fly over everything, actors included. Only one lane can show in the view, and its test
// is cheap, so the ambient sheet is selected only for a bird in view.
RPG_NOINLINE static void draw_birds(Camera camera) {
    AmbientBird bird = ambient_bird(bird_lane(camera.y), game.ticks, camera.x);
    if(!bird.visible)
        return;
    avm_set_sprite(AMBIENT_SPRITES);
    int16_t x = bird.x, y = (int16_t)(bird.y - camera.y);
    // The leader, then its followers behind it on either side, each a little later in its rise
    // and fall.
    for(uint8_t index = 0; index <= bird.followers; ++index) {
        BirdPose pose = ambient_bird_pose((uint8_t)(bird.clock - index * BIRD_TRAIL_CLOCK));
        int16_t side = index == 1 ? BIRD_TRAIL_Y : index == 2 ? -BIRD_TRAIL_Y : 0;
        avm_draw_plus_mask(index ? x + bird.trail : x, y + side + pose.dy, pose.frame);
    }
}

// Keep the framebuffer read in the path for tilesets with unpainted cells.
RPG_NOINLINE static void clear_unpainted_tiles(uint8_t height) {
    if(!exploration_buffer_clear)
        avm_draw_filled_rect_black(0, 0, DISPLAY_WIDTH, height);
}

// The terrain. Each phase of the tile cycle has its own sheet, so every animated tile shows its
// current frame at the cost of selecting that sheet.
RPG_NOINLINE static void draw_tiles(Camera camera, uint8_t height) {
    static_assert(TILE_OUTSIDE == UINT8_MAX);
    View view = world_view(camera);
    uint8_t rows = (uint8_t)((height - view.top + TILE - 1) >> TILE_SHIFT);
    avm_set_sprite(tileset_phase_sprites(cache.tileset, tile_phase(game.ticks)));
    uint8_t columns = DISPLAY_TILE_WIDTH + (view.left != 0);
    avm_draw_tilemap_u8_overwrite_skip(view.left, view.top, view.tiles, columns, rows, CACHE_WIDTH);
}

// The overlay of the tile pass, drawn at its tiles' places in this view, which dialog may have
// shifted. Each phase of the tile cycle has its own sheet, as the terrain does.
RPG_NOINLINE static void draw_tile_overlay(Camera shown) {
    avm_set_sprite(overlay_phase_sprites(tile_phase(game.ticks)));
    avm_draw_tilemap_u8_plus_mask_skip(
        (int16_t)(tile_overlay.left * TILE - shown.x), (int16_t)(tile_overlay.top * TILE - shown.y),
        tile_overlay.frames, VIEW_SPAN_WIDTH, VIEW_SPAN_HEIGHT, VIEW_SPAN_WIDTH);
}

// Actors in ascending foot order, so a lower actor covers a higher one.
RPG_NOINLINE static void draw_idol(Camera c, TilePos at, FLAG turns) {
    int16_t x = at.x * TILE - c.x, y = at.y * TILE - c.y;
    if(x <= -TILE || x >= 128 || y <= -TILE || y >= 68)
        return;
    Actor pose{0, 0, madness::facing(turns), 0};
    avm_draw_filled_rect_black(x, y, 16, 14);
    avm_draw_plus_mask(x, y - 3, actor_frame(pose, 31, 0));
    avm_draw_filled_rect_white(x + 2, y + 13, 12, 2);
}

RPG_NOINLINE static void draw_projections(Camera c) {
    if(!seal::live())
        return;
    avm_set_sprite(ACTOR_SPRITES);
    uint8_t tick = seal::phase();
    for(uint8_t lane = 0; lane < seal::PROJECTIONS; ++lane) {
        if(seal::beaten(lane))
            continue;
        Actor slime = seal::projection(tick, lane);
        int16_t x = slime.x - c.x, y = slime.y - c.y;
        if(x > -TILE && x < 128 && y > -TILE && y < 64)
            avm_draw_plus_mask(x, y, actor_frame(slime, 22, game.ticks));
    }
}

// The box that the wolves walk round while they hold Dunn at his wagon: its northwest corner is
// where a wolf's sprite starts, and its west side is the road.
static constexpr uint16_t WOLVES_LEFT = (positions::MoonWagon.x - 1) * TILE,
                          WOLVES_TOP = (positions::MoonWagon.y - 3) * TILE, WOLVES_WIDE = 3 * TILE,
                          WOLVES_TALL = 4 * TILE;

// Whether the view's rows may reach the wolves' walk: a test of one byte, inline, so that a frame
// elsewhere pays almost nothing. The drawing clips the columns.
static inline __attribute__((always_inline)) bool wagon_wolves_near(Camera shown) {
    static_assert(WOLVES_TALL + TILE + DISPLAY_HEIGHT <= 256);
    return !((uint16_t)(shown.y + DISPLAY_HEIGHT - WOLVES_TOP) >> 8);
}

// The wolves are drawn, not cast: they take no actor slot and run no rules, and each one's place is
// read off the clock. They go clockwise, half a lap apart, until they are beaten.
RPG_NOINLINE static void draw_wagon_wolves(Camera shown) {
    constexpr int16_t WIDE = WOLVES_WIDE, TALL = WOLVES_TALL, ROUND = 2 * (WIDE + TALL);
    constexpr uint8_t WOLF_ROW = 17;
    if(!moon_wolves_waiting())
        return;
    int16_t const left = (int16_t)(WOLVES_LEFT - shown.x);
    int16_t const top = (int16_t)(WOLVES_TOP - shown.y);
    avm_set_sprite(ACTOR_SPRITES);
    uint8_t const pose = actor_walk_pose(game.ticks);
    int16_t along = (int16_t)((uint16_t)(game.ticks / 2) % (uint16_t)ROUND);
    for(uint8_t wolf = 0; wolf < 2; ++wolf) {
        int16_t x = along, y = 0;
        DIRECTION facing = EAST;
        if(along >= 2 * WIDE + TALL) {
            x = 0;
            y = (int16_t)(ROUND - along);
            facing = NORTH;
        } else if(along >= WIDE + TALL) {
            x = (int16_t)(2 * WIDE + TALL - along);
            y = TALL;
            facing = WEST;
        } else if(along >= WIDE) {
            x = WIDE;
            y = (int16_t)(along - WIDE);
            facing = SOUTH;
        }
        Actor const body{0, 0, facing, 1};
        avm_draw_plus_mask((int16_t)(left + x), (int16_t)(top + y),
                           actor_frame_at_pose(body, WOLF_ROW, pose));
        along = (int16_t)(along < ROUND / 2 ? along + ROUND / 2 : along - ROUND / 2);
    }
}

RPG_NOINLINE static void draw_actors(Camera c) {
    avm_set_sprite(ACTOR_SPRITES);
    if(game.area == AREA_OUTDOOR && game.get_flag(FLAG_TROUBLE_STARTED) &&
       !game.get_flag(FLAG_TROUBLE_REPORTED)) {
        constexpr auto cart = positions::MineSpill;
        int16_t x = cart.x * TILE - c.x, y = cart.y * TILE - c.y;
        if(x > -TILE && x < 128 && y > -TILE && y < 64)
            avm_draw_sprite_overwrite(x, y, tileset_phase_sprites(TILESET_WORLD, 0),
                                      TILE_MINECART_TIPPED);
    }
    if(game.area == AREA_OUTDOOR && wagon_wolves_near(c))
        draw_wagon_wolves(c);
    if(game.area == AREA_VENLOR) {
        draw_idol(c, positions::WestIdol, FLAG_WEST_IDOL);
        draw_idol(c, positions::EastIdol, FLAG_EAST_IDOL);
        draw_idol(c, positions::SouthIdol, FLAG_SOUTH_IDOL);
    }
    uint16_t order[ACTOR_DRAW_CAPACITY];
    uint8_t count = actor_draw_order(order);
    uint8_t const pose = actor_walk_pose(game.ticks);
    for(uint8_t i = 0; i < count; ++i) {
        uint16_t const entry = order[i];
        uint8_t slot = actor_draw_slot(entry);
        int16_t const y = (int16_t)(entry >> 4) - (int16_t)c.y;
        Actor const* actor = &game.player;
        uint8_t row = 0;
        if(slot < NPC_CAPACITY) {
            Npc const& npc = game.npcs.actors[slot];
            actor = &npc.actor;
            row = npc_sprite_row(npc);
            // A static object draws its own image, which leaves the selected sheet alone.
            if(npc.policy_pending & NPC_FLAG_STATIC) {
                avm_draw_sprite_plus_mask((int16_t)actor->x - (int16_t)c.x, y, NPC_STATIC_SPRITES, row);
                continue;
            }
        } else if(slot != PLAYER_DRAW_SLOT) {
            uint8_t const index = (uint8_t)(slot - FIRST_COMPANION_DRAW_SLOT);
            actor = &companion_actor(index);
            row = companion_sprite_row(index);
        }
        avm_draw_plus_mask((int16_t)actor->x - (int16_t)c.x, y, actor_frame_at_pose(*actor, row, pose));
    }
}

// The terrain and the effects that lie on it. Inline, so the world renderer pays no extra call.
static inline __attribute__((always_inline)) void draw_terrain(Camera shown, uint8_t height) {
    draw_tiles(shown, height);
    uint8_t tileset = cache.tileset;
    uint8_t const origin = gust_origin(shown);
    if(tile_wind_base(tileset) && gust_in_view(origin))
        draw_gusts(shown, height, origin);
    if(tileset_has_ambient(tileset))
        draw_ambient_tiles(shown, height);
}

void rpg_render_terrain(Camera camera, uint8_t height) {
    // The cutscene owns the workspace, so clear unpainted terrain independently of exploration.
    if(tileset_has_outside(cache.tileset))
        avm_draw_filled_rect_black(0, 0, DISPLAY_WIDTH, height);
    draw_terrain(camera, height);
}

void rpg_render_sky(Camera camera) {
    if(tileset_has_sky(cache.tileset))
        draw_birds(camera);
}

// The hull, with an opaque outline to cover the ripples beneath it.
static constexpr auto BOAT_SPRITE PROGMEM = [] {
    constexpr uint8_t SIZE = 24;
    constexpr uint8_t HALF = SIZE / 2;
    constexpr uint8_t HULL_SPAN[] = {5, 8, 9, 10, 10, 10, 9, 8, 5};
    struct Sprite {
        uint8_t width, height;
        uint8_t frames[1][SIZE * (SIZE / 8) * 2];
    } sprite{SIZE, SIZE, {}};

    for(uint8_t y = 0; y < SIZE; ++y) {
        for(uint8_t x = 0; x < SIZE; ++x) {
            int8_t const row = y - HALF + 4;
            int8_t const along = x - HALF;
            uint8_t const distance = along < 0 ? -along : along;
            bool opaque = false;
            for(int8_t neighbor = row - 1; neighbor <= row + 1; ++neighbor)
                if(neighbor >= 0 && neighbor < 9 && distance <= HULL_SPAN[neighbor] + 1)
                    opaque = true;
            if(!opaque)
                continue;

            bool white = false;
            if(row >= 0 && row < 9) {
                uint8_t const span = HULL_SPAN[row];
                white =
                    distance <= span && (row < 2 || row > 6 || distance >= span - 1 || !distance);
            }
            uint8_t const bit = (uint8_t)(1u << (y % 8));
            uint8_t const offset = (uint8_t)(((y / 8) * SIZE + x) * 2);
            if(white)
                sprite.frames[0][offset] |= bit;
            sprite.frames[0][offset + 1] |= bit;
        }
    }
    return sprite;
}();

RPG_NOINLINE void render_boat(int16_t x, int16_t y) {
    avm_draw_sprite_plus_mask(x - 4, y - 4, &BOAT_SPRITE, 0);
}

// The float and the rod on the river's trail are still.
RPG_NOINLINE static void draw_river_prop(Camera shown, TilePos at, uint8_t frame) {
    int16_t const x = (int16_t)(at.x * TILE - shown.x);
    if(x > -TILE && x < (int16_t)DISPLAY_WIDTH)
        avm_draw_sprite_plus_mask(x, (int16_t)(at.y * TILE - shown.y), NPC_STATIC_SPRITES, frame);
}

// Piers's boat lies by the bench. While Hamlin's rod is missing, its float is snagged by the
// bridge and the rod stands in the water by the causeway, both on the rows beside the boat's.
RPG_NOINLINE static void draw_ford_props(Camera shown, uint8_t height) {
    constexpr int16_t OVERHANG = 4;
    static_assert(ford::ROD.y == ford::FLOAT.y && ford::ROD.y == ford::BOAT_MOORED.y + 1);
    int16_t const row = (int16_t)(ford::BOAT_MOORED.y * TILE - shown.y);
    if(row <= -2 * TILE - OVERHANG || row >= height + OVERHANG)
        return;
    int16_t const x = (int16_t)(ford::BOAT_MOORED.x * TILE - shown.x);
    if(x > -TILE - OVERHANG && x < (int16_t)DISPLAY_WIDTH + OVERHANG)
        render_boat(x, row);
    static_assert(FLAG_FORD_CLEAR == FLAG_FORD_STARTED + 1);
    if(game.flags.read_bits(FLAG_FORD_STARTED, 2) != 1)
        return;
    draw_river_prop(shown, ford::FLOAT, NPC_STATIC_FISHING_FLOAT);
    draw_river_prop(shown, ford::ROD, NPC_STATIC_FISHING_ROD);
}

// Terrain, the effects that lie on it, the overlay, the actors, and then the birds above them. Each
// pass is out of line, so only one pass's locals are on the stack at a time.
RPG_NOINLINE static void draw_world(uint8_t covered) {
    uint8_t height = 64 - covered;
    Camera shown = covered ? game_camera(height) : camera;
    if(tileset_has_outside(cache.tileset))
        clear_unpainted_tiles(height);
    draw_terrain(shown, height);
    if(tile_overlay.used)
        draw_tile_overlay(shown);
    if(game.area == AREA_OUTDOOR) {
        draw_ford_props(shown, height);
    }
    uint8_t tileset = cache.tileset;
    // The chamber's projections lie under the actors. Drawing them from here keeps their frame off
    // the actors' own.
    if(game.area == AREA_SEAL_CHAMBER)
        draw_projections(shown);
    draw_actors(shown);
    if(tileset_has_sky(tileset))
        draw_birds(shown);

    if(!covered && (quest_selected() != QUEST_NONE || game.custom_marker))
        draw_quest_arrow();
}

void rpg_render_world(uint8_t covered) {
    exploration_buffer_clear = false;
    draw_world(covered);
}

// Whether the world has faded out and has not yet faded back in. The screen that follows, a battle
// or a scene, then begins from black and starts no fade out of its own, so a world that is hidden
// shows no frame of itself until something reveals it.
static bool world_faded_out;

bool world_hidden() {
    return world_faded_out;
}

void world_hide() {
    world_faded_out = true;
}

void rpg_present_exploration() {
    if(world_faded_out)
        return;
    draw_world(0);
    avm_display(true);
    exploration_buffer_clear = true;
}

// Rebuild the outgoing image: exploration and dialog normally clear the framebuffer after
// presenting it. This also removes any overlay before the world is faded away. A world that
// already faded out has nothing left to fade.
void fade_world_out() {
    dialog_close();
    if(world_faded_out)
        return;
    avm_draw_filled_rect_black(0, 0, DISPLAY_WIDTH, 64);
    rpg_render_world();
    fade_to_black();
    world_faded_out = true;
}

// The caller finishes destination cache/tile/NPC updates while the OLED stays black. Re-rendering
// this frozen scene under the masks avoids a second framebuffer or any extra static RAM.
void fade_world_in() {
    for(uint8_t step = FADE_STEPS; step--;) {
        rpg_render_world();
        show_fade(step);
    }
    world_faded_out = false;
    input_sync();
}

static void draw_title_sprite(TitleSprite sprite) {
    if(sprite.visible)
        avm_draw_plus_mask(sprite.x, sprite.y, sprite.frame);
}

// A pine goes on band by band from its top, each band shifted as far as the tree leans there.
static void draw_title_tree(TitleTree const& tree, uint8_t const PROGMEM* bands, uint16_t ticks) {
    int16_t lean = title_tree_lean(tree, ticks);

    for(uint8_t band = 0; band < tree.bands; ++band)
        avm_draw_sprite_plus_mask((int16_t)(tree.x + title_band_shift(tree, band, lean)),
                                  (int16_t)(tree.y + band * 8), bands, band);
}

// The background covers the whole screen, so the frame needs no clearing. Everything else goes
// on top from the far sky forward: the layers of the foreground hide whatever was drawn before
// them, which is how a creature comes out from behind a tree. The name goes on last.
void render_title(uint16_t ticks, uint8_t fade) {
    avm_draw_sprite_overwrite(0, 0, TITLE_SCENE, 0);
    avm_set_sprite(TITLE_SPRITES);

    // Sky and castle.
    for(uint8_t slot = 0; slot < TITLE_TWINKLES; ++slot) {
        TitleSprite star = title_twinkle(slot, ticks);
        if(star.visible) {
            // The star's own pixel is in the background; these are the arms of its cross.
            avm_draw_filled_rect_white((int16_t)(star.x - 1), star.y, 3, 1);
            avm_draw_filled_rect_white(star.x, (int16_t)(star.y - 1), 1, 3);
        }
    }
    avm_draw_plus_mask(TITLE_FLAG_AT.x, TITLE_FLAG_AT.y, title_flag_frame(ticks));
    for(uint8_t bird = 0; bird < TITLE_FLOCK; ++bird)
        draw_title_sprite(title_flock(bird, ticks));

    // Water.
    for(uint8_t slot = 0; slot < TITLE_RIPPLES; ++slot)
        draw_title_sprite(title_ripple(slot, ticks));
    TitleFish fish = title_fish(ticks);
    draw_title_sprite(fish.ring);
    draw_title_sprite(fish.fish);

    // The bank, from its far side to its near side.
    draw_title_tree(PINE_SMALL, TITLE_PINE_SMALL, ticks);
    draw_title_sprite(title_rabbit(ticks));
    draw_title_tree(PINE_LEFT, TITLE_PINE_LEFT, ticks);
    draw_title_sprite(title_mouse(ticks));
    draw_title_tree(PINE_RIGHT, TITLE_PINE_RIGHT, ticks);
    avm_draw_sprite_plus_mask(TITLE_ROCK_AT.x, TITLE_ROCK_AT.y, TITLE_ROCK, 0);
    for(TitlePerch const& perch : TITLE_PERCHES)
        draw_title_sprite(title_bird(perch, ticks));

    // Air.
    for(uint8_t mote = 0; mote < TITLE_MOTE_COUNT; ++mote) {
        TitleSprite dust = title_mote(mote, ticks);
        if(dust.visible)
            avm_draw_filled_rect_white(dust.x, dust.y, MOTE_LENGTH, 1);
    }

    draw_fade(fade);
    avm_draw_sprite_plus_mask(TITLE_LOGO_X, TITLE_LOGO_Y, TITLE_LOGO, 0);
}

static int16_t text_draw_clipped(int16_t x, int16_t y, char const PROGMEM* text, uint16_t width);

// Five columns per icon, with the least significant bit at the top.
enum MENU_ICON : uint8_t {
    MENU_LEFT,
    MENU_RIGHT,
    MENU_UP,
    MENU_DOWN,
    MENU_BOOK,
    MENU_BLADE,
    MENU_STAR,
    MENU_PACK,
    MENU_CROSS,
    MENU_WORN,
    MENU_WORN_BY_ALLY,
    MENU_NOTE,
};

static constexpr uint8_t MENU_ICONS[] PROGMEM = {
    5, 5,
    0x04, 0x0a, 0x11, 0x00, 0x00, // Left
    0x11, 0x0a, 0x04, 0x00, 0x00, // Right
    0x04, 0x02, 0x01, 0x02, 0x04, // Up
    0x01, 0x02, 0x04, 0x02, 0x01, // Down
    0x0f, 0x09, 0x1f, 0x09, 0x0f, // Open book
    0x10, 0x18, 0x0c, 0x06, 0x03, // Blade
    0x04, 0x0e, 0x1f, 0x0e, 0x04, // Star
    0x1e, 0x15, 0x17, 0x15, 0x1e, // Pack
    0x11, 0x0a, 0x04, 0x0a, 0x11, // Cross
    0x04, 0x08, 0x04, 0x02, 0x01, // Check mark: worn by this member
    0x04, 0x0a, 0x11, 0x0a, 0x04, // Open diamond: worn by another member
    0x18, 0x1f, 0x01, 0x19, 0x1f, // Beamed notes: the song that plays
};

enum MENU_BUTTON : uint8_t { MENU_BUTTON_A, MENU_BUTTON_B };

static constexpr uint8_t MENU_BUTTON_SPRITES[] PROGMEM = {
    7, 7,
    0x3e, 0x7f, 0x43, 0x75, 0x43, 0x7f, 0x3e, // A
    0x3e, 0x7f, 0x41, 0x55, 0x6b, 0x7f, 0x3e, // B
};

static constexpr uint8_t SPEAKER_SPRITES[] PROGMEM = {
    10, 7,
    0x1c, 0x1c, 0x3e, 0x7f, 0x00, 0x22, 0x1c, 0x41, 0x22, 0x1c, // Waves
    0x1c, 0x1c, 0x3e, 0x7f, 0x00, 0x22, 0x14, 0x08, 0x14, 0x22, // Muted
};

void render_pre_title(uint8_t step) {
    constexpr int16_t LOGO_LEFT = (DISPLAY_WIDTH - TITLE_LOGO_WIDTH) / 2;
    constexpr int16_t CREDIT_BASELINE_OFFSET = TITLE_LOGO_HEIGHT + 9;
    constexpr int16_t GROUP_HEIGHT = CREDIT_BASELINE_OFFSET + 1;
    constexpr int16_t LOGO_TOP = (DISPLAY_HEIGHT - GROUP_HEIGHT) / 2;
    // Precompute smoothstep, 3t² − 2t³, for both display coordinates.
    static constexpr auto LOGO_POSITIONS PROGMEM = [] {
        struct Positions {
            uint8_t x[PRE_TITLE_MOVE_STEPS + 1], y[PRE_TITLE_MOVE_STEPS + 1];
        } positions{};
        constexpr uint32_t N = PRE_TITLE_MOVE_STEPS;
        constexpr uint32_t DENOMINATOR = N * N * N;
        for(uint32_t i = 0; i <= N; ++i) {
            uint32_t smooth = i * i * (3 * N - 2 * i);
            positions.x[i] = LOGO_LEFT +
                ((TITLE_LOGO_X - LOGO_LEFT) * smooth + DENOMINATOR / 2) / DENOMINATOR;
            positions.y[i] = LOGO_TOP -
                ((LOGO_TOP - TITLE_LOGO_Y) * smooth + DENOMINATOR / 2) / DENOMINATOR;
        }
        return positions;
    }();

    avm_draw_filled_rect_black(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if(step < PRE_TITLE_MOVE_STEPS) {
        auto credit = F("by brow1067");
        avm_set_text_font(AVM_FONT_BR5D);
        int16_t credit_x = (DISPLAY_WIDTH - avm_text_width(credit)) / 2;
        avm_draw_text(credit_x, LOGO_TOP + CREDIT_BASELINE_OFFSET, credit);

        constexpr int16_t ICON_X = DISPLAY_WIDTH - 13;
        constexpr int16_t ICON_Y = DISPLAY_HEIGHT - 10;
        avm_draw_sprite_overwrite(ICON_X - 10, ICON_Y, MENU_BUTTON_SPRITES, MENU_BUTTON_B);
        avm_draw_sprite_self_masked(ICON_X, ICON_Y, SPEAKER_SPRITES, game.options.disabled);
        draw_fade(step * FADE_STEPS / PRE_TITLE_MOVE_STEPS);
    }
    avm_draw_sprite_plus_mask(LOGO_POSITIONS.x[step], LOGO_POSITIONS.y[step], TITLE_LOGO, 0);
}

static constexpr int16_t MENU_BUTTON_LABEL_OFFSET = 10;
static constexpr int16_t MENU_LEFT_EDGE = 4;
static constexpr int16_t MENU_RIGHT_EDGE = 124;
static constexpr int16_t MENU_FOOTER = 60;

static void draw_menu_rule(int16_t x, int16_t y, int16_t width = DISPLAY_WIDTH) {
    avm_draw_filled_rect_white(x + MENU_LEFT_EDGE, y, width - 2 * MENU_LEFT_EDGE, 1);
}

static void draw_menu_frame(int16_t x, int16_t y = 0, int16_t width = DISPLAY_WIDTH,
                            int16_t height = 64) {
    avm_draw_filled_rect_black(x, y, width, height);
    avm_draw_filled_rect_white(x + 1, y + 1, width - 2, height - 2);
    avm_draw_filled_rect_black(x + 2, y + 2, width - 4, height - 4);
}

static int16_t draw_menu_title(int16_t x, char const PROGMEM* title, uint16_t width, int16_t y = 10) {
    avm_set_text_font(AVM_FONT_PIXELOIDSANSBOLD);
    int16_t end = text_draw_clipped(x, y, title, width);
    avm_set_text_font(AVM_FONT_BR5D);
    return end;
}

static void draw_menu_button(int16_t x, int16_t y, MENU_BUTTON button,
                             char const PROGMEM* action) {
    avm_draw_sprite_overwrite(x, y - 6, MENU_BUTTON_SPRITES, button);
    avm_draw_text(x + MENU_BUTTON_LABEL_OFFSET, y, action);
}

RPG_NOINLINE void render_cutscene_skip() {
    constexpr int16_t X = 2, BASELINE = 61;
    auto label = F("Skip");
    avm_set_text_font(AVM_FONT_BR5D);
    avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    // The final glyph has one column of trailing space. The descender reaches the baseline.
    avm_draw_filled_rect_black(X + MENU_BUTTON_LABEL_OFFSET - 1, BASELINE - 6,
                               avm_text_width(label) + 1, 8);
    draw_menu_button(X, BASELINE, MENU_BUTTON_B, label);
}

static void draw_menu_footer(int16_t x, char const PROGMEM* action,
                             char const PROGMEM* back = F("Back")) {
    draw_menu_rule(x, 52);
    if(action)
        draw_menu_button(x + MENU_LEFT_EDGE, MENU_FOOTER, MENU_BUTTON_A, action);
    if(back)
        draw_menu_button(x + MENU_RIGHT_EDGE - MENU_BUTTON_LABEL_OFFSET - avm_text_width(back),
                         MENU_FOOTER, MENU_BUTTON_B, back);
}

static void begin_menu_row(int16_t x, int16_t y, bool selected, int16_t width) {
    if(selected) {
        // Leave one pixel above BR5D's ascenders and include the baseline for descenders.
        avm_draw_filled_rect_white(x + MENU_LEFT_EDGE, y - 6, width, 7);
        avm_set_text_mode(AVM_TEXT_BLACK_TRANSPARENT);
    }
}

static void draw_menu_scroll(int16_t x, int16_t top, int16_t bottom, bool above, bool below,
                             int16_t width = DISPLAY_WIDTH) {
    if(above)
        avm_draw_sprite_self_masked(x + width - 10, top - 5, MENU_ICONS, MENU_UP);
    if(below)
        avm_draw_sprite_self_masked(x + width - 10, bottom - 3, MENU_ICONS, MENU_DOWN);
}

static void draw_dialog_footer_button(int16_t x, int16_t y, MENU_BUTTON button,
                                      char const PROGMEM* label, uint16_t label_width) {
    avm_draw_filled_rect_black(x - 1, y, MENU_BUTTON_LABEL_OFFSET + label_width + 2, 1);
    draw_menu_button(x, y, button, label);
}

void render_dialog_options(char const PROGMEM* const* rows, uint8_t count, uint8_t selected,
                           uint8_t baseline, bool above, bool below, bool allow_back) {
    constexpr uint8_t ROW_HEIGHT = 7, BAR_WIDTH = 112;
    for(uint8_t row = 0; row < count; ++row) {
        int16_t y = baseline + row * ROW_HEIGHT;
        begin_menu_row(0, y, row == selected, BAR_WIDTH);
        text_draw_clipped(7, y, rows[row], BAR_WIDTH - 6);
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_scroll(0, baseline, baseline + (DIALOG_OPTION_ROWS - 1) * ROW_HEIGHT, above, below);
    int16_t footer = baseline + DIALOG_OPTION_ROWS * ROW_HEIGHT + 1;
    auto pick = F("Pick");
    draw_dialog_footer_button(MENU_LEFT_EDGE, footer, MENU_BUTTON_A, pick, avm_text_width(pick));
    if(allow_back) {
        auto back = F("Back");
        uint16_t width = avm_text_width(back);
        draw_dialog_footer_button(MENU_RIGHT_EDGE - MENU_BUTTON_LABEL_OFFSET - width, footer,
                                  MENU_BUTTON_B, back, width);
    }
}

static constexpr uint8_t ANSWER_GAP = 6;

// Where the "No" button starts. Its label ends at the menu's right edge.
static int16_t answer_no_x() {
    return MENU_RIGHT_EDGE - MENU_BUTTON_LABEL_OFFSET - avm_text_width(F("No"));
}

static int16_t answer_yes_x() {
    return answer_no_x() - ANSWER_GAP - MENU_BUTTON_LABEL_OFFSET - avm_text_width(F("Yes"));
}

uint8_t dialog_answers_left() {
    // The cleared border reaches one column past the button.
    return (uint8_t)(answer_yes_x() - 1);
}

void render_dialog_answers(int16_t baseline) {
    auto yes = F("Yes");
    auto no = F("No");
    draw_dialog_footer_button(answer_yes_x(), baseline, MENU_BUTTON_A, yes, avm_text_width(yes) - 1);
    draw_dialog_footer_button(answer_no_x(), baseline, MENU_BUTTON_B, no, avm_text_width(no) - 1);
}

RPG_NOINLINE static char const PROGMEM* menu_label(PAUSE_ITEM item) {
    static char const PROGMEM* const PROGMEM LABELS[] = {
        F("Resume"), F("Save"), F("Party"), F("Supplies"), F("Journal"), F("Map"),
        F("Jukebox"), F("Audio"), F("Pass"), F("Load"), F("New Game"),
    };
    if(item == PAUSE_PARTY && party_has_unspent_perks(game.party))
        return F("Party !");
    return LABELS[item];
}

uint8_t menu_width(PauseMenuView const& view) {
    avm_set_text_font(AVM_FONT_PIXELOIDSANSBOLD);
    uint16_t width = avm_text_width(F("Paused")) + 8;
    avm_set_text_font(AVM_FONT_BR5D);
    for(uint8_t row = 0; row < view.count; ++row) {
        uint16_t item_width = avm_text_width(menu_label(pause_item(view, row))) + 14;
        if(item_width > width)
            width = item_width;
    }
    return (uint8_t)(width + (view.count > PAUSE_ROWS ? 6 : 0));
}

void render_menu(uint8_t revealed, uint8_t width, PauseMenuView const& view, MENU_EXIT action,
                 BattleScreen const* battle) {
    if(battle)
        render_battle(*battle);
    else
        rpg_render_world();
    uint8_t fade = (uint8_t)((uint16_t)revealed * (FADE_STEPS / 2) / width);
    if(menu_opens_screen(action))
        fade = FADE_STEPS / 2;
    else if(menu_play_exit(action) != PLAY_CONTINUE)
        fade = FADE_STEPS - fade;
    draw_fade(fade);
    if(!revealed)
        return;

    int16_t x = (int16_t)revealed - width;
    // Keep one black row beneath the last highlight before the bottom border.
    draw_menu_frame(x, 0, width, 65);
    draw_menu_title(x + 4, F("Paused"), width - 8);
    draw_menu_rule(x, PAUSE_DIVIDER, width);

    uint8_t y = PAUSE_FIRST_BASELINE;
    uint8_t end = view.first + PAUSE_ROWS;
    uint8_t gutter = view.count > PAUSE_ROWS ? 8 : 0;
    for(uint8_t row = view.first; row < end && row < view.count; ++row) {
        begin_menu_row(x, y, row == view.selected, width - 8 - gutter);
        avm_draw_text(x + 7, y, menu_label(pause_item(view, row)));
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
        y += PAUSE_ROW_STEP;
    }
    constexpr int16_t LAST_BASELINE = PAUSE_FIRST_BASELINE + (PAUSE_ROWS - 1) * PAUSE_ROW_STEP;
    draw_menu_scroll(x, PAUSE_FIRST_BASELINE, LAST_BASELINE, view.first, end < view.count, width);
}

void render_confirmation(char const PROGMEM* title, bool can_cancel) {
    char const PROGMEM* accept = can_cancel ? F("Accept") : F("Close");
    char const PROGMEM* cancel = F("Cancel");
    int16_t accept_width = MENU_BUTTON_LABEL_OFFSET + avm_text_width(accept);
    int16_t cancel_width = MENU_BUTTON_LABEL_OFFSET + avm_text_width(cancel);
    int16_t width = 12 + accept_width + (can_cancel ? 8 + cancel_width : 0);
    avm_set_text_font(AVM_FONT_PIXELOIDSANSBOLD);
    int16_t title_width = avm_text_width(title) + 12;
    if(title_width > width)
        width = title_width;
    int16_t x = (DISPLAY_WIDTH - width) / 2;
    constexpr uint8_t Y = 18, HEIGHT = 28;
    draw_menu_frame(x, Y, width, HEIGHT);
    draw_menu_title(x + 6, title, width - 12, Y + 10);
    draw_menu_rule(x, Y + 13, width);
    draw_menu_button(can_cancel ? x + 6 : (DISPLAY_WIDTH - accept_width) / 2,
                     Y + 23, MENU_BUTTON_A, accept);
    if(can_cancel)
        draw_menu_button(x + width - 6 - cancel_width, Y + 23, MENU_BUTTON_B, cancel);
}

void render_formation_banner(int16_t x, bool at_bottom, char const PROGMEM* action, bool selected) {
    char const PROGMEM* title = F("Formation");
    char const PROGMEM* start = F("Start Battle");
    int16_t width = MENU_BUTTON_LABEL_OFFSET + avm_text_width(start) + 12;
    avm_set_text_font(AVM_FONT_PIXELOIDSANSBOLD);
    int16_t title_width = avm_text_width(title) + 12;
    if(title_width > width)
        width = title_width;
    constexpr int16_t HEIGHT = 32;
    int16_t y = at_bottom ? DISPLAY_HEIGHT - HEIGHT : 0;
    draw_menu_frame(x, y, width, HEIGHT);
    draw_menu_title(x + 6, title, width - 12, y + 10);
    draw_menu_rule(x, y + 12, width);
    if(action)
        draw_menu_button(x + 6, y + 20, MENU_BUTTON_A, action);
    draw_menu_button(x + 6, y + 28, MENU_BUTTON_B, selected ? F("Cancel") : start);
}

void render_audio(uint8_t revealed, OPTION_ITEM selection, bool closing,
                  BattleScreen const* battle) {
    if(battle)
        render_battle(*battle);
    else
        rpg_render_world();
    draw_fade(closing ? (uint8_t)((uint16_t)revealed * (FADE_STEPS / 2) / AUDIO_WIDTH)
                      : FADE_STEPS / 2);
    if(!revealed)
        return;

    int16_t x = DISPLAY_WIDTH - revealed;
    draw_menu_frame(x, 0, AUDIO_WIDTH);
    draw_menu_title(x + 4, F("Audio"), AUDIO_WIDTH - 8);
    draw_menu_rule(x, 13, AUDIO_WIDTH);
    draw_menu_rule(x, 52, AUDIO_WIDTH);
    if(selection == OPTION_ENABLE)
        draw_menu_button(x + 4, MENU_FOOTER, MENU_BUTTON_A, F("Toggle"));
    draw_menu_button(x + 53, MENU_FOOTER, MENU_BUTTON_B, F("Back"));

    constexpr uint8_t FIRST_BASELINE = 23;
    constexpr uint8_t ROW_STEP = 11;
    begin_menu_row(x, FIRST_BASELINE, selection == OPTION_ENABLE, AUDIO_WIDTH - 8);
    avm_draw_text(x + 7, FIRST_BASELINE, F("Enable"));
    avm_draw_text(x + 40, FIRST_BASELINE, game.options.disabled ? F("Off") : F("On"));
    avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);

    static char const PROGMEM* const PROGMEM LABELS[] = {F("Music"), F("SFX")};
    for(uint8_t item = OPTION_MUSIC; item <= OPTION_SFX; ++item) {
        uint8_t y = FIRST_BASELINE + item * ROW_STEP;
        uint8_t level = option_level((OPTION_ITEM)item);
        bool selected = item == selection;
        begin_menu_row(x, y, selected, AUDIO_WIDTH - 8);
        avm_draw_text(x + 7, y, LABELS[item - OPTION_MUSIC]);
        if(selected) {
            if(level)
                avm_draw_sprite_erase(x + 34, y - 5, MENU_ICONS, MENU_LEFT);
            if(level < OPTION_VOLUME_MAX)
                avm_draw_sprite_erase(x + 80, y - 5, MENU_ICONS, MENU_RIGHT);
        }
        constexpr uint8_t TRACK_LEFT = 40, TRACK_WIDTH = 38;
        int16_t knob = x + TRACK_LEFT + level * (TRACK_WIDTH - 3) / OPTION_VOLUME_MAX;
        if(selected) {
            avm_draw_filled_rect_black(x + TRACK_LEFT, y - 3, TRACK_WIDTH, 1);
            avm_draw_filled_rect_black(knob, y - 5, 3, 5);
        } else {
            avm_draw_filled_rect_white(x + TRACK_LEFT, y - 3, TRACK_WIDTH, 1);
            avm_draw_filled_rect_white(knob, y - 5, 3, 5);
        }
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
}

static void render_jukebox_panel(int16_t x, JukeboxView const& view) {
    draw_menu_frame(x);
    draw_menu_title(x + 4, F("Jukebox"), 60);
    draw_menu_rule(x, 13);
    // Silence would look like a fault, so the title row says why no song is heard.
    bool off = game.options.disabled;
    if(off || !game.options.music) {
        auto reason = off ? F("Sound off") : F("Music volume 0");
        avm_draw_text(x + MENU_RIGHT_EDGE - avm_text_width(reason), 10, reason);
    }

    MUSIC_TRACK playing = off ? MUSIC_COUNT : music_current();
    for(uint8_t row = 0; row < JUKEBOX_ROWS && view.first + row < MUSIC_COUNT; ++row) {
        auto song = (MUSIC_TRACK)(view.first + row);
        int16_t y = JUKEBOX_FIRST_BASELINE + row * JUKEBOX_ROW_STEP;
        bool selected = song == view.selected;
        begin_menu_row(x, y, selected, 112);
        if(song == playing) {
            if(selected)
                avm_draw_sprite_erase(x + 7, y - 5, MENU_ICONS, MENU_NOTE);
            else
                avm_draw_sprite_self_masked(x + 7, y - 5, MENU_ICONS, MENU_NOTE);
        }
        avm_draw_text(x + 15, y, music_title(song));
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_scroll(x, JUKEBOX_FIRST_BASELINE,
                     JUKEBOX_FIRST_BASELINE + (JUKEBOX_ROWS - 1) * JUKEBOX_ROW_STEP, view.first > 0,
                     view.first + JUKEBOX_ROWS < MUSIC_COUNT);
    draw_menu_footer(x, off ? F("Sound on") : playing == view.selected ? F("Stop") : F("Play"));
}

void render_jukebox(uint8_t revealed, bool closing, JukeboxView const& view) {
    if(revealed < JUKEBOX_WIDTH) {
        rpg_render_world();
        draw_fade(closing ? (uint8_t)((uint16_t)revealed * (FADE_STEPS / 2) / JUKEBOX_WIDTH)
                          : FADE_STEPS / 2);
    }
    if(revealed)
        render_jukebox_panel(DISPLAY_WIDTH - revealed, view);
}

// Measures text[from, to) four characters at a time, as the dialog measures words. Each chunk is
// a short NUL-terminated scratch string on the stack, and the text itself stays in program memory.
// Advances are additive, so the width of a range is the sum of its chunks.
__attribute__((noinline)) static uint16_t text_range_width(char const PROGMEM* text, uint16_t from,
                                                           uint16_t to) {
    char chunk[5];
    uint16_t width = 0;
    while(from < to) {
        uint8_t count = (uint8_t)(to - from < 4 ? to - from : 4);
        memcpy_P(chunk, text + from, count);
        from += count;
        chunk[count] = 0;
        width += avm_text_width(chunk);
    }
    return width;
}

// Draws text[from, to) in chunks from the pen at (x, y), and returns the pen's x after the last
// one.
__attribute__((noinline)) static int16_t
text_draw_range(int16_t x, int16_t y, char const PROGMEM* text, uint16_t from, uint16_t to) {
    char chunk[25];
    while(from < to) {
        uint8_t count = (uint8_t)(to - from < 24 ? to - from : 24);
        memcpy_P(chunk, text + from, count);
        from += count;
        chunk[count] = 0;
        x = avm_draw_text(x, y, chunk).x;
    }
    return x;
}

// The wrap's width callback for any text. It holds no state, so no program-memory pointer is
// captured or passed by value. A captured flash pointer was truncated to 16 bits when the closure
// was coerced.
struct TextRangeWidth {
    uint16_t operator()(char const PROGMEM* text, uint16_t from, uint16_t to) const {
        return text_range_width(text, from, to);
    }
};

// Draws as much of text as fits in `width` pixels, and returns the pen's x after it.
__attribute__((noinline)) static int16_t
text_draw_clipped(int16_t x, int16_t y, char const PROGMEM* text, uint16_t width) {
    if(avm_text_width(text) <= width)
        return avm_draw_text(x, y, text).x;
    uint8_t fit = 0;
    while(fit < UINT8_MAX && text[fit] && text_range_width(text, 0, (uint8_t)(fit + 1)) <= width)
        ++fit;
    return text_draw_range(x, y, text, 0, fit);
}

void journal_open(JournalView& view, QUEST_ID id) {
    view.open = id;
    view.scroll = 0;
    view.line_count =
        journal_wrap(quest_summary(id), TextRangeWidth{}, view.starts, JOURNAL_SUMMARY_LINES);
}

static char const PROGMEM* journal_status_label(QUEST_STATUS status, bool compact = false) {
    switch(status) {
        case QUEST_ACTIVE:
            return F("Active");
        case QUEST_COMPLETED:
            return compact ? F("Done") : F("Completed");
        case QUEST_FAILED:
            return F("Failed");
        default:
            return F("");
    }
}

static void render_journal_list(int16_t x, JournalView const& view) {
    avm_draw_sprite_self_masked(x + 5, 4, MENU_ICONS, MENU_BOOK);
    draw_menu_title(x + 14, F("Journal"), 100);
    draw_menu_rule(x, 12);

    uint8_t count = view.quests.count;
    draw_menu_footer(x, count ? F("Open") : nullptr);
    if(!count) {
        char const PROGMEM* empty = F("No quests yet");
        avm_draw_text(x + (JOURNAL_WIDTH - avm_text_width(empty)) / 2, 34, empty);
        return;
    }

    uint8_t first = view.first;
    QUEST_ID tracked = quest_selected();
    for(uint8_t row = 0; row < JOURNAL_ROWS && first + row < count; ++row) {
        uint8_t index = first + row;
        QUEST_ID id = view.visible[row];
        int16_t y = 20 + row * 9;
        char const PROGMEM* state =
            tracked == id ? F("Tracked") : journal_status_label(view.quests.status(id), true);
        int16_t state_x = 113 - avm_text_width(state);
        begin_menu_row(x, y, index == view.selection, 112);
        text_draw_clipped(x + 7, y, quest_title(id), state_x - 10);
        avm_draw_text(x + state_x, y, state);
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_scroll(x, 20, 47, first, first + JOURNAL_ROWS < count);
}

static void render_journal_detail(int16_t x, JournalView const& view) {
    constexpr int16_t WIDTH = MENU_RIGHT_EDGE - MENU_LEFT_EDGE;
    constexpr int16_t SUBTITLE = 18;
    int16_t left = x + MENU_LEFT_EDGE;
    QUEST_ID id = view.open;
    char const PROGMEM* title = quest_title(id);
    avm_set_text_font(AVM_FONT_PIXELOIDSANSBOLD);
    if(avm_text_width(title) > WIDTH && title[0] == 'T' && title[1] == 'h' &&
       title[2] == 'e' && title[3] == ' ')
        title += 4;
    // A title too wide for the title font is set whole in the row font instead of being clipped.
    if(avm_text_width(title) <= WIDTH) {
        draw_menu_title(left, title, WIDTH);
    } else {
        avm_set_text_font(AVM_FONT_BR5D);
        avm_draw_text(left, 10, title);
    }

    if(auto objective = quest_objective(id)) {
        int16_t end = avm_draw_text(left, SUBTITLE, F("Goal: ")).x;
        text_draw_clipped(end, SUBTITLE, objective, left + WIDTH - end);
    }
    draw_menu_rule(x, 21);

    char const PROGMEM* summary = quest_summary(id);
    for(uint8_t row = 0; row < JOURNAL_DETAIL_LINES && view.scroll + row < view.line_count; ++row) {
        uint8_t line = view.scroll + row;
        uint16_t from = view.starts[line], to = view.starts[line + 1];
        while(to > from && summary[to - 1] == ' ')
            --to;
        text_draw_range(x + 4, 28 + 7 * row, summary, from, to);
    }
    draw_menu_scroll(x, 28, 49, view.scroll,
                     view.scroll + JOURNAL_DETAIL_LINES < view.line_count);

    bool tracked = quest_selected() == id;
    QUEST_STATUS state = view.quests.status(id);
    char const PROGMEM* action = nullptr;
    if(state == QUEST_ACTIVE)
        action = tracked ? F("Untrack") : F("Track");
    draw_menu_footer(x, action);
    char const PROGMEM* status = tracked ? F("Tracked") : journal_status_label(state);
    avm_draw_text(left + (WIDTH - avm_text_width(status)) / 2, MENU_FOOTER, status);
}

// The panel's frame and contents, with its left edge at x.
static void render_journal_panel(int16_t x, JournalView const& view) {
    draw_menu_frame(x);
    if(view.open == QUEST_NONE)
        render_journal_list(x, view);
    else
        render_journal_detail(x, view);
}

void render_journal(uint8_t revealed, bool closing, JournalView const& view) {
    // A fully revealed panel covers every pixel, so nothing under it is drawn.
    if(revealed == JOURNAL_WIDTH && !closing) {
        render_journal_panel(0, view);
        return;
    }
    rpg_render_world();
    draw_fade(closing ? (uint8_t)((uint16_t)revealed * (FADE_STEPS / 2) / JOURNAL_WIDTH)
                      : FADE_STEPS / 2);
    if(!revealed)
        return;
    render_journal_panel(DISPLAY_WIDTH - revealed, view);
}

// Draws a label, then its value one space after it.
static void draw_label_value(int16_t x, int16_t baseline, char const PROGMEM* label,
                             char const PROGMEM* value) {
    int16_t end = avm_draw_text(x, baseline, label).x;
    avm_draw_text((int16_t)(end + avm_text_width(F(" "))), baseline, value);
}

static constexpr int16_t PARTY_ROW_SUBTITLE = 18;
static constexpr int16_t PARTY_ROW_BODY = 29;
static constexpr int16_t PARTY_ROW_STEP = 7;
static constexpr int16_t PARTY_MARGIN = MENU_LEFT_EDGE;
static constexpr int16_t PARTY_EDGE = MENU_RIGHT_EDGE;

static void render_party_divider(int16_t x) {
    draw_menu_rule(x, 21);
}

void render_battle_result(bool victory, uint8_t gold_gained) {
    constexpr int16_t X = 24, WIDTH = 80;
    int16_t y = victory ? 10 : 14;
    draw_menu_frame(X, y, WIDTH, victory ? 45 : 36);
    draw_menu_title(X + 6, victory ? F("VICTORY") : F("DEFEAT"), WIDTH - 12, y + 10);
    draw_menu_rule(X, y + 13, WIDTH);
    if(victory) {
        avm_draw_textf(X + 6, y + 23, F("+%u Gold"), gold_gained);
        avm_draw_textf(X + 6, y + 31, F("+%u XP to party"), PARTY_VICTORY_EXPERIENCE);
    } else {
        avm_draw_text(X + 6, y + 23, F("Game Over"));
    }
    draw_menu_button(X + 6, y + (victory ? 40 : 31), MENU_BUTTON_A, F("Continue"));
}

void render_duel_result(bool won, bool bout) {
    constexpr int16_t X = 24, Y = 14, WIDTH = 80;
    draw_menu_frame(X, Y, WIDTH, 36);
    if(bout)
        draw_menu_title(X + 6, won ? F("BOUT WON") : F("BOUT LOST"), WIDTH - 12, Y + 10);
    else
        draw_menu_title(X + 6, won ? F("DUEL WON") : F("DUEL LOST"), WIDTH - 12, Y + 10);
    draw_menu_rule(X, Y + 13, WIDTH);
    if(bout)
        avm_draw_text(X + 6, Y + 23, F("Nothing was lost"));
    else
        avm_draw_text(X + 6, Y + 23, F("Health restored"));
    draw_menu_button(X + 6, Y + 31, MENU_BUTTON_A, F("Continue"));
}

void render_quest_notice(QuestNotice const& notice) {
    constexpr int16_t WIDTH = 104, X = (DISPLAY_WIDTH - WIDTH) / 2, MARGIN = 6, ROW_HEIGHT = 8;
    constexpr uint8_t MAX_LINES = 3;
    uint8_t starts[MAX_LINES + 1];
    bool started = notice.started;
    avm_set_text_font(AVM_FONT_BR5D);
    uint8_t lines = notice.objective ? text_wrap(notice.objective, WIDTH - 2 * MARGIN,
                                                 TextRangeWidth{}, starts, MAX_LINES)
                                     : (uint8_t)((notice.experience != 0) + (notice.gold != 0));
    int16_t height = 40 + ROW_HEIGHT * lines;
    int16_t y = (64 - height) / 2;
    draw_menu_frame(X, y, WIDTH, height);
    draw_menu_title(X + MARGIN, started ? F("Quest Start") : F("Quest Complete"),
                    WIDTH - 2 * MARGIN, y + 10);
    // The quest's name, in the row font that the title leaves selected.
    text_draw_clipped(X + MARGIN, y + 19, quest_title(notice.quest), WIDTH - 2 * MARGIN);
    draw_menu_rule(X, y + 22, WIDTH);

    int16_t baseline = y + 30;
    if(started) {
        for(uint8_t row = 0; row < lines; ++row) {
            uint8_t from = starts[row], to = starts[row + 1];
            while(to > from && notice.objective[to - 1] == ' ')
                --to;
            text_draw_range(X + MARGIN, baseline, notice.objective, from, to);
            baseline += ROW_HEIGHT;
        }
    } else {
        if(notice.experience) {
            avm_draw_textf(X + MARGIN, baseline, F("+%u XP to party"), notice.experience);
            baseline += ROW_HEIGHT;
        }
        if(notice.gold)
            avm_draw_textf(X + MARGIN, baseline, F("+%u Gold"), notice.gold);
    }

    draw_menu_rule(X, y + height - 13, WIDTH);
    draw_menu_button(X + MARGIN, y + height - 5, MENU_BUTTON_A,
                     started ? F("Track") : F("Continue"));
    if(started) {
        auto close = F("Close");
        int16_t right = X + WIDTH - MARGIN - MENU_BUTTON_LABEL_OFFSET - avm_text_width(close);
        draw_menu_button(right, y + height - 5, MENU_BUTTON_B, close);
    }
}

void render_battle_offer(uint8_t attack, uint8_t attack_rows, bool swap, uint8_t choice,
                         bool at_bottom) {
    uint8_t const rows = (uint8_t)(attack_rows + swap);
    uint16_t widest = avm_text_width(F("Swap"));
    if(attack_rows) {
        uint16_t attack_width = avm_text_width(F("Attack"));
        if(attack_width > widest)
            widest = attack_width;
    }
    if(attack_rows >= 2) {
        uint16_t special_width = avm_text_width(BATTLE_SPECIAL_NAMES[attack]);
        if(special_width > widest)
            widest = special_width;
    }
    if(attack_rows == 3) {
        uint16_t signature_width = avm_text_width(BATTLE_SIGNATURE_NAMES[attack]);
        if(signature_width > widest)
            widest = signature_width;
    }
    uint16_t cost_width = avm_text_width(F("9 AP"));
    int16_t width = 18 + widest + cost_width;
    // Leave one interior pixel between each outer row and the frame.
    int16_t height = 6 + rows * 7;
    int16_t x = (DISPLAY_WIDTH - width) / 2;
    int16_t y = at_bottom ? 64 - height - 2 : 2;
    draw_menu_frame(x, y, width, height);
    for(uint8_t row = 0; row < rows; ++row) {
        int16_t baseline = y + 9 + row * 7;
        begin_menu_row(x, baseline, row == choice, width - 8);
        avm_draw_text(x + 7, baseline,
                      row == attack_rows ? F("Swap")
                      : row == 0         ? F("Attack")
                                         : party_special_name(attack, (uint8_t)(row - 1)));
        if(row && row < attack_rows)
            avm_draw_textf(x + width - 6 - cost_width, baseline, F("%u AP"),
                           row == 1 ? SPECIAL_INFO[attack].ap : BATTLE_SIGNATURE_AP);
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
}

void render_map_popup(uint8_t rows, uint8_t choice, bool at_bottom) {
    bool const marked = rows == 3;
    int16_t const width =
        (int16_t)avm_text_width(marked ? F("Delete marker") : F("Place marker")) + 14;
    int16_t const height = 6 + rows * 7;
    int16_t const x = (DISPLAY_WIDTH - width) / 2;
    int16_t const y = at_bottom ? 64 - height - 2 : 2;
    draw_menu_frame(x, y, width, height);
    for(uint8_t row = 0; row < rows; ++row) {
        int16_t const baseline = y + 9 + row * 7;
        begin_menu_row(x, baseline, row == choice, width - 8);
        avm_draw_text(x + 7, baseline,
                      row == rows - 1 ? F("Cancel")
                      : !marked       ? F("Place marker")
                      : row           ? F("Delete marker")
                                      : F("Move marker"));
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
}

void render_level_up_notice(char const PROGMEM* title, LevelUpNotice notice) {
    draw_menu_frame(3, 2, 122, 60);
    draw_menu_title(8, title, 112, 13);
    draw_menu_rule(3, 16, 122);
    uint8_t y = 24;
    for(uint8_t i = 0; i < game.party.count; ++i) {
        if(!(notice.members & (1 << i)))
            continue;
        PartyMember const& member = game.party.members[i];
        text_draw_clipped(8, y, party_member_name(member), 78);
        avm_draw_textf(90, y, F("Lv %u"), member.level);
        y += 7;
    }
    if(notice.perk_earned)
        avm_draw_text(8, 57, F("Perk available!"));
    draw_menu_rule(3, 49, 122);
    draw_menu_button(79, 57, MENU_BUTTON_A, F("Continue"));
}

static void render_party_header(int16_t x, PartyUi const& ui) {
    PartyMember const& member = game.party.members[ui.member];
    uint8_t count = game.party.count;
    bool pending_perk = party_unspent_perks(member);
    int16_t end = draw_menu_title(x + PARTY_MARGIN, party_member_name(member), pending_perk ? 76 : 84);
    if(pending_perk)
        avm_draw_sprite_self_masked(end + 2, 4, MENU_ICONS, MENU_STAR);

    if(count > 1) {
        avm_draw_sprite_self_masked(x + 95, 4, MENU_ICONS, MENU_LEFT);
        avm_draw_textf(x + 102, 9, F("%u/%u"), ui.member + 1, count);
        avm_draw_sprite_self_masked(x + 120, 4, MENU_ICONS, MENU_RIGHT);
    }
}

// Draws the visible lines of a detail page's description from its scroll position. A mark at the
// right shows that more text lies above or below.
static void render_party_text(int16_t x, PartyUi const& ui) {
    char const PROGMEM* text = party_ui_text(ui, game.party);
    if(!text)
        return;
    for(uint8_t row = 0; row < PARTY_TEXT_ROWS && ui.scroll + row < ui.line_count; ++row) {
        uint8_t line = ui.scroll + row;
        uint8_t from = ui.starts[line], to = ui.starts[line + 1];
        // Each line stops at its last word, so the spaces that join it to the next line are not
        // drawn.
        while(to > from && text[to - 1] == ' ')
            --to;
        text_draw_range((int16_t)(x + PARTY_MARGIN),
                        (int16_t)(PARTY_ROW_BODY + PARTY_ROW_STEP * row), text, from, to);
    }
    draw_menu_scroll(x, PARTY_ROW_BODY, PARTY_ROW_BODY + PARTY_ROW_STEP * 3, ui.scroll,
                     ui.scroll + PARTY_TEXT_ROWS < ui.line_count);
}

static void render_party_overview(int16_t x, PartyUi const& ui) {
    PartyMember const& member = game.party.members[ui.member];
    int16_t left = x + PARTY_MARGIN;
    render_party_header(x, ui);
    draw_menu_rule(x, 12);

    // Level, HP, AP and experience share one line, in columns that fit their widest values.
    avm_draw_textf(left, 20, F("Lv %u"), member.level);
    avm_draw_filled_rect_white(x + 24, 14, 1, 7);
    avm_draw_textf(x + 27, 20, F("HP %u/%u"), member.hp, party_max_hp(member));
    avm_draw_filled_rect_white(x + 59, 14, 1, 7);
    avm_draw_textf(x + 62, 20, F("AP %u/%u"), member.ap, party_max_ap(member));
    avm_draw_filled_rect_white(x + 86, 14, 1, 7);
    if(member.level == PARTY_MAX_LEVEL)
        avm_draw_text(x + 89, 20, F("XP max"));
    else
        avm_draw_textf(x + 89, 20, F("XP %u/%u"), member.experience,
                       party_experience_needed(member.level));

    draw_label_value(left, 28, F("Move:"), party_movement_name(member.movement_class));
    draw_label_value(x + 64, 28, F("Attack:"), party_attack_name(member.attack_class));
    draw_menu_rule(x, 30);

    static constexpr char const PROGMEM* CATEGORIES[CATEGORY_COUNT] PROGMEM = {
        F("Special Attacks"),
        F("Perks"),
        F("Equipment"),
        F("Dismiss"),
    };
    uint8_t const categories = party_ui_entries(ui, game.party);
    for(uint8_t category = 0; category < categories; ++category) {
        int16_t y = 38 + 7 * category;
        bool selected = category == ui.selection[PARTY_PAGE_OVERVIEW];
        MENU_ICON icon = static_cast<MENU_ICON>(MENU_BLADE + category);
        begin_menu_row(x, y, selected, PARTY_EDGE - PARTY_MARGIN);
        avm_draw_text(x + 15, y, CATEGORIES[category]);
        if(category == CATEGORY_SPECIALS)
            avm_draw_textf(x + 108, y, F("%u"), party_special_count(member));
        if(category == CATEGORY_PERKS && party_unspent_perks(member))
            avm_draw_textf(x + 108, y, F("%u"), party_unspent_perks(member));
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
        if(selected) {
            avm_draw_sprite_erase(x + 7, y - 5, MENU_ICONS, icon);
            avm_draw_sprite_erase(x + 118, y - 5, MENU_ICONS, MENU_RIGHT);
        } else {
            avm_draw_sprite_self_masked(x + 7, y - 5, MENU_ICONS, icon);
            avm_draw_sprite_self_masked(x + 118, y - 5, MENU_ICONS, MENU_RIGHT);
        }
    }
}

static void render_party_specials(int16_t x, PartyUi const& ui) {
    PartyMember const& member = game.party.members[ui.member];
    int16_t left = x + PARTY_MARGIN;
    render_party_header(x, ui);
    draw_label_value(left, PARTY_ROW_SUBTITLE, F("SPECIALS -"),
                     party_attack_name(member.attack_class));
    render_party_divider(x);

    uint8_t count = party_special_count(member);
    if(!count)
        avm_draw_textf(left, PARTY_ROW_BODY, F("First special at Lv %u"), BATTLE_STARTER_LEVEL);
    uint8_t selected = ui.selection[PARTY_PAGE_SPECIALS];
    for(uint8_t row = 0; row < count; ++row) {
        int16_t y = (int16_t)(PARTY_ROW_BODY + PARTY_ROW_STEP * row);
        begin_menu_row(x, y, row == selected, PARTY_EDGE - PARTY_MARGIN);
        avm_draw_text((int16_t)(left + 3), y, party_special_name(member.attack_class, row));
        avm_draw_textf((int16_t)(x + PARTY_EDGE - 24), y, F("%u AP"),
                       row == 0 ? SPECIAL_INFO[member.attack_class].ap : BATTLE_SIGNATURE_AP);
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_footer(x, count ? F("Inspect") : nullptr);
}

static void render_party_special_details(int16_t x, PartyUi const& ui) {
    PartyMember const& member = game.party.members[ui.member];
    uint8_t attack = member.attack_class;
    AttackInfo const& normal = ATTACK_INFO[attack];
    int16_t left = x + PARTY_MARGIN;
    draw_menu_title(left, party_special_name(attack, ui.entry), 94);
    avm_draw_textf((int16_t)(x + PARTY_EDGE - 24), 9, F("%u AP"),
                   ui.entry == 0 ? SPECIAL_INFO[attack].ap : BATTLE_SIGNATURE_AP);
    avm_draw_text(left, PARTY_ROW_SUBTITLE, party_attack_name(attack));
    uint8_t rank = party_attack_perk_rank(member);
    if(ui.entry && attack == ATTACK_REACH)
        avm_draw_text((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Range 2"));
    else if(attack == THROUGHSHOT_CLASS && rank >= THROUGHSHOT_RANK)
        avm_draw_text((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Range 2+"));
    else if(attack == BLOOD_HUNT_CLASS && rank >= BLOOD_HUNT_RANK)
        avm_draw_text((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Range 1-2"));
    else if(attack == BLIND_SIDE_CLASS && rank >= BLIND_SIDE_RANK)
        avm_draw_text((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Blind Side"));
    else if(attack == CROSSCUT_CLASS && rank >= CROSSCUT_RANK)
        avm_draw_text((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Diagonal 1-2"));
    else if(normal.geometry == BATTLE_ATTACK_DIAGONAL)
        avm_draw_text((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Diagonal 1"));
    else if(normal.attack_min == normal.attack_max)
        avm_draw_textf((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Range %u"), normal.attack_min);
    else
        avm_draw_textf((int16_t)(x + 64), PARTY_ROW_SUBTITLE, F("Range %u-%u"), normal.attack_min,
                       normal.attack_max);
    render_party_divider(x);
    render_party_text(x, ui);
    draw_menu_footer(x, nullptr);
}

static void render_party_perk_index(int16_t x, PartyUi const& ui) {
    PartyMember const& member = game.party.members[ui.member];
    int16_t left = x + PARTY_MARGIN;
    render_party_header(x, ui);
    avm_draw_text(left, PARTY_ROW_SUBTITLE, F("PERKS"));
    render_party_divider(x);

    uint8_t selected = ui.selection[PARTY_PAGE_PERKS];
    int16_t right = x + PARTY_EDGE - 20;
    for(uint8_t row = 0; row < PERK_ROW_COUNT; ++row) {
        int16_t y = (int16_t)(PARTY_ROW_BODY + PARTY_ROW_STEP * row);
        int16_t label_x = (int16_t)(left + 3);
        begin_menu_row(x, y, row == selected, PARTY_EDGE - PARTY_MARGIN);
        if(row == PERK_ROW_MOVEMENT) {
            draw_label_value(label_x, y, F("Movement:"), party_movement_name(member.movement_class));
            avm_draw_textf(right, y, F("%u/%u"), party_movement_perk_rank(member),
                           PERK_TRACK_RANKS);
        } else {
            draw_label_value(label_x, y, F("Attack:"), party_attack_name(member.attack_class));
            avm_draw_textf(right, y, F("%u/%u"), party_attack_perk_rank(member), PERK_TRACK_RANKS);
        }
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_footer(x, F("Open"));
}

static void render_party_perk_list(int16_t x, PartyUi const& ui) {
    int16_t left = x + PARTY_MARGIN;
    uint8_t kind = ui.selection[PARTY_PAGE_PERKS];
    uint8_t count = party_ui_entries(ui, game.party);
    uint8_t selected = ui.selection[PARTY_PAGE_PERK_LIST];
    uint8_t first = selected >= PARTY_TEXT_ROWS ? (uint8_t)(selected - (PARTY_TEXT_ROWS - 1)) : 0;

    draw_menu_title(left, kind == PERK_ROW_MOVEMENT ? F("Movement Perks") : F("Attack Perks"), 120);
    uint8_t track = party_perk_track(party_ui_row_perk(ui, game.party, 0));
    avm_draw_text(left, PARTY_ROW_SUBTITLE, party_track_name(track));
    if(ui.perk_learned)
        avm_draw_text(x + PARTY_EDGE - 44, PARTY_ROW_SUBTITLE, F("Learned!"));
    render_party_divider(x);

    PartyMember const& member = game.party.members[ui.member];
    PERK_TRACK_KIND track_kind = kind == PERK_ROW_MOVEMENT ? PERK_MOVEMENT : PERK_ATTACK;
    for(uint8_t k = 0; k < PARTY_TEXT_ROWS && first + k < count; ++k) {
        uint8_t index = (uint8_t)(first + k);
        uint8_t code = party_ui_row_perk(ui, game.party, index);
        int16_t y = (int16_t)(PARTY_ROW_BODY + PARTY_ROW_STEP * k);
        begin_menu_row(x, y, index == selected, 112);
        avm_draw_textf((int16_t)(left + 3), y, F("%u."), index + 1);
        avm_draw_text((int16_t)(left + 15), y, party_perk_name(code));
        PARTY_PERK_STATUS status = party_perk_status(member, track_kind, index + 1);
        if(status != PERK_STATUS_FUTURE) {
            char const PROGMEM* label = status == PERK_STATUS_EARNED ? F("Earned") :
                                        status == PERK_STATUS_LEARNABLE ? F("Ready") : F("Locked");
            avm_draw_text(x + PARTY_EDGE - 8 - avm_text_width(label), y, label);
        }
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_scroll(x, PARTY_ROW_BODY, PARTY_ROW_BODY + PARTY_ROW_STEP * 3, first,
                     first + PARTY_TEXT_ROWS < count);
    draw_menu_footer(x, F("Open"));
}

static void render_party_perk_details(int16_t x, PartyUi const& ui) {
    int16_t left = x + PARTY_MARGIN;
    uint8_t track = party_perk_track(ui.entry);
    draw_menu_title(left, party_perk_name(ui.entry), 120);
    draw_label_value(left, PARTY_ROW_SUBTITLE,
                     track < MOVEMENT_CLASS_COUNT ? F("Movement:") : F("Attack:"),
                     party_track_name(track));
    render_party_divider(x);
    render_party_text(x, ui);

    draw_menu_footer(x, party_ui_can_learn(ui, game.party) ? F("Learn") : nullptr);
}

static void render_party_perk_confirm(int16_t x, PartyUi const& ui) {
    int16_t left = x + PARTY_MARGIN;
    draw_menu_title(left, F("Learn Perk?"), 120);
    avm_draw_text(left, PARTY_ROW_SUBTITLE, party_perk_name(ui.entry));
    render_party_divider(x);
    avm_draw_text(left, PARTY_ROW_BODY, F("Spend 1 choice."));
    avm_draw_text(left, PARTY_ROW_BODY + PARTY_ROW_STEP, F("This is permanent."));
    draw_menu_footer(x, F("Learn"), F("Cancel"));
}

static void render_party_equipment(int16_t x, PartyUi const& ui) {
    PartyMember const& member = game.party.members[ui.member];
    int16_t left = x + PARTY_MARGIN;
    render_party_header(x, ui);
    avm_draw_text(left, PARTY_ROW_SUBTITLE, F("EQUIPMENT"));
    render_party_divider(x);

    uint8_t selected = ui.selection[PARTY_PAGE_EQUIPMENT];
    for(uint8_t slot = 0; slot < SLOT_COUNT; ++slot) {
        int16_t y = (int16_t)(PARTY_ROW_BODY + PARTY_ROW_STEP * slot);
        begin_menu_row(x, y, slot == selected, PARTY_EDGE - PARTY_MARGIN);
        avm_draw_text(left + 3, y, party_slot_name(slot));
        char const PROGMEM* equipped = party_equipped(member, slot);
        text_draw_clipped(x + 46, y, equipped, PARTY_EDGE - 46);
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    // The fourth line gives the effect of the highlighted slot's item.
    auto item = equipment_item(equipment_get(member, (EQUIPMENT_SLOT)selected));
    if(item)
        avm_draw_text(left, PARTY_ROW_BODY + PARTY_ROW_STEP * SLOT_COUNT, item->modifier);
    draw_menu_footer(x, F("Open"));
}

static void render_party_item_list(int16_t x, PartyUi const& ui) {
    int16_t left = x + PARTY_MARGIN;
    draw_menu_title(left, party_slot_name(party_ui_slot(ui)), 76);

    // One line per item, so the page shows a full list. The highlighted item's details take the
    // title's right side (its wearer) and the subtitle (its effect).
    constexpr uint8_t VISIBLE = PARTY_TEXT_ROWS;
    uint8_t count = party_ui_entries(ui, game.party);
    uint8_t selected = ui.selection[PARTY_PAGE_ITEM_LIST];
    uint8_t first = ui.window;

    ITEM_ID chosen = party_ui_row_item(ui, selected);
    auto chosen_definition = equipment_item(chosen);
    if(chosen_definition) {
        avm_draw_text(left, PARTY_ROW_SUBTITLE, chosen_definition->modifier);
        uint8_t wearer = equipment_wearer(chosen);
        if(wearer != PARTY_CAPACITY) {
            auto name = wearer == ui.member ? F("Equipped") : party_member_name(game.party.members[wearer]);
            avm_draw_text((int16_t)(x + PARTY_EDGE - avm_text_width(name)), 9, name);
        }
    } else if(ui.equipment_feedback == PartyUi::UNEQUIPPED) {
        avm_draw_text(left, PARTY_ROW_SUBTITLE, F("Unequipped"));
    }
    render_party_divider(x);

    for(uint8_t row = 0; row < VISIBLE && first + row < count; ++row) {
        uint8_t index = first + row;
        ITEM_ID item = party_ui_row_item(ui, index);
        auto definition = equipment_item(item);
        int16_t y = PARTY_ROW_BODY + PARTY_ROW_STEP * row;
        begin_menu_row(x, y, index == selected, 112);
        text_draw_clipped(left + 3, y, definition ? definition->name : F("(Unequip)"), 100);
        uint8_t wearer = equipment_wearer(item);
        if(wearer != PARTY_CAPACITY) {
            MENU_ICON icon = wearer == ui.member ? MENU_WORN : MENU_WORN_BY_ALLY;
            // The highlighted row is white, so its mark is drawn dark.
            if(index == selected)
                avm_draw_sprite_erase(left + 105, y - 5, MENU_ICONS, icon);
            else
                avm_draw_sprite_self_masked(left + 105, y - 5, MENU_ICONS, icon);
        }
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_scroll(x, PARTY_ROW_BODY, PARTY_ROW_BODY + PARTY_ROW_STEP * 3, first,
                     first + VISIBLE < count);
    draw_menu_footer(x, selected                          ? F("Inspect")
                        : equipment_can_change(ui.member) ? F("Unequip")
                                                          : nullptr);
    if(!selected && !equipment_can_change(ui.member))
        avm_draw_text(left, MENU_FOOTER, F("Unconscious"));
}

static void render_party_item_details(int16_t x, PartyUi const& ui) {
    int16_t left = x + PARTY_MARGIN;
    ITEM_ID item = (ITEM_ID)ui.entry;
    auto definition = equipment_item(item);
    draw_menu_title(left, definition->name, 120);
    avm_draw_text(left, PARTY_ROW_SUBTITLE, party_slot_name(definition->slot));
    uint8_t wearer = equipment_wearer(item);
    if(wearer != PARTY_CAPACITY) {
        auto name = party_member_name(game.party.members[wearer]);
        int16_t name_x = x + PARTY_EDGE - avm_text_width(name);
        avm_draw_text(name_x - avm_text_width(F("Worn: ")), PARTY_ROW_SUBTITLE, F("Worn: "));
        avm_draw_text(name_x, PARTY_ROW_SUBTITLE, name);
    }
    render_party_divider(x);
    render_party_text(x, ui);

    draw_menu_footer(x, !equipment_can_equip(ui.member, item) ? nullptr
                        : wearer == PARTY_CAPACITY            ? F("Equip")
                                                              : F("Transfer"));
    if(wearer == ui.member)
        avm_draw_text(left, MENU_FOOTER,
                      ui.equipment_feedback == PartyUi::TRANSFERRED ? F("Transferred") :
                                                                    F("Equipped"));
    else if(!equipment_can_change(ui.member) ||
            (wearer != PARTY_CAPACITY && !equipment_can_change(wearer)))
        avm_draw_text(left, MENU_FOOTER, F("Unconscious"));
}

static void render_party_dismiss(int16_t x, PartyUi const& ui) {
    PartyMember const& member = game.party.members[ui.member];
    int16_t left = x + PARTY_MARGIN;
    draw_menu_title(left, F("Dismiss?"), 120);
    avm_draw_text(left, PARTY_ROW_SUBTITLE, party_member_name(member));
    render_party_divider(x);
    avm_draw_text(left, PARTY_ROW_BODY, F("Their equipment returns to you."));
    avm_draw_text(left, PARTY_ROW_BODY + PARTY_ROW_STEP, F("They go home, keeping their"));
    avm_draw_text(left, PARTY_ROW_BODY + PARTY_ROW_STEP * 2, F("progress, and can rejoin."));
    draw_menu_footer(x, F("Dismiss"), F("Cancel"));
}

// The sliding background and the panel render in sequence, so their temporary frames can be
// separate.
RPG_NOINLINE static void render_party_panel(int16_t x, PartyUi const& ui) {
    draw_menu_frame(x);
    switch(ui.page) {
        case PARTY_PAGE_OVERVIEW:
            render_party_overview(x, ui);
            break;
        case PARTY_PAGE_SPECIALS:
            render_party_specials(x, ui);
            break;
        case PARTY_PAGE_SPECIAL_DETAILS:
            render_party_special_details(x, ui);
            break;
        case PARTY_PAGE_PERKS:
            render_party_perk_index(x, ui);
            break;
        case PARTY_PAGE_PERK_LIST:
            render_party_perk_list(x, ui);
            break;
        case PARTY_PAGE_PERK_DETAILS:
            render_party_perk_details(x, ui);
            break;
        case PARTY_PAGE_PERK_CONFIRM:
            render_party_perk_confirm(x, ui);
            break;
        case PARTY_PAGE_EQUIPMENT:
            render_party_equipment(x, ui);
            break;
        case PARTY_PAGE_ITEM_LIST:
            render_party_item_list(x, ui);
            break;
        case PARTY_PAGE_ITEM_DETAILS:
            render_party_item_details(x, ui);
            break;
        case PARTY_PAGE_DISMISS:
            render_party_dismiss(x, ui);
            break;
        case PARTY_PAGE_COUNT:
            break;
    }
}

// The Party panel slides in over the world. Once it covers the whole screen, the world beneath it
// is no longer drawn.
void render_party(uint8_t revealed, bool closing, PartyUi const& ui) {
    if(revealed == PARTY_WIDTH && !closing) {
        render_party_panel(0, ui);
        return;
    }
    rpg_render_world();
    draw_fade(closing ? (uint8_t)((uint16_t)revealed * (FADE_STEPS / 2) / PARTY_WIDTH)
                      : FADE_STEPS / 2);
    if(!revealed)
        return;
    render_party_panel(DISPLAY_WIDTH - revealed, ui);
}

void party_layout(PartyUi& ui) {
    party_ui_layout(ui, game.party, TextRangeWidth{});
}

void supplies_layout(SuppliesUi& ui) {
    ui.lines = text_wrap(supply_description(ui.supply), 110, TextRangeWidth{}, ui.starts,
                         SUPPLIES_WRAP_CAPACITY);
}

static void render_supplies_rows(int16_t x, SuppliesUi const& ui, uint8_t count) {
    bool targets = ui.page == SUPPLIES_TARGET;
    // A list of more than four rows scrolls, and leaves the right edge to its arrows.
    bool scrolls = !targets && count > SUPPLIES_ROWS;
    for(uint8_t row = 0; row < (scrolls ? SUPPLIES_ROWS : count); ++row) {
        int16_t y = 22 + row * 8;
        auto id = targets ? ui.supply : supplies_at_row(game.supplies, ui.first + row);
        bool selected = targets ? row == (uint8_t)ui.target : id == ui.supply;
        begin_menu_row(x, y, selected, scrolls ? 112 : 120);
        if(targets) {
            PartyMember const& member = game.party.members[row];
            bool ap = ui.supply == SUPPLY_ETHER || ui.supply == SUPPLY_CLEARBELL;
            bool valid = supply_can_use(ui.supply, game.party, row);
            if(!valid)
                avm_draw_text(x + 7, y, F("-"));
            text_draw_clipped(x + 15, y, party_member_name(member), 57);
            avm_draw_textf(x + 76, y, ap ? F("AP %u/%u") : F("HP %u/%u"),
                           ap ? member.ap : member.hp,
                           ap ? party_max_ap(member) : party_max_hp(member));
        } else {
            avm_draw_text(x + 7, y, supply_name(id));
            avm_draw_textf(x + (scrolls ? 96 : 104), y, F("x%u"), supply_count(game.supplies, id));
        }
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    if(scrolls)
        draw_menu_scroll(x, 22, 46, ui.first > 0, ui.first + SUPPLIES_ROWS < count);
}

static void render_supplies_panel(int16_t x, SuppliesUi const& ui) {
    draw_menu_frame(x);
    draw_menu_title(x + 4, ui.page == SUPPLIES_LIST ? F("Supplies") : supply_name(ui.supply), 120);
    draw_menu_rule(x, 13);
    // A drink's name fills the title, so its target page leaves the hint out.
    if(ui.page == SUPPLIES_TARGET && !supply_is_drink(ui.supply))
        avm_draw_text(x + 65, 10, F("Choose target"));

    switch(ui.page) {
        case SUPPLIES_LIST:
        case SUPPLIES_TARGET: {
            bool targets = ui.page == SUPPLIES_TARGET;
            uint8_t count = targets ? game.party.count : supplies_listed(game.supplies);
            if(count || targets)
                render_supplies_rows(x, ui, count);
            else {
                auto empty = F("No Supplies!");
                avm_draw_text(x + (SUPPLIES_WIDTH - avm_text_width(empty)) / 2, 34, empty);
            }
            draw_menu_footer(x, targets ? F("Use") : count ? F("Inspect") : nullptr);
            if(ui.feedback)
                avm_draw_text(x + 60, MENU_FOOTER, ui.feedback);
            break;
        }
        case SUPPLIES_DETAILS: {
            auto description = supply_description(ui.supply);
            for(uint8_t row = 0; row < SUPPLIES_DETAIL_LINES && ui.scroll + row < ui.lines; ++row) {
                uint8_t line = ui.scroll + row;
                uint8_t from = ui.starts[line], to = ui.starts[line + 1];
                while(to > from && description[to - 1] == ' ')
                    --to;
                text_draw_range(x + 4, 22 + 7 * row, description, from, to);
            }
            draw_menu_scroll(x, 22, 36, ui.scroll, ui.scroll + SUPPLIES_DETAIL_LINES < ui.lines);
            avm_draw_textf(x + 4, 47, F("Owned: %u"), supply_count(game.supplies, ui.supply));
            if(ui.feedback)
                text_draw_clipped(x + 47, 47, ui.feedback, 77);
            draw_menu_footer(x, F("Use"));
            break;
        }
        case SUPPLIES_CONFIRM:
            avm_draw_text(x + 4, 25, F("Restore up to 4 HP to all"));
            avm_draw_text(x + 4, 33, F("conscious party members?"));
            draw_menu_footer(x, F("Confirm"), F("Cancel"));
            break;
    }
}

void render_supplies(uint8_t revealed, bool closing, SuppliesUi const& ui) {
    if(revealed < SUPPLIES_WIDTH) {
        rpg_render_world();
        draw_fade(closing ? (uint8_t)((uint16_t)revealed * (FADE_STEPS / 2) / SUPPLIES_WIDTH)
                          : FADE_STEPS / 2);
    }
    if(revealed)
        render_supplies_panel(DISPLAY_WIDTH - revealed, ui);
}


void shop_layout(ShopUi& ui) {
    ui.lines = text_wrap(supply_description(ui.item), 110, TextRangeWidth{}, ui.starts,
                         SUPPLIES_WRAP_CAPACITY);
}

static void render_shop_panel(int16_t x, ShopUi const& ui) {
    draw_menu_frame(x);
    draw_menu_title(x + 4,
                    ui.page != SHOP_LIST            ? supply_name(ui.item)
                    : ui.stock >> SUPPLY_ELIXIR & 1 ? F("General Store")
                    : ui.stock >> SUPPLY_ETHER & 1  ? F("Workshop")
                                                    : F("Apothecary"),
                    ui.page == SHOP_LIST ? 81 : 120);
    draw_menu_rule(x, 13);

    if(ui.page == SHOP_LIST) {
        avm_draw_textf(x + 88, 10, F("%u G"), game.gold);
        uint8_t row = 0;
        for(uint8_t id = 0; id < SUPPLY_COUNT; ++id) {
            if(!(ui.stock >> id & 1))
                continue;
            auto item = (SUPPLY_ID)id;
            int16_t y = 22 + row++ * 8;
            begin_menu_row(x, y, item == ui.item, 120);
            avm_draw_text(x + 7, y, supply_name(item));
            avm_draw_textf(x + 78, y, F("%u G"), shop_price(item));
            avm_draw_textf(x + 106, y, F("x%u"), supply_count(game.supplies, item));
            avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
        }
        draw_menu_footer(x, F("Inspect"), F("Exit"));
        if(ui.feedback)
            avm_draw_text(x + 52, MENU_FOOTER, ui.feedback);
        return;
    }

    if(ui.page == SHOP_DETAILS) {
        auto description = supply_description(ui.item);
        for(uint8_t row = 0; row < SUPPLIES_DETAIL_LINES && ui.scroll + row < ui.lines; ++row) {
            uint8_t line = ui.scroll + row;
            uint8_t from = ui.starts[line], to = ui.starts[line + 1];
            while(to > from && description[to - 1] == ' ')
                --to;
            text_draw_range(x + 4, 22 + 7 * row, description, from, to);
        }
        draw_menu_scroll(x, 22, 36, ui.scroll, ui.scroll + SUPPLIES_DETAIL_LINES < ui.lines);
        draw_menu_footer(x, F("Buy"));
    } else {
        avm_draw_text(x + 4, 23, F("Buy one?"));
        if(ui.feedback)
            avm_draw_text(x + 4, 35, ui.feedback);
        draw_menu_footer(x, F("Confirm"), F("Cancel"));
    }
    avm_draw_textf(x + 4, 47, F("Price: %u G"), shop_price(ui.item));
    avm_draw_textf(x + 70, 47, F("Owned: %u/%u"), supply_count(game.supplies, ui.item),
                   supply_limit(ui.item));
}

void render_shop(uint8_t revealed, bool closing, ShopUi const& ui) {
    if(revealed < SUPPLIES_WIDTH) {
        rpg_render_world();
        draw_fade(closing ? (uint8_t)((uint16_t)revealed * (FADE_STEPS / 2) / SUPPLIES_WIDTH)
                          : FADE_STEPS / 2);
    }
    if(revealed)
        render_shop_panel(DISPLAY_WIDTH - revealed, ui);
}

void class_choice_layout(ClassChoiceUi& ui) {
    avm_set_text_font(AVM_FONT_BR5D);
    class_choice_wrap(ui, TextRangeWidth{});
}

static void render_class_list(ClassChoiceUi const& ui) {
    bool movement = ui.page == CLASS_PAGE_MOVEMENT;
    draw_menu_title(MENU_LEFT_EDGE, movement ? F("Choose Movement") : F("Choose Attack"), 120);
    draw_menu_rule(0, 12);

    uint8_t count = movement ? (uint8_t)MOVEMENT_CLASS_COUNT : (uint8_t)ATTACK_CLASS_COUNT;
    uint8_t selected = movement ? ui.movement : ui.attack;
    uint8_t first = selected >= CLASS_LIST_ROWS ? selected - (CLASS_LIST_ROWS - 1) : 0;
    for(uint8_t row = 0; row < CLASS_LIST_ROWS && first + row < count; ++row) {
        uint8_t index = first + row;
        int16_t y = 20 + 7 * row;
        begin_menu_row(0, y, index == selected, 112);
        avm_draw_text(7, y, movement ? party_movement_name(index) : party_attack_name(index));
        avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    }
    draw_menu_scroll(0, 20, 48, first, first + CLASS_LIST_ROWS < count);
    // The choice cannot be abandoned, so only the attack list leads back.
    draw_menu_footer(0, F("Details"), movement ? nullptr : F("Back"));
}

static void render_class_details(ClassChoiceUi const& ui) {
    bool movement = ui.page == CLASS_PAGE_MOVEMENT_DETAILS;
    draw_menu_title(MENU_LEFT_EDGE,
                    movement ? party_movement_name(ui.movement) : party_attack_name(ui.attack), 76);
    char const PROGMEM* kind = movement ? F("Movement") : F("Attack");
    avm_draw_text(MENU_RIGHT_EDGE - avm_text_width(kind), 10, kind);
    draw_menu_rule(0, 12);

    char const PROGMEM* text = class_choice_text(ui);
    for(uint8_t row = 0; row < CLASS_TEXT_ROWS && ui.scroll + row < ui.line_count; ++row) {
        uint8_t line = ui.scroll + row;
        uint8_t from = ui.starts[line], to = ui.starts[line + 1];
        while(to > from && text[to - 1] == ' ')
            --to;
        text_draw_range(MENU_LEFT_EDGE, 22 + 8 * row, text, from, to);
    }
    draw_menu_scroll(0, 22, 46, ui.scroll, ui.scroll + CLASS_TEXT_ROWS < ui.line_count);
    draw_menu_footer(0, F("Choose"));
}

static void render_class_confirm(ClassChoiceUi const& ui) {
    draw_menu_title(MENU_LEFT_EDGE, F("Ready?"), 120);
    draw_menu_rule(0, 12);
    draw_label_value(MENU_LEFT_EDGE, 23, F("Movement:"), party_movement_name(ui.movement));
    draw_label_value(MENU_LEFT_EDGE, 32, F("Attack:"), party_attack_name(ui.attack));
    avm_draw_text(MENU_LEFT_EDGE, 45, F("These classes are permanent."));
    draw_menu_footer(0, F("Confirm"));
}

void render_class_choice(ClassChoiceUi const& ui) {
    avm_set_text_font(AVM_FONT_BR5D);
    avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    draw_menu_frame(0);
    if(ui.page == CLASS_PAGE_CONFIRM)
        render_class_confirm(ui);
    else if(class_choice_describes(ui.page))
        render_class_details(ui);
    else
        render_class_list(ui);
}
