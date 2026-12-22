#include "cutscenes.h"

#include "cutscene.h"
#include "map_positions.h"
#include "sfx.h"

// The Moon Hunt (quests/moon_hunt.h). The traveler has told Dunn to stay back, and steps out onto
// the road. The wolves that were walking round the wagon close on the traveler from both sides and
// leap: their fight follows at once, from the black of the fade. The scene has no words: the wolves
// never speak.

namespace {

constexpr uint8_t DUNN = 0, ALDEN = 1, WEST_WOLF = 2, EAST_WOLF = 3;
constexpr uint8_t ALDEN_ROW = 0, DUNN_ROW = 1, WOLF_ROW = 17;

// Offsets from the wagon's front wheel, in tiles. The road runs north to south one tile to its
// west, and Dunn stands against the north side of the wagon's bed.
constexpr TilePos at_wagon(int8_t dx, int8_t dy) {
    TilePos from = positions::MoonWagon;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

// Each wolf walks to its place in the row north of Dunn, then both move as one.
RPG_NOINLINE bool close_in(int8_t west, int8_t east, uint8_t pace) {
    cutscene_walk(WEST_WOLF, at_wagon(west, -2), pace);
    cutscene_walk(EAST_WOLF, at_wagon(east, -2), pace);
    return cutscene_wait_actors();
}

} // namespace

bool cutscene_moon_hunt() {
    cutscene_set_scene(at_wagon(0, -2));
    cutscene_place(DUNN, DUNN_ROW, at_wagon(1, -1), WEST);
    cutscene_place(ALDEN, ALDEN_ROW, at_wagon(1, -2), WEST);
    cutscene_place(WEST_WOLF, WOLF_ROW, at_wagon(-4, -2), EAST);
    cutscene_place(EAST_WOLF, WOLF_ROW, at_wagon(4, -2), WEST);
    if(!cutscene_fade_in(5))
        return false;

    cutscene_walk(ALDEN, at_wagon(-1, -2), 2);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors() || !close_in(-3, 1, 2))
        return false;
    // The traveler looks from one to the other, and they rush.
    cutscene_face(ALDEN, EAST);
    if(!cutscene_wait(12))
        return false;
    cutscene_face(ALDEN, WEST);
    if(!cutscene_wait(12))
        return false;
    sfx_play(SFX_LEAP);
    return close_in(-2, 0, 1) && cutscene_wait(8) && cutscene_fade_out(6);
}
