#include "cutscenes.h"

#include "ambient.h"
#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"

#include <avm.h>

// The opening of a new game. In a ritual chamber, a hooded figure calls creatures into the world,
// and they walk out of its circle into the dark, until the player has seen enough.

namespace {

constexpr TilePos CIRCLE = positions::RitualCircle;
constexpr uint8_t FIGURE_ROW = 31;
// The figure stands in the first actor slot. The summoned creatures take the others as they come.
constexpr uint8_t FIGURE = 0;
// Effect slots.
constexpr uint8_t SWIRL = 0, CASCADE = 1, FLASH = 2, BURST = 3;

// A tile near the circle's center.
constexpr TilePos beside(int8_t x, int8_t y) {
    return {CIRCLE.area, (uint8_t)(CIRCLE.x + x), (uint8_t)(CIRCLE.y + y)};
}

// A way through the circle: where a creature arrives, and where its walk ends, just out of view,
// so that it leaves the scene. Tiles are offsets from the circle's center.
struct Route {
    int8_t x, y;
    int8_t to_x, to_y;
    CUTSCENE_WALK walk;
};

constexpr CUTSCENE_WALK OUT = CUTSCENE_WALK_LEAVE;
constexpr CUTSCENE_WALK DOWN_AND_OUT = CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST;

// No route crosses the figure or anything that stands on the floor.
constexpr Route PROGMEM ROUTES[] = {
    {-2, 0, -5, 0, OUT},  {2, 0, 5, 0, OUT},    {-2, -1, -5, -1, OUT},
    {2, -1, 5, -1, OUT},  {-2, 1, -5, 1, OUT},  {2, 1, 5, 1, OUT},
    {-1, 0, -5, 0, OUT},  {1, 0, 5, 0, OUT},    {0, -1, -5, -1, OUT},
    {0, -1, 5, -1, OUT},  {1, -1, 5, -1, OUT},  {-1, 1, -5, 2, DOWN_AND_OUT},
    {-1, 1, -1, 3, OUT},  {0, 1, 0, 3, OUT},    {1, 1, 1, 3, OUT},
};
constexpr uint8_t ROUTE_COUNT = sizeof(ROUTES) / sizeof(ROUTES[0]);

// The creatures of the world are the sprite rows from the rat to the golem.
constexpr uint8_t FIRST_CREATURE = 16, CREATURES = 15, SKELETON = 23;
// Frames for each pixel that a creature walks, by sprite row from the first creature: vermin and
// wolves scurry, and the dead and the stone shamble.
constexpr uint8_t PROGMEM PACES[CREATURES] = {1, 1, 1, 1, 2, 2, 2, 2, 3, 2, 1, 2, 2, 2, 3};

// How long the summoning runs, in frames, before the A button offers to end it.
constexpr uint16_t PROMPT_AFTER = 400;
// The most actors in the circle at once, the figure included. With the magic around them, one more
// would overrun the frame.
constexpr uint8_t CROWD = 5;

// A small generator of the scene's own, so the scene leaves the game's random numbers alone.
uint16_t roll(uint16_t& seed) {
    seed = ambient_hash(seed);
    return seed;
}

bool call(uint8_t sprite_row, CUTSCENE_ARRIVAL arrival, Route const& route) {
    uint8_t actor = cutscene_free_actor();
    if(actor == CUTSCENE_ACTORS)
        return false;
    cutscene_place(actor, sprite_row, beside(route.x, route.y), SOUTH, arrival);
    cutscene_walk(actor, beside(route.to_x, route.to_y), PACES[sprite_row - FIRST_CREATURE],
                  route.walk);
    return true;
}

// The first to answer are skeletons, in bursts of light.
RPG_NOINLINE bool call_skeletons() {
    // The routes west, east, and down on either side of the figure.
    static constexpr uint8_t PROGMEM SKELETON_ROUTES[] = {0, 1, 12, 14};
    for(uint8_t i = 0; i < sizeof(SKELETON_ROUTES); ++i) {
        Route route;
        memcpy_P(&route, &ROUTES[SKELETON_ROUTES[i]], sizeof(route));
        if(!call(SKELETON, CUTSCENE_ARRIVE_FLASH, route) || !cutscene_wait(22))
            return false;
    }
    return cutscene_wait(40);
}

// A creature that has not come this round, in no fixed order. Every kind comes once before any
// comes again.
uint8_t next_creature(uint16_t& seed, uint16_t& called) {
    if(called == (1u << CREATURES) - 1)
        called = 0;
    uint8_t kind = (uint8_t)(roll(seed) % CREATURES);
    while(called & (1u << kind))
        kind = (uint8_t)(kind + 1 < CREATURES ? kind + 1 : 0);
    called |= (uint16_t)(1u << kind);
    return (uint8_t)(FIRST_CREATURE + kind);
}

// Every other creature of the world follows, each in one of the magical ways, with bursts of
// light between them. It goes on for as long as the player watches: A ends it once the button
// shows.
RPG_NOINLINE bool summon_until_continued() {
    uint16_t seed = (uint16_t)(avm_millis() | 1);
    // The skeletons and rat have come already.
    uint16_t called = (1u << (SKELETON - FIRST_CREATURE)) | 1u;
    uint16_t watched = 0;
    uint8_t creature_wait = 0, burst_wait = 30, spark = 0;

    while(!cutscene_continued()) {
        if(watched < PROMPT_AFTER && ++watched == PROMPT_AFTER)
            cutscene_show_prompt();

        if(creature_wait) {
            --creature_wait;
        } else if(cutscene_actor_count() < CROWD) {
            Route route;
            memcpy_P(&route, &ROUTES[roll(seed) % ROUTE_COUNT], sizeof(route));
            // Another route is tried on the next frame while someone stands in this one's way in.
            if(cutscene_clear(beside(route.x, route.y))) {
                auto arrival = (CUTSCENE_ARRIVAL)(1 + roll(seed) % (CUTSCENE_ARRIVAL_COUNT - 1));
                if(!call(next_creature(seed, called), arrival, route))
                    return false;
                creature_wait = (uint8_t)(20 + roll(seed) % 24);
            }
        }

        if(burst_wait) {
            --burst_wait;
        } else {
            cutscene_effect((uint8_t)(BURST + spark), CUTSCENE_EFFECT_BURST,
                            beside((int8_t)(roll(seed) % 7 - 3), (int8_t)(roll(seed) % 3 - 1)));
            // A burst is heard only between the louder sounds of the arrivals.
            sfx_ambient(SFX_ARCANE_SPARK);
            spark = (uint8_t)(spark == 2 ? 0 : spark + 1);
            burst_wait = (uint8_t)(25 + roll(seed) % 40);
        }

        if(!cutscene_wait(1))
            return false;
    }
    return true;
}

bool burst(uint8_t effect, int8_t x, int8_t y) {
    cutscene_effect(effect, CUTSCENE_EFFECT_BURST, beside(x, y));
    sfx_play(SFX_ARCANE_SPARK);
    return cutscene_wait(16);
}

// Comets begin to circle the figure, sparks cascade and burst around, and the magic breaks loose.
RPG_NOINLINE bool gather_magic() {
    cutscene_effect(SWIRL, CUTSCENE_EFFECT_SWIRL, CIRCLE);
    sfx_play(SFX_ARCANE_SWIRL);
    if(!cutscene_wait(60))
        return false;
    cutscene_effect(CASCADE, CUTSCENE_EFFECT_CASCADE, CIRCLE);
    sfx_play(SFX_ARCANE_CASCADE);
    if(!cutscene_wait(75) || !burst(BURST, -2, -1) || !burst(BURST + 1, 2, 0) ||
       !burst(BURST + 2, 1, -1) || !burst(BURST, -1, 1))
        return false;
    sfx_play(SFX_ARCANE_CASCADE);
    if(!cutscene_wait(50))
        return false;

    cutscene_effect(FLASH, CUTSCENE_EFFECT_FLASH, CIRCLE);
    sfx_play(SFX_ARCANE_SURGE);
    if(!cutscene_wait(4))
        return false;
    cutscene_effect(BURST, CUTSCENE_EFFECT_BURST, beside(-2, 0));
    cutscene_effect(BURST + 1, CUTSCENE_EFFECT_BURST, beside(2, 0));
    cutscene_effect(BURST + 2, CUTSCENE_EFFECT_BURST, beside(0, -1));
    if(!cutscene_wait(45))
        return false;
    sfx_play(SFX_ARCANE_CASCADE);
    return cutscene_wait(50);
}

} // namespace

