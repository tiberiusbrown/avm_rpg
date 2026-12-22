#include "quests/hollow_mountain.h"

#include "encounter.h"
#include "sfx.h"

#include <string.h>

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

// A lane is centered on a tile about the ring and reaches `radius` tiles either side of it, along a
// row or down a column. Its projection travels two lanes' length every 256 / `speed` ticks, at a
// pace no faster than the traveler's. Five lanes cross the chamber and two run up and down it, so
// that each crystal's stance is swept and little of the floor between them is never crossed.
// A lane in pixels, from its west or north end.
struct ProjectionLane {
    uint8_t x, y, length;
    bool vertical;
    uint8_t phase, speed;
};

// The lane centered `dx` and `dy` tiles from the ring.
static constexpr ProjectionLane lane_about_ring(int8_t dx, int8_t dy, uint8_t radius, bool vertical,
                                                uint8_t phase, uint8_t speed) {
    constexpr auto ring = positions::SealChamberRing;
    return {(uint8_t)((ring.x + dx - (vertical ? 0 : radius)) * TILE),
            (uint8_t)((ring.y + dy - (vertical ? radius : 0)) * TILE),
            (uint8_t)(2 * radius * TILE),
            vertical,
            phase,
            speed};
}

static constexpr ProjectionLane PROGMEM LANES[PROJECTIONS] = {
    lane_about_ring(0, -2, 1, false, 36, 2), lane_about_ring(0, 0, 2, false, 136, 1),
    lane_about_ring(0, 1, 3, false, 212, 1), lane_about_ring(0, 2, 3, false, 136, 1),
    lane_about_ring(0, 3, 3, false, 88, 1),  lane_about_ring(-3, 1, 2, true, 172, 1),
    lane_about_ring(3, 0, 2, true, 96, 1),
};

Actor projection(uint8_t tick, uint8_t lane) {
    ProjectionLane l;
    memcpy_P(&l, &LANES[lane], sizeof(l));
    uint8_t p = (uint8_t)(tick * l.speed + l.phase);
    uint8_t tri = p < 128 ? p : (uint8_t)-p;
    uint8_t along = (uint8_t)((uint16_t)(l.length * tri) >> 7);
    if(l.vertical)
        return {l.x, (uint16_t)(l.y + along), p < 128 ? SOUTH : NORTH, 1};
    return {(uint16_t)(l.x + along), l.y, p < 128 ? EAST : WEST, 1};
}

static bool touching(Actor slime) {
    return (uint16_t)(game.player.x + FOOT_CENTER_X - slime.x - 2) < 12 &&
           (uint16_t)(game.player.y + FOOT_CENTER_Y - slime.y - 2) < 12;
}

// Whether the lane passes near enough for its slime to touch the traveler, which is cheaper to
// ask than where the slime is.
static bool passes(uint8_t lane) {
    ProjectionLane l;
    memcpy_P(&l, &LANES[lane], sizeof(l));
    if(l.vertical)
        return (uint16_t)(game.player.x + FOOT_CENTER_X - l.x - 2) < 12;
    return (uint16_t)(game.player.y + FOOT_CENTER_Y - l.y - 2) < 12;
}

// The lane of the first slime that touches the traveler, or PROJECTIONS. Out of line, so that the
// lanes' locals are not on the stack below a crystal's dialog.
RPG_NOINLINE static uint8_t touching_lane() {
    for(uint8_t lane = 0; lane < PROJECTIONS; ++lane)
        if(passes(lane) && !beaten(lane) && touching(projection(phase(), lane)))
            return lane;
    return PROJECTIONS;
}

void beat_slime() {
    uint8_t lane = touching_lane();
    if(lane < PROJECTIONS)
        game.transient_bits.write_byte(BEATEN,
                                       (uint8_t)(game.transient_bits.read_byte(BEATEN) | 1u << lane));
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
    // The clock waits for the fight, so the slime is still here when it has been won.
    if(touching_lane() < PROJECTIONS) {
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + SEAL_SLIME_SPAWN));
        return;
    }
    game.transient_bits.write_byte(CLOCK, phase() + 1);
}

RPG_NOINLINE void operate(uint8_t bit) {
    uint8_t old = dark();
    if((old & bit) || touching_lane() < PROJECTIONS || interrupted(old)) {
        sfx_play(SFX_ERROR);
        return;
    }
    game.transient_bits.write_bits(0, 3, old | bit);
    sfx_play(SFX_CRYSTAL_CHIME);
    if(interrupted(dark()))
        game.set_flag(FLAG_CUTSCENE_PENDING);
    else if(!old)
        dialog::hollow_mountain::first_success();
    else
        dialog::hollow_mountain::second_success();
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
