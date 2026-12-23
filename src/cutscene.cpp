#include "cutscene.h"

#include "world_assets.h"
#include "tile_ids.h"
#include "ambient.h"
#include "logic/cutscenes.h"
#include "quest.h"
#include "runtime_workspace.h"

#include <avm.h>
#include <new>

// The stage owns the runtime workspace while a cutscene plays.
static constexpr CutsceneStage& stage = runtime_workspace.cutscene;
static bool cutscene_playing;
static constexpr uint32_t SKIP_PROMPT_MS = 3000;
static bool skip_prompt;
// Frames for each step of a caption's fades.
static constexpr uint8_t CAPTION_FADE_FRAMES = 3;
static uint32_t skip_prompt_started;

static constexpr SFX PROGMEM ARRIVAL_SOUNDS[] = {
    SFX_NONE,        SFX_SUMMON_FLASH, SFX_SUMMON_BLINK,
    SFX_SUMMON_SMOKE, SFX_SUMMON_BOLT, SFX_SUMMON_VORTEX,
};
static_assert(sizeof(ARRIVAL_SOUNDS) / sizeof(ARRIVAL_SOUNDS[0]) == CUTSCENE_ARRIVAL_COUNT);

// ---- Drawing ----

// `radius` pixels along a turn of 256 steps. A shift divides much faster than a signed division.
static int16_t reach(uint8_t angle, uint8_t radius) {
    return (int16_t)((int16_t)(ambient_sine(angle) * radius) >> 6);
}

// A magic frame with its middle at a screen position. The magic sheet is selected.
static void draw_magic(int16_t x, int16_t y, uint8_t frame) {
    avm_draw_plus_mask((int16_t)(x - TILE / 2), (int16_t)(y - TILE / 2), frame);
}

// A sparkle or mote with its middle at a screen position. The spark sheet is selected.
static void draw_spark(int16_t x, int16_t y, uint8_t frame) {
    avm_draw_plus_mask((int16_t)(x - SPARK_SIZE / 2), (int16_t)(y - SPARK_SIZE / 2), frame);
}

// Three comets of motes circle the center, on an orbit flattened as the floor is, and widen from
// nothing as they start. The far half of the orbit passes behind whoever stands in the middle, so
// each pass draws one half.
RPG_NOINLINE static void draw_swirl(CutsceneEffect const& effect, int16_t cx, int16_t cy,
                                    bool front) {
    static constexpr int8_t PROGMEM LIFT[] = {-7, -1, 5};
    uint8_t grown = effect.age < 32 ? effect.age : 32;
    uint8_t across = (uint8_t)(grown * 3 / 4), along = (uint8_t)(grown * 5 / 16);

    avm_set_sprite(SPARK_SPRITES);
    for(uint8_t comet = 0; comet < 3; ++comet) {
        // The head of each comet, then the smaller motes that trail it.
        for(uint8_t tail = 0; tail < 3; ++tail) {
            uint8_t angle = (uint8_t)(stage.clock * 5 + comet * 85 - tail * 13);
            // The wave rises over the first half of the turn: the half in front.
            if((angle < 128) != front)
                continue;
            int16_t x = (int16_t)(cx + reach((uint8_t)(angle + 64), across));
            int16_t y = (int16_t)(cy + reach(angle, along) + LIFT[comet]);
            draw_spark(x, y, (uint8_t)(SPARK_MOTE + tail));
        }
    }
}

// Sparkles that open, fall a little and break apart, each at its own beat and at a new place
// every time. More of them join over the first half second.
RPG_NOINLINE static void draw_cascade(CutsceneEffect const& effect, int16_t cx, int16_t cy) {
    constexpr uint8_t SPARKS = 6;
    static constexpr uint8_t PROGMEM SHAPES[] = {0, 1, 2, 2, 2, 1, 3, 3};
    uint8_t count = (uint8_t)(effect.age / 4 + 1);
    if(count > SPARKS)
        count = SPARKS;

    avm_set_sprite(SPARK_SPRITES);
    for(uint8_t spark = 0; spark < count; ++spark) {
        uint16_t beat = (uint16_t)(stage.clock + spark * 7);
        uint8_t phase = beat & 15;
        uint16_t place = ambient_hash((uint16_t)((beat >> 4) * 0x6D2Bu + spark * 0x9E37u + 1));
        int16_t x = (int16_t)(cx + (place & 63) - 32);
        int16_t y = (int16_t)(cy + ((place >> 8) & 31) - 24 + phase / 2);
        draw_spark(x, y, (uint8_t)(SPARK_SPARKLE + SHAPES[phase / 2]));
    }
}

