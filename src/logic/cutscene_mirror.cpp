#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Hungry Mirror (quests/hungry_mirror.h). The traveler comes out of the glass of the abandoned
// house with the room of mirrors solved, and the girl who lives in it steps out after them, hands
// back the sandwich that she took, says that she is sorry and fades. The scene is shown rather
// than told: the glass ripples, she comes out of it, and what she gives back is in her words.

namespace {

constexpr uint8_t MIRRA = 0, ALDEN = 1;
constexpr uint8_t ALDEN_ROW = 0, MIRRA_ROW = 10;
// Effect slot: the light that she leaves in.
constexpr uint8_t LIGHT = 0;

// Offsets from the cell of the mirror, in tiles. The traveler stands on the floor in front of it.
constexpr TilePos at_mirror(int8_t dx, int8_t dy) {
    TilePos from = positions::AbandonedHouseMirror;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

} // namespace

bool cutscene_mirror() {
    cutscene_set_scene(at_mirror(0, 2));
    cutscene_place(ALDEN, ALDEN_ROW, at_mirror(1, 2), NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;

    // The glass ripples, and she steps out of it.
    sfx_play(SFX_ORB_LIGHT);
    cutscene_effect(LIGHT, CUTSCENE_EFFECT_BURST, at_mirror(0, 0));
    cutscene_place(MIRRA, MIRRA_ROW, at_mirror(0, 0), SOUTH, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(40))
        return false;
    cutscene_walk(MIRRA, at_mirror(1, 1), 3, CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(MIRRA, SOUTH);
    cutscene_face(ALDEN, NORTH);
    if(!cutscene_wait(16))
        return false;
    dialog::hungry_mirror::sandwich();

    // She goes back to the glass, and is gone before she reaches it.
    cutscene_walk(MIRRA, at_mirror(0, 1), 3);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(MIRRA, NORTH);
    if(!cutscene_wait(20))
        return false;
    sfx_play(SFX_CRYSTAL_CHIME);
    cutscene_effect(LIGHT, CUTSCENE_EFFECT_BURST, at_mirror(0, 1));
    cutscene_remove(MIRRA);
    if(!cutscene_wait(40))
        return false;
    cutscene_face(ALDEN, WEST);
    return cutscene_wait(24) && cutscene_fade_out(6);
}
