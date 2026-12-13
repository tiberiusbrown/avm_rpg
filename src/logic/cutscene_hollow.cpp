#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

namespace {
using namespace positions;
constexpr auto RING = SealChamberRing;
constexpr TilePos ALDEN{RING.area, RING.x - 1, RING.y + 1};
constexpr TilePos WIZARD{RING.area, RING.x + 2, RING.y};
} // namespace

RPG_NOINLINE bool cutscene_king_slime() {
    cutscene_set_scene(RING);
    cutscene_place(0, 0, ALDEN, NORTH);
    cutscene_place(1, 31, WIZARD, WEST);
    if(!cutscene_fade_in(5))
        return false;
    cutscene_face(1, SOUTH);
    dialog::hollow_mountain::meeting();
    cutscene_face(1, WEST);
    cutscene_effect(0, CUTSCENE_EFFECT_SWIRL, RING);
    sfx_play(SFX_ARCANE_CASCADE);
    if(!cutscene_wait(36))
        return false;
    dialog::hollow_mountain::triumph();
    cutscene_stop_effect(0);
    cutscene_effect(0, CUTSCENE_EFFECT_FLASH, RING, 5);
    sfx_play(SFX_GUARDIAN_CRUMBLE);
    cutscene_place(2, KING_SLIME_ROW, RING, SOUTH);
    if(!cutscene_wait(60))
        return false;
    dialog::hollow_mountain::disappointment();
    cutscene_effect(1, CUTSCENE_EFFECT_BURST, WIZARD, 14);
    sfx_play(SFX_ARCANE_SURGE);
    cutscene_remove(1);
    cutscene_walk(2, WIZARD, 1);
    return cutscene_wait_actors() && cutscene_wait(14) && cutscene_fade_out(4);
}

RPG_NOINLINE bool cutscene_breakout() {
    constexpr TilePos side{ALDEN.area, ALDEN.x - 2, ALDEN.y};
    cutscene_set_scene(SealChamberKing);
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