// The effect that covers an actor's entrance, over the actor's screen position.
RPG_NOINLINE static void draw_arrival(CUTSCENE_ARRIVAL arrival, uint8_t age, int16_t x, int16_t y) {
    int16_t cx = (int16_t)(x + TILE / 2), cy = (int16_t)(y + TILE / 2);
    // Blinks and the first part of a vortex are sparks; the rest are the larger magic.
    bool sparks = arrival == CUTSCENE_ARRIVE_BLINK ||
                  (arrival == CUTSCENE_ARRIVE_VORTEX && age < 18);
    avm_set_sprite(sparks ? SPARK_SPRITES : MAGIC_SPRITES);
    switch(arrival) {
        case CUTSCENE_ARRIVE_FLASH:
            if(age < 16)
                draw_magic(cx, cy, (uint8_t)(MAGIC_BURST + age / 4));
            break;
        case CUTSCENE_ARRIVE_BLINK:
            // Sparkles hop from side to side of the flickering shape.
            if(age < 24)
                draw_spark((int16_t)(cx + ((age & 4) ? 7 : -7)), (int16_t)(cy - 6 + age / 3),
                           (uint8_t)(SPARK_SPARKLE + (age & 7) / 2));
            break;
        case CUTSCENE_ARRIVE_SMOKE:
            if(age < 24)
                draw_magic(cx, cy, (uint8_t)(MAGIC_SMOKE + age / 6));
            break;
        case CUTSCENE_ARRIVE_LIGHTNING: {
            // The bolt reaches from the top of the view to the feet, and flickers once.
            if(age < 4 || (age >= 6 && age < 10)) {
                uint8_t stroke = (uint8_t)(age / 3);
                for(int16_t top = (int16_t)(y - 3); top > -TILE; top -= TILE) {
                    avm_draw_plus_mask(x, top, (uint8_t)(MAGIC_BOLT + stroke % 3));
                    ++stroke;
                }
            }
            if(age >= 4 && age < 16)
                draw_magic(cx, (int16_t)(cy + 5), (uint8_t)(MAGIC_BURST + (age - 4) / 3));
            break;
        }
        case CUTSCENE_ARRIVE_VORTEX:
            if(age < 18) {
                uint8_t radius = (uint8_t)(20 - age);
                for(uint8_t mote = 0; mote < 6; ++mote) {
                    uint8_t angle = (uint8_t)(age * 9 + mote * 43);
                    // The ring is flattened as the floor is.
                    draw_spark((int16_t)(cx + reach((uint8_t)(angle + 64), radius)),
                               (int16_t)(cy + reach(angle, (uint8_t)(radius * 2 / 3))),
                               (uint8_t)(SPARK_MOTE + (mote & 1)));
                }
            } else if(age < 30) {
                draw_magic(cx, cy, (uint8_t)(MAGIC_BURST + (age - 18) / 3));
            }
            break;
        default:
            break;
    }
}

// The decal's four overlay frames, over the terrain and under everything else. The overlay's sheet
// for the current phase of the tile cycle is the one the world draws from.
RPG_NOINLINE static void draw_decal(Camera view) {
    int16_t x = (int16_t)(stage.decal_x * TILE - view.x),
            y = (int16_t)(stage.decal_y * TILE - view.y);
    avm_set_sprite(overlay_phase_sprites(tile_phase(game.ticks)));
    for(uint8_t cell = 0; cell < 4; ++cell)
        avm_draw_plus_mask((int16_t)(x + (cell & 1) * TILE), (int16_t)(y + (cell >> 1) * TILE),
                           (uint8_t)(stage.decal_frame - 1 + cell));
}

// One layer of magic: what lies behind the actors, or what lies over them.
RPG_NOINLINE static void draw_effects(Camera view, bool front) {
    for(auto const& effect : stage.effects) {
        int16_t x = (int16_t)(effect.x - view.x), y = (int16_t)(effect.y - view.y);
        if(effect.kind == CUTSCENE_EFFECT_SWIRL) {
            draw_swirl(effect, x, y, front);
        } else if(front && effect.kind == CUTSCENE_EFFECT_CASCADE) {
            draw_cascade(effect, x, y);
        } else if(front && effect.kind == CUTSCENE_EFFECT_BURST) {
            avm_set_sprite(MAGIC_SPRITES);
            uint8_t frame = (uint8_t)(effect.age / 3);
            draw_magic(x, y, (uint8_t)(MAGIC_BURST + (frame < 3 ? frame : 3)));
        }
    }
    if(!front)
        return;
    for(auto const& actor : stage.actors)
        if(actor.flags && actor.age < CUTSCENE_ARRIVAL_FRAMES)
            draw_arrival(actor.arrival, actor.age, (int16_t)(actor.x - view.x),
                         (int16_t)(actor.y - view.y));
}

