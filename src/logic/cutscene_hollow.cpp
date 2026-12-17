#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "logic/seal.h"
#include "sfx.h"

namespace {
using namespace positions;
constexpr auto RING = SealChamberRing;
constexpr TilePos ALDEN{RING.area, RING.x - 1, RING.y + 1};

// Slots 7–9 leave room for the whole escaping pack.
void channels(uint8_t dark) {
    uint8_t slot = 7;
    for(uint8_t bit = 1; bit <= 4; bit <<= 1)
        cutscene_place(slot++, dark & bit ? DARK_ROW : CHANNEL_ROW, seal::fitting(bit),
                       bit == 1   ? EAST
                       : bit == 2 ? SOUTH
                                  : WEST);
}
} // namespace

RPG_NOINLINE bool cutscene_seal_arrival() {
    cutscene_set_scene(SealChamberSpawn);
    channels(0);
    cutscene_place(0, 0, SealChamberSpawn, NORTH);
    cutscene_place(1, 31, SealChamberMalrec, SOUTH);
    if(!cutscene_fade_in(2))
        return false;
    cutscene_pan(SealWest, 36);
    if(!cutscene_wait_camera())
        return false;
    cutscene_pan(seal::stance(2), 32);
    if(!cutscene_wait_camera() || !cutscene_wait(12))
        return false;
    dialog::hollow_mountain::arrival();
    cutscene_pan(SealEast, 32);
    if(!cutscene_wait_camera() || !cutscene_wait(12))
        return false;
    dialog::hollow_mountain::lines();
    return cutscene_fade_out(2);
}

RPG_NOINLINE bool cutscene_king_slime() {
    uint8_t dark = seal::dark();
    uint8_t last = 7 ^ dark;
    TilePos wizard = seal::stance(last);
    cutscene_set_scene(wizard);
    channels(dark);
    cutscene_place(0, 0, ALDEN, NORTH);
    cutscene_place(1, 31, SealChamberMalrec, SOUTH);
    if(!cutscene_fade_in(2) || !cutscene_wait(12))
        return false;
    channels(7);
    sfx_play(SFX_LEVER_OFF);
    if(!cutscene_wait(12))
        return false;
    dialog::hollow_mountain::meeting();
    cutscene_walk(1, wizard, 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(1, last == 1 ? WEST : last == 2 ? NORTH : EAST);
    dialog::hollow_mountain::force();
    channels(dark);
    sfx_play(SFX_ARCANE_SURGE);
    cutscene_effect(1, CUTSCENE_EFFECT_BURST, wizard, 18);
    if(!cutscene_wait(18))
        return false;
    cutscene_face(1, last == 1 ? EAST : last == 2 ? SOUTH : WEST);
    cutscene_pan(RING, 22);
    cutscene_effect(0, CUTSCENE_EFFECT_SWIRL, RING);
    sfx_play(SFX_ARCANE_CASCADE);
    if(!cutscene_wait(36))
        return false;
    dialog::hollow_mountain::triumph();
    cutscene_stop_effect(0);
    cutscene_effect(0, CUTSCENE_EFFECT_FLASH, RING, 5);
    sfx_play(SFX_GUARDIAN_CRUMBLE);
    channels(7);
    cutscene_place(2, KING_SLIME_ROW, SealChamberKing, SOUTH);
    if(!cutscene_wait(60))
        return false;
    dialog::hollow_mountain::disappointment();
    cutscene_effect(1, CUTSCENE_EFFECT_BURST, wizard, 14);
    sfx_play(SFX_ARCANE_SURGE);
    cutscene_remove(1);
    cutscene_walk(2, RING, 1);
    return cutscene_wait_actors() && cutscene_wait(14) && cutscene_fade_out(4);
}

RPG_NOINLINE bool cutscene_breakout() {
    constexpr TilePos side{ALDEN.area, ALDEN.x - 2, ALDEN.y};
    cutscene_set_scene(SealChamberKing);
    channels(7);
    cutscene_place(0, 0, side, EAST);
    if(!cutscene_fade_in(4))
        return false;
    cutscene_effect(0, CUTSCENE_EFFECT_SWIRL, RING);
    sfx_play(SFX_ARCANE_CASCADE);
    static constexpr uint8_t PROGMEM rows[] = {18, 16, 21, 22, 20, 18};
    for(uint8_t i = 0; i < sizeof(rows); ++i) {
        cutscene_place(i + 1, rows[i], RING, SOUTH);
        cutscene_walk(i + 1, SealChamberExit, 1, CUTSCENE_WALK_LEAVE);
        if(!cutscene_wait(17))
            return false;
    }
    cutscene_stop_effect(0);
    if(!cutscene_wait_actors())
        return false;
    dialog::hollow_mountain::escape();
    return cutscene_fade_out(5);
}
