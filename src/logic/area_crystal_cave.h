#ifndef LOGIC_AREA_CRYSTAL_CAVE_H
#define LOGIC_AREA_CRYSTAL_CAVE_H

#include "area_ids.h"
#include "container_rewards.h"
#include "crystal_cave.h"
#include "dialog.h"
#include "hazard.h"
#include "mechanisms.h"
#include "overlay.h"
#include "tile_ids.h"

// The crystal cave, behind the cave mouth in the cliffs north of Eliza's house. Three chambers of
// obstacles (crystal_cave.h) test the traveler's timing: fields of spikes, a grotto of pulse
// crystals whose waves the rock shelters from, and a chasm crossed on phasing stones. Beyond it a
// vault holds a chest, and a plate there opens a short passage down to the first chamber for good.
// The obstacles keep no state, and one that strikes the traveler ends the game as a lost battle
// does (hazard.h), so every attempt is a fresh one.

namespace handler_impl {

inline constexpr DungeonLink CRYSTAL_CAVE_LINKS[] = {
    {positions::CrystalCaveExit, positions::CrystalCaveRoomsRegion},
};

template <> struct AreaPassages<AREA_CRYSTAL_CAVE> {
    static constexpr Passage TABLE[] = {
        {positions::CrystalCaveEntrance, positions::CrystalCaveExit, -1},
    };
};

// The plate and the gate of the shortcut share a flag.
template <> struct AreaMechanisms<AREA_CRYSTAL_CAVE> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_PLATE, one_cell(positions::CrystalCavePlate), FLAG_CRYSTAL_CAVE_SHORTCUT,
         CAVE_TILE_PRESSURE_PLATE_DOWN},
        {MECHANISM_GATE, one_cell(positions::CrystalCaveShortcut), FLAG_CRYSTAL_CAVE_SHORTCUT,
         CAVE_TILE_GATE_FRONT_OPEN},
        {MECHANISM_CHEST, one_cell(positions::CrystalCaveChest), FLAG_CRYSTAL_CAVE_LOOTED,
         CAVE_TILE_CHEST_OPEN},
    };
};

template <>
struct ChestReward<positions::CrystalCaveChest>
    : ContainerReward<35, ItemReward{ITEM_SCOUT_SANDALS}> {
    static constexpr auto MESSAGE = dialog::chests::crystal_cave();
};

// The spike field that holds a tile.
constexpr uint8_t spike_field_at(TilePos pos) {
    uint8_t field = 0;
    while(field + 1 < SPIKE_FIELD_COUNT && !SPIKE_FIELDS[field].contains(pos))
        ++field;
    return field;
}

constexpr TileRegion spike_part(TilePos pos) {
    return chunk_part(SPIKE_FIELDS[spike_field_at(pos)], pos);
}

// The map puts this handler on each field, and it runs once for each chunk's part of it.
template <TilePos POS>
    requires(spike_part(POS).origin == POS)
void crystal_cave_spikes(Gameplay<POS>) {
    static_assert(SPIKE_FIELDS[spike_field_at(POS)].contains(POS),
                  "crystal_cave_spikes belongs on a spike field");
    constexpr uint8_t field = spike_field_at(POS);
    constexpr TileRegion part = spike_part(POS);
    crystal_cave_judge_spikes(field, part);
}

template <TilePos POS>
    requires(spike_part(POS).origin == POS)
void crystal_cave_spikes(Tiles<POS>) {
    constexpr uint8_t field = spike_field_at(POS);
    constexpr TileRegion part = spike_part(POS);
    crystal_cave_show_spikes(field, part);
}

// The map puts this handler on the whole grotto floor. One chunk's part judges the traveler and
// one draws the wave, once a frame each.
template <TilePos POS>
    requires(chunk_part(SHOCKWAVE_FLOOR, POS).origin == POS)
void crystal_cave_shockwaves(Gameplay<POS>) {
    constexpr TileRegion part = chunk_part(SHOCKWAVE_FLOOR, POS);
    if(player_foot_first_in(SHOCKWAVE_FLOOR, part))
        crystal_cave_judge_shockwave();
}

template <TilePos POS>
    requires(chunk_part(SHOCKWAVE_FLOOR, POS).origin == POS)
void crystal_cave_shockwaves(Tiles<POS>) {
    constexpr TileRegion part = chunk_part(SHOCKWAVE_FLOOR, POS);
    if(overlay_first_in(SHOCKWAVE_FLOOR, part))
        crystal_cave_show_shockwave();
}

// Declared and never defined. A crystal or stone that the rules do not name fails to compile.
void crystal_cave_marker_missing();

consteval uint8_t pulse_crystal_at(TilePos pos) {
    uint8_t crystal = 0;
    while(crystal < PULSE_CRYSTAL_COUNT && PULSE_CRYSTALS[crystal] != pos)
        ++crystal;
    if(crystal == PULSE_CRYSTAL_COUNT)
        crystal_cave_marker_missing();
    return crystal;
}

template <TilePos POS> void crystal_cave_pulse_crystal(Gameplay<POS>) {
    constexpr uint8_t crystal = pulse_crystal_at(POS);
    crystal_cave_sound_pulse(crystal, POS);
}

// The crystal flashes while it gathers its wave.
template <TilePos POS> void crystal_cave_pulse_crystal(Tiles<POS>) {
    constexpr uint8_t crystal = pulse_crystal_at(POS);
    if(pulse_charging(crystal_cave_clock(game.ticks, PULSE_DELAYS[crystal])))
        set_tile<POS>(CAVE_TILE_PULSE_CRYSTAL_CHARGING);
}

consteval uint8_t stepping_stone_at(TilePos pos) {
    uint8_t stone = 0;
    while(stone < STEPPING_STONE_COUNT && STEPPING_STONES[stone] != pos)
        ++stone;
    if(stone == STEPPING_STONE_COUNT)
        crystal_cave_marker_missing();
    return stone;
}

// A stone is terrain: while it stands, the tile pass lays it over the chasm of the map. One that
// vanishes beneath the traveler's foot center takes them with it.
template <TilePos POS> void crystal_cave_stone(Gameplay<POS>) {
    constexpr uint8_t stone = stepping_stone_at(POS);
    if(game.player_is_on_tile<POS>())
        crystal_cave_judge_stone(stone);
}

template <TilePos POS> void crystal_cave_stone(Tiles<POS>) {
    constexpr uint8_t stone = stepping_stone_at(POS);
    if(uint8_t const tile = crystal_cave_stone_tile(stone))
        set_tile<POS>(tile);
}

} // namespace handler_impl

#endif