// A crowned, wobbling silhouette wider than two ordinary actor cells.
RPG_NOINLINE static void draw_king(int16_t x, int16_t y) {
    x += TILE / 2;
    y -= 6 + ((game.ticks >> 3) & 1);
    // Paint the outline first. Each band overlaps the next by two pixels.
    auto band = [=](int8_t top, uint8_t radius, uint8_t height, bool outline) {
        if(outline)
            avm_draw_filled_rect_black(x - radius - 1, y + top - 1, radius * 2 + 3, height + 2);
        else
            avm_draw_filled_rect_white(x - radius, y + top, radius * 2 + 1, height);
    };
    for(uint8_t pass = 0; pass < 2; ++pass) {
        band(0, 7, 1, !pass);
        band(1, 11, 1, !pass);
        band(2, 13, 1, !pass);
        band(3, 15, 1, !pass);
        band(4, 16, 1, !pass);
        band(5, 17, 1, !pass);
        band(6, 18, 2, !pass);
        band(8, 19, 2, !pass);
        band(10, 20, 5, !pass);
        band(15, 21, 2, !pass);
        band(17, 22, 3, !pass);
        band(20, 21, 1, !pass);
        band(21, 19, 1, !pass);
        band(22, 15, 1, !pass);
    }
    for(int8_t dx = -7; dx <= 5; dx += 12)
        avm_draw_filled_rect_black(x + dx, y + 9, 3, 5);
    avm_draw_filled_rect_black(x - 3, y + 15, 7, 2);
    avm_draw_filled_rect_black(x - 9, y - 7, 19, 10);
    avm_draw_filled_rect_white(x - 7, y - 2, 15, 3);
    for(int8_t dx = -7; dx <= 5; dx += 6)
        avm_draw_filled_rect_white(x + dx, y - 5, 3, 4);
}

// A lift cage seen from above: a black floor plate inside iron rails, with bars along its far
// side, hanging from a chain that climbs to the top of the view. The plate fits two travelers side
// by side, from the tile at `x` to the next. The chain shows only while the cage is in the view, so
// a cage that waits below it hangs no chain across the scene.
RPG_NOINLINE static void draw_cage(int16_t x, int16_t y) {
    constexpr int16_t width = 38;
    int16_t const left = (int16_t)(x - 3), top = (int16_t)(y - 5);
    int16_t const chain = (int16_t)(left + width / 2);
    if(top > 0 && top < CUTSCENE_VIEW_HEIGHT) {
        avm_draw_filled_rect_black(chain - 2, 0, 5, top);
        avm_draw_filled_rect_white(chain - 1, 0, 1, top);
        avm_draw_filled_rect_white(chain + 1, 0, 1, top);
        for(int16_t rung = (int16_t)(top - 4); rung > 0; rung = (int16_t)(rung - 8))
            avm_draw_filled_rect_white(chain - 1, rung, 3, 1);
    }
    avm_draw_filled_rect_black(left - 1, top - 1, width + 2, 25);
    avm_draw_filled_rect_white(left, top, width, 2);
    avm_draw_filled_rect_white(left, (int16_t)(top + 21), width, 2);
    avm_draw_filled_rect_white(left, top, 2, 23);
    avm_draw_filled_rect_white((int16_t)(left + width - 2), top, 2, 23);
    for(int16_t bar = (int16_t)(left + 6); bar < left + width - 4; bar = (int16_t)(bar + 6))
        avm_draw_filled_rect_white(bar, (int16_t)(top + 2), 1, 6);
}

// A bell with a yoke, seen from the front. It hangs from the middle of its tile, and while it rings
// its lip swings from side to side, every eight ticks, as much as a pendulum's would.
RPG_NOINLINE static void draw_bell(int16_t x, int16_t y, bool ringing) {
    static constexpr uint8_t PROGMEM spans[] = {1, 2, 3, 3, 4, 4, 5, 5};
    int16_t const sway = ringing ? ((game.ticks >> 3) & 1 ? 3 : -3) : 0;
    int16_t const cx = (int16_t)(x + TILE / 2);
    for(uint8_t i = 0; i < sizeof(spans); ++i) {
        int16_t const w = spans[i], mid = (int16_t)(cx + sway * i / 8);
        avm_draw_filled_rect_black(mid - w - 1, y + 1 + i, w * 2 + 3, 3);
    }
    for(uint8_t i = 0; i < sizeof(spans); ++i) {
        int16_t const w = spans[i], mid = (int16_t)(cx + sway * i / 8);
        avm_draw_filled_rect_white(mid - w, y + 2 + i, w * 2 + 1, 1);
    }
    avm_draw_filled_rect_black(cx + sway - 2, y + 10, 5, 4);
    avm_draw_filled_rect_white(cx + sway - 1, y + 11, 3, 2);
}

