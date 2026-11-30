#ifndef LOGIC_CRYSTAL_CAVE_H
#define LOGIC_CRYSTAL_CAVE_H

#include "map_positions.h"
#include "obstacle_clock.h"
#include "rpg.h"

// The rules of the crystal cave's three obstacle chambers. Every obstacle keeps time with the
// shared obstacle clock (obstacle_clock.h), so it keeps no state and every attempt meets the same
// rhythm. All repeat every 256 ticks (5.12 seconds). At that rate a step of the clock is a tick,
// which is how the delays and lengths below are given.
inline constexpr uint16_t CRYSTAL_CAVE_RATE = 256;

constexpr uint8_t crystal_cave_clock(uint16_t ticks, uint8_t delay) {
    return obstacle_clock(ticks, CRYSTAL_CAVE_RATE, delay);
}

// ---- Spike fields ----

// The fields from west to east, each across the whole gallery. Neighbors rise in turn, and the
// ground between them is never struck.
inline constexpr TileRegion SPIKE_FIELDS[] = {
    positions::CrystalCaveSpikesARegion, positions::CrystalCaveSpikesBRegion,
    positions::CrystalCaveSpikesCRegion, positions::CrystalCaveSpikesDRegion};
inline constexpr uint8_t SPIKE_FIELD_COUNT = sizeof(SPIKE_FIELDS) / sizeof(SPIKE_FIELDS[0]);
inline constexpr uint8_t SPIKE_DELAYS[SPIKE_FIELD_COUNT] = {0, 128, 64, 192};

// A cycle starts with the spikes standing. They sink, rest in their holes, and rattle with their
// tips out before they rise again.
inline constexpr uint8_t SPIKE_RAISED_TICKS = 96, SPIKE_WARNING_TICKS = 48;

enum SPIKE_STATE : uint8_t { SPIKE_RAISED, SPIKE_RESTING, SPIKE_WARNING };

constexpr SPIKE_STATE spike_state(uint8_t clock) {
    if(clock < SPIKE_RAISED_TICKS)
        return SPIKE_RAISED;
    return clock < 256 - SPIKE_WARNING_TICKS ? SPIKE_RESTING : SPIKE_WARNING;
}

// ---- Shockwaves ----

// The pulse crystals of the grotto. Each charges, with motes rising from every tile that its wave
// will cross, and then sends a ring outward, one tile at a time.
inline constexpr TilePos PULSE_CRYSTALS[] = {positions::CrystalCavePulseA,
                                             positions::CrystalCavePulseB};
inline constexpr uint8_t PULSE_CRYSTAL_COUNT = sizeof(PULSE_CRYSTALS) / sizeof(PULSE_CRYSTALS[0]);
inline constexpr uint8_t PULSE_DELAYS[PULSE_CRYSTAL_COUNT] = {0, 128};
inline constexpr uint8_t PULSE_CHARGE_TICKS = 48;
inline constexpr uint8_t WAVE_RADIUS = 6, WAVE_STEP_TICKS = 8;

// The grotto that the waves cross, and all the rock in it: formations, and the places where its
// walls step in. Rock and crystals stop a wave, so the ground behind them is sheltered.
inline constexpr TileRegion SHOCKWAVE_FLOOR = positions::CrystalCaveShockwavesRegion;
inline constexpr TileRegion SHOCKWAVE_ROCKS[] = {
    positions::CrystalCaveRockARegion, positions::CrystalCaveRockBRegion,
    positions::CrystalCaveRockCRegion, positions::CrystalCaveRockDRegion,
    positions::CrystalCaveRockERegion, positions::CrystalCaveRockFRegion,
    positions::CrystalCaveRockGRegion, positions::CrystalCaveRockHRegion,
    positions::CrystalCaveRockIRegion, positions::CrystalCaveRockJRegion,
    positions::CrystalCaveRockKRegion, positions::CrystalCaveRockLRegion,
    positions::CrystalCaveRockMRegion, positions::CrystalCaveRockNRegion};

