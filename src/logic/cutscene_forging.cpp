#include "cutscenes.h"

#include "cutscene.h"
#include "map_positions.h"
#include "sfx.h"

#include <avm.h>

// Ulf takes the cold iron to his forge. He walks to the anvil beside the hearth and hammers the ore
// into a fang, the sparks fly with each blow, and he plunges it into the quenching bucket. The
// traveler watches from below the anvil, and the next word with Ulf puts the fang in their hand.

namespace {

constexpr uint8_t ALDEN = 0, ALDEN_ROW = 0, ULF = 1, ULF_ROW = 6;
// Effect slots: a burst for each blow, and the sparks that fly between blows.
constexpr uint8_t BLOW = 0, SPARKS = 1;
constexpr uint8_t BLOWS = 5, BLOW_FRAMES = 22;

// Offsets from the smith's usual place, in tiles. The hearth is above the anvil, two tiles east.
constexpr TilePos at(int8_t dx, int8_t dy) {
    return {positions::UlfForge.area, (uint8_t)(positions::UlfForge.x + dx),
            (uint8_t)(positions::UlfForge.y + dy)};
}

} // namespace

bool cutscene_forging() {
    constexpr TilePos ANVIL = at(2, 0);

    cutscene_set_scene(ANVIL);
    cutscene_place(ULF, ULF_ROW, at(0, 0), EAST);
    // Below the anvil, where the traveler watches the smith work.
    cutscene_place(ALDEN, ALDEN_ROW, at(2, 1), NORTH);
    sfx_play(SFX_FIRE_CRACKLE);
    if(!cutscene_fade_in(5) || !cutscene_wait(30))
        return false;

    // He steps up to the anvil.
    cutscene_walk(ULF, at(1, 0), 2);
    if(!cutscene_wait_actors() || !cutscene_wait(20))
        return false;

    for(uint8_t blow = 0; blow < BLOWS; ++blow) {
        cutscene_effect(BLOW, CUTSCENE_EFFECT_BURST, ANVIL);
        sfx_play(SFX_CLASH);
        // The sparks begin with the second blow and fly until the bucket.
        if(blow == 1)
            cutscene_effect(SPARKS, CUTSCENE_EFFECT_CASCADE, ANVIL);
        if(!cutscene_wait(BLOW_FRAMES))
            return false;
    }

    cutscene_stop_effect(SPARKS);
    sfx_play(SFX_STEAM_HISS);
    return cutscene_wait(60) && cutscene_fade_out(5);
}