// A loose string of chain, ending in an open padlock.
RPG_NOINLINE static void draw_chain_pile(int16_t x, int16_t y) {
    for(uint8_t link = 0; link < 4; ++link) {
        int16_t lx = (int16_t)(x + 1 + link * 3), ly = (int16_t)(y + 9 + (link & 1) * 2);
        avm_draw_filled_rect_white(lx, ly, 4, 3);
        avm_draw_filled_rect_black((int16_t)(lx + 1), (int16_t)(ly + 1), 2, 1);
    }
    avm_draw_filled_rect_white((int16_t)(x + 12), (int16_t)(y + 8), 1, 2);
    avm_draw_filled_rect_white((int16_t)(x + 12), (int16_t)(y + 8), 3, 1);
    avm_draw_filled_rect_white((int16_t)(x + 11), (int16_t)(y + 10), 5, 4);
    avm_draw_filled_rect_black((int16_t)(x + 13), (int16_t)(y + 11), 1, 2);
}

// The actors from the back of the scene to the front, so a lower actor covers a higher one.
// Props keep the actor sheet selected. A channel runs from its fitting
// through the adjacent stance to the edge of the inlay.
RPG_NOINLINE static void draw_prop(int16_t x, int16_t y, uint8_t row, DIRECTION facing) {
    if(row == CHANNEL_ROW) {
        int8_t dx = facing == EAST ? TILE : facing == WEST ? -TILE : 0;
        int8_t dy = dx ? 0 : TILE;
        auto sheet = overlay_phase_sprites(tile_phase(game.ticks));
        avm_draw_sprite_plus_mask(x + dx, y + dy, sheet,
                                  dx ? OVERLAY_BEAM_HORIZONTAL : OVERLAY_BEAM_VERTICAL);
        avm_draw_sprite_plus_mask(x + 2 * dx, y + 2 * dy, sheet,
                                  OVERLAY_BEAM_IMPACT_NORTH + ((facing + 2) & 3));
    } else if(row == DARK_ROW)
        avm_draw_sprite_overwrite(x, y, tileset_phase_sprites(TILESET_DUNGEON, 0),
                                  DUNGEON_TILE_ORB_DARK);
    else if(row == SILK_ROSE_ROW) {
        // An open bloom over a short stem with two leaves.
        auto box = [&](uint8_t dx, uint8_t dy, uint8_t width, uint8_t height) {
            avm_draw_filled_rect_white((int16_t)(x + dx), (int16_t)(y + dy), width, height);
        };
        avm_draw_filled_rect_black((int16_t)(x + 3), (int16_t)(y + 4), 9, 10);
        box(5, 5, 2, 1);
        box(8, 5, 2, 1);
        box(4, 6, 7, 2);
        box(5, 8, 5, 1);
        box(7, 9, 1, 4);
        box(5, 10, 1, 1);
        box(9, 10, 1, 1);
        box(6, 11, 3, 1);
        avm_draw_filled_rect_black((int16_t)(x + 5), (int16_t)(y + 6), 1, 1);
        avm_draw_filled_rect_black((int16_t)(x + 9), (int16_t)(y + 6), 1, 1);
        avm_draw_filled_rect_black((int16_t)(x + 7), (int16_t)(y + 7), 1, 1);
    } else if(row == WRECK_ROW)
        avm_draw_sprite_overwrite(x, y, tileset_phase_sprites(TILESET_HOUSE, 0),
                                  facing == WRECK_POT ? HOUSE_TILE_POT_BROKEN : HOUSE_TILE_DEBRIS);
    else if(row == LOG_LEFT_ROW || row == LOG_RIGHT_ROW)
        avm_draw_sprite_overwrite(x, y, tileset_phase_sprites(TILESET_WORLD, 0),
                                  row == LOG_LEFT_ROW ? TILE_LOG_LEFT : TILE_LOG_RIGHT);
    else if(row == CABINET_ROW || row == OPEN_DOOR_ROW)
        avm_draw_sprite_overwrite(x, y, tileset_phase_sprites(TILESET_DUNGEON, 0),
                                  row == OPEN_DOOR_ROW ? DUNGEON_TILE_DUNGEON_DOOR_OPEN
                                  : facing == EAST     ? DUNGEON_TILE_CABINET_HOLLOW
                                                       : DUNGEON_TILE_CABINET_ROSE);
    else
        avm_draw_sprite_plus_mask(x, y, NPC_STATIC_SPRITES,
                                  row == CRATE_ROW       ? NPC_STATIC_CRATE
                                  : row == BOULDER_ROW   ? NPC_STATIC_BOULDER
                                  : row == FLOAT_ROW     ? NPC_STATIC_FISHING_FLOAT
                                  : row == SCARECROW_ROW ? NPC_STATIC_TRADE_SCARECROW_A
                                  : row == ROD_ROW ? (facing == EAST ? NPC_STATIC_FISHING_ROD_TUG
                                                                     : NPC_STATIC_FISHING_ROD)
                                                   : NPC_STATIC_BOULDER_SPLIT);
}

