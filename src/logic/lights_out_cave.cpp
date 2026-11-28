#include "logic/lights_out_cave.h"

#include "map_positions.h"
#include "npc.h"
#include "sfx.h"

// Out of line: nine plates share it.
RPG_NOINLINE void lights_out_cave_step_plate(uint8_t plate, uint16_t toggles) {
    TransientBits& plates = game.transient_bits;
    plates.toggle_bits(0, toggles);

    constexpr uint16_t ALL_DOWN = (uint16_t)((1u << LIGHTS_OUT_PLATE_COUNT) - 1);
    if(plates.read_bits(0, LIGHTS_OUT_PLATE_COUNT) == ALL_DOWN) {
        game.set_flag(FLAG_LIGHTS_OUT_CAVE_SOLVED);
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
