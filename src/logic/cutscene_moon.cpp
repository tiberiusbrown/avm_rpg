#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Moon Hunt (quests/moon_hunt.h). A trader sits on the roof of his wagon on the south road,
// shouting prices at two wolves that circle it, and the traveler walks down the road to it. The
// scene ends as the wolves turn: their fight follows at once, from the black of the fade. The
// scene is shown rather than told: the wolves never speak, and snarl and rush instead.

namespace {

constexpr uint8_t DUNN = 0, ALDEN = 1, WEST_WOLF = 2, EAST_WOLF = 3;
constexpr uint8_t ALDEN_ROW = 0, DUNN_ROW = 1, WOLF_ROW = 17;

// Offsets from the wagon's front wheel, in tiles. The road runs north to south one tile to its
// west, and the broken pot and the whole pot lie in front of the wagon's bed.
constexpr TilePos at_wagon(int8_t dx, int8_t dy) {
    TilePos from = positions::MoonWagon;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

// The wolves go round the wagon in opposite directions, so that one is always in front of the
// traveler.
RPG_NOINLINE bool circle(bool lap) {
    if(lap) {
        cutscene_walk(WEST_WOLF, at_wagon(-3, 2), 2);
        cutscene_walk(EAST_WOLF, at_wagon(3, -1), 2);
    } else {
        cutscene_walk(WEST_WOLF, at_wagon(-3, -2), 2);
        cutscene_walk(EAST_WOLF, at_wagon(3, 2), 2);
    }
    sfx_play(SFX_STEP);
    return cutscene_wait_actors();
}

} // namespace

bool cutscene_moon_hunt() {
    cutscene_set_scene(at_wagon(0, -2));
    // Dunn sits on the wagon's roof, and Alden stands on the road where the pennants begin.
    cutscene_place(DUNN, DUNN_ROW, at_wagon(0, 0), SOUTH);
    cutscene_place(WEST_WOLF, WOLF_ROW, at_wagon(-3, -2), SOUTH);
    cutscene_place(EAST_WOLF, WOLF_ROW, at_wagon(3, 2), NORTH);
    cutscene_place(ALDEN, ALDEN_ROW, at_wagon(-1, -4), SOUTH);
    if(!cutscene_fade_in(5))
        return false;

    // The wolves pad round the wagon while Dunn calls out from its roof. The traveler comes down
    // the road, and stops where the road is nearest the wagon.
    cutscene_walk(ALDEN, at_wagon(-1, -1), 2);
    if(!circle(true) || !circle(false))
        return false;
    cutscene_face(DUNN, WEST);
    if(!cutscene_wait_actors() || !cutscene_wait(12))
        return false;
    dialog::moon_hunt::prices();

    // They turn from the wagon, toward the one who spoke up, and rush.
    cutscene_face(ALDEN, EAST);
    cutscene_walk(WEST_WOLF, at_wagon(-2, -1), 2);
    cutscene_walk(EAST_WOLF, at_wagon(-1, 2), 2);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(24))
        return false;
    sfx_play(SFX_LEAP);
    cutscene_walk(WEST_WOLF, at_wagon(-1, -2), 1);
    cutscene_walk(EAST_WOLF, at_wagon(-1, 0), 1);
    return cutscene_wait(14) && cutscene_fade_out(6);
}
