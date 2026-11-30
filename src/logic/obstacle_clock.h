#ifndef LOGIC_OBSTACLE_CLOCK_H
#define LOGIC_OBSTACLE_CLOCK_H

#include <stdint.h>

// The clock of timed obstacles, for every area's handlers: spikes, waves, vanishing ground and the
// like.
//
// An obstacle keeps no state. What it does at any moment follows from game.ticks alone, so the
// gameplay handler that judges the traveler and the tile pass that shows the obstacle agree, as do
// the handlers of every chunk that the obstacle crosses, and nothing is saved.
//
// An obstacle repeats a cycle, which its clock counts from 0 to 255 before it starts again. Its
// `rate` sets how long a cycle lasts, which is 65536 / rate ticks of 20 ms:
//
//     rate      64    128    192    256    320    384    512   1024
//     ticks   1024    512  341.3    256  204.8  170.7    128     64
//
// A `delay` and every mark are steps of the clock, each a 256th of a cycle, so a delay of 128
// starts half a cycle late at any rate. At a rate of 256 a step is a tick. A cycle that is not a
// whole number of ticks runs a tick longer some times than others. The tick counter wraps every
// 65536 ticks, about 22 minutes, without a skip at any rate.
//
// To make an obstacle:
//
// 1. Name its rate once, as a constant. Use a multiple of 64, so that all such obstacles repeat
//    together within 1024 ticks, few enough for a native test to search every moment. A rate of 256
//    compiles to no multiplication; another costs one a call.
// 2. Mark where each state starts in steps of the clock. Where a state has to last long enough for
//    the traveler to act, as a warning does, take its length from obstacle_steps(), which counts in
//    ticks: the same number of steps lasts less at a higher rate.
// 3. Show and judge a state by a range, such as obstacle_clock(...) < mark.
// 4. Start a sound with obstacle_clock_reaches(), never by testing the clock for equality: below a
//    rate of 256 the clock stays on a step for several ticks, and above it passes over steps.
//
// For example, jets of flame that burn for the first quarter of each cycle, after a warning of at
// least 40 ticks:
//
//     inline constexpr uint16_t FLAME_RATE = 320;
//     inline constexpr uint8_t FLAME_BURNING = 64;
//     inline constexpr uint8_t FLAME_WARNING = obstacle_steps(FLAME_RATE, 40);
//
//     // In the gameplay stage, for the jet whose cycle starts `delay` steps late:
//     if(obstacle_clock(game.ticks, FLAME_RATE, delay) < FLAME_BURNING &&
//        player_foot_overlaps(jet))
//         player_defeat();
//     if(obstacle_clock_reaches(game.ticks, FLAME_RATE, delay, 256 - FLAME_WARNING))
//         sfx_play(SFX_FLAME_WARNING);

// Where in its cycle an obstacle stands.
constexpr uint8_t obstacle_clock(uint16_t ticks, uint16_t rate, uint8_t delay) {
    // An unsigned product, which wraps alike on the guest and on a host.
    return (uint8_t)(((uint16_t)(1u * ticks * rate) >> 8) - delay);
}

// Whether the clock comes to `mark`, or passes it, on this tick: true on exactly one tick of each
// cycle.
constexpr bool obstacle_clock_reaches(uint16_t ticks, uint16_t rate, uint8_t delay, uint8_t mark) {
    // At a step a tick the clock stands on each mark for exactly one tick, a cheaper test.
    if(rate == 256)
        return obstacle_clock(ticks, rate, delay) == mark;
    uint16_t const start = (uint16_t)((uint8_t)(mark + delay) << 8);
    // How far the cycle has run past the mark, in 256ths of a step: less than one tick's advance on
    // the first tick only.
    return (uint16_t)(1u * ticks * rate - start) < rate;
}

// Declared and never defined. A length that no state of a cycle can hold fails to compile.
void obstacle_state_outlasts_cycle();

// The fewest steps of the clock whose state lasts at least `ticks` ticks in every cycle.
consteval uint8_t obstacle_steps(uint16_t rate, uint16_t ticks) {
    uint32_t const steps = ((uint32_t)ticks * rate + 255) / 256;
    if(steps > 255)
        obstacle_state_outlasts_cycle();
    return (uint8_t)steps;
}

#endif
