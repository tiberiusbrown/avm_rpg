#include "logic/area_barn.h"

namespace handler_impl {

static constexpr uint8_t CRATE_PROGRESS_BYTE = 0;
// The barn's only NPC is the sliding crate.
static constexpr NPC_ID FIRST_PROP = (NPC_ID)NPC_MANUAL_FIRST;

static constexpr PixelPos tile_origin(TilePos tile) {
    return {(uint16_t)(tile.x * TILE), (uint16_t)(tile.y * TILE)};
}

bool barn_crate_sliding() {
    return game.transient_bits.read_byte(CRATE_PROGRESS_BYTE) != 0;
}

void barn_push_crate() {
    constexpr TilePos aside = positions::BarnCrateAside;
    constexpr PixelPos destination = tile_origin(aside);
    static_assert(aside.x == positions::BarnHatch.x + 1 && aside.y == positions::BarnHatch.y &&
                  aside.x / CHUNK_WIDTH == positions::BarnHatch.x / CHUNK_WIDTH);
    if(tile_solid(cached_tile(aside)) || npc_square_occupied(destination))
        return;
    NPC_ID id = npc_static_spawn({tile_origin(positions::BarnHatch), NPC_STATIC_CRATE});
    if(!id)
        return;

    npc_static_reserve(id, destination);
    game.transient_bits.write_byte(CRATE_PROGRESS_BYTE, 1);
    sfx_play(SFX_SCRAPE_OPEN);
}

void barn_slide_crate() {
    constexpr PixelPos start = tile_origin(positions::BarnHatch);
    uint8_t progress = game.transient_bits.read_byte(CRATE_PROGRESS_BYTE);
    if(progress < TILE &&
       npc_static_place(FIRST_PROP, {(uint16_t)(start.x + progress), start.y})) {
        game.transient_bits.write_byte(CRATE_PROGRESS_BYTE, (uint8_t)(progress + 1));
        return;
    }
    if(npc_static_retire(FIRST_PROP))
        game.set_flag(FLAG_BARN_HATCH_REVEALED);
    game.transient_bits.write_byte(CRATE_PROGRESS_BYTE, 0);
}

} // namespace handler_impl
