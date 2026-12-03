#ifndef LOGIC_AREA_BARN_CELLAR_H
#define LOGIC_AREA_BARN_CELLAR_H

#include "container_rewards.h"
#include "hazard.h"
#include "map_positions.h"
#include "mechanisms.h"

namespace handler_impl {

template <> struct AreaPassages<AREA_BARN_CELLAR> {
    static constexpr Passage TABLE[] = {
        {positions::BarnHatch, positions::BarnCellarLadder, 1},
    };
};

inline constexpr DungeonLink BARN_CELLAR_LINKS[] = {
    {positions::BarnCellarLadder, positions::BarnCellarRoomsRegion},
};

template <> struct AreaMessages<AREA_BARN_CELLAR> {
    static constexpr Message TABLE[] = {
        {positions::BarnCellarPlaque, F("Watch the tracks. Let the blades pass before you cross.")},
    };
};

template <> struct AreaMechanisms<AREA_BARN_CELLAR> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_GATE, one_cell(positions::BarnCellarGate), FLAG_BARN_CELLAR_SHORTCUT,
         DUNGEON_TILE_GATE_FRONT_OPEN},
        {MECHANISM_PLATE, one_cell(positions::BarnCellarPlate), FLAG_BARN_CELLAR_SHORTCUT,
         DUNGEON_TILE_PRESSURE_PLATE_DOWN},
        // This chest is the sole source of the Barn Fork. Its ownership bit records the claim.
        {MECHANISM_CHEST, one_cell(positions::BarnCellarChest), equipment_flag(ITEM_BARN_FORK),
         DUNGEON_TILE_CHEST_OPEN},
    };
};

template <>
struct ChestReward<positions::BarnCellarChest> : ContainerReward<15, ItemReward{ITEM_BARN_FORK}> {
    static constexpr auto MESSAGE = F("You found 15 G and a Barn Fork!");
};

enum BARN_RAIL : uint8_t { BARN_RAIL_SOUTH, BARN_RAIL_EAST, BARN_RAIL_NECK, BARN_RAIL_NORTH };

void barn_judge_rail(BARN_RAIL rail);
void barn_show_rail(BARN_RAIL rail);

template <TilePos POS> consteval BARN_RAIL barn_rail() {
    if constexpr(POS == positions::BarnCellarSouthSaw)
        return BARN_RAIL_SOUTH;
    if constexpr(POS == positions::BarnCellarEastSaw)
        return BARN_RAIL_EAST;
    if constexpr(POS == positions::BarnCellarNeckSaw)
        return BARN_RAIL_NECK;
    static_assert(POS == positions::BarnCellarSouthSaw || POS == positions::BarnCellarEastSaw ||
                  POS == positions::BarnCellarNeckSaw || POS == positions::BarnCellarNorthSaw);
    return BARN_RAIL_NORTH;
}

template <TilePos POS> void barn_cellar_saw(Gameplay<POS>) {
    if(frame_simulating)
        barn_judge_rail(barn_rail<POS>());
}

template <TilePos POS> void barn_cellar_saw(Tiles<POS>) {
    barn_show_rail(barn_rail<POS>());
}

} // namespace handler_impl

#endif
