#include "cutscenes.h"

#include "ambient.h"
#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "overlay.h"

#include <avm.h>

// Malrec's practice sessions: now and then he tries for a dragon again, something else happens
// instead, and the rest of the spell spills into the burned marks outdoors, where the creatures
// that the traveler beat come back.

namespace {

constexpr TilePos CIRCLE = positions::RitualCircle;
constexpr uint8_t FIGURE_ROW = 31, RAT = 16, WOLF = 17, BAT = 18, SLIME = 22, SKELETON = 23;
// The wizard stands in the first actor slot, and what he summons takes the next ones.
constexpr uint8_t WIZARD = 0, SUMMONED = 1;
constexpr uint8_t SWIRL = 0, BURST = 1, FLASH = 2;

constexpr uint8_t MISHAPS = 8;
// The mishaps drawn in this round, so that none repeats until the round is used up.
// Unsaved: power-on starts a fresh round.
uint8_t seen_mishaps;

constexpr TilePos beside(int8_t x, int8_t y) {
    return {CIRCLE.area, (uint8_t)(CIRCLE.x + x), (uint8_t)(CIRCLE.y + y)};
}

// A small generator of the scene's own, so the scene leaves the game's random numbers alone.
uint8_t roll(uint16_t& seed, uint8_t count) {
    seed = ambient_hash(seed);
    return (uint8_t)(seed % count);
}

RPG_NOINLINE void boast(uint8_t line) {
    switch(line) {
        case 0:
            dialog::practice::dragon_tonight();
            break;
        case 1:
            dialog::practice::dragon_week();
            break;
        case 2:
            dialog::practice::dragon_chalk();
            break;
        case 3:
            dialog::practice::dragon_page();
            break;
        case 4:
            dialog::practice::dragon_stand_back();
            break;
        default:
            dialog::practice::dragon_charm();
    }
}

RPG_NOINLINE void shrug(uint8_t line) {
    switch(line) {
        case 0:
            dialog::practice::leftover_magic();
            break;
        case 1:
            dialog::practice::leftover_landed();
            break;
        case 2:
            dialog::practice::leftover_countryside();
            break;
        default:
            dialog::practice::leftover_quantity();
    }
}

// A crate arrives, and the dragon in it is a rat.
RPG_NOINLINE bool crate() {
    cutscene_place(SUMMONED, CRATE_ROW, beside(2, 0), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    cutscene_face(WIZARD, EAST);
    if(!cutscene_wait(45))
        return false;
    dialog::practice::crate();
    cutscene_place(SUMMONED, RAT, beside(2, 0), WEST, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(45))
        return false;
    dialog::practice::crate_rat();
    cutscene_walk(SUMMONED, beside(5, 0), 1, CUTSCENE_WALK_LEAVE);
    return cutscene_wait_actors();
}

// One slime, and then slimes all round him.
RPG_NOINLINE bool slimes() {
    cutscene_place(SUMMONED, SLIME, beside(2, 0), WEST, CUTSCENE_ARRIVE_FLASH);
    cutscene_face(WIZARD, EAST);
    if(!cutscene_wait(45))
        return false;
    dialog::practice::slime();
    cutscene_place(SUMMONED + 1, SLIME, beside(-2, 0), EAST, CUTSCENE_ARRIVE_BLINK);
    cutscene_face(WIZARD, WEST);
    if(!cutscene_wait(14))
        return false;
    cutscene_place(SUMMONED + 2, SLIME, beside(1, 0), WEST, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(14))
        return false;
    cutscene_place(SUMMONED + 3, SLIME, beside(-1, 0), EAST, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(14))
        return false;
    cutscene_place(SUMMONED + 4, SLIME, beside(3, 0), WEST, CUTSCENE_ARRIVE_BLINK);
    cutscene_face(WIZARD, SOUTH);
    if(!cutscene_wait(45))
        return false;
    dialog::practice::slimes();
    return true;
}

// A boulder that rolls at him, and backs him across the circle.
RPG_NOINLINE bool boulder() {
    cutscene_place(SUMMONED, BOULDER_ROW, beside(2, 0), SOUTH, CUTSCENE_ARRIVE_LIGHTNING);
    cutscene_face(WIZARD, EAST);
    if(!cutscene_wait(45))
        return false;
    dialog::practice::boulder();
    sfx_play(SFX_BOULDER_ROLL);
    cutscene_walk(SUMMONED, beside(-1, 0), 2, CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait(20))
        return false;
    cutscene_walk(WIZARD, beside(-3, 0), 2, CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait_actors())
        return false;
    dialog::practice::boulder_rolls();
    return true;
}

bool ring(uint8_t times) {
    for(uint8_t i = 0; i < times; ++i) {
        sfx_play(SFX_CRYSTAL_CHIME);
        cutscene_face(WIZARD, i & 1 ? WEST : EAST);
        if(!cutscene_wait(18))
            return false;
    }
    return true;
}

// A bell that hangs in the air beside him and will not stop.
RPG_NOINLINE bool bell() {
    cutscene_place(SUMMONED, BELL_ROW, beside(2, 0), EAST, CUTSCENE_ARRIVE_FLASH);
    if(!cutscene_wait(34) || !ring(3))
        return false;
    dialog::practice::bell();
    if(!ring(6))
        return false;
    dialog::practice::bell_louder();
    return true;
}

// Skeletons that answer the call, and then leave without a word.
RPG_NOINLINE bool skeletons() {
    cutscene_place(SUMMONED, SKELETON, beside(-2, 0), EAST, CUTSCENE_ARRIVE_FLASH);
    if(!cutscene_wait(14))
        return false;
    cutscene_place(SUMMONED + 1, SKELETON, beside(2, 0), WEST, CUTSCENE_ARRIVE_FLASH);
    if(!cutscene_wait(14))
        return false;
    cutscene_place(SUMMONED + 2, SKELETON, beside(3, 0), WEST, CUTSCENE_ARRIVE_FLASH);
    if(!cutscene_wait(45))
        return false;
    dialog::practice::skeletons();
    cutscene_walk(SUMMONED, beside(-5, 0), 2, CUTSCENE_WALK_LEAVE);
    cutscene_walk(SUMMONED + 1, beside(5, 0), 2, CUTSCENE_WALK_LEAVE);
    cutscene_walk(SUMMONED + 2, beside(6, 0), 2, CUTSCENE_WALK_LEAVE);
    cutscene_face(WIZARD, WEST);
    if(!cutscene_wait(24))
        return false;
    cutscene_face(WIZARD, EAST);
    if(!cutscene_wait(24))
        return false;
    cutscene_face(WIZARD, SOUTH);
    dialog::practice::skeletons_leave();
    return cutscene_wait_actors();
}

// A wolf that does not care to be summoned. It chases him out of one side of the view, and both
// come round again from the other.
RPG_NOINLINE bool wolf() {
    cutscene_place(SUMMONED, WOLF, beside(2, 0), WEST, CUTSCENE_ARRIVE_SMOKE);
    cutscene_face(WIZARD, EAST);
    if(!cutscene_wait(45))
        return false;
    dialog::practice::wolf();
    sfx_play(SFX_BITE);
    cutscene_walk(WIZARD, beside(-5, 0), 1);
    if(!cutscene_wait(8))
        return false;
    cutscene_walk(SUMMONED, beside(-5, 0), 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_place(WIZARD, FIGURE_ROW, beside(5, 0), WEST);
    cutscene_place(SUMMONED, WOLF, beside(7, 0), WEST);
    cutscene_walk(WIZARD, beside(-1, 0), 1);
    cutscene_walk(SUMMONED, beside(1, 0), 1);
    sfx_play(SFX_BITE);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(WIZARD, EAST);
    dialog::practice::wolf_sit();
    cutscene_walk(SUMMONED, beside(5, 0), 2, CUTSCENE_WALK_LEAVE);
    return cutscene_wait_actors();
}

// The spell strikes the one who casts it, and leaves him reeling.
RPG_NOINLINE bool lightning() {
    cutscene_place(WIZARD, FIGURE_ROW, CIRCLE, SOUTH, CUTSCENE_ARRIVE_LIGHTNING);
    if(!cutscene_wait(34))
        return false;
    cutscene_effect(BURST, CUTSCENE_EFFECT_BURST, CIRCLE);
    for(uint8_t turn = 0; turn < 12; ++turn) {
        cutscene_face(WIZARD, (DIRECTION)(turn & 3));
        if(!cutscene_wait(5))
            return false;
    }
    cutscene_face(WIZARD, SOUTH);
    dialog::practice::lightning();
    return true;
}

// A very small dragon.
RPG_NOINLINE bool bat() {
    cutscene_place(SUMMONED, BAT, beside(2, 0), WEST, CUTSCENE_ARRIVE_BLINK);
    cutscene_face(WIZARD, EAST);
    if(!cutscene_wait(40))
        return false;
    dialog::practice::bat();
    sfx_play(SFX_BAT_SQUEAK);
    // Up first, so it passes over his head.
    cutscene_walk(SUMMONED, beside(-2, -1), 1, CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait(40))
        return false;
    cutscene_face(WIZARD, WEST);
    if(!cutscene_wait_actors())
        return false;
    cutscene_walk(SUMMONED, beside(5, -1), 1, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(30))
        return false;
    cutscene_face(WIZARD, EAST);
    if(!cutscene_wait_actors())
        return false;
    // Shouted after it: dialog moves the view, and would hide the bat.
    dialog::practice::bat_leaves();
    return true;
}

// A mishap that this round has not drawn. A used-up round starts again with the one just shown
// already drawn, so none comes twice running.
RPG_NOINLINE bool mishap(uint16_t& seed) {
    uint8_t turn = roll(seed, MISHAPS);
    while(seen_mishaps & (1u << turn))
        turn = (uint8_t)((turn + 1) % MISHAPS);
    seen_mishaps |= (uint8_t)(1u << turn);
    if(seen_mishaps == (1u << MISHAPS) - 1)
        seen_mishaps = (uint8_t)(1u << turn);
    switch(turn) {
        case 0:
            return crate();
        case 1:
            return slimes();
        case 2:
            return boulder();
        case 3:
            return bell();
        case 4:
            return skeletons();
        case 5:
            return wolf();
        case 6:
            return lightning();
        default:
            return bat();
    }
}

// The session in the chamber: the boast, the spell, what answers it, and what he makes of that.
RPG_NOINLINE bool session(uint16_t& seed) {
    cutscene_set_scene(CIRCLE);
    cutscene_place(WIZARD, FIGURE_ROW, CIRCLE, SOUTH);
    music_play(MUSIC_CREEPY);
    if(!cutscene_fade_in(3) || !cutscene_wait(16))
        return false;
    boast(roll(seed, 6));

    cutscene_effect(SWIRL, CUTSCENE_EFFECT_SWIRL, CIRCLE);
    sfx_play(SFX_ARCANE_SWIRL);
    if(!cutscene_wait(45))
        return false;
    cutscene_effect(FLASH, CUTSCENE_EFFECT_FLASH, CIRCLE);
    sfx_play(SFX_ARCANE_SURGE);
    if(!cutscene_wait(4))
        return false;
    cutscene_stop_effect(SWIRL);
    if(!cutscene_wait(12) || !mishap(seed) || !cutscene_wait(12))
        return false;

    shrug(roll(seed, 4));
    return cutscene_fade_out(3);
}

// The burned marks of the open country, by their top left cells.
struct Mark {
    uint8_t x, y;
};
constexpr Mark mark_at(TilePos at) {
    return {at.x, at.y};
}
constexpr Mark PROGMEM MARKS[] = {mark_at(positions::EastMark), mark_at(positions::OakMark),
                                  mark_at(positions::QuarryMark), mark_at(positions::RuinsMark),
                                  mark_at(positions::MineMarking)};
static_assert(positions::EastMark.area == AREA_OUTDOOR && positions::OakMark.area == AREA_OUTDOOR &&
              positions::QuarryMark.area == AREA_OUTDOOR &&
              positions::RuinsMark.area == AREA_OUTDOOR &&
              positions::MineMarking.area == AREA_OUTDOOR);
constexpr uint8_t MARK_COUNT = sizeof(MARKS) / sizeof(MARKS[0]);
constexpr uint8_t CUTS = 4;

// Where the creatures appear around a mark's two by two cells, clear of what stands near any of
// the marks, and the step that each then takes.
struct Spot {
    int8_t x, y, step;
};
constexpr Spot PROGMEM SPOTS[] = {{-1, 0, -1}, {2, 1, 1}, {2, 0, -1}};
constexpr uint8_t SPOT_COUNT = sizeof(SPOTS) / sizeof(SPOTS[0]);

// Shows one mark. The scene's work that runs no frames stays out of line, so its locals are off the
// stack while frames run: the scene is close to the stack's limit.
RPG_NOINLINE void show_mark(TilePos mark) {
    cutscene_set_scene(mark);
    // The middle of the four cells.
    cutscene_shift_camera(TILE / 2, TILE / 2);
    cutscene_decal(mark, OVERLAY_SCORCH_NORTH_WEST);
}

// A creature of any kind, arriving in any of the magical ways at one of the spots around a mark.
RPG_NOINLINE void summon(uint8_t actor, TilePos mark, uint16_t& seed) {
    Spot spot;
    memcpy_P(&spot, &SPOTS[actor], sizeof(spot));
    TilePos at{mark.area, (uint8_t)(mark.x + spot.x), (uint8_t)(mark.y + spot.y)};
    // The sprite rows from the rat to the golem.
    uint8_t const row = (uint8_t)(RAT + roll(seed, 15));
    auto const arrival = (CUTSCENE_ARRIVAL)(1 + roll(seed, CUTSCENE_ARRIVAL_COUNT - 1));
    cutscene_place(actor, row, at, spot.x < 0 ? WEST : EAST, arrival);
    at.y = (uint8_t)(at.y + spot.step);
    cutscene_walk(actor, at, 1);
}

// A cut to one mark, where the leftovers of the spell turn into creatures.
RPG_NOINLINE bool spill(uint8_t mark, uint16_t& seed) {
    TilePos const at{AREA_OUTDOOR, MARKS[mark].x, MARKS[mark].y};
    show_mark(at);
    if(!cutscene_fade_in(1))
        return false;
    for(uint8_t actor = 0; actor < SPOT_COUNT; ++actor) {
        summon(actor, at, seed);
        if(!cutscene_wait(7))
            return false;
    }
    return cutscene_wait(40) && cutscene_fade_out(1);
}

} // namespace

bool cutscene_practice() {
    uint16_t seed = (uint16_t)(avm_millis() | 1);
    if(!session(seed))
        return false;
    uint8_t mark = roll(seed, MARK_COUNT);
    for(uint8_t cut = 0; cut < CUTS; ++cut) {
        if(!spill(mark, seed))
            return false;
        mark = (uint8_t)(mark + 1 < MARK_COUNT ? mark + 1 : 0);
    }
    return true;
}
