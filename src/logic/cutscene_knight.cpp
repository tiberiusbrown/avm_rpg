#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Black Knight (quests/black_knight.h). The traveler stands in the armory niche before the
// armor's stand, and Maud, who has followed from the hall, stands to one side. The armor steps out
// of its stand and down, turns to the traveler and bows, and draws its sword and points it: shown,
// because the armor never speaks, and Maud says only what she makes of it. The scene ends as the
// bout begins. The scene that follows the bout shows the visor lift, a wisp of blue fire rise out of
// the armor and go out, and the armor fall quiet.

namespace {

// Slots draw in order where actors stand on the same row.
constexpr uint8_t KNIGHT = 0, MAUD = 1, ALDEN = 2;
constexpr uint8_t ALDEN_ROW = 0, KNIGHT_ROW = 30;
constexpr uint8_t EFFECT = 0;

// Offsets from the armor's stand, in tiles: the niche's floor is the two rows below it.
constexpr TilePos at_stand(int8_t dx, int8_t dy) {
    TilePos from = positions::ArmorStand;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

// The armor in front of its stand, the traveler before it and Maud to one side.
void stand_in_niche() {
    cutscene_place(MAUD, MAUD_ROW, at_stand(2, 2), WEST);
    cutscene_place(ALDEN, ALDEN_ROW, at_stand(0, 2), NORTH);
}

} // namespace

bool cutscene_knight() {
    cutscene_set_scene(at_stand(1, 2));
    stand_in_niche();
    if(!cutscene_fade_in(5) || !cutscene_wait(14))
        return false;

    // The armor wakes: a chill, a flicker, and it stands in front of its stand.
    sfx_play(SFX_GUARDIAN_STIR);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_SWIRL, at_stand(0, 1), 36);
    if(!cutscene_wait(30))
        return false;
    cutscene_place(KNIGHT, KNIGHT_ROW, at_stand(0, 1), SOUTH, CUTSCENE_ARRIVE_BLINK);
    sfx_play(SFX_CHAIN_RATTLE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;

    // It bows to the traveler, once, the way a duelist does, and rises.
    cutscene_face(KNIGHT, EAST);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(14))
        return false;
    cutscene_face(KNIGHT, SOUTH);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(20))
        return false;

    // It draws its sword and holds it out, and Maud says what she sees.
    sfx_play(SFX_CLASH);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_BURST, at_stand(0, 1), 12);
    if(!cutscene_wait(24))
        return false;
    cutscene_face(MAUD, NORTH);
    dialog::black_knight::bow();
    return cutscene_wait(12) && cutscene_fade_out(6);
}

bool cutscene_knight_down() {
    cutscene_set_scene(at_stand(1, 2));
    stand_in_niche();
    cutscene_place(KNIGHT, KNIGHT_ROW, at_stand(0, 1), SOUTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    // The visor lifts, and a wisp of blue fire comes out of the armor, rises and goes out.
    sfx_play(SFX_ORB_LIGHT);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_CASCADE, at_stand(0, 1), 56);
    if(!cutscene_wait(40))
        return false;
    cutscene_remove(KNIGHT);
    sfx_play(SFX_SUMMON_BLINK);
    if(!cutscene_wait(40))
        return false;
    cutscene_face(MAUD, NORTH);
    dialog::black_knight::victory();
    return cutscene_wait(12) && cutscene_fade_out(6);
}
