#ifndef LOGIC_STONE_GUARDIAN_H
#define LOGIC_STONE_GUARDIAN_H

#include "chunk.h"
#include "enemy_spawn.h"
#include "handler_defaults.h"
#include "overlay.h"
#include "sfx.h"
#include "tile_ids.h"

// The Stone Guardian: the fallen rock across the road south of the countryside is a golem asleep.
// Facing its north face and pressing A wakes it; the rocks shake and gather into the guardian, and
// the battle follows at once. Its fall leaves the road open for good. Everything about it is here
// and in stone_guardian_scene.cpp, which animates it.
//
// The guardian takes a place in the enemy catalog for its defeat flag and its battle, but it never
// stands in the world as an actor: its handler challenges the traveler itself.

// Where the guardian's spawn stands in the enemy catalog, which fixes its saved defeat flag.
inline constexpr uint8_t STONE_GUARDIAN_SPAWN = 9;
inline constexpr FLAG FLAG_STONE_GUARDIAN_DEFEATED = enemy_defeated_flag_at(STONE_GUARDIAN_SPAWN);

// The transient byte that holds an awake guardian: zero while it sleeps, and otherwise one more
// than the column of the landslide that it gathered in. It stays set through the battle, until the
// guardian has crumbled. A save is never made between, so a load finds it asleep.
inline constexpr uint8_t STONE_GUARDIAN_BYTE = 0;

inline bool stone_guardian_fallen() {
    return game.get_flag(FLAG_STONE_GUARDIAN_DEFEATED);
}

inline bool stone_guardian_awake() {
    return game.transient_bits.read_byte(STONE_GUARDIAN_BYTE) != 0;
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

// The cell that an awake guardian stands on: the first row of rock.
inline TilePos stone_guardian_cell() {
    return {LANDSLIDE.origin.area,
            (uint8_t)(LANDSLIDE.origin.x +
                      game.transient_bits.read_byte(STONE_GUARDIAN_BYTE) - 1),
            (uint8_t)(LANDSLIDE.origin.y + 1)};
}

// ---- The encounter ----

inline constexpr BattleEncounter PROGMEM BATTLE_STONE_GUARDIAN = battle_encounter(ENEMY_GOLEM);

struct StoneGuardianHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The world has faded back in on the guardian, which the tile pass still shows.
    static void after_victory() {
        stone_guardian_crumble(stone_guardian_cell());
        game.transient_bits.write_byte(STONE_GUARDIAN_BYTE, 0);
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

// Only the north face can be reached while the rocks lie there.
template <TilePos POS>
    requires(POS.y == LANDSLIDE.origin.y + 1)
void landslide(Dialog<POS>) {
    if(stone_guardian_fallen() || stone_guardian_awake() || !player_just_interacted<POS>())
        return;
    stone_guardian_rise(POS);
    game.transient_bits.write_byte(STONE_GUARDIAN_BYTE,
                                   (uint8_t)(POS.x - LANDSLIDE.origin.x + 1));
    // The exploration loop answers the challenge as soon as this update ends.
    encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + STONE_GUARDIAN_SPAWN));
}

// The sign at the landslide tells what became of it.
template <TilePos POS> void landslide_sign(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog_show(stone_guardian_fallen() ? F("The road south is open.")
                                            : F("The road south is buried under fallen rock."));
}

} // namespace handler_impl

#endif
