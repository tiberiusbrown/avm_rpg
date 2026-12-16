#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Stolen Hour (quests/stolen_hour.h). Three scenes, none with a word from a creature: the
// bakery as the traveler finds it, with Hesper caught in the middle of a shout and a small imp that
// runs out past the traveler; the clockmaker's wall of clocks, shaken until the imp and its cousin
// fall out; and the bakery again, when the hour is out and Hesper finishes her word.

namespace {

constexpr uint8_t HESPER = 0, IMP = 1, ALDEN = 2, COUSIN = 3;
constexpr uint8_t ALDEN_ROW = 0, HESPER_ROW = 12, IMP_ROW = 26;
constexpr uint8_t EFFECT = 0;

// An offset from Hesper's place at her oven, and from the bench by the clocks, in tiles.
constexpr TilePos at_oven(int8_t dx, int8_t dy) {
    TilePos from = positions::HesperBakery;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

constexpr TilePos at_bench(int8_t dx, int8_t dy) {
    TilePos from = positions::CorinBench;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

} // namespace

bool cutscene_hour() {
    cutscene_set_scene(at_oven(-1, 1));
    cutscene_place(HESPER, HESPER_ROW, at_oven(0, 0), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, at_oven(-3, 2), EAST);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    // Nothing in the shop moves. The traveler speaks to the baker, and she doesn't answer.
    dialog::stolen_hour::frozen_entry();
    if(!cutscene_wait(16))
        return false;

    // The imp slips out of the oven's light with a glass under its arm and runs for the door.
    cutscene_place(IMP, IMP_ROW, at_oven(-1, 0), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    cutscene_walk(IMP, positions::BakerExit, 1, CUTSCENE_WALK_LEAVE);
    sfx_play(SFX_STEP);
    cutscene_face(ALDEN, SOUTH);
    if(!cutscene_wait_actors() || !cutscene_wait(20))
        return false;

    cutscene_face(ALDEN, NORTH);
    dialog::stolen_hour::imp_runs();
    return cutscene_wait(12) && cutscene_fade_out(6);
}

bool cutscene_hour_fight() {
    cutscene_set_scene(at_bench(2, 1));
    cutscene_place(ALDEN, ALDEN_ROW, at_bench(2, 3), NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(14))
        return false;

    // The wall shakes. The clocks swing on their nails, and something falls out of each side of it.
    sfx_play(SFX_CHAIN_RATTLE);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_SWIRL, at_bench(2, -2), 30);
    if(!cutscene_wait(30))
        return false;
    cutscene_place(IMP, IMP_ROW, at_bench(1, 0), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    cutscene_place(COUSIN, IMP_ROW, at_bench(3, 0), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    sfx_play(SFX_CLASH);
    cutscene_face(ALDEN, NORTH);
    if(!cutscene_wait(20))
        return false;
    dialog::stolen_hour::fight_cousin();
    return cutscene_wait(12) && cutscene_fade_out(6);
}

bool cutscene_hour_restored() {
    cutscene_set_scene(at_oven(-1, 1));
    cutscene_place(HESPER, HESPER_ROW, at_oven(0, 0), SOUTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    // The hour comes back into the shop: a rush of light at the oven, and Hesper finishes her word.
    sfx_play(SFX_ORB_LIGHT);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_FLASH, at_oven(-1, -1), 12);
    if(!cutscene_wait(24))
        return false;
    dialog::stolen_hour::hesper_finish();
    cutscene_face(HESPER, WEST);
    sfx_play(SFX_STEP);
    return cutscene_wait(30) && cutscene_fade_out(6);
}
