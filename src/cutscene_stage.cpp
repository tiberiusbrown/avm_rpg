#include "cutscene_stage.h"

#include <string.h>

// A burst shows four frames of three ticks each. A flash is a blink: its duration of three frames
// presents two white ones.
static constexpr uint8_t BURST_FRAMES = 12, FLASH_FRAMES = 3;

static uint16_t clamped(int16_t value, int16_t limit) {
    if(value < 0)
        return 0;
    if(limit < 0)
        limit = 0;
    return (uint16_t)(value > limit ? limit : value);
}

void stage_reset(CutsceneStage& stage, Camera camera) {
    memset(&stage, 0, sizeof(stage));
    stage.camera = camera;
    stage.window_x = stage.window_y = UINT8_MAX;
}

Camera stage_focus(MapDimensions map, TilePos focus) {
    int16_t x = (int16_t)(focus.x * TILE + TILE / 2 - CUTSCENE_VIEW_WIDTH / 2);
    int16_t y = (int16_t)(focus.y * TILE + TILE / 2 - CUTSCENE_VIEW_HEIGHT / 2);
    return {clamped(x, (int16_t)(map.width_tiles * TILE - CUTSCENE_VIEW_WIDTH)),
            clamped(y, (int16_t)(map.height_tiles * TILE - CUTSCENE_VIEW_HEIGHT))};
}

Camera stage_dialog_view(Camera camera, uint8_t covered) {
    // Two thirds of the covered rows, so a subject in the middle of the view rises clear of both
    // the panel and the speaker's name above it. Moving less than the panel covers keeps the
    // uncovered rows on the map.
    camera.y = (uint16_t)(camera.y + (uint16_t)(covered * 2) / 3);
    return camera;
}

void stage_pan(CutsceneStage& stage, Camera to, uint16_t frames) {
    stage.pan = {stage.camera, to, 0, frames};
    if(!frames)
        stage.camera = to;
}

bool stage_panning(CutsceneStage const& stage) {
    return stage.pan.age < stage.pan.frames;
}

// A pan measures its progress in 1024 parts: fine enough that a slow pan steps evenly, and small
// enough that its easing curve is computed exactly in 32 bits.
static constexpr uint8_t PAN_SHIFT = 10;
static constexpr uint16_t PAN_PARTS = 1u << PAN_SHIFT;

// The pixel nearest to the way from `from` to `to` at `weight` parts.
static uint16_t between(uint16_t from, uint16_t to, uint16_t weight) {
    int32_t distance = (int16_t)(to - from);
    return (uint16_t)(from + (int16_t)((distance * weight + PAN_PARTS / 2) >> PAN_SHIFT));
}

static RPG_NOINLINE void pan_step(CutsceneStage& stage) {
    CutscenePan& pan = stage.pan;
    ++pan.age;
    // Smoothstep, 3t^2 - 2t^3. Rounding only the final result keeps the camera from ever
    // stepping back.
    uint16_t t = (uint16_t)(((uint32_t)pan.age << PAN_SHIFT) / pan.frames);
    uint16_t weight = (uint16_t)((uint32_t)t * t * (uint16_t)(3 * PAN_PARTS - 2 * t) >>
                                 (2 * PAN_SHIFT));
    stage.camera = {between(pan.from.x, pan.to.x, weight), between(pan.from.y, pan.to.y, weight)};
}

void stage_place(CutsceneActor& actor, uint8_t row, TilePos at, DIRECTION facing,
                 CUTSCENE_ARRIVAL arrival) {
    actor = {};
    actor.x = (uint16_t)(at.x * TILE);
    actor.y = (uint16_t)(at.y * TILE);
    actor.goal_x = at.x;
    actor.goal_y = at.y;
    actor.row = row;
    actor.facing = facing;
    actor.flags = CUTSCENE_ACTOR_PRESENT;
    actor.arrival = arrival;
    actor.age = arrival == CUTSCENE_ARRIVE_NOW ? CUTSCENE_ARRIVAL_FRAMES : 0;
}

void stage_walk(CutsceneActor& actor, TilePos to, uint8_t pace, CUTSCENE_WALK walk) {
    if(!(actor.flags & CUTSCENE_ACTOR_PRESENT))
        return;
    actor.goal_x = to.x;
    actor.goal_y = to.y;
    actor.pace = pace ? pace : 1;
    actor.flags = (uint8_t)(CUTSCENE_ACTOR_PRESENT | CUTSCENE_ACTOR_WALKING |
                            (walk << CUTSCENE_ACTOR_WALK_SHIFT));
}

bool stage_busy(CutsceneStage const& stage) {
    for(auto const& actor : stage.actors)
        if((actor.flags & CUTSCENE_ACTOR_PRESENT) &&
           ((actor.flags & CUTSCENE_ACTOR_WALKING) || actor.age < CUTSCENE_ARRIVAL_FRAMES))
            return true;
    return false;
}

uint8_t stage_free_actor(CutsceneStage const& stage) {
    for(uint8_t i = 0; i < CUTSCENE_ACTORS; ++i)
        if(!stage.actors[i].flags)
            return i;
    return CUTSCENE_ACTORS;
}

