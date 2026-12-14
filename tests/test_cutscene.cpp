// The shared cutscene stage: camera framing and pans, actor walks and arrivals, and effects.
#include "cutscene_stage.h"
#include "map_positions.h"
#include "world_assets.h"

#include <stdio.h>
#include <stdlib.h>

static unsigned checks;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

static CutsceneStage stage;

static constexpr MapDimensions MAP{30, 14};
static constexpr uint8_t AREA = 3;

static void framing() {
    // A tile in the open is centered.
    Camera camera = stage_focus(MAP, {AREA, 19, 6});
    CHECK(camera.x == 19 * TILE + TILE / 2 - 64 && camera.y == 6 * TILE + TILE / 2 - 32);
    // Near an edge the view stays on the map.
    camera = stage_focus(MAP, {AREA, 0, 0});
    CHECK(camera.x == 0 && camera.y == 0);
    camera = stage_focus(MAP, {AREA, 29, 13});
    CHECK(camera.x == 30 * TILE - 128 && camera.y == 14 * TILE - 64);
    // A map smaller than the view holds it at the corner.
    camera = stage_focus({4, 2}, {AREA, 2, 1});
    CHECK(camera.x == 0 && camera.y == 0);

    // The dialog panel pushes the view down, further the more it covers, and the rows it leaves
    // uncovered stay on the map even from the bottom edge.
    camera = stage_focus(MAP, {AREA, 19, 13});
    uint16_t last = camera.y;
    for(uint8_t rows = 0; rows <= 31; ++rows) {
        Camera covered = stage_dialog_view(camera, rows);
        CHECK(covered.x == camera.x && covered.y >= last && covered.y - camera.y <= rows);
        CHECK(covered.y + (64 - rows) <= MAP.height_tiles * TILE);
        last = covered.y;
    }
    CHECK(stage_dialog_view(camera, 0).y == camera.y && last > camera.y);
}

static void pans() {
    Camera from{10, 100}, to{250, 20};
    stage_reset(stage, from);
    CHECK(!stage_panning(stage));
    stage_pan(stage, to, 120);
    CHECK(stage_panning(stage) && stage.camera.x == from.x && stage.camera.y == from.y);

    // The camera moves steadily from one point to the other, easing at both ends, and arrives
    // exactly.
    Camera last = stage.camera;
    uint16_t fastest = 0, first = 0, final = 0;
    for(unsigned frame = 0; frame < 120; ++frame) {
        CHECK(stage_panning(stage));
        stage_step(stage);
        CHECK(stage.camera.x >= last.x && stage.camera.x <= to.x);
        CHECK(stage.camera.y <= last.y && stage.camera.y >= to.y);
        uint16_t step = (uint16_t)(stage.camera.x - last.x);
        if(step > fastest)
            fastest = step;
        if(frame < 10)
            first = (uint16_t)(first + step);
        if(frame >= 110)
            final = (uint16_t)(final + step);
        last = stage.camera;
    }
    CHECK(!stage_panning(stage) && stage.camera.x == to.x && stage.camera.y == to.y);
    CHECK(fastest >= 2 && fastest <= 4);
    CHECK(first < 10 && final < 10);
    stage_step(stage);
    CHECK(stage.camera.x == to.x && stage.camera.y == to.y);

    // A pan of no frames jumps.
    stage_pan(stage, from, 0);
    CHECK(!stage_panning(stage) && stage.camera.x == from.x && stage.camera.y == from.y);

    // The longest pan across the largest map neither overflows nor overshoots.
    stage_reset(stage, {0, 0});
    Camera far{MAX_MAP_WIDTH * TILE - 128, MAX_MAP_HEIGHT * TILE - 64};
    stage_pan(stage, far, 60000);
    uint16_t previous = 0;
    for(unsigned frame = 0; frame < 60000; ++frame) {
        stage_step(stage);
        CHECK(stage.camera.x >= previous && stage.camera.x <= far.x);
        previous = stage.camera.x;
    }
    CHECK(stage.camera.x == far.x && stage.camera.y == far.y);
}

// Runs the stage until no actor is arriving or walking, and returns the frames it took.
static unsigned walk_to_rest() {
    unsigned frames = 0;
    while(stage_busy(stage)) {
        stage_step(stage);
        CHECK(++frames < 2000);
    }
    return frames;
}