// Ruin on the floor, under everyone who walks over it.
RPG_NOINLINE static void draw_wrecks(Camera view) {
    for(auto const& actor : stage.actors)
        if(actor.row == WRECK_ROW && (actor.flags & CUTSCENE_ACTOR_PRESENT))
            draw_prop(actor.x - view.x, actor.y - view.y, WRECK_ROW, actor.facing);
}

RPG_NOINLINE static void draw_cast(Camera view) {
    uint8_t order[CUTSCENE_ACTORS];
    uint8_t count = 0;
    for(uint8_t i = 0; i < CUTSCENE_ACTORS; ++i) {
        if(!stage_actor_visible(stage.actors[i]))
            continue;
        uint8_t at = count++;
        for(; at && stage.actors[order[at - 1]].y > stage.actors[i].y; --at)
            order[at] = order[at - 1];
        order[at] = i;
    }

    avm_set_sprite(ACTOR_SPRITES);
    for(uint8_t i = 0; i < count; ++i) {
        CutsceneActor const& shown = stage.actors[order[i]];
        if(shown.row == DRAGON_ROW || shown.row == GIANT_ROW) {
            uint8_t frame = shown.row == DRAGON_ROW ? (shown.facing == EAST ? 1 : 0)
                                                    : 2 + ((shown.y / TILE) & 1);
            // Center the 32×32 illustration on the actor's tile.
            avm_draw_sprite_plus_mask(shown.x - view.x - 8, shown.y - view.y - 8,
                                      BOSS_SPRITES, frame);
            continue;
        }
        if(shown.row >= cutscene_static_row(0) &&
           shown.row < cutscene_static_row(NPC_STATIC_COUNT)) {
            avm_draw_sprite_plus_mask(shown.x - view.x, shown.y - view.y, NPC_STATIC_SPRITES,
                                      shown.row - cutscene_static_row(0));
            continue;
        }
        if(shown.row == KING_SLIME_ROW) {
            draw_king(shown.x - view.x, shown.y - view.y);
            continue;
        }
        if(shown.row == CAGE_ROW) {
            draw_cage((int16_t)(shown.x - view.x), (int16_t)(shown.y - view.y));
            continue;
        }
        if(shown.row == CHAIN_PILE_ROW) {
            draw_chain_pile((int16_t)(shown.x - view.x), (int16_t)(shown.y - view.y));
            continue;
        }
        if(shown.row >= OPEN_DOOR_ROW && shown.row <= BOULDER_ROW) {
            draw_prop(shown.x - view.x, shown.y - view.y, shown.row, (DIRECTION)shown.facing);
            continue;
        }
        if(shown.row == BELL_ROW) {
            draw_bell((int16_t)(shown.x - view.x), (int16_t)(shown.y - view.y),
                      shown.facing == EAST);
            continue;
        }
        if(shown.row == BOAT_ROW) {
            render_boat((int16_t)(shown.x - view.x), (int16_t)(shown.y - view.y));
            continue;
        }
        Actor actor{shown.x, shown.y, shown.facing,
                    (uint8_t)((shown.flags & CUTSCENE_ACTOR_WALKING) &&
                              !(shown.flags & (CUTSCENE_WALK_SLIDE << CUTSCENE_ACTOR_WALK_SHIFT)) &&
                              shown.age >= CUTSCENE_ARRIVAL_FRAMES)};
        avm_draw_plus_mask((int16_t)(actor.x - view.x), (int16_t)(actor.y - view.y),
                           actor_frame(actor, shown.row, game.ticks));
    }
}

static bool flash_lit() {
    for(auto const& effect : stage.effects)
        if(effect.kind == CUTSCENE_EFFECT_FLASH)
            return true;
    return false;
}

// The scene with `covered` rows under the dialog panel. Each pass is out of line, so only one
// pass's locals are on the stack at a time.
RPG_NOINLINE static void draw_scene(uint8_t covered) {
    if(!covered && flash_lit()) {
        avm_draw_filled_rect_white(0, 0, CUTSCENE_VIEW_WIDTH, CUTSCENE_VIEW_HEIGHT);
        return;
    }
    Camera view = stage_dialog_view(stage.camera, covered);
    // The window holds the same tiles until the view's own tile changes.
    uint8_t tx = (uint8_t)(view.x >> TILE_SHIFT), ty = (uint8_t)(view.y >> TILE_SHIFT);
    if(tx != stage.window_x || ty != stage.window_y) {
        reload_tile_window(stage.cache, world_area(game.area)->tiles, game.dimensions, view);
        stage.window_x = tx;
        stage.window_y = ty;
    }
    rpg_render_terrain(view, (uint8_t)(CUTSCENE_VIEW_HEIGHT - covered));
    if(stage.decal_frame)
        draw_decal(view);
    draw_effects(view, false);
    draw_wrecks(view);
    draw_cast(view);
    draw_effects(view, true);
    rpg_render_sky(view);
}

