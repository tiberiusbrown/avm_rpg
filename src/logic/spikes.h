#pragma once

#include "hazard.h"
#include "obstacle_clock.h"
#include "sfx.h"

// In a 256-step cycle, the field starts with the spikes standing. They sink, rest in their holes,
// and rattle with their tips out before they rise again.
inline constexpr uint8_t SPIKE_RAISED_TICKS = 96, SPIKE_WARNING_TICKS = 48;

enum SPIKE_STATE : uint8_t { SPIKE_RAISED, SPIKE_RESTING, SPIKE_WARNING };

constexpr SPIKE_STATE spike_state(uint8_t clock) {
    if(clock < SPIKE_RAISED_TICKS)
        return SPIKE_RAISED;
    return clock < 256 - SPIKE_WARNING_TICKS ? SPIKE_RESTING : SPIKE_WARNING;
}

template <uint16_t RATE> void judge_spikes(uint8_t delay, TileRegion part) {
    if(spike_state(obstacle_clock(game.ticks, RATE, delay)) == SPIKE_RAISED &&
       player_foot_overlaps(part))
        player_defeat();
    bool const rises = obstacle_clock_reaches(game.ticks, RATE, delay, 0);
    if((rises || obstacle_clock_reaches(game.ticks, RATE, delay, 256 - SPIKE_WARNING_TICKS)) &&
       hazard_in_earshot(part.origin, 5, 4))
        sfx_play(rises ? SFX_SPIKE_THRUST : SFX_SPIKE_RATTLE);
}
