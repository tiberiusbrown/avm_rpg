#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "quests/serpent_ford.h"
#include "sfx.h"

// The Serpent of the Ford (quests/serpent_ford.h). Piers stands on the rock at the end of the
// stones that reach into the river and waves at the bank, while his boat turns in the reeds above
// him. The traveler steps out onto the stones beside him, and the coil that lay on them slips off
// into the water and under the boat. A moment later it comes up, and a slime rises from the reeds
// with it: they come ashore on either side of the traveler, and the scene ends as they close. The
// scene is shown rather than told: the creatures never speak, and splash and slide instead.

namespace {

// Slots draw in order where actors stand on the same row, so the boat comes before the people.
constexpr uint8_t BOAT = 0, PIERS = 1, ALDEN = 2, SNAKE = 3, SLIME = 4;
constexpr uint8_t ALDEN_ROW = 0, PIERS_ROW = 2, SNAKE_ROW = 21, SLIME_ROW = 22;

// Offsets from the rock where Piers stands, in tiles. The stones lie one tile south of it, and the
// bank beyond them.
constexpr TilePos at_rock(int8_t dx, int8_t dy) {
    TilePos from = positions::FordRock;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

// Piers waves at the bank: toward one side and then the other.
RPG_NOINLINE bool wave() {
    for(uint8_t i = 0; i < 3; ++i) {
        cutscene_face(PIERS, EAST);
        if(!cutscene_wait(8))
            return false;
        cutscene_face(PIERS, WEST);
        if(!cutscene_wait(8))
            return false;
    }
    cutscene_face(PIERS, SOUTH);
    return true;
}

} // namespace

bool cutscene_ford() {
    cutscene_set_scene(at_rock(0, 1));
    // The boat turns east of the rock, the coil lies on the stones east of the traveler's place,
    // and the traveler comes up from the bank.
    cutscene_place(BOAT, BOAT_ROW, ford::BOAT_ADRIFT, SOUTH);
    cutscene_place(PIERS, PIERS_ROW, at_rock(0, 0), SOUTH);
    cutscene_place(SNAKE, SNAKE_ROW, at_rock(1, 1), WEST);
    cutscene_place(ALDEN, ALDEN_ROW, at_rock(0, 3), NORTH);
    if(!cutscene_fade_in(5))
        return false;

    if(!wave())
        return false;
    cutscene_walk(ALDEN, at_rock(0, 1), 2);
    if(!cutscene_wait_actors() || !cutscene_wait(10))
        return false;
    dialog::serpent_ford::warning();

    // The coil slips off the stones, across the water and under the boat.
    cutscene_face(ALDEN, EAST);
    cutscene_walk(SNAKE, at_rock(1, 0), 2);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_WATER_SPLASH);
    cutscene_walk(SNAKE, ford::BOAT_ADRIFT, 1, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors() || !cutscene_wait(24))
        return false;

    // Piers has an explanation. Then the water gives them up: the snake beside the boat, the slime
    // from the reeds on the west of the stones.
    cutscene_face(PIERS, EAST);
    dialog::serpent_ford::after();
    cutscene_place(SNAKE, SNAKE_ROW, ford::BOAT_ADRIFT, SOUTH, CUTSCENE_ARRIVE_BLINK);
    cutscene_place(SLIME, SLIME_ROW, at_rock(-2, 0), SOUTH, CUTSCENE_ARRIVE_BLINK);
    sfx_play(SFX_WATER_SPLASH);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;

    // They come ashore on either side of the traveler, on the stones.
    cutscene_face(ALDEN, SOUTH);
    cutscene_walk(SNAKE, at_rock(1, 1), 2);
    cutscene_walk(SLIME, at_rock(-1, 1), 2);
    sfx_play(SFX_STEP);
    return cutscene_wait_actors() && cutscene_wait(10) && cutscene_fade_out(6);
}