bool cutscene_opening() {
    cutscene_set_scene(positions::RitualPanStart);
    cutscene_place(FIGURE, FIGURE_ROW, CIRCLE, SOUTH);
    music_play(MUSIC_CREEPY);
    if(!cutscene_fade_in(6))
        return false;

    // The camera drifts from among the tombs to the circle and the figure in it.
    if(!cutscene_wait(40))
        return false;
    cutscene_pan(positions::RitualReveal, 320);
    if(!cutscene_wait_camera() || !cutscene_wait(30))
        return false;
    dialog::opening::hour();

    // It goes on past the altar, and comes to rest on the figure.
    cutscene_pan(positions::RitualAltar, 150);
    if(!cutscene_wait_camera())
        return false;
    cutscene_pan(CIRCLE, 120);
    if(!cutscene_wait_camera() || !cutscene_wait(20))
        return false;
    dialog::opening::boast();

    if(!gather_magic())
        return false;
    dialog::opening::come_forth();
    if(!cutscene_wait(20) || !call_skeletons() || !cutscene_wait_actors())
        return false;

    // Clear the sparks so the player can see what answered the spell.
    cutscene_stop_effect(SWIRL);
    cutscene_stop_effect(CASCADE);
    dialog::opening::dragon();
    constexpr uint8_t RAT = 1;
    cutscene_face(FIGURE, EAST);
    cutscene_place(RAT, FIRST_CREATURE, beside(2, 0), WEST, CUTSCENE_ARRIVE_FLASH);
    if(!cutscene_wait(65))
        return false;
    dialog::opening::rat();
    cutscene_walk(RAT, beside(5, 0), 1, CUTSCENE_WALK_LEAVE);
    cutscene_face(FIGURE, SOUTH);

    if(!cutscene_wait_actors())
        return false;
    cutscene_effect(SWIRL, CUTSCENE_EFFECT_SWIRL, CIRCLE);
    cutscene_effect(CASCADE, CUTSCENE_EFFECT_CASCADE, CIRCLE);
    if(!summon_until_continued() || !cutscene_fade_out(10))
        return false;

    using namespace positions;
    cutscene_set_scene(BoulderC);
    cutscene_place(0, BOULDER_ROW, {BoulderA.area, BoulderA.x, BoulderA.y - 1}, SOUTH);
    cutscene_place(1, SPLIT_ROW, BoulderB, SOUTH);
    cutscene_place(2, SPLIT_ROW, BoulderC, SOUTH);
    cutscene_place(3, BOULDER_ROW, BoulderD, SOUTH);
    if(!cutscene_fade_in(1))
        return false;
    sfx_play(SFX_BOULDER_ROLL);
    cutscene_walk(0, BoulderA, 2);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_GUARDIAN_CRUMBLE);
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, BoulderA);
    return cutscene_wait(8) && cutscene_fade_out(1);
}