static void walks() {
    stage_reset(stage, {0, 0});
    CHECK(stage_free_actor(stage) == 0 && !stage_busy(stage));
    CutsceneActor& actor = stage.actors[0];
    stage_place(actor, 23, {AREA, 5, 5}, SOUTH, CUTSCENE_ARRIVE_NOW);
    CHECK(stage_actor_visible(actor) && !stage_busy(stage) && stage_free_actor(stage) == 1);
    CHECK(actor.x == 5 * TILE && actor.y == 5 * TILE && actor.facing == SOUTH);

    // Across first: east, then north, one pixel every other frame, facing the way it goes.
    stage_walk(actor, {AREA, 8, 3}, 2, CUTSCENE_WALK_STAY);
    unsigned frames = 0;
    bool turned = false;
    while(stage_busy(stage)) {
        uint16_t x = actor.x, y = actor.y;
        stage_step(stage);
        ++frames;
        unsigned moved = (actor.x != x) + (actor.y != y);
        CHECK(moved <= 1);
        if(actor.y != y) {
            CHECK(actor.x == 8 * TILE && actor.facing == NORTH);
            turned = true;
        } else if(actor.x != x) {
            CHECK(!turned && actor.facing == EAST);
        }
        CHECK(frames < 400);
    }
    CHECK(actor.x == 8 * TILE && actor.y == 3 * TILE);
    CHECK(frames >= 2 * 5 * TILE - 1 && frames <= 2 * 5 * TILE + 1);
    CHECK(actor.flags == CUTSCENE_ACTOR_PRESENT);

    // Down first: south, then west.
    stage_walk(actor, {AREA, 6, 4}, 1, CUTSCENE_WALK_DOWN_FIRST);
    stage_step(stage);
    CHECK(actor.x == 8 * TILE && actor.y == 3 * TILE + 1 && actor.facing == SOUTH);
    walk_to_rest();
    CHECK(actor.x == 6 * TILE && actor.y == 4 * TILE && actor.facing == WEST);

    // A walk to where the actor stands ends at once.
    stage_walk(actor, {AREA, 6, 4}, 1, CUTSCENE_WALK_STAY);
    CHECK(walk_to_rest() == 1);

    // A blast carries Malrec backward, still watching its source.
    stage_walk(actor, {AREA, 7, 4}, 2, CUTSCENE_WALK_SLIDE);
    while(stage_busy(stage)) {
        stage_step(stage);
        CHECK(actor.facing == WEST);
    }
    CHECK(actor.x == 7 * TILE);
    stage_walk(actor, {AREA, 6, 4}, 1, CUTSCENE_WALK_STAY);
    walk_to_rest();

    // Leaving frees the slot on arrival.
    stage_walk(actor, {AREA, 7, 4}, 1, CUTSCENE_WALK_LEAVE);
    CHECK(walk_to_rest() == TILE);
    CHECK(!actor.flags && !stage_actor_visible(actor) && stage_free_actor(stage) == 0);

    // A free slot takes no walk.
    stage_walk(actor, {AREA, 1, 1}, 1, CUTSCENE_WALK_STAY);
    CHECK(!actor.flags && !stage_busy(stage));

    // Every slot taken leaves none free.
    for(auto& each : stage.actors)
        stage_place(each, 16, {AREA, 1, 1}, SOUTH, CUTSCENE_ARRIVE_NOW);
    CHECK(stage_free_actor(stage) == CUTSCENE_ACTORS);
}

static void arrivals() {
    for(uint8_t style = CUTSCENE_ARRIVE_FLASH; style < CUTSCENE_ARRIVAL_COUNT; ++style) {
        stage_reset(stage, {0, 0});
        CutsceneActor& actor = stage.actors[0];
        stage_place(actor, 16, {AREA, 5, 5}, SOUTH, (CUTSCENE_ARRIVAL)style);
        stage_walk(actor, {AREA, 6, 5}, 1, CUTSCENE_WALK_LEAVE);
        // Hidden at first, and standing until it has arrived.
        CHECK(!stage_actor_visible(actor) && stage_busy(stage));
        bool shown = false;
        for(uint8_t frame = 0; frame < CUTSCENE_ARRIVAL_FRAMES; ++frame) {
            stage_step(stage);
            shown |= stage_actor_visible(actor);
            CHECK(actor.x == 5 * TILE);
        }
        CHECK(shown && stage_actor_visible(actor));
        stage_step(stage);
        CHECK(actor.x == 5 * TILE + 1);
        walk_to_rest();
        CHECK(!actor.flags);
    }
}

