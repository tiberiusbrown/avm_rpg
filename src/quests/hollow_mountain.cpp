#include "quests/hollow_mountain.h"

#include "encounter.h"
#include "sfx.h"

void venlor_key() {
    dialog::hollow_mountain::key();
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE void warn_bram() {
    dialog::hollow_mountain::alarm();
    game.set_flag(FLAG_BRAM_WARNED);
    sfx_play(SFX_CRYSTAL_CHIME, SFX_CRYSTAL_CHIME);
    dialog::last_crossing::orders();
    quest_award_reward(QUEST_HOLLOW_MOUNTAIN, 60, 0);
    quest_announce_start(QUEST_LAST_CROSSING);
}

namespace seal {

Actor projection(uint8_t tick, bool upper) {
    constexpr auto ring = positions::SealChamberRing;
    uint8_t p = upper ? (uint8_t)(tick + 96) : tick;
    uint8_t tri = p < 128 ? p : 256 - p;
    uint8_t radius = upper ? 2 : 3;
    uint16_t x = (ring.x - radius) * TILE + (2 * radius * TILE * tri) / 128;
    return {x, (uint16_t)((ring.y + (upper ? -2 : 2)) * TILE), p < 128 ? EAST : WEST, 1};
}

static bool touching(Actor slime) {
    return (uint16_t)(game.player.x + FOOT_CENTER_X - slime.x - 2) < 12 &&
           (uint16_t)(game.player.y + FOOT_CENTER_Y - slime.y - 2) < 12;
}

static bool contact() {
    return touching(projection(phase(), false)) || touching(projection(phase(), true));
}

RPG_NOINLINE void update() {
    if(game.get_flag(FLAG_VENLOR_KEY) || game.get_flag(FLAG_CUTSCENE_PENDING) ||
       encounter_pending())
        return;
    if(!introduced()) {
        game.set_flag(FLAG_CUTSCENE_PENDING);
        return;
    }
    if(interrupted(dark()))
        return;
    uint8_t remaining = interference();
    if(remaining)
        game.transient_bits.write_byte(INTERFERENCE, remaining - 1);
    else if(contact()) {
        game.transient_bits.write_byte(INTERFERENCE, 36);
        sfx_play(SFX_WATER_SPLASH);
    }
    game.transient_bits.write_byte(CLOCK, phase() + 1);
}

RPG_NOINLINE void operate(uint8_t bit) {
    uint8_t old = dark();
    if((old & bit) || interference() || contact() || interrupted(old)) {
        sfx_play(SFX_ERROR);
        return;
    }
    game.transient_bits.write_bits(0, 3, old | bit);
    sfx_play(SFX_CRYSTAL_CHIME);
    if(!old)
        dialog::hollow_mountain::first_success();
    else
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

TilePos nearest() {
    uint8_t best = 255;
    TilePos target{};
    for(uint8_t bit = 1; bit <= 4; bit <<= 1) {
        if(dark() & bit)
            continue;
        TilePos p = fitting(bit);
        int dx = (game.player.x + FOOT_CENTER_X) / TILE - p.x;
        int dy = (game.player.y + FOOT_CENTER_Y) / TILE - p.y;
        int distance = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
        if(distance < best) {
            best = distance;
            target = p;
        }
    }
    return target;
}

} // namespace seal
