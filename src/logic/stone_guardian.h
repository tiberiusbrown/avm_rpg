#ifndef LOGIC_STONE_GUARDIAN_H
#define LOGIC_STONE_GUARDIAN_H

#include "chunk.h"
#include "enemy_spawn.h"
#include "handler_defaults.h"
#include "overlay.h"
#include "sfx.h"
#include "tile_ids.h"

// The Stone Guardian: the fallen rock across the road south of the countryside is a golem asleep.
// Approaching its north face wakes it; the rocks shake and gather into the guardian, and the
// battle follows at once. Its fall leaves the road open for good. Everything about it is here
// and in stone_guardian_scene.cpp, which animates it.
//
// The guardian takes a place in the enemy catalog for its defeat flag and its battle, but it never
// stands in the world as an actor: its handler challenges the traveler itself.

// Where the guardian's spawn stands in the enemy catalog, which fixes its saved defeat flag.
inline constexpr uint8_t STONE_GUARDIAN_SPAWN = 9;
inline constexpr NPC_ID STONE_GUARDIAN_ID = (NPC_ID)(NPC_ENEMY_FIRST + STONE_GUARDIAN_SPAWN);
inline constexpr FLAG FLAG_STONE_GUARDIAN_DEFEATED = enemy_defeated_flag_at(STONE_GUARDIAN_SPAWN);

inline bool stone_guardian_fallen() {
    return game.get_flag(FLAG_STONE_GUARDIAN_DEFEATED);
}

inline bool stone_guardian_awake() {
    return encounter_active_enemy() == STONE_GUARDIAN_ID;
}

// The landslide is two tiles wide. Its first and last rows are the ends of the road above and below
// it, and the rows between are the rocks.
inline constexpr TileRegion LANDSLIDE = positions::LandslideRegion;
inline constexpr uint8_t LANDSLIDE_ROCK_ROWS = 6;
static_assert(LANDSLIDE.width == 2 && LANDSLIDE.height == LANDSLIDE_ROCK_ROWS + 2,
              "the landslide marker frames the rocks");

// A cell of the landslide that keeps the map's tile.
inline constexpr uint8_t LANDSLIDE_KEEP = 0xFF;

// The ground that shows once the rocks have left, row by row: the road runs through, with a little
// rubble beside it.
inline constexpr uint8_t LANDSLIDE_GROUND[LANDSLIDE.height][LANDSLIDE.width] = {
    {TILE_ROAD_NS, LANDSLIDE_KEEP},  {TILE_ROAD_NS, TILE_GRASS_0A},
    {TILE_ROAD_NS, TILE_ROCK_FLAT},  {TILE_ROAD_NS, TILE_GRASS_08},
    {TILE_ROAD_NS, TILE_ROCK_SMALL}, {TILE_ROAD_NS, TILE_GRASS_59},
    {TILE_ROAD_NS, TILE_GRASS_09},   {TILE_ROAD_NS, LANDSLIDE_KEEP},
};

// ---- The scenes ----

// Shakes the rocks apart and gathers them into the guardian on the faced rock. They are drawn on
// the frozen exploration view, and the guardian stands on the overlay when it returns.
void stone_guardian_rise(TilePos at);
// The beaten guardian shakes and falls to rubble where it stood.
void stone_guardian_crumble(TilePos at);

// The guardian rises in the column the player approached. Exploration stays in place through
// the battle, so the return to the world and the crumble can use that same column.
inline TilePos stone_guardian_cell() {
    constexpr TilePos west = positions::StoneGuardian;
    uint8_t const column = game.player.x + FOOT_CENTER_X >= (west.x + 1) * TILE;
    return {west.area, (uint8_t)(west.x + column), west.y};
}

// ---- The encounter ----

inline constexpr BattleEncounter PROGMEM BATTLE_STONE_GUARDIAN = battle_encounter(ENEMY_GOLEM);

struct StoneGuardianHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The encounter won the frame's contact checks, and the exploration view is ready to animate.
    static RPG_NOINLINE bool before_battle() {
        stone_guardian_rise(stone_guardian_cell());
        return true;
    }

    // The world has faded back in on the guardian, which the tile pass still shows.
    static void after_victory() {
        stone_guardian_crumble(stone_guardian_cell());
    }
};

using StoneGuardianEnemies = TypeList<EnemySpawn<positions::StoneGuardian, &BATTLE_STONE_GUARDIAN,
                                                 30, ENEMY_WANDER, SPEED_NORMAL, 0, RESPAWN_NEVER,
                                                 StoneGuardianHooks>>;

namespace handler_impl {

// The rocks are gone while the guardian stands and after its fall.
template <TilePos POS> void landslide(Tiles<POS>) {
    constexpr uint8_t TILE_SHOWN =
        LANDSLIDE_GROUND[POS.y - LANDSLIDE.origin.y][POS.x - LANDSLIDE.origin.x];
    if constexpr(TILE_SHOWN != LANDSLIDE_KEEP) {
        if(stone_guardian_fallen() || stone_guardian_awake()) {
            set_tile<POS>(TILE_SHOWN);
            if(stone_guardian_awake() && POS == stone_guardian_cell())
                set_overlay(POS, OVERLAY_GUARDIAN);
        }
    }
}

// The guardian wakes when the player's feet come within two pixels of the rocks' north face.
// Queue the encounter so the rise plays only when this battle is selected.
template <TilePos POS>
    requires(POS == positions::StoneGuardian)
void landslide(Dialog<POS>) {
    constexpr TileRegion approach{LANDSLIDE.origin, LANDSLIDE.width, 1};
    constexpr uint8_t wake_distance = 2;
    constexpr uint16_t wake_y = POS.y * TILE - (FOOT_BOTTOM + 1) - wake_distance;
    if(game.player.y < wake_y || !game.player_is_in_region(approach) || stone_guardian_fallen() ||
       stone_guardian_awake())
        return;
    encounter_contact(STONE_GUARDIAN_ID);
}

} // namespace handler_impl

#endif