// The ring, from 1 to WAVE_RADIUS, that a crystal's wave stands on, or 0 between waves.
constexpr uint8_t wave_ring(uint8_t clock) {
    return clock < WAVE_RADIUS * WAVE_STEP_TICKS ? (uint8_t)(clock / WAVE_STEP_TICKS + 1) : 0;
}

constexpr bool pulse_charging(uint8_t clock) {
    return clock >= 256 - PULSE_CHARGE_TICKS;
}

// One crystal charges or sends its wave at a time, so one picture a frame shows it.
static_assert(
    [] {
        for(uint16_t tick = 0; tick < 256; ++tick) {
            uint8_t busy = 0;
            for(uint8_t delay : PULSE_DELAYS) {
                uint8_t const clock = crystal_cave_clock(tick, delay);
                busy += wave_ring(clock) != 0 || pulse_charging(clock);
            }
            if(busy > 1)
                return false;
        }
        return true;
    }(),
    "the crystals take turns");

// The overlay frame that ring `ring` of a crystal's wave shows on a tile of the grotto's floor, or
// OVERLAY_EMPTY where it does not pass. A wave strikes exactly the tiles that show a frame.
uint8_t shockwave_frame(uint8_t crystal, uint8_t ring, TilePos tile);
// Whether any wave ever passes over a tile.
bool shockwave_reaches(TilePos tile);

// ---- Stepping stones ----

// The phasing stones of the chasm in the order that a crossing from the east meets them: four
// groups of three, with a permanent stone between one group and the next.
inline constexpr TilePos STEPPING_STONES[] = {
    positions::CrystalCaveStoneA, positions::CrystalCaveStoneB, positions::CrystalCaveStoneC,
    positions::CrystalCaveStoneD, positions::CrystalCaveStoneE, positions::CrystalCaveStoneF,
    positions::CrystalCaveStoneG, positions::CrystalCaveStoneH, positions::CrystalCaveStoneI,
    positions::CrystalCaveStoneJ, positions::CrystalCaveStoneK, positions::CrystalCaveStoneL};
inline constexpr uint8_t STEPPING_STONE_COUNT =
    sizeof(STEPPING_STONES) / sizeof(STEPPING_STONES[0]);
inline constexpr uint8_t STONE_GROUP_SIZE = 3;

// A cycle starts as the stone appears. It stands, cracks and shakes for the end of that time, is
// gone, and shows where it will stand shortly before it returns.
inline constexpr uint8_t STONE_STANDING_TICKS = 176, STONE_CRACKING_TICKS = 48,
                         STONE_FORMING_TICKS = 32;

enum STONE_STATE : uint8_t { STONE_WHOLE, STONE_CRACKING, STONE_GONE, STONE_FORMING };

// Within a group each stone appears 24 ticks after the one east of it, and each group starts a
// quarter cycle after the group east of it.
constexpr uint8_t stone_delay(uint8_t stone) {
    return (uint8_t)(stone / STONE_GROUP_SIZE * 64 + stone % STONE_GROUP_SIZE * 24);
}

constexpr STONE_STATE stone_state(uint8_t clock) {
    if(clock < STONE_STANDING_TICKS - STONE_CRACKING_TICKS)
        return STONE_WHOLE;
    if(clock < STONE_STANDING_TICKS)
        return STONE_CRACKING;
    return clock < 256 - STONE_FORMING_TICKS ? STONE_GONE : STONE_FORMING;
}

// Whether a stone in this state holds the traveler up.
constexpr bool stone_holds(STONE_STATE state) {
    return state <= STONE_CRACKING;
}

// ---- The handlers' shared steps ----

// Each obstacle's step in the gameplay stage judges the traveler and sounds its warnings, and its
// step in the tile pass shows it.
void crystal_cave_judge_spikes(uint8_t field, TileRegion part);
void crystal_cave_show_spikes(uint8_t field, TileRegion part);
void crystal_cave_judge_shockwave();
void crystal_cave_show_shockwave();
void crystal_cave_sound_pulse(uint8_t crystal, TilePos at);
// The traveler's foot center is on the stone.
void crystal_cave_judge_stone(uint8_t stone);
// The tile that a stone shows over the chasm, or 0 while it is gone.
uint8_t crystal_cave_stone_tile(uint8_t stone);

#endif