uint8_t stage_actor_count(CutsceneStage const& stage) {
    uint8_t count = 0;
    for(auto const& actor : stage.actors)
        if(actor.flags)
            ++count;
    return count;
}

bool stage_clear(CutsceneStage const& stage, TilePos at) {
    uint16_t x = (uint16_t)(at.x * TILE), y = (uint16_t)(at.y * TILE);
    for(auto const& actor : stage.actors) {
        // Two tile-sized squares overlap when they are less than a tile apart on both axes.
        if(actor.flags && (uint16_t)(actor.x - x + TILE - 1) < 2 * TILE - 1 &&
           (uint16_t)(actor.y - y + TILE - 1) < 2 * TILE - 1)
            return false;
    }
    return true;
}

bool stage_actor_visible(CutsceneActor const& actor) {
    if(!(actor.flags & CUTSCENE_ACTOR_PRESENT) || actor.row == WRECK_ROW)
        return false;
    if(actor.age >= CUTSCENE_ARRIVAL_FRAMES)
        return true;
    switch(actor.arrival) {
        case CUTSCENE_ARRIVE_FLASH:
        case CUTSCENE_ARRIVE_LIGHTNING:
            return actor.age >= 6;
        case CUTSCENE_ARRIVE_SMOKE:
            return actor.age >= 8;
        case CUTSCENE_ARRIVE_VORTEX:
            return actor.age >= 18;
        case CUTSCENE_ARRIVE_BLINK:
            // A flicker that shows more often the longer it lasts.
            return ((uint8_t)(actor.age * 13) & (CUTSCENE_ARRIVAL_FRAMES - 1)) < actor.age;
        default:
            return true;
    }
}

void stage_effect(CutsceneEffect& effect, CUTSCENE_EFFECT_KIND kind, TilePos at, uint8_t duration) {
    if(!duration && kind == CUTSCENE_EFFECT_BURST)
        duration = BURST_FRAMES;
    if(!duration && kind == CUTSCENE_EFFECT_FLASH)
        duration = FLASH_FRAMES;
    effect = {(uint16_t)(at.x * TILE + TILE / 2), (uint16_t)(at.y * TILE + TILE / 2), kind, 0,
              duration};
}

// One pixel of the walk, on the leg that comes first until it is done. Arriving ends the walk.
static RPG_NOINLINE void walk_step(CutsceneActor& actor) {
    uint16_t goal_x = (uint16_t)(actor.goal_x * TILE), goal_y = (uint16_t)(actor.goal_y * TILE);
    bool slide = (actor.flags >> CUTSCENE_ACTOR_WALK_SHIFT) & CUTSCENE_WALK_SLIDE;
    bool down_first =
        (actor.flags >> CUTSCENE_ACTOR_WALK_SHIFT) & CUTSCENE_WALK_DOWN_FIRST;
    if(actor.x != goal_x && !(down_first && actor.y != goal_y)) {
        bool east = actor.x < goal_x;
        if(!slide)
            actor.facing = east ? EAST : WEST;
        actor.x = (uint16_t)(east ? actor.x + 1 : actor.x - 1);
    } else if(actor.y != goal_y) {
        bool south = actor.y < goal_y;
        if(!slide)
            actor.facing = south ? SOUTH : NORTH;
        actor.y = (uint16_t)(south ? actor.y + 1 : actor.y - 1);
    }
    if(actor.x != goal_x || actor.y != goal_y)
        return;
    if((actor.flags >> CUTSCENE_ACTOR_WALK_SHIFT) & CUTSCENE_WALK_LEAVE)
        actor.flags = 0;
    else
        actor.flags &= (uint8_t)~CUTSCENE_ACTOR_WALKING;
}

void stage_show_prompt(CutsceneStage& stage) {
    if(stage.prompt)
        return;
    stage.prompt = 1;
    stage.continued = false;
}

uint8_t stage_prompt_frame(CutsceneStage const& stage) {
    return stage.prompt > PROMPT_BLINK_FRAMES;
}

void stage_press(CutsceneStage& stage) {
    if(!stage.prompt)
        return;
    stage.prompt = 0;
    stage.continued = true;
}

void stage_step(CutsceneStage& stage) {
    ++stage.clock;
    if(stage.prompt)
        stage.prompt = (uint8_t)(stage.prompt % (2 * PROMPT_BLINK_FRAMES) + 1);
    if(stage_panning(stage))
        pan_step(stage);
    for(auto& actor : stage.actors) {
        if(!(actor.flags & CUTSCENE_ACTOR_PRESENT))
            continue;
        if(actor.age < CUTSCENE_ARRIVAL_FRAMES)
            ++actor.age;
        else if((actor.flags & CUTSCENE_ACTOR_WALKING) && !(stage.clock % actor.pace))
            walk_step(actor);
    }
    for(auto& effect : stage.effects) {
        if(effect.kind == CUTSCENE_EFFECT_NONE)
            continue;
        if(effect.age < UINT8_MAX)
            ++effect.age;
        if(effect.duration && effect.age >= effect.duration)
            effect.kind = CUTSCENE_EFFECT_NONE;
    }
}