// The A button where dialog shows it, ringed in black over the scene.
RPG_NOINLINE static void draw_prompt(uint8_t sprite_frame) {
    constexpr uint8_t X = CUTSCENE_VIEW_WIDTH - PROMPT_SIZE - 2;
    constexpr uint8_t Y = CUTSCENE_VIEW_HEIGHT - PROMPT_SIZE - 2;
    avm_draw_filled_rect_black(X - 1, Y - 1, PROMPT_SIZE + 2, PROMPT_SIZE + 2);
    avm_draw_sprite_overwrite(X, Y, PROMPT_SPRITES, sprite_frame);
}

bool cutscene_render_background(uint8_t covered) {
    if(!cutscene_playing)
        return false;
    draw_scene(covered);
    return true;
}

// ---- The script's calls ----

// Starts a frame: takes the player's input and advances the stage. Returns false for a skip.
RPG_NOINLINE static bool begin_frame() {
    input_wait_frame();
    uint8_t const pressed = input_pressed();
    if(skip_prompt && avm_millis32() - skip_prompt_started >= SKIP_PROMPT_MS)
        skip_prompt = false;
    if(pressed & BTN_B) {
        if(skip_prompt)
            return false;
        skip_prompt = true;
        skip_prompt_started = avm_millis32();
    }
    if(pressed & BTN_A)
        stage_press(stage);
    stage_step(stage);
    return true;
}

// Presents what the frame has drawn, under `fade` steps of black, with the buttons over it.
RPG_NOINLINE static void end_frame(uint8_t fade) {
    if(stage.prompt)
        draw_prompt(stage_prompt_frame(stage));
    draw_fade(fade);
    if(skip_prompt && fade < FADE_STEPS)
        render_cutscene_skip();
    avm_display(true);
}

// Advances and presents one frame of the scene under `fade` steps of black.
RPG_NOINLINE static bool run_frame(uint8_t fade) {
    // Dialog that the script just showed slides away over the scene before it moves on. Its slide
    // draws the scene from deep in the stack, so it is called from here and no deeper.
    dialog_close();
    if(!begin_frame())
        return false;
    // The animation clock of tiles, ambient effects and walking poses.
    ++game.ticks;
    draw_scene(0);
    end_frame(fade);
    return true;
}

// The same for a caption, which has nothing behind it.
RPG_NOINLINE static bool caption_frame(char const PROGMEM* words, CaptionLayout const& layout,
                                       uint8_t fade) {
    if(!begin_frame())
        return false;
    render_cutscene_caption(words, layout);
    end_frame(fade);
    return true;
}

void cutscene_set_scene(TilePos focus) {
    Area const PROGMEM* area = world_area(focus.area);
    game.area = focus.area;
    game.dimensions = {area->width, area->height};
    stage_reset(stage, stage_focus(game.dimensions, focus));
}

void cutscene_shift_camera(int8_t dx, int8_t dy) {
    stage.camera = {(uint16_t)(stage.camera.x + dx), (uint16_t)(stage.camera.y + dy)};
}

void cutscene_decal(TilePos top_left, uint8_t first_frame) {
    stage.decal_x = top_left.x;
    stage.decal_y = top_left.y;
    stage.decal_frame = (uint8_t)(first_frame + 1);
}

bool cutscene_wait(uint16_t frames) {
    while(frames--)
        if(!run_frame(0))
            return false;
    return true;
}

bool cutscene_wait_camera() {
    while(stage_panning(stage))
        if(!run_frame(0))
            return false;
    return true;
}

bool cutscene_wait_actors() {
    while(stage_busy(stage))
        if(!run_frame(0))
            return false;
    return true;
}

void cutscene_pan(TilePos focus, uint16_t frames) {
    stage_pan(stage, stage_focus(game.dimensions, focus), frames);
}

uint8_t cutscene_free_actor() {
    uint8_t slot;
    while((slot = stage_free_actor(stage)) == CUTSCENE_ACTORS)
        if(!run_frame(0))
            break;
    return slot;
}

uint8_t cutscene_actor_count() {
    return stage_actor_count(stage);
}

bool cutscene_clear(TilePos at) {
    return stage_clear(stage, at);
}

void cutscene_place(uint8_t actor, uint8_t sprite_row, TilePos at, DIRECTION facing,
                    CUTSCENE_ARRIVAL arrival) {
    stage_place(stage.actors[actor], sprite_row, at, facing, arrival);
    if(arrival != CUTSCENE_ARRIVE_NOW)
        sfx_play(ARRIVAL_SOUNDS[arrival]);
}

