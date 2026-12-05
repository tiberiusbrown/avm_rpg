#include "logic/lights_out_cave.h"

#include "map_positions.h"
#include "npc.h"
#include "sfx.h"

// Out of line: every plate of both boards shares it.
RPG_NOINLINE void lights_out_step_plate(uint8_t plate, uint16_t toggles, uint8_t count,
                                        FLAG solved) {
    TransientBits& plates = game.transient_bits;
    plates.toggle_bits(0, toggles);

    // A full run of sixteen plates shifts to all ones without overflowing.
    uint16_t all_down = (uint16_t)(0xFFFFu >> (16 - count));
    if(plates.read_bits(0, count) == all_down) {
        game.set_flag(solved);
        // The last plate is heard to sink, and then the gate to grind open.
        sfx_play(SFX_PLATE_DOWN, SFX_GRIND_OPEN);
        return;
    }
    sfx_play(plates.get_flag(plate) ? SFX_PLATE_DOWN : SFX_PLATE_UP);
}

void lights_out_cave_push_boulder() {
    bool moved = npc_push(NPC_LIGHTS_OUT_CAVE_BOULDER, game.player.facing,
                          positions::LightsOutCaveAlcoveRegion);
    if(moved)
        game.set_flag(FLAG_LIGHTS_OUT_CAVE_OPENED);
    sfx_play(moved ? SFX_BOULDER_ROLL : SFX_ERROR);
}
