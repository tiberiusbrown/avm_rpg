#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Ghost Ship (quests/ghost_ship.h). The traveler comes down to the shore where a ship was lost.
// The fog closes in, the ghost captain and two skeletons of his crew come out of it, and the
// captain holds out a hand for the toll that his letter spoke of: shown, because the ghost never
// speaks. The fight follows the scene. The farewell that follows the fight shows the crew trudging
// off into the mist, and the captain tipping his hat to the traveler before he goes.

namespace {

constexpr uint8_t CAPTAIN = 0, SKELETON_A = 1, SKELETON_B = 2, ALDEN = 3;
constexpr uint8_t ALDEN_ROW = 0, SKELETON_ROW = 23, CAPTAIN_ROW = 27;
constexpr uint8_t MIST = 0;

// Offsets from the shore's middle, in tiles.
constexpr TilePos at_shore(int8_t dx, int8_t dy) {
    TilePos from = positions::ShipSite;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

} // namespace

bool cutscene_ship() {
    cutscene_set_scene(at_shore(0, 0));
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
    cutscene_place(SKELETON_B, SKELETON_ROW, at_shore(1, 1), WEST, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;

    // The captain holds out his hand, and waits for the toll. Alden says what he makes of it.
    sfx_play(SFX_STEP);
    if(!cutscene_wait(24))
        return false;
    dialog::ghost_ship::shore();
    if(!cutscene_wait(16))
        return false;
    dialog::ghost_ship::shore_toll();
    sfx_play(SFX_CLASH);
    cutscene_effect(MIST, CUTSCENE_EFFECT_BURST, at_shore(0, 0), 12);
    return cutscene_wait(20) && cutscene_fade_out(6);
}

bool cutscene_ship_farewell() {
    cutscene_set_scene(at_shore(0, 0));
    cutscene_place(ALDEN, ALDEN_ROW, at_shore(-2, 0), EAST);
    cutscene_place(CAPTAIN, CAPTAIN_ROW, at_shore(1, -1), WEST);
    cutscene_place(SKELETON_A, SKELETON_ROW, at_shore(0, -1), WEST);
    cutscene_place(SKELETON_B, SKELETON_ROW, at_shore(1, 1), WEST);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    // The crew turns and trudges off into the mist, one after the other.
    cutscene_effect(MIST, CUTSCENE_EFFECT_CASCADE, at_shore(3, 0), 120);
    cutscene_walk(SKELETON_A, at_shore(4, -1), 3, CUTSCENE_WALK_LEAVE);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(40))
        return false;
    cutscene_walk(SKELETON_B, at_shore(4, 1), 3, CUTSCENE_WALK_LEAVE);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(40))
        return false;

    // The captain looks back, tips his hat, and follows them.
    cutscene_face(CAPTAIN, SOUTH);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(16))
        return false;
    cutscene_face(CAPTAIN, WEST);
    if(!cutscene_wait(24))
        return false;
    sfx_play(SFX_SUMMON_BLINK);
    cutscene_walk(CAPTAIN, at_shore(4, -1), 3, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors() || !cutscene_wait(16))
        return false;
    dialog::ghost_ship::farewell();
    return cutscene_wait(12) && cutscene_fade_out(6);
}
