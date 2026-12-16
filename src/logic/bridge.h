#pragma once

#include "area_village.h"
#include "south_road.h"
#include "quests/fifth_seal.h"
#include "quests/shorter_road.h"

#ifndef RPG_NPC_POLICY_HEADER
inline bool tamsin_across() {
    return bridge::working() && bridge::length() == 3;
}

inline bool sella_at_mine() {
    return game.get_flag(FLAG_SELLA_MET) ||
           (game.get_flag(FLAG_SEAL_MAP_READ) &&
            game.player_is_in_region(positions::SouthClearingRegion));
}

inline bool sella_on_watch() {
    return game.get_flag(FLAG_SEAL_MAP_READ);
}

template <>
struct NpcPolicy<NPC_TAMSIN> : AtOneOf<NO_LOCATION, When<positions::TamsinShop, bridge::open>,
                                       When<positions::TamsinWest, tamsin_across>,
                                       When<positions::TamsinYard, bridge::working>> {};

template <>
struct NpcPolicy<NPC_SELLA> : AtOneOf<NO_LOCATION, When<positions::SellaMine, sella_at_mine>,
                                      When<positions::SellaLake, sella_on_watch>> {};
#endif

template <> struct NpcContent<NPC_TAMSIN> : Resident<NPC_TAMSIN, 12> {
    static constexpr auto name = F("Tamsin");

    static void talk() {
        bridge::tamsin();
    }
};

template <> struct NpcContent<NPC_SELLA> : Resident<NPC_SELLA, 14> {
    static constexpr auto name = F("Sella");

    static void talk() {
        sella_talk();
    }
};

struct TimberHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_SEAL_MAP_READ);
    }
};

using BridgeEnemies =
    TypeList<EnemySpawn<positions::TimberBeetles, &BATTLE_QUARRY_BEETLES, 20, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, TimberHooks>>;

namespace handler_impl {

template <TilePos POS> void mine_warning(Dialog<POS>) {
    if(game.get_flag(FLAG_SEAL_MAP_READ) && !game.get_flag(FLAG_MINE_STAIR) &&
       player_just_interacted<POS>())
        dialog::fifth_seal::left();
}

template <TilePos POS> void mine_torch(Gameplay<POS>) {
    if(game.get_flag(FLAG_MINE_STAIR) &&
       (player_is_walking_onto<POS>() || player_just_interacted<POS>()))
        teleport_player<positions::HollowSpawn>(NORTH);
}

template <TilePos POS> void mine_torch(Tiles<POS>) {
    if(game.get_flag(FLAG_MINE_STAIR))
        set_tile<POS>(TILE_HOLE_LADDER);
}

template <TilePos POS> void mine_torch(Dialog<POS>) {
    if(game.get_flag(FLAG_SEAL_MAP_READ) && player_just_interacted<POS>())
        try_mine_torch();
}

// The authored map is the finished crossing. Cover unbuilt spans with their river tiles.
template <TilePos POS> void bridge_deck(Tiles<POS>) {
    constexpr uint8_t section = positions::EastLanding.x - POS.x;
    if(bridge::length() < section)
        set_tile<POS>(section == 1   ? TILE_WATER_RIGHT
                      : section == 2 ? TILE_WATER
                                     : TILE_WATER_LEFT);
}

template <TilePos POS> void bridge_work(Tiles<POS>) {
    using namespace positions;
    if(!game.get_flag(FLAG_SEAL_MAP_READ))
        return;
    if constexpr(POS == RoadEndSign || POS == VillageForkSign || POS == BridgeSign)
        set_tile<POS>(TILE_SIGN);
    else if(!bridge::open()) {
        if constexpr(POS == WorkBell)
            set_tile<POS>(TILE_BELFRY);
        if constexpr(POS == LinePost)
            set_tile<POS>(TILE_CUT_BLOCK);
        if constexpr(POS == Windlass)
            set_tile<POS>(TILE_HOIST_BASE);
        if constexpr(POS == WindlassTop)
            set_tile<POS>(TILE_HOIST_TOP);
        if constexpr(POS == RunnerLever)
            set_tile<POS>(TILE_RUNNER_LEVER);
        if constexpr(POS == StackLeft || POS == StackRight)
            set_tile<POS>(POS == StackLeft ? TILE_LOG_LEFT : TILE_LOG_RIGHT);
    }
}

template <TilePos POS> void bridge_work(Dialog<POS>) {
    using namespace positions;
    if(!game.get_flag(FLAG_SEAL_MAP_READ))
        return;
    if constexpr(POS == RoadEndSign || POS == VillageForkSign || POS == BridgeSign) {
        if(!player_just_interacted<POS>())
            return;
        if constexpr(POS == RoadEndSign)
            dialog_show(dialog::shorter_road::north_sign());
        if constexpr(POS == VillageForkSign)
            dialog_show(dialog::shorter_road::west_sign());
        if constexpr(POS == BridgeSign)
            dialog_show(bridge::open() ? dialog::shorter_road::east_sign()
                                       : dialog::shorter_road::plans());
    } else if constexpr(POS == WorkBell || POS == LinePost || POS == Windlass ||
                        POS == RunnerLever) {
        if(bridge::open() || !player_just_interacted<POS>())
            return;
        if constexpr(POS == WorkBell)
            bridge::bell();
        if constexpr(POS == LinePost)
            bridge::loop();
        if constexpr(POS == Windlass)
            bridge::haul();
        if constexpr(POS == RunnerLever)
            bridge::reset();
    }
}

// Each log rolls two rows toward the center lane. Both halves move as one.
template <TilePos POS> constexpr bool NORTH_LOG = positions::NorthRunnerRegion.contains(POS);
template <TilePos POS>
constexpr uint8_t RUNNER_STEP = NORTH_LOG<POS> ? POS.y - positions::NorthRunnerRegion.origin.y
                                               : positions::SouthRunnerRegion.origin.y + 2 - POS.y;

template <TilePos POS> void runner(Tiles<POS>) {
    if(!bridge::working())
        return;
    if(bridge::pushes(NORTH_LOG<POS>) == RUNNER_STEP<POS>)
        set_tile<POS>(POS.x == positions::NorthRunnerRegion.origin.x ? TILE_LOG_LEFT
                                                                     : TILE_LOG_RIGHT);
    else if constexpr(RUNNER_STEP<POS> == 2)
        set_overlay(POS, OVERLAY_RUNE_SQUARE);
}

template <TilePos POS> void runner(Dialog<POS>) {
    if constexpr(RUNNER_STEP<POS> < 2)
        if(bridge::working() && bridge::pushes(NORTH_LOG<POS>) == RUNNER_STEP<POS> &&
           player_just_interacted<POS>())
            bridge::roll(NORTH_LOG<POS>);
}
} // namespace handler_impl
