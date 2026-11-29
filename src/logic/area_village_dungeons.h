#ifndef LOGIC_AREA_VILLAGE_DUNGEONS_H
#define LOGIC_AREA_VILLAGE_DUNGEONS_H

#include "area_ids.h"
#include "container_rewards.h"
#include "laser_vault.h"
#include "mechanisms.h"
#include "overlay.h"
#include "tile_ids.h"

// The dungeons near the village. They share one map, one dungeon to a room, as the caves share the
// caves map. This header owns that map's tables, which list every dungeon, and each dungeon's
// content.
//
// The laser vault lies behind the mine door in the southern clearing. A beam of light must be led
// by turning mirrors (laser_vault.h) into a crystal receptor, which opens the gate to a small vault
// with a chest.

namespace handler_impl {

// A dungeon pairs the inside end of its passage with the floor that it serves. Both are map
// markers. Quest guidance inside a dungeon points to that way out.
struct DungeonLink {
    TilePos exit;
    TileRegion rooms;
};

inline constexpr DungeonLink DUNGEON_LINKS[] = {
    {positions::LaserVaultExit, positions::LaserVaultRoomsRegion},
};

template <> struct AreaPassages<AREA_VILLAGE_DUNGEONS> {
    static constexpr Passage TABLE[] = {
        {positions::LaserVaultEntrance, positions::LaserVaultExit, -1},
    };
};

// The gate opens with the flag that solving the puzzle sets. The receptor lights on the overlay
// with the beam.
template <> struct AreaMechanisms<AREA_VILLAGE_DUNGEONS> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_GATE, one_cell(positions::LaserVaultGate), FLAG_LASER_VAULT_SOLVED,
         DUNGEON_TILE_GATE_SIDE_OPEN},
        {MECHANISM_CHEST, one_cell(positions::LaserVaultChest), FLAG_LASER_VAULT_LOOTED,
         DUNGEON_TILE_CHEST_OPEN},
    };
};

template <>
struct ChestReward<positions::LaserVaultChest> : ContainerReward<25, ItemReward{ITEM_MOON_SHARD}> {
    static constexpr auto MESSAGE = F("You found 25 G and a Moon Shard!");
};

template <> struct AreaMessages<AREA_VILLAGE_DUNGEONS> {
    static constexpr Message TABLE[] = {
        {positions::LaserVaultPlaque, F("Turn the mirrors until the light finds its crystal.")},
        {positions::LaserVaultFixedMirror, F("This mirror is set fast in stone.")},
    };
};

// The map puts this handler on the whole of the beam's region, and the first tile of each chunk's
// part of it runs. The one whose part holds the region's first tile in view shows the beam.
template <TilePos POS>
    requires(laser_vault_beam_anchor(POS))
void laser_vault_beam(Tiles<POS>) {
    if(overlay_first_in(LASER_VAULT_BEAM, laser_vault_beam_part(POS)))
        laser_vault_show_beam();
}

// A turning mirror's number, which is its transient bit.
template <TilePos POS> consteval uint8_t laser_vault_mirror_number() {
    uint8_t number = 0;
    while(number < LASER_VAULT_TURNING_COUNT && LASER_VAULT_TURNING[number].pos != POS)
        ++number;
    return number;
}

// Facing a turning mirror and pressing A turns it, until the vault is solved.
template <TilePos POS> void laser_vault_mirror(Gameplay<POS>) {
    constexpr uint8_t mirror = laser_vault_mirror_number<POS>();
    static_assert(mirror < LASER_VAULT_TURNING_COUNT,
                  "laser_vault_mirror belongs on a turning mirror");
    if(!game.get_flag(FLAG_LASER_VAULT_SOLVED) && player_just_interacted<POS>())
        laser_vault_turn_mirror(mirror);
}

} // namespace handler_impl

#endif
