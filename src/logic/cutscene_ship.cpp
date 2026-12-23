#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The mail signal brings the crew out of the fog. Once the fight is over, the captain
// delivers the letters and follows the crew into the mist.

namespace {

constexpr uint8_t CAPTAIN = 0, SKELETON_A = 1, SKELETON_B = 2, ALDEN = 3;
constexpr uint8_t ALDEN_ROW = 0, SKELETON_ROW = 23, CAPTAIN_ROW = 27;
constexpr uint8_t MIST = 0;
constexpr CUTSCENE_WALK LEAVE_ROUND =
    (CUTSCENE_WALK)(CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST);

// Offsets from the shore's middle, in tiles.
constexpr TilePos at_shore(int8_t dx, int8_t dy) {
    TilePos from = positions::ShipSite;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

} // namespace

bool cutscene_ship() {
    cutscene_set_scene(at_shore(-1, 0));
    cutscene_place(ALDEN, ALDEN_ROW, at_shore(-2, 0), EAST);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;

    // The fog rolls in off the water.
    sfx_play(SFX_GUARDIAN_STIR);
    cutscene_effect(MIST, CUTSCENE_EFFECT_SWIRL, at_shore(1, 0), 60);
    if(!cutscene_wait(44))
        return false;

    // The captain steps out of it, and his crew with him.
    cutscene_place(CAPTAIN, CAPTAIN_ROW, at_shore(1, -1), WEST, CUTSCENE_ARRIVE_BLINK);
    sfx_play(SFX_CHAIN_RATTLE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    cutscene_place(SKELETON_A, SKELETON_ROW, at_shore(0, -1), WEST, CUTSCENE_ARRIVE_SMOKE);
    cutscene_place(SKELETON_B, SKELETON_ROW, at_shore(0, 0), WEST, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;

    // The guards close on the carrier before the captain can hand over the mail.
    dialog::ghost_ship::shore();
    cutscene_walk(SKELETON_A, at_shore(-1, -1), 2);
    cutscene_walk(SKELETON_B, at_shore(-1, 1), 2);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors())
        return false;
    dialog::ghost_ship::attack();
    sfx_play(SFX_CLASH);
    cutscene_effect(MIST, CUTSCENE_EFFECT_BURST, at_shore(0, 0), 12);
    return cutscene_wait(20) && cutscene_fade_out(6);
}

bool cutscene_ship_farewell() {
    cutscene_set_scene(at_shore(-1, 0));
    cutscene_place(ALDEN, ALDEN_ROW, at_shore(-2, 0), EAST);
    cutscene_place(CAPTAIN, CAPTAIN_ROW, at_shore(1, -1), WEST);
    cutscene_place(SKELETON_A, SKELETON_ROW, at_shore(-1, -1), WEST);
    cutscene_place(SKELETON_B, SKELETON_ROW, at_shore(-1, 1), WEST);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    // The captain steps between the guards to hand over the mail, round the stump.
    cutscene_walk(CAPTAIN, at_shore(0, -1), 2);
    if(!cutscene_wait_actors())
        return false;
    cutscene_walk(CAPTAIN, at_shore(-1, 0), 2, CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(CAPTAIN, WEST);
    dialog::ghost_ship::handover();

    // The crew turns and trudges off into the mist, one after the other. What lies about the signal
    // stands in the straight way, so one goes up the shore, and the other down it.
    cutscene_effect(MIST, CUTSCENE_EFFECT_CASCADE, at_shore(3, 1), 120);
    cutscene_walk(SKELETON_A, at_shore(0, -3), 3, LEAVE_ROUND);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(40))
        return false;
    cutscene_walk(SKELETON_B, at_shore(4, 2), 3, LEAVE_ROUND);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(40))
        return false;

    // The captain looks back, tips his hat, and goes the lower way.
    cutscene_face(CAPTAIN, SOUTH);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(16))
        return false;
    cutscene_face(CAPTAIN, WEST);
    if(!cutscene_wait(24))
        return false;
    sfx_play(SFX_SUMMON_BLINK);
    cutscene_walk(CAPTAIN, at_shore(4, 2), 3, LEAVE_ROUND);
    if(!cutscene_wait_actors() || !cutscene_wait(16))
        return false;
    dialog::ghost_ship::farewell();
    return cutscene_wait(12) && cutscene_fade_out(6);
}
