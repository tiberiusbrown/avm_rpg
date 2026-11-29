#include "logic/inscription_shrine.h"

#include "chunk.h"
#include "dialog.h"
#include "npc.h"
#include "sfx.h"

#ifdef RPG_AVM
#include <avm.h>
#endif

// How long the screen stays white when the cursed floor takes the traveler, in frames.
static constexpr uint8_t CURSE_FLASH_FRAMES = 6;

// The safe tiles of the cursed floor as bits, row by row from its north-west corner.
static constexpr uint32_t make_safe_tiles() {
    constexpr TileRegion floor = SHRINE_CURSED_FLOOR;
    static_assert(floor.width * floor.height <= 32, "the cursed floor fits one word of bits");
    uint32_t tiles = 0;
    for(TilePos step : SHRINE_PATH)
        tiles |=
            (uint32_t)1 << ((step.y - floor.origin.y) * floor.width + (step.x - floor.origin.x));
    return tiles;
}

static constexpr uint32_t SAFE_TILES = make_safe_tiles();

// A brief white screen. Host tests show nothing.
static void curse_flash() {
#ifdef RPG_AVM
    for(uint8_t frame = 0; frame < CURSE_FLASH_FRAMES; ++frame) {
        input_wait_frame();
        avm_draw_filled_rect_white(0, 0, 128, 64);
        avm_display(false);
    }
#endif
}

RPG_NOINLINE void shrine_take_lantern() {
    game.transient_bits.set_flag(SHRINE_BIT_LANTERN);
    sfx_play(SFX_ORB_LIGHT);
    // The pedestal empties and the markings in reach show behind the words.
    refresh_tile_cache();
    dialog::inscription_shrine::lantern();
}

void shrine_open_passage() {
    game.transient_bits.set_flag(SHRINE_BIT_PASSAGE);
    sfx_play(SFX_GRIND_OPEN);
}

// Out of line: four seals share it.
RPG_NOINLINE void shrine_touch_seal(uint8_t place) {
    TransientBits& visit = game.transient_bits;
    uint8_t const lit = (uint8_t)visit.read_bits(SHRINE_BIT_SEALS, SHRINE_SEAL_BITS);
    if(place != lit) {
        visit.write_bits(SHRINE_BIT_SEALS, SHRINE_SEAL_BITS, 0);
        sfx_play(SFX_ERROR);
        return;
    }
    if(lit + 1 == SEAL_COUNT) {
        game.set_flag(FLAG_INSCRIPTION_SHRINE_SOLVED);
        // The last seal is heard to wake, and then the gates to grind open.
        sfx_play(SFX_ORB_LIGHT, SFX_GRIND_OPEN);
        return;
    }
    visit.write_bits(SHRINE_BIT_SEALS, SHRINE_SEAL_BITS, (uint16_t)(lit + 1));
    sfx_play(SFX_CRYSTAL_CHIME);
}

// The curse of the floor: a white flash, and the traveler stands where the floor begins. The
// visit goes on, so the lantern, the open wall and the seals are kept: this moves the traveler
// within the room rather than through teleport_player, which would end the visit. It reports a
// teleport all the same, so the frame stops here, takes no step, and fades the room back in.
static void curse() {
    sfx_play(SFX_ARCANE_SURGE);
    curse_flash();
    constexpr uint8_t x = positions::InscriptionShrineCurseReturn.x,
                      y = positions::InscriptionShrineCurseReturn.y;
    game.player = {x * TILE, y * TILE, NORTH, 0};
    game.previous_player_tile.x = x;
    game.previous_player_tile.y = y;
    game.can_interact = false;
    frame_pressed = 0;
    teleported = true;
}

// Out of line: the parts of the floor in each chunk share it.
RPG_NOINLINE void shrine_floor_step(TileRegion part) {
    if(!game.player.walking)
        return;
    TilePos const tile{game.area, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                       (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)};
    if(tile == game.previous_player_tile || !part.contains(tile))
        return;
    constexpr TileRegion floor = SHRINE_CURSED_FLOOR;
    uint8_t const index =
        (uint8_t)((tile.y - floor.origin.y) * floor.width + (tile.x - floor.origin.x));
    if(!(SAFE_TILES >> index & 1))
        curse();
}

void shrine_left() {
    game.transient_bits.set_flag(ABANDONED_HOUSE_BIT_DRESSER_ASIDE);
}

// Out of line, so that its frame does not grow that of the world update, which calls it.
RPG_NOINLINE void abandoned_house_push_dresser() {
    bool const aside =
        shrine_solved() || game.transient_bits.get_flag(ABANDONED_HOUSE_BIT_DRESSER_ASIDE);
    if(npc_push(NPC_ABANDONED_HOUSE_DRESSER, game.player.facing,
                positions::AbandonedHouseDresserSlideRegion)) {
        game.transient_bits.set_flag(ABANDONED_HOUSE_BIT_DRESSER_ASIDE);
        sfx_play(SFX_BOULDER_ROLL);
        return;
    }
    sfx_play(SFX_ERROR);
    // A push from the wrong side finds the clue to the right one.
    if(!aside)
        dialog::abandoned_house::stuck();
}
