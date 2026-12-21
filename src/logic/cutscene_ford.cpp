#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "quests/serpent_ford.h"
#include "sfx.h"

// The One That Got Away (quests/serpent_ford.h), in three scenes. Something takes Hamlin's line,
// drags the float and the lucky rod off upstream and under the bridge, and Hamlin is left on the
// bank. Piers, on the bench, then shows where it went: the rod stands jammed in the water beside
// the causeway, tugging. And when the traveler pulls it free from the causeway's rock, a snake and
// a slime come up with it. The scenes are shown rather than told: the creatures never speak, and
// splash and slide instead.

namespace {

// Slots draw in order where actors stand on the same row, so the boat comes before the people.
constexpr uint8_t BOAT = 0, ROD = 1, FLOAT = 2, ALDEN = 3, HAMLIN = 4, PIERS = 4, SNAKE = 5,
                  SLIME = 6;
constexpr uint8_t ALDEN_ROW = 0, HAMLIN_ROW = 1, PIERS_ROW = 2, SNAKE_ROW = 21, SLIME_ROW = 22;

// Offsets from a marker, in tiles.
constexpr TilePos near(TilePos from, int8_t dx, int8_t dy) {
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

constexpr TilePos HAMLIN_POST = positions::HamlinBank;
constexpr TilePos BENCH = positions::FordBench;
constexpr TilePos ROCK = positions::FordRock;

// The traveler comes into a scene where the player left them.
void place_traveler() {
    cutscene_place(ALDEN, ALDEN_ROW,
                   {game.area, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                    (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)},
                   game.player.facing);
}

// Something pulls at the rod.
RPG_NOINLINE bool tug() {
    for(uint8_t i = 0; i < 3; ++i) {
        cutscene_face(ROD, EAST);
        sfx_play(SFX_STEP);
        if(!cutscene_wait(6))
            return false;
        cutscene_face(ROD, SOUTH);
        if(!cutscene_wait(6))
            return false;
    }
    return true;
}

} // namespace

bool cutscene_ford_bite() {
    cutscene_set_scene(near(HAMLIN_POST, 2, 1));
    // Hamlin faces the water, with the rod propped before him and the float beyond it.
    cutscene_place(HAMLIN, HAMLIN_ROW, HAMLIN_POST, SOUTH);
    cutscene_place(ROD, ROD_ROW, near(HAMLIN_POST, 0, 1), SOUTH);
    cutscene_place(FLOAT, FLOAT_ROW, near(HAMLIN_POST, 0, 2), SOUTH);
    place_traveler();
    if(!cutscene_fade_in(5))
        return false;

    cutscene_walk(ALDEN, near(HAMLIN_POST, 1, 0), 2);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(ALDEN, WEST);
    if(!cutscene_wait(10))
        return false;
    dialog::serpent_ford::bite();
    if(!tug())
        return false;
    dialog::serpent_ford::strike();

    // The float races off east, the rod after it, and both vanish under the bridge.
    sfx_play(SFX_WATER_SPLASH);
    cutscene_face(ROD, EAST);
    cutscene_walk(FLOAT, near(HAMLIN_POST, 5, 2), 1, CUTSCENE_WALK_LEAVE);
    cutscene_walk(ROD, near(HAMLIN_POST, 4, 2), 1,
                  (CUTSCENE_WALK)(CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST));
    cutscene_pan(near(HAMLIN_POST, 4, 1), 40);
    if(!cutscene_wait_actors())
        return false;
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, near(HAMLIN_POST, 5, 2), 12);
    sfx_play(SFX_WATER_SPLASH);
    cutscene_face(HAMLIN, EAST);
    cutscene_face(ALDEN, EAST);
    if(!cutscene_wait(24))
        return false;
    cutscene_pan(near(HAMLIN_POST, 2, 1), 24);
    if(!cutscene_wait_camera())
        return false;
    dialog::serpent_ford::gone();
    return cutscene_fade_out(6);
}

bool cutscene_ford_witness() {
    cutscene_set_scene(near(BENCH, 0, 1));
    cutscene_place(BOAT, BOAT_ROW, ford::BOAT_MOORED, SOUTH);
    cutscene_place(ROD, ROD_ROW, ford::ROD, SOUTH);
    cutscene_place(PIERS, PIERS_ROW, BENCH, WEST);
    place_traveler();
    if(!cutscene_fade_in(5))
        return false;

    if(!cutscene_wait(8))
        return false;
    cutscene_face(PIERS, SOUTH);
    dialog::serpent_ford::shot();

    // The camera follows the ferryman's finger across the water, to where the rod shakes.
    cutscene_pan(near(ford::ROD, -1, 0), 24);
    if(!cutscene_wait_camera())
        return false;
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, ford::ROD, 12);
    sfx_play(SFX_WATER_SPLASH);
    if(!tug())
        return false;
    dialog::serpent_ford::tugging();

    cutscene_pan(near(BENCH, 0, 1), 24);
    if(!cutscene_wait_camera())
        return false;
    cutscene_face(PIERS, WEST);
    dialog::serpent_ford::directions();
    return cutscene_fade_out(6);
}

bool cutscene_ford() {
    cutscene_set_scene(ROCK);
    cutscene_place(BOAT, BOAT_ROW, ford::BOAT_MOORED, SOUTH);
    cutscene_place(ROD, ROD_ROW, ford::ROD, SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, ROCK, NORTH);
    if(!cutscene_fade_in(5))
        return false;

    if(!cutscene_wait(8) || !tug())
        return false;
    dialog::serpent_ford::heave();

    // The rod comes free as the traveler steps back, and what was holding it comes up after it.
    cutscene_walk(ALDEN, near(ROCK, 0, 1), 2, CUTSCENE_WALK_SLIDE);
    cutscene_walk(ROD, ROCK, 2);
    sfx_play(SFX_WATER_SPLASH);
    if(!cutscene_wait_actors())
        return false;
    cutscene_place(SNAKE, SNAKE_ROW, ford::ROD, SOUTH, CUTSCENE_ARRIVE_BLINK);
    cutscene_place(SLIME, SLIME_ROW, near(ROCK, -1, -1), SOUTH, CUTSCENE_ARRIVE_BLINK);
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, ford::ROD, 16);
    sfx_play(SFX_WATER_SPLASH);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;

    // They come ashore on either side of the traveler.
    cutscene_walk(SNAKE, near(ROCK, 1, 0), 2);
    cutscene_walk(SLIME, near(ROCK, -1, 1), 2);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors())
        return false;
    dialog::serpent_ford::surfaced();
    return cutscene_wait(10) && cutscene_fade_out(6);
}
