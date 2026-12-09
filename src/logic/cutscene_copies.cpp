#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

#include <avm.h>

// Brother Anselm has read the copies and will not leave them on his desk. He tells the traveler
// that the abbot is in the church, and carries the copies out of the scriptorium. The traveler,
// who has promised to say nothing, watches him go.

namespace {

constexpr uint8_t ALDEN = 0, ALDEN_ROW = 0, ANSELM = 1, ANSELM_ROW = 36;
constexpr uint8_t ANSELM_PACE = 2;

} // namespace

bool cutscene_copies_taken() {
    constexpr TilePos DESK = positions::AnselmDesk;

    cutscene_set_scene(DESK);
    // The monk sits where he always does, and the traveler stands before him.
    cutscene_place(ANSELM, ANSELM_ROW, DESK, SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, {DESK.area, DESK.x, (uint8_t)(DESK.y + 1)}, NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(30))
        return false;

    dialog::rubbings::copies_taken();

    // Out by the door of the scriptorium, past the traveler's side.
    cutscene_walk(ANSELM, positions::ScriptoriumExit, ANSELM_PACE, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(24))
        return false;
    cutscene_face(ALDEN, EAST);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_DOOR_CLOSE);
    return cutscene_wait(50) && cutscene_fade_out(5);
}
