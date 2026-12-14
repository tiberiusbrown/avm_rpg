#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Chains Below (quests/chains_below.h). Hale works the winch at the quarry's hoist, and the
// cage lowers the traveler into the southern mine, where goblins come out of the dark for them.
// After the fight the traveler finds Marit with her lock already picked, rides up with her, and
// Hale runs to meet them at the hoist. The mine is only a backdrop: its chambers are as the player
// knows them. The scenes are shown rather than told: nobody narrates, and the creatures, which
// never speak, walk in.

namespace {

// Slots draw in order where actors stand on the same row, so the cage comes before the travelers
// who stand in it.
constexpr uint8_t CAGE = 0, ALDEN = 1, HALE = 2, MARIT = 3, WEST_GOBLIN = 4, EAST_GOBLIN = 5,
                  BRUTE = 6, CHAINS = 7;
constexpr uint8_t ALDEN_ROW = 0, HALE_ROW = 6, MARIT_ROW = 9, BRUTE_ROW = 25, GOBLIN_ROW = 26;
// Effect slot: the dust that the cage shakes loose.
constexpr uint8_t DUST = 0;

constexpr TilePos beside(TilePos from, int8_t dx, int8_t dy) {
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

// Offsets from the hoist's base, in tiles. The traveler stands below it, and Hale beside the post.
constexpr TilePos at_hoist(int8_t dx, int8_t dy) {
    return beside(positions::QuarryHoist, dx, dy);
}

// Offsets from where the cage lands at the foot of the shaft, in the mine's northern chamber.
constexpr TilePos at_cage(int8_t dx, int8_t dy) {
    return beside(positions::ChainsCage, dx, dy);
}

// Offsets from the place where Marit is held.
constexpr TilePos at_cell(int8_t dx, int8_t dy) {
    return beside(positions::ChainsCell, dx, dy);
}

// The traveler tells Hale that they are ready, steps onto the lift, and Hale hauls on the winch
// while the cage goes down.
RPG_NOINLINE bool descend() {
    cutscene_set_scene(at_hoist(0, 0));
    cutscene_place(ALDEN, ALDEN_ROW, at_hoist(0, 1), NORTH);
    cutscene_place(HALE, HALE_ROW, at_hoist(1, 1), WEST);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    dialog::chains_below::descent_ready();
    cutscene_walk(ALDEN, at_hoist(0, 0), 2);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(ALDEN, SOUTH);
    sfx_play(SFX_CREAK);
    if(!cutscene_wait(24))
        return false;

    // Hale walks the bar of the winch to and fro, and the chain pays out.
    for(uint8_t haul = 0; haul < 2; ++haul) {
        sfx_play(SFX_CHAIN_RATTLE);
        cutscene_walk(HALE, at_hoist(2, 1), 2);
        if(!cutscene_wait_actors())
            return false;
        cutscene_walk(HALE, at_hoist(1, 1), 2);
        if(!cutscene_wait_actors())
            return false;
    }
    sfx_play(SFX_CHAIN_RATTLE);
    cutscene_walk(HALE, at_hoist(2, 1), 2);
    return cutscene_fade_out(6);
}

// The cage comes down the shaft and lands. The traveler calls, a chain answers, and goblins come
// out of the dark on both sides, with something larger coming down beside the chain.
RPG_NOINLINE bool arrive() {
    cutscene_set_scene(at_cage(0, -1));
    cutscene_place(CAGE, CAGE_ROW, at_cage(-1, -6), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, at_cage(-1, -6), SOUTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(30))
        return false;

    sfx_play(SFX_CHAIN_RATTLE);
    cutscene_walk(CAGE, at_cage(-1, 0), 1, CUTSCENE_WALK_SLIDE);
    cutscene_walk(ALDEN, at_cage(-1, 0), 1, CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_RUMBLE);
    cutscene_effect(DUST, CUTSCENE_EFFECT_BURST, at_cage(0, 0));
    if(!cutscene_wait(40))
        return false;

    dialog::chains_below::descent_call();
    sfx_play(SFX_CHAIN_RATTLE);
    if(!cutscene_wait(50))
        return false;

    cutscene_place(WEST_GOBLIN, GOBLIN_ROW, at_cage(-6, -1), EAST);
    cutscene_place(EAST_GOBLIN, GOBLIN_ROW, at_cage(5, -1), WEST);
    cutscene_place(BRUTE, BRUTE_ROW, at_cage(-2, -6), SOUTH);
    cutscene_walk(WEST_GOBLIN, at_cage(-3, -1), 2);
    cutscene_walk(EAST_GOBLIN, at_cage(2, -1), 2);
    cutscene_walk(BRUTE, at_cage(-2, -2), 2);
    for(uint8_t step = 0; step < 8; ++step) {
        // The traveler turns to each in turn as they come.
        if(step == 1)
            cutscene_face(ALDEN, WEST);
        else if(step == 3)
            cutscene_face(ALDEN, EAST);
        else if(step == 5)
            cutscene_face(ALDEN, NORTH);
        sfx_play(SFX_STEP);
        if(!cutscene_wait(16))
            return false;
    }
    return cutscene_wait_actors() && cutscene_wait(24) && cutscene_fade_out(8);
}

// Marit paces beside the chain that she has slipped, and the traveler walks in. They go back to
// the cage together, and it carries them up.
RPG_NOINLINE bool free_marit() {
    cutscene_set_scene(at_cell(0, 1));
    cutscene_place(CHAINS, CHAIN_PILE_ROW, at_cell(-1, 0), SOUTH);
    cutscene_place(MARIT, MARIT_ROW, at_cell(0, 0), EAST);
    cutscene_place(ALDEN, ALDEN_ROW, at_cell(0, 4), NORTH);
    if(!cutscene_fade_in(5))
        return false;

    cutscene_walk(MARIT, at_cell(1, 0), 3);
    cutscene_walk(ALDEN, at_cell(0, 2), 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(MARIT, SOUTH);
    if(!cutscene_wait(16))
        return false;
    dialog::chains_below::reunion_arrive();

    // The cage waits where it landed. The camera follows them down to it.
    cutscene_place(CAGE, CAGE_ROW, at_cage(-1, 0), SOUTH);
    cutscene_pan(at_cage(0, -1), 70);
    cutscene_walk(MARIT, at_cage(0, 0), 1, CUTSCENE_WALK_DOWN_FIRST);
    cutscene_walk(ALDEN, at_cage(-1, 0), 1);
    if(!cutscene_wait_actors() || !cutscene_wait_camera())
        return false;
    cutscene_face(MARIT, SOUTH);
    cutscene_face(ALDEN, SOUTH);
    sfx_play(SFX_CREAK);
    if(!cutscene_wait(30))
        return false;

    sfx_play(SFX_CHAIN_RATTLE);
    constexpr CUTSCENE_WALK RISE = CUTSCENE_WALK_SLIDE | CUTSCENE_WALK_LEAVE;
    cutscene_walk(CAGE, at_cage(-1, -6), 1, RISE);
    cutscene_walk(MARIT, at_cage(0, -6), 1, RISE);
    cutscene_walk(ALDEN, at_cage(-1, -6), 1, RISE);
    return cutscene_wait(36) && cutscene_fade_out(6);
}

// The cage reaches the hoist, and Hale runs to meet his sister.
RPG_NOINLINE bool meet_hale() {
    cutscene_set_scene(at_hoist(-1, 1));
    cutscene_place(MARIT, MARIT_ROW, at_hoist(0, 1), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, at_hoist(1, 1), WEST);
    cutscene_place(HALE, HALE_ROW, at_hoist(-5, 1), EAST);
    if(!cutscene_fade_in(5))
        return false;
    sfx_play(SFX_CREAK);
    cutscene_effect(DUST, CUTSCENE_EFFECT_BURST, at_hoist(0, 0));
    cutscene_walk(HALE, at_hoist(-1, 1), 1);
    if(!cutscene_wait_actors() || !cutscene_wait(10))
        return false;

    cutscene_face(MARIT, WEST);
    dialog::chains_below::reunion_meet();
    return cutscene_wait(20) && cutscene_fade_out(8);
}

} // namespace

bool cutscene_chains(bool reunion) {
    if(reunion)
        return free_marit() && meet_hale();
    return descend() && arrive();
}
