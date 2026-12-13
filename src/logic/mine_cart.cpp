#include "logic/area_hollow_mountain.h"

namespace handler_impl::mine {

constexpr auto START = positions::HollowCart;
constexpr uint8_t DISTANCE = positions::HollowTimber.x - START.x;
constexpr uint8_t STEP = 6;

void release() {
    if(!game.get_flag(FLAG_MINE_POINTS)) {
        dialog_show(dialog::hollow_mountain::siding());
        return;
    }
    game.transient_bits.write_byte(0, 1);
    sfx_play(SFX_BOULDER_ROLL);
}

void advance() {
    uint8_t tick = game.transient_bits.read_byte(0);
    if(tick == STEP * DISTANCE) {
        game.transient_bits.write_byte(0, 0);
        game.set_flag(FLAG_TIMBER_BROKEN);
        sfx_play(SFX_GUARDIAN_CRUMBLE);
    } else {
        game.transient_bits.write_byte(0, tick + 1);
    }
}

void show_cart() {
    // Lay the switched track first so the moving cart always draws on top.
    constexpr auto points = positions::HollowPoints;
    if(game.get_flag(FLAG_MINE_POINTS))
        set_tile<TilePos{points.area, points.x, START.y}>(CAVE_TILE_RAIL_HORIZONTAL);
    uint8_t tick = game.transient_bits.read_byte(0);
    if(game.get_flag(FLAG_TIMBER_BROKEN) || tick) {
        set_tile<START>(CAVE_TILE_RAIL_EAST_SOUTH);
        if(tick)
            set_tile({START.area, (uint8_t)(START.x + (tick - 1) / STEP), START.y},
                     CAVE_TILE_MINECART_FULL);
    }
}

} // namespace handler_impl::mine