// The rat in Eliza's bedroom goes wild as the traveler reaches the doorway: it tears through the
// dresser, the plant and the floor, and charges at the doorway before it goes back to its nest.
// The wreckage it makes stays, laid by the room's tiles (rat_wreck). The live rat waits for the
// Party hint.
bool cutscene_rat_rampage() {
    constexpr uint8_t DUST = 0;
    // Wreckage lies under everyone, so its slots only have to be free.
    constexpr uint8_t DRAWER = 2, POT = 3, SOIL = 4, ALDEN = 0, RAT = 1;
    constexpr uint8_t RAT_ROW = 16, PACE = 1;
    constexpr auto nest = positions::RatNest;
    constexpr auto hall = positions::RatHall;
    auto const tile = [&](int8_t x, int8_t y) {
        return TilePos{nest.area, (uint8_t)(nest.x + x), (uint8_t)(nest.y + y)};
    };
    // The room as the camera frames it: the hall, the doorway and the five-tile floor, exactly
    // eight tiles wide and four tall.
    cutscene_set_scene(tile(-1, -1));
    cutscene_shift_camera(-8, 8);
    cutscene_place(ALDEN, 0, hall, EAST);
    cutscene_place(RAT, RAT_ROW, nest, WEST);
    if(!cutscene_fade_in(2))
        return false;

    // The traveler reaches the doorway as the rat bolts for the dresser and rips a drawer out.
    cutscene_walk(ALDEN, tile(-4, 0), 2);
    cutscene_walk(RAT, tile(0, -2), PACE, CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(RAT, WEST);
    sfx_play(SFX_SMASH);
    cutscene_effect(DUST, CUTSCENE_EFFECT_BURST, tile(-1, -2));
    cutscene_place(DRAWER, WRECK_ROW, tile(-1, -1), WRECK_DEBRIS);
    if(!cutscene_wait(10))
        return false;

    // Back across the floor, then down the wall, and into the plant by the door.
    cutscene_walk(RAT, tile(-2, -1), PACE, CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait_actors())
        return false;
    cutscene_walk(RAT, tile(-2, 1), PACE);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(RAT, WEST);
    sfx_play(SFX_SMASH);
    cutscene_effect(DUST, CUTSCENE_EFFECT_BURST, tile(-3, 1));
    cutscene_place(POT, WRECK_ROW, tile(-3, 1), WRECK_POT);
    cutscene_place(SOIL, WRECK_ROW, tile(-2, 1), WRECK_DEBRIS);
    if(!cutscene_wait(8))
        return false;

    // Along the rug and back at the traveler.
    cutscene_walk(RAT, tile(0, 1), PACE);
    if(!cutscene_wait_actors())
        return false;
    cutscene_walk(RAT, tile(0, 0), PACE);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_BAT_SQUEAK);
    cutscene_walk(RAT, tile(-2, 0), PACE);
    if(!cutscene_wait_actors())
        return false;
    // The traveler steps back and the rat swerves off.
    cutscene_walk(ALDEN, hall, PACE);
    cutscene_walk(RAT, tile(-3, 0), PACE);
    if(!cutscene_wait_actors())
        return false;
    if(!cutscene_wait(6))
        return false;
    cutscene_walk(RAT, nest, PACE);
    cutscene_walk(ALDEN, tile(-4, 0), 2);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(RAT, WEST);
    if(!cutscene_wait(12))
        return false;
    dialog::giant_rat::sighting();
    return cutscene_fade_out(2);
}
