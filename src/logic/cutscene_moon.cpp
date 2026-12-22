#include "cutscenes.h"

#include "cutscene.h"
#include "map_positions.h"
#include "sfx.h"

// The Moon Hunt (quests/moon_hunt.h). The traveler has told Dunn to stay back, and steps out to
// draw the wolves off. They leave the trader, close on the traveler, and leap: their fight follows
// at once, from the black of the fade. The scene has no words: the wolves never speak.

namespace {

constexpr uint8_t DUNN = 0, ALDEN = 1, NORTH_WOLF = 2, SOUTH_WOLF = 3;
constexpr uint8_t ALDEN_ROW = 0, DUNN_ROW = 1, WOLF_ROW = 17;

// Offsets from the wagon's front wheel, in tiles. Dunn stands in front of the wagon, and the wolves
// stand east of him.
constexpr TilePos at_wagon(int8_t dx, int8_t dy) {
    TilePos from = positions::MoonWagon;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

RPG_NOINLINE bool close_in(TilePos north, TilePos south, uint8_t pace) {
    cutscene_walk(NORTH_WOLF, north, pace);
    cutscene_walk(SOUTH_WOLF, south, pace);
    return cutscene_wait_actors();
}

} // namespace

bool cutscene_moon_hunt() {
    cutscene_set_scene(at_wagon(0, 1));
    cutscene_place(DUNN, DUNN_ROW, at_wagon(0, 1), EAST);
    cutscene_place(ALDEN, ALDEN_ROW, at_wagon(-1, 1), EAST);
    cutscene_place(NORTH_WOLF, WOLF_ROW, at_wagon(1, 1), WEST);
    cutscene_place(SOUTH_WOLF, WOLF_ROW, at_wagon(1, 2), WEST);
    if(!cutscene_fade_in(5))
        return false;

    cutscene_walk(ALDEN, at_wagon(-1, 2), 2);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(ALDEN, EAST);
    if(!cutscene_wait(12) || !close_in(at_wagon(1, 2), at_wagon(0, 2), 2) || !cutscene_wait(12))
        return false;
    sfx_play(SFX_LEAP);
    return close_in(at_wagon(0, 2), at_wagon(-1, 2), 1) && cutscene_wait(8) && cutscene_fade_out(6);
}
