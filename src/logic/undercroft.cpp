#include "logic/area_undercroft.h"

#include "npc.h"

namespace handler_impl::undercroft {

static constexpr PixelPos origin(bool north) {
    TilePos p = north ? positions::UndercroftNorthStone : positions::UndercroftSouthStone;
    return {(uint16_t)(p.x * TILE), (uint16_t)(p.y * TILE)};
}

static_assert(positions::UndercroftSouthStone.x == positions::UndercroftSouthGate.x &&
              positions::UndercroftSouthStone.y == positions::UndercroftSouthGate.y + 1 &&
              positions::UndercroftNorthStone.x == positions::UndercroftNorthGate.x &&
              positions::UndercroftNorthStone.y == positions::UndercroftNorthGate.y + 1);

RPG_NOINLINE void push(bool north) {
    PixelPos start = origin(north);
    NPC_ID actor = npc_static_spawn({start, NPC_STATIC_STONE_BLOCK});
    if(!actor)
        return;
    npc_static_reserve(actor, {start.x, (uint16_t)(start.y - TILE)});
    game.transient_bits.write_byte(north, 1);
    sfx_play(SFX_SCRAPE_OPEN);
}

// Only one stone can be in motion. It holds the gate from the first frame of the slide.
void advance(bool north) {
    constexpr NPC_ID actor = (NPC_ID)NPC_MANUAL_FIRST;
    uint8_t step = game.transient_bits.read_byte(north);
    PixelPos start = origin(north);
    if(step < TILE && npc_static_place(actor, {start.x, (uint16_t)(start.y - step)})) {
        game.transient_bits.write_byte(north, step + 1);
        return;
    }
    if(npc_static_retire(actor)) {
        game.set_flag(wedge(north));
        sfx_play(SFX_GRIND_OPEN);
    }
    game.transient_bits.write_byte(north, 0);
}

} // namespace handler_impl::undercroft