static void effects() {
    stage_reset(stage, {0, 0});
    stage_effect(stage.effects[0], CUTSCENE_EFFECT_SWIRL, {AREA, 2, 3}, 0);
    stage_effect(stage.effects[1], CUTSCENE_EFFECT_BURST, {AREA, 2, 3}, 0);
    stage_effect(stage.effects[2], CUTSCENE_EFFECT_FLASH, {AREA, 2, 3}, 0);
    stage_effect(stage.effects[3], CUTSCENE_EFFECT_CASCADE, {AREA, 2, 3}, 40);
    CHECK(stage.effects[0].x == 2 * TILE + TILE / 2 && stage.effects[0].y == 3 * TILE + TILE / 2);
    // Effects do not hold up a script that waits for the actors.
    CHECK(!stage_busy(stage));
    for(unsigned frame = 1; frame <= 600; ++frame) {
        stage_step(stage);
        // A flash is a blink, a burst is short, and a timed effect ends on time.
        CHECK((stage.effects[2].kind != CUTSCENE_EFFECT_NONE) == (frame < 3));
        CHECK((stage.effects[1].kind != CUTSCENE_EFFECT_NONE) == (frame < 12));
        CHECK((stage.effects[3].kind != CUTSCENE_EFFECT_NONE) == (frame < 40));
        // An open-ended effect lasts, and its age does not wrap round to its start.
        CHECK(stage.effects[0].kind == CUTSCENE_EFFECT_SWIRL);
        CHECK(stage.effects[0].age == (frame < 255 ? frame : 255));
    }
    CHECK(stage.clock == 600);
}

static void crowds() {
    stage_reset(stage, {0, 0});
    TilePos here{AREA, 5, 5};
    CHECK(stage_actor_count(stage) == 0 && stage_clear(stage, here));
    stage_place(stage.actors[3], 16, here, SOUTH, CUTSCENE_ARRIVE_BLINK);
    // An arriving actor takes its tile before it shows.
    CHECK(stage_actor_count(stage) == 1 && !stage_clear(stage, here));
    // Neighbouring tiles are clear until an actor walks into them.
    for(TilePos beside : {TilePos{AREA, 4, 5}, TilePos{AREA, 6, 5}, TilePos{AREA, 5, 4},
                          TilePos{AREA, 5, 6}, TilePos{AREA, 6, 6}})
        CHECK(stage_clear(stage, beside));
    stage_walk(stage.actors[3], {AREA, 7, 5}, 1, CUTSCENE_WALK_STAY);
    for(unsigned frame = 0; frame < CUTSCENE_ARRIVAL_FRAMES + 1; ++frame)
        stage_step(stage);
    CHECK(!stage_clear(stage, here) && !stage_clear(stage, {AREA, 6, 5}));
    walk_to_rest();
    CHECK(stage_clear(stage, here) && !stage_clear(stage, {AREA, 7, 5}));
    // A tile at the map's edge is not blocked by an actor far away.
    CHECK(stage_clear(stage, {AREA, 0, 0}));
}

static void prompts() {
    stage_reset(stage, {0, 0});
    // Without a button, a press does nothing and is not remembered.
    CHECK(!stage.prompt && !stage.continued);
    stage_press(stage);
    stage_step(stage);
    CHECK(!stage.prompt && !stage.continued);

    // The button blinks between its two frames until A answers it.
    stage_show_prompt(stage);
    for(unsigned frame = 0; frame < 600; ++frame) {
        CHECK(stage.prompt && !stage.continued);
        CHECK(stage_prompt_frame(stage) == (frame / PROMPT_BLINK_FRAMES) % 2);
        // Showing a button that already shows leaves its blink alone.
        stage_show_prompt(stage);
        stage_step(stage);
    }
    // Effects and actors do not wait on the button.
    CHECK(stage.clock == 601);
    stage_press(stage);
    CHECK(!stage.prompt && stage.continued);
    stage_step(stage);
    CHECK(!stage.prompt && stage.continued);
    // A new button waits afresh.
    stage_show_prompt(stage);
    CHECK(stage.prompt && !stage.continued);
}

// The opening cutscene's markers frame a view inside its chamber.
static void opening_markers() {
    MapDimensions chamber{RITUAL_WIDTH, RITUAL_HEIGHT};
    for(TilePos focus : {positions::RitualPanStart, positions::RitualReveal,
                         positions::RitualAltar, positions::RitualCircle}) {
        CHECK(focus.area == AREA_RITUAL);
        Camera camera = stage_focus(chamber, focus);
        CHECK(camera.x + 128 <= RITUAL_WIDTH * TILE && camera.y + 64 <= RITUAL_HEIGHT * TILE);
    }
    // The figure is in view where the first line is spoken, above the panel and to the right of
    // the portrait.
    Camera line = stage_dialog_view(stage_focus(chamber, positions::RitualReveal), 31);
    int x = positions::RitualCircle.x * TILE - line.x, y = positions::RitualCircle.y * TILE - line.y;
    CHECK(x >= 32 && x <= 128 - TILE && y >= 0 && y + TILE <= 22);
}

int main() {
    framing();
    pans();
    walks();
    arrivals();
    effects();
    crowds();
    prompts();
    opening_markers();
    printf("PASS cutscene stage: %u checks\n", checks);
}
