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
constexpr uint8_t SLIME_ROW = 22;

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

// A slime that Malrec calls up swirls into being and sets off to one side, as on patrol.
[[nodiscard]] RPG_NOINLINE static bool summon_guard(uint8_t slot, TilePos at, TilePos to,
                                                    uint8_t frames) {
    cutscene_place(slot, SLIME_ROW, at, SOUTH, CUTSCENE_ARRIVE_VORTEX);
    cutscene_walk(slot, to, 3);
    return cutscene_wait(frames);
}

RPG_NOINLINE bool cutscene_seal_arrival() {
    cutscene_set_scene(SealChamberSpawn);
    channels(0);
    cutscene_place(0, 0, SealChamberSpawn, NORTH);
    cutscene_place(1, 31, SealChamberMalrec, SOUTH);
    if(!cutscene_fade_in(2) || !cutscene_wait(20))
        return false;
    cutscene_pan(SealWest, 90);
    if(!cutscene_wait_camera() || !cutscene_wait(20))
        return false;
    cutscene_pan(seal::stance(2), 70);
    if(!cutscene_wait_camera() || !cutscene_wait(16))
        return false;
    dialog::hollow_mountain::arrival();
    dialog::hollow_mountain::summon();
    sfx_play(SFX_ARCANE_SURGE);
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, SealChamberMalrec, 18);
    if(!cutscene_wait(24))
        return false;
    // One rises in front of each crystal, and two more between Alden and the ring.
    constexpr TilePos north = seal::stance(2), west = seal::stance(1), east = seal::stance(4);
    if(!summon_guard(2, north, {north.area, north.x - 1, north.y}, 60))
        return false;
    cutscene_pan(west, 70);
    if(!cutscene_wait_camera() || !summon_guard(3, west, {west.area, west.x, west.y + 1}, 60))
        return false;
    cutscene_pan(east, 80);
    if(!cutscene_wait_camera() || !summon_guard(4, east, {east.area, east.x, east.y - 1}, 60))
        return false;
    dialog::hollow_mountain::lines();
    cutscene_pan(SealChamberSpawn, 80);
    if(!cutscene_wait_camera() ||
       !summon_guard(5, {RING.area, RING.x - 2, RING.y + 3},
                     {RING.area, RING.x - 1, RING.y + 3}, 16) ||
       !summon_guard(6, {RING.area, RING.x + 2, RING.y + 2},
                     {RING.area, RING.x + 1, RING.y + 2}, 72))
        return false;
    return cutscene_fade_out(2);
}

RPG_NOINLINE bool cutscene_king_slime() {
    // All three crystals are dark. Malrec drives the spell back through them from the north one.
    TilePos wizard = seal::stance(2);
    cutscene_set_scene(wizard);
    channels(7);
    cutscene_place(0, 0, ALDEN, NORTH);
    cutscene_place(1, 31, SealChamberMalrec, SOUTH);
    if(!cutscene_fade_in(2) || !cutscene_wait(12))
        return false;
    sfx_play(SFX_LEVER_OFF);
    if(!cutscene_wait(12))
        return false;
    dialog::hollow_mountain::meeting();
    cutscene_walk(1, wizard, 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(1, NORTH);
    dialog::hollow_mountain::force();
    channels(0);
    sfx_play(SFX_ARCANE_SURGE);
    cutscene_effect(1, CUTSCENE_EFFECT_BURST, wizard, 18);
    if(!cutscene_wait(18))
        return false;
    cutscene_face(1, SOUTH);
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