void cutscene_walk(uint8_t actor, TilePos to, uint8_t pace, CUTSCENE_WALK walk) {
    stage_walk(stage.actors[actor], to, pace, walk);
}

void cutscene_face(uint8_t actor, DIRECTION facing) {
    stage.actors[actor].facing = facing;
}

void cutscene_remove(uint8_t actor) {
    stage.actors[actor].flags = 0;
}

void cutscene_effect(uint8_t effect, CUTSCENE_EFFECT_KIND kind, TilePos at, uint8_t duration) {
    stage_effect(stage.effects[effect], kind, at, duration);
}

void cutscene_stop_effect(uint8_t effect) {
    stage.effects[effect].kind = CUTSCENE_EFFECT_NONE;
}

bool cutscene_fade_in(uint8_t step_frames) {
    for(uint8_t step = FADE_STEPS; step--;)
        for(uint8_t frame = 0; frame < step_frames; ++frame)
            if(!run_frame(step))
                return false;
    return true;
}

bool cutscene_fade_out(uint8_t step_frames) {
    for(uint8_t step = 1; step <= FADE_STEPS; ++step)
        for(uint8_t frame = 0; frame < step_frames; ++frame)
            if(!run_frame(step))
                return false;
    return true;
}

bool cutscene_caption(char const PROGMEM* words) {
    dialog_close();
    // The first scene is not set yet, or the last one is over.
    stage_reset(stage, {});
    CaptionLayout layout;
    input_wait_frame();
    layout_cutscene_caption(words, layout);
    for(uint8_t step = FADE_STEPS; step--;)
        for(uint8_t frame = 0; frame < CAPTION_FADE_FRAMES; ++frame)
            if(!caption_frame(words, layout, step))
                return false;
    // A press from before the words could be read is not remembered.
    stage_show_prompt(stage);
    while(!stage.continued)
        if(!caption_frame(words, layout, 0))
            return false;
    for(uint8_t step = 1; step <= FADE_STEPS; ++step)
        for(uint8_t frame = 0; frame < CAPTION_FADE_FRAMES; ++frame)
            if(!caption_frame(words, layout, step))
                return false;
    return true;
}

void cutscene_show_prompt() {
    stage_show_prompt(stage);
}

bool cutscene_continued() {
    return stage.continued;
}

void cutscene_leave_player(TilePos at, DIRECTION facing) {
    game.player = {(uint16_t)(at.x * TILE), (uint16_t)(at.y * TILE), facing, 0};
    game.previous_player_tile = at;
}

