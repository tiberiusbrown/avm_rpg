// The stone guardian's two scenes, drawn over the frozen exploration view. A scene borrows the
// frame the way dialog does: the world stands still, and only the rocks and the overlay change.
#include "stone_guardian.h"

#include "overlay.h"
#include "runtime_workspace.h"

#include <avm.h>

namespace {

constexpr uint8_t SHAKE_FRAMES = 40, GATHER_FRAMES = 32, FORM_FRAMES = 16, STAND_FRAMES = 20;
constexpr uint8_t ROCK_COUNT = LANDSLIDE_ROCK_ROWS * LANDSLIDE.width;
// The view leans a tile south, so that more of the rock shows below the traveler. The terrain
// window reaches a tile beyond the view.
constexpr uint8_t LEAN = TILE;
static_assert(LEAN <= SHAKE_FRAMES, "the view leans over as the rocks shake");

// The screen position of a world pixel on the frozen view.
int16_t screen_x(uint8_t tile) {
    return (int16_t)((uint16_t)tile * TILE - camera.x);
}

int16_t screen_y(uint8_t tile) {
    return (int16_t)((uint16_t)tile * TILE - camera.y);
}

// The rock tiles as the map shows them, taken before the cells are cleared. Cells outside the
// terrain window are far out of view, and fly in as small stones.
struct Rocks {
    uint8_t tile[ROCK_COUNT];
};

TilePos rock_cell(uint8_t rock) {
    return {LANDSLIDE.origin.area, (uint8_t)(LANDSLIDE.origin.x + (rock & 1)),
            (uint8_t)(LANDSLIDE.origin.y + 1 + rock / 2)};
}

// Takes the rocks off the terrain, so that the scene can draw them as they move.
RPG_NOINLINE void lift_rocks(Rocks& rocks) {
    for(uint8_t rock = 0; rock < ROCK_COUNT; ++rock) {
        TilePos const cell = rock_cell(rock);
        uint8_t const shown = cached_tile(cell);
        rocks.tile[rock] = shown == TILE_OUTSIDE ? TILE_ROCK_SMALL : shown;
        set_tile(cell, (rock & 3) == 3 ? TILE_GRASS_59 : TILE_GRASS_0A);
    }
}

// One frame of the shaking: each row of rock jolts a pixel against the rows beside it, harder as
// the scene goes on.
RPG_NOINLINE void shake_frame(Rocks const& rocks, uint8_t frame) {
    input_wait_frame();
    if(frame < LEAN)
        ++camera.y;
    rpg_render_world();
    avm_set_sprite(tileset_sprites(TILESET_WORLD));
    uint8_t const reach = frame < SHAKE_FRAMES / 2 ? 1 : 2;
    for(uint8_t rock = 0; rock < ROCK_COUNT; ++rock) {
        TilePos const cell = rock_cell(rock);
        int8_t const jolt = ((frame >> 1) + (rock >> 1)) & 1 ? reach : -reach;
        int16_t const y = screen_y(cell.y);
        if(y < 64 && y > -TILE)
            avm_draw_overwrite((int16_t)(screen_x(cell.x) + jolt), y, rocks.tile[rock]);
    }
    avm_display(true);
}

// One frame of the gathering: every rock crosses from its cell toward the guardian's, the lower
// ones setting out later.
RPG_NOINLINE void gather_frame(Rocks const& rocks, TilePos at, uint8_t frame) {
    input_wait_frame();
    rpg_render_world();
    avm_set_sprite(tileset_sprites(TILESET_WORLD));
    for(uint8_t rock = 0; rock < ROCK_COUNT; ++rock) {
        TilePos const cell = rock_cell(rock);
        uint8_t const start = rock;
        if(frame >= (uint8_t)(start + GATHER_FRAMES - ROCK_COUNT))
            continue;
        // Sixteenths of the way there.
        int8_t const along =
            frame <= start ? 0 : (int8_t)((uint16_t)(frame - start) * 16 /
                                          (GATHER_FRAMES - ROCK_COUNT));
        int16_t const from_x = screen_x(cell.x), from_y = screen_y(cell.y);
        int16_t const x = (int16_t)(from_x + (screen_x(at.x) - from_x) * along / 16);
        int16_t const y = (int16_t)(from_y + (screen_y(at.y) - from_y) * along / 16);
        if(y < 64 && y > -TILE)
            avm_draw_self_masked(x, y, rocks.tile[rock]);
    }
    avm_display(true);
}

// Shows one overlay frame on a tile for a number of frames, jolting the view of it by turns with a
// second frame.
RPG_NOINLINE void hold(TilePos at, uint8_t first, uint8_t second, uint8_t frames) {
    for(uint8_t frame = 0; frame < frames; ++frame) {
        input_wait_frame();
        overlay_clear();
        set_overlay(at, (frame >> 2) & 1 ? second : first);
        rpg_render_world();
        avm_display(true);
    }
}

// Moves the view a pixel a frame with the guardian standing in it.
RPG_NOINLINE void lean(TilePos at, int8_t step) {
    for(uint8_t frame = 0; frame < LEAN; ++frame) {
        camera.y = (uint16_t)(camera.y + step);
        hold(at, step > 0 ? OVERLAY_GUARDIAN : OVERLAY_EMPTY,
             step > 0 ? OVERLAY_GUARDIAN : OVERLAY_EMPTY, 1);
    }
}

} // namespace

RPG_NOINLINE void stone_guardian_rise(TilePos at) {
    Rocks rocks;
    lift_rocks(rocks);
    sfx_play(SFX_GUARDIAN_STIR);
    for(uint8_t frame = 0; frame < SHAKE_FRAMES; ++frame)
        shake_frame(rocks, frame);
    sfx_play(SFX_GUARDIAN_RISE);
    for(uint8_t frame = 0; frame < GATHER_FRAMES; ++frame)
        gather_frame(rocks, at, frame);
    hold(at, OVERLAY_GUARDIAN_RUBBLE, OVERLAY_GUARDIAN_GATHERING, FORM_FRAMES);
    hold(at, OVERLAY_GUARDIAN_GATHERING, OVERLAY_GUARDIAN, FORM_FRAMES);
    // The battle fades out from this view, with the guardian standing.
    hold(at, OVERLAY_GUARDIAN, OVERLAY_GUARDIAN, STAND_FRAMES);
}

RPG_NOINLINE void stone_guardian_crumble(TilePos at) {
    lean(at, 1);
    hold(at, OVERLAY_GUARDIAN, OVERLAY_GUARDIAN, STAND_FRAMES);
    sfx_play(SFX_GUARDIAN_CRUMBLE);
    hold(at, OVERLAY_GUARDIAN, OVERLAY_GUARDIAN_GATHERING, FORM_FRAMES);
    hold(at, OVERLAY_GUARDIAN_GATHERING, OVERLAY_GUARDIAN_RUBBLE, FORM_FRAMES);
    hold(at, OVERLAY_GUARDIAN_RUBBLE, OVERLAY_GUARDIAN_RUBBLE, STAND_FRAMES);
    lean(at, -1);
    input_sync();
}
