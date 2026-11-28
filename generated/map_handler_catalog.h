/* Generated from TMX/TSX; do not edit. */

#pragma once
#include "logic/handlers.h"
#include "static_chunk_dispatch.h"
struct MapOperation_enter_house {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_enter_house<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.enter_house();
    }
};
struct MapOperation_leave_house {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_leave_house<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.leave_house();
    }
};
struct MapOperation_lights_out_cave_entrance {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_lights_out_cave_entrance<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.lights_out_cave_entrance();
    }
};
struct MapOperation_lights_out_cave_plate {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_lights_out_cave_plate<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.lights_out_cave_plate();
    }
};
struct MapOperation_open_chest {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_open_chest<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.open_chest();
    }
};
struct MapOperation_show_message {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_show_message<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.show_message();
    }
};
struct MapOperation_show_state {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_show_state<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.show_state();
    }
};
struct MapOperation_take_passage {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_take_passage<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.take_passage();
    }
};
using AllMapHandlers = TypeList<
    MapSite<positions::AldenDoor, MapOperation_enter_house>,
    MapSite<positions::AldenSign, MapOperation_show_message>,
    MapSite<positions::BarnDoor, MapOperation_show_message>,
    MapSite<positions::BarnSign, MapOperation_show_message>,
    MapSite<positions::BramDoor, MapOperation_show_message>,
    MapSite<positions::BramSign, MapOperation_show_message>,
    MapSite<positions::ElizaDoor, MapOperation_enter_house>,
    MapSite<positions::ElizaSign, MapOperation_show_message>,
    MapSite<positions::InnDoor, MapOperation_enter_house>,
    MapSite<positions::InnSign, MapOperation_show_message>,
    MapSite<positions::LightsOutCaveEntrance, MapOperation_lights_out_cave_entrance>,
    MapSite<positions::NorthHouseDoor, MapOperation_show_message>,
    MapSite<positions::NorthHouseSign, MapOperation_show_message>,
    MapSite<positions::ShopDoor, MapOperation_enter_house>,
    MapSite<positions::ShopSign, MapOperation_show_message>,
    MapSite<positions::SouthHouseDoor, MapOperation_show_message>,
    MapSite<positions::SouthHouseSign, MapOperation_show_message>,
    MapSite<positions::AldenExit, MapOperation_leave_house>,
    MapSite<positions::ElizaExit, MapOperation_leave_house>,
    MapSite<positions::InnExit, MapOperation_leave_house>,
    MapSite<positions::ShopExit, MapOperation_leave_house>,
    MapSite<positions::LightsOutCaveChest, MapOperation_open_chest>,
    MapSite<positions::LightsOutCaveGate, MapOperation_show_state>,
    MapSite<positions::LightsOutCaveLadder, MapOperation_take_passage>,
    MapSite<positions::LightsOutCavePlates_0, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_1, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_2, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_3, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_4, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_5, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_6, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_7, MapOperation_lights_out_cave_plate>,
    MapSite<positions::LightsOutCavePlates_8, MapOperation_lights_out_cave_plate>
>;
