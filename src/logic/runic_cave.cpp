#include "logic/area_runic_cave.h"

namespace handler_impl::runic_cave {

void advance() {
    if(!game.get_flag(FLAG_RUNIC_CAVE_SOLVED) && BOARD.tick() == ROYAL &&
       BOARD.axis(ROYAL, ROYAL_BLOCK) == positions::RunicCaveTargetRegion.origin.x) {
        game.transient_bits.set_flag(SOLVED_THIS_VISIT);
        game.set_flag(FLAG_RUNIC_CAVE_SOLVED);
        sfx_play(SFX_ORB_LIGHT, SFX_GRIND_OPEN);
    }
}

void show() {
    bool arrived_solved =
        game.get_flag(FLAG_RUNIC_CAVE_SOLVED) && !game.transient_bits.get_flag(SOLVED_THIS_VISIT);
    show_sliding_blocks<BOARD>(arrived_solved ? SOLVED_OFFSETS : nullptr);
}

void interact() {
    if(!game.get_flag(FLAG_RUNIC_CAVE_SOLVED))
        BOARD.interact(positions::RunicCaveBoardRegion);
}

} // namespace handler_impl::runic_cave