RPG_NOINLINE void cutscene_play(CUTSCENE scene) {
    if(scene == CUTSCENE_NONE)
        return;
    // A scene borrows the area, its dimensions and the animation clock, which draw it.
    uint8_t area = game.area;
    MapDimensions dimensions = game.dimensions;
    uint16_t ticks = game.ticks;

    bool finished = true;
    skip_prompt = false;
    input_sync();
    ::new (&runtime_workspace.cutscene) CutsceneStage;
    cutscene_playing = true;
    switch(scene) {
        case CUTSCENE_BRIDGE:
            finished = cutscene_bridge();
            break;
        case CUTSCENE_CROSSING:
            finished = cutscene_crossing();
            break;
        case CUTSCENE_MADNESS:
            finished = cutscene_madness();
            break;
        case CUTSCENE_GIANT:
            finished = cutscene_giant();
            break;
        case CUTSCENE_KING_SLIME:
            finished = cutscene_king_slime();
            break;
        case CUTSCENE_BREAKOUT:
            finished = cutscene_breakout();
            break;
        case CUTSCENE_SLIME_AGAIN:
            finished = cutscene_slime_again();
            break;
        case CUTSCENE_RAT_RAMPAGE:
            finished = cutscene_rat_rampage();
            break;
        case CUTSCENE_SEAL_ARRIVAL:
            finished = cutscene_seal_arrival();
            break;
        case CUTSCENE_CROSSING_AFTER:
            finished = cutscene_crossing_after();
            break;
        case CUTSCENE_OPENING:
            finished = cutscene_opening();
            break;
        case CUTSCENE_MINE_MARK:
        case CUTSCENE_RUIN_SLIME:
            finished = cutscene_mark(scene == CUTSCENE_RUIN_SLIME);
            break;
        case CUTSCENE_RUBBING:
            finished = cutscene_rubbing();
            break;
        case CUTSCENE_FORGING:
            finished = cutscene_forging();
            break;
        case CUTSCENE_COPIES_TAKEN:
            finished = cutscene_copies_taken();
            break;
        case CUTSCENE_CHAINS_DESCENT:
        case CUTSCENE_CHAINS_REUNION:
            finished = cutscene_chains(scene == CUTSCENE_CHAINS_REUNION);
            break;
        case CUTSCENE_MIRROR:
            finished = cutscene_mirror();
            break;
        case CUTSCENE_MOON_HUNT:
            finished = cutscene_moon_hunt();
            break;
        case CUTSCENE_FORD:
            finished = cutscene_ford();
            break;
        case CUTSCENE_FORD_BITE:
            finished = cutscene_ford_bite();
            break;
        case CUTSCENE_FORD_WITNESS:
            finished = cutscene_ford_witness();
            break;
        case CUTSCENE_BRIAR:
            finished = cutscene_briar();
            break;
        case CUTSCENE_BELL:
            finished = cutscene_bell();
            break;
        case CUTSCENE_BELL_FAREWELL:
            finished = cutscene_bell_farewell();
            break;
        case CUTSCENE_KNIGHT:
            finished = cutscene_knight();
            break;
        case CUTSCENE_KNIGHT_DOWN:
            finished = cutscene_knight_down();
            break;
        case CUTSCENE_HOUR:
            finished = cutscene_hour();
            break;
        case CUTSCENE_HOUR_FIGHT:
            finished = cutscene_hour_fight();
            break;
        case CUTSCENE_HOUR_RESTORED:
            finished = cutscene_hour_restored();
            break;
        case CUTSCENE_SHIP:
            finished = cutscene_ship();
            break;
        case CUTSCENE_SHIP_FAREWELL:
            finished = cutscene_ship_farewell();
            break;
        case CUTSCENE_FAMILIAR_ESCAPE:
            finished = cutscene_familiar_escape();
            break;
        case CUTSCENE_FAMILIAR_NEST:
            finished = cutscene_familiar_nest();
            break;
        case CUTSCENE_FAMILIAR_AFTER:
            finished = cutscene_familiar_after();
            break;
        case CUTSCENE_PRACTICE:
            finished = cutscene_practice();
            break;
        case CUTSCENE_ROSE_HOUSE:
            finished = cutscene_rose_house();
            break;
        case CUTSCENE_ROSE_FIELD:
            finished = cutscene_rose_field();
            break;
        case CUTSCENE_ROSE_ACT:
            finished = cutscene_rose_act();
            break;
        case CUTSCENE_ROSE_AGNES:
            finished = cutscene_rose_agnes();
            break;
        case CUTSCENE_ROSE_FINALE:
            finished = cutscene_rose_finale();
            break;
        case CUTSCENE_ROSE_AFTER:
            finished = cutscene_rose_after();
            break;
        case CUTSCENE_BERTRAM_TALE:
            finished = cutscene_bertram_tale();
            break;
        case CUTSCENE_BERTRAM_FALL:
            finished = cutscene_bertram_fall();
            break;
        case CUTSCENE_BERTRAM_LUNCH:
            finished = cutscene_bertram_lunch();
            break;
        case CUTSCENE_BERTRAM_VERSE:
            finished = cutscene_bertram_verse();
            break;
        case CUTSCENE_BERTRAM_STORY:
            finished = cutscene_bertram_story();
            break;
        case CUTSCENE_BERTRAM_TRUTH:
            finished = cutscene_bertram_truth();
            break;
        case CUTSCENE_BURGLAR_VISIT:
            finished = cutscene_burglar_visit();
            break;
        case CUTSCENE_BURGLAR_WATCH:
            finished = cutscene_burglar_watch();
            break;
        case CUTSCENE_BURGLAR_DINNER:
            finished = cutscene_burglar_dinner();
            break;
        case CUTSCENE_BURGLAR_CART:
            finished = cutscene_burglar_cart();
            break;
        case CUTSCENE_BURGLAR_FLOOD:
            finished = cutscene_burglar_flood();
            break;
        case CUTSCENE_BURGLAR_PAID:
            finished = cutscene_burglar_paid();
            break;
        case CUTSCENE_BURGLAR_CAUGHT:
            finished = cutscene_burglar_caught();
            break;
        case CUTSCENE_BURGLAR_ROUNDS:
            finished = cutscene_burglar_rounds();
            break;
        default:
            break;
    }
    cutscene_playing = false;
    if(!finished) {
        sfx_play(SFX_NONE);
        avm_audio_stop_sfx();
        draw_fade(FADE_STEPS);
        avm_display(true);
    }
    // Every scene ends on black, with the world not yet back on the screen.
    world_hide();

    game.area = area;
    game.dimensions = dimensions;
    game.ticks = ticks;
    // The stage overwrote the runtime workspace, as a battle does.
    resume_exploration_workspace();
    quest_resume_after_battle();
    world_reclaim_workspace();
    input_sync();
    // The story records the scene once the world and its quests are whole again.
    story_cutscene_played(scene);
}
