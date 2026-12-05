/* Generated from TMX/TSX; do not edit. */

#pragma once
#include "logic/handlers.h"
#include "static_chunk_dispatch.h"
struct MapOperation_barn_cellar_saw {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_barn_cellar_saw<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.barn_cellar_saw();
    }
};
struct MapOperation_barn_crate_aside {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_barn_crate_aside<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.barn_crate_aside();
    }
};
struct MapOperation_barn_hatch {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_barn_hatch<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.barn_hatch();
    }
};
struct MapOperation_crystal_cave_pulse_crystal {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_crystal_cave_pulse_crystal<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.crystal_cave_pulse_crystal();
    }
};
struct MapOperation_crystal_cave_shockwaves {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_crystal_cave_shockwaves<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.crystal_cave_shockwaves();
    }
};
struct MapOperation_crystal_cave_spikes {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_crystal_cave_spikes<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.crystal_cave_spikes();
    }
};
struct MapOperation_crystal_cave_stone {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_crystal_cave_stone<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.crystal_cave_stone();
    }
};
struct MapOperation_decor_rail_east_north {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_rail_east_north<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_rail_east_north();
    }
};
struct MapOperation_decor_rail_end_east {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_rail_end_east<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_rail_end_east();
    }
};
struct MapOperation_decor_rail_end_north {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_rail_end_north<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_rail_end_north();
    }
};
struct MapOperation_decor_rail_end_south {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_rail_end_south<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_rail_end_south();
    }
};
struct MapOperation_decor_rail_end_west {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_rail_end_west<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_rail_end_west();
    }
};
struct MapOperation_decor_scorch_north_east {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_scorch_north_east<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_scorch_north_east();
    }
};
struct MapOperation_decor_scorch_north_west {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_scorch_north_west<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_scorch_north_west();
    }
};
struct MapOperation_decor_scorch_south_east {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_scorch_south_east<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_scorch_south_east();
    }
};
struct MapOperation_decor_scorch_south_west {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_decor_scorch_south_west<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.decor_scorch_south_west();
    }
};
struct MapOperation_enter_house {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_enter_house<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.enter_house();
    }
};
struct MapOperation_garrick_door {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_garrick_door<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.garrick_door();
    }
};
struct MapOperation_inn_bed {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inn_bed<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inn_bed();
    }
};
struct MapOperation_inn_counter {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inn_counter<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inn_counter();
    }
};
struct MapOperation_inn_taken_bed {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inn_taken_bed<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inn_taken_bed();
    }
};
struct MapOperation_inscription_shrine_cursed_floor {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inscription_shrine_cursed_floor<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inscription_shrine_cursed_floor();
    }
};
struct MapOperation_inscription_shrine_hidden_wall {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inscription_shrine_hidden_wall<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inscription_shrine_hidden_wall();
    }
};
struct MapOperation_inscription_shrine_ladder {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inscription_shrine_ladder<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inscription_shrine_ladder();
    }
};
struct MapOperation_inscription_shrine_pedestal {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inscription_shrine_pedestal<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inscription_shrine_pedestal();
    }
};
struct MapOperation_inscription_shrine_rune {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inscription_shrine_rune<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inscription_shrine_rune();
    }
};
struct MapOperation_inscription_shrine_seal {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_inscription_shrine_seal<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.inscription_shrine_seal();
    }
};
struct MapOperation_landslide {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_landslide<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.landslide();
    }
};
struct MapOperation_laser_vault_beam {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_laser_vault_beam<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.laser_vault_beam();
    }
};
struct MapOperation_laser_vault_mirror {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_laser_vault_mirror<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.laser_vault_mirror();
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
struct MapOperation_mine_lights_out_plate {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_mine_lights_out_plate<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.mine_lights_out_plate();
    }
};
struct MapOperation_mine_mark_north_east {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_mine_mark_north_east<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.mine_mark_north_east();
    }
};
struct MapOperation_mine_mark_north_west {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_mine_mark_north_west<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.mine_mark_north_west();
    }
};
struct MapOperation_mine_mark_south_east {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_mine_mark_south_east<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.mine_mark_south_east();
    }
};
struct MapOperation_mine_mark_south_west {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_mine_mark_south_west<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.mine_mark_south_west();
    }
};
struct MapOperation_open_chest {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_open_chest<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.open_chest();
    }
};
struct MapOperation_press_plate {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_press_plate<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.press_plate();
    }
};
struct MapOperation_runic_cave_board {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_runic_cave_board<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.runic_cave_board();
    }
};
struct MapOperation_runic_cave_reset {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_runic_cave_reset<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.runic_cave_reset();
    }
};
struct MapOperation_shop_counter {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_shop_counter<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.shop_counter();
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
struct MapOperation_watchtower_cot {
    template <TilePos POS, HandlerStage STAGE> static constexpr bool implemented =
        handler_impl::implemented_watchtower_cot<POS, STAGE>();
    template <TilePos POS, HandlerStage STAGE> static void run() {
        Handler<POS, STAGE>{}.watchtower_cot();
    }
};
template <> struct MapHandlers<1> {
    using type = TypeList<
    MapSite<positions::AbandonedHouseDoor, MapOperation_enter_house>,
    MapSite<positions::AbandonedHouseSign, MapOperation_show_message>,
    MapSite<positions::AldenDoor, MapOperation_enter_house>,
    MapSite<positions::AldenSign, MapOperation_show_message>,
    MapSite<positions::BarnDoor, MapOperation_enter_house>,
    MapSite<positions::BarnSign, MapOperation_show_message>,
    MapSite<positions::BramDoor, MapOperation_show_message>,
    MapSite<positions::BramSign, MapOperation_show_message>,
    MapSite<positions::CampRemains, MapOperation_show_message>,
    MapSite<positions::CrystalCaveEntrance, MapOperation_take_passage>,
    MapSite<positions::ElizaDoor, MapOperation_enter_house>,
    MapSite<positions::ElizaSign, MapOperation_show_message>,
    MapSite<positions::GarrickDoor, MapOperation_garrick_door>,
    MapSite<positions::GarrickSign, MapOperation_show_message>,
    MapSite<positions::InnDoor, MapOperation_enter_house>,
    MapSite<positions::InnSign, MapOperation_show_message>,
    MapSite<positions::Landslide_0, MapOperation_landslide>,
    MapSite<positions::Landslide_1, MapOperation_landslide>,
    MapSite<positions::Landslide_2, MapOperation_landslide>,
    MapSite<positions::Landslide_3, MapOperation_landslide>,
    MapSite<positions::Landslide_4, MapOperation_landslide>,
    MapSite<positions::Landslide_5, MapOperation_landslide>,
    MapSite<positions::Landslide_6, MapOperation_landslide>,
    MapSite<positions::Landslide_7, MapOperation_landslide>,
    MapSite<positions::Landslide_8, MapOperation_landslide>,
    MapSite<positions::Landslide_9, MapOperation_landslide>,
    MapSite<positions::Landslide_10, MapOperation_landslide>,
    MapSite<positions::Landslide_11, MapOperation_landslide>,
    MapSite<positions::Landslide_12, MapOperation_landslide>,
    MapSite<positions::Landslide_13, MapOperation_landslide>,
    MapSite<positions::Landslide_14, MapOperation_landslide>,
    MapSite<positions::Landslide_15, MapOperation_landslide>,
    MapSite<positions::LaserVaultEntrance, MapOperation_take_passage>,
    MapSite<positions::LightsOutCaveEntrance, MapOperation_lights_out_cave_entrance>,
    MapSite<positions::MineEntrance, MapOperation_take_passage>,
    MapSite<positions::MineMarking, MapOperation_mine_mark_north_west>,
    MapSite<positions::MineMarkingNorthEast, MapOperation_mine_mark_north_east>,
    MapSite<positions::MineMarkingSouthEast, MapOperation_mine_mark_south_east>,
    MapSite<positions::MineMarkingSouthWest, MapOperation_mine_mark_south_west>,
    MapSite<positions::MinerDwellingDoor, MapOperation_enter_house>,
    MapSite<positions::RuinPillar, MapOperation_show_message>,
    MapSite<positions::RuinsMark, MapOperation_decor_scorch_north_west>,
    MapSite<positions::RunicCaveEntrance, MapOperation_take_passage>,
    MapSite<positions::ShopDoor, MapOperation_enter_house>,
    MapSite<positions::ShopSign, MapOperation_show_message>,
    MapSite<positions::SouthRoadChest, MapOperation_open_chest>,
    MapSite<positions::SouthRoadForkSign, MapOperation_show_message>,
    MapSite<positions::SouthmostRoadForkSign, MapOperation_show_message>,
    MapSite<positions::WatchtowerDoor, MapOperation_enter_house>,
    MapSite<positions::WatchtowerSign, MapOperation_show_message>,
    MapSite<GENERATED_TILE_1_70_0, MapOperation_decor_scorch_north_east>,
    MapSite<GENERATED_TILE_1_71_0, MapOperation_decor_scorch_south_west>,
    MapSite<GENERATED_TILE_1_72_0, MapOperation_decor_scorch_south_east>,
    MapSite<GENERATED_TILE_1_73_0, MapOperation_decor_rail_end_north>,
    MapSite<GENERATED_TILE_1_74_0, MapOperation_decor_rail_end_north>,
    MapSite<GENERATED_TILE_1_75_0, MapOperation_decor_rail_end_south>,
    MapSite<GENERATED_TILE_1_76_0, MapOperation_decor_rail_end_west>,
    MapSite<GENERATED_TILE_1_77_0, MapOperation_decor_rail_end_east>,
    MapSite<GENERATED_TILE_1_78_0, MapOperation_decor_rail_east_north>,
    MapSite<GENERATED_TILE_1_79_0, MapOperation_decor_rail_end_east>,
    MapSite<GENERATED_TILE_1_80_0, MapOperation_decor_rail_end_west>,
    MapSite<GENERATED_TILE_1_81_0, MapOperation_decor_rail_end_east>
>;
};
template <> struct MapHandlers<2> {
    using type = TypeList<
    MapSite<positions::AbandonedHouseExit, MapOperation_leave_house>,
    MapSite<positions::AbandonedHouseTrapdoor, MapOperation_take_passage>,
    MapSite<positions::AldenExit, MapOperation_leave_house>,
    MapSite<positions::ElizaExit, MapOperation_leave_house>,
    MapSite<positions::GarrickExit, MapOperation_leave_house>,
    MapSite<positions::InnBed_0, MapOperation_inn_bed>,
    MapSite<positions::InnBed_1, MapOperation_inn_bed>,
    MapSite<positions::InnBedA_0, MapOperation_inn_taken_bed>,
    MapSite<positions::InnBedA_1, MapOperation_inn_taken_bed>,
    MapSite<positions::InnBedB_0, MapOperation_inn_taken_bed>,
    MapSite<positions::InnBedB_1, MapOperation_inn_taken_bed>,
    MapSite<positions::InnBedC_0, MapOperation_inn_taken_bed>,
    MapSite<positions::InnBedC_1, MapOperation_inn_taken_bed>,
    MapSite<positions::InnCounter_0, MapOperation_inn_counter>,
    MapSite<positions::InnCounter_1, MapOperation_inn_counter>,
    MapSite<positions::InnCounter_2, MapOperation_inn_counter>,
    MapSite<positions::InnCounter_3, MapOperation_inn_counter>,
    MapSite<positions::InnExit, MapOperation_leave_house>,
    MapSite<positions::MinerDwellingExit, MapOperation_leave_house>,
    MapSite<positions::ShopCounter_0, MapOperation_shop_counter>,
    MapSite<positions::ShopCounter_1, MapOperation_shop_counter>,
    MapSite<positions::ShopCounter_2, MapOperation_shop_counter>,
    MapSite<positions::ShopCounter_3, MapOperation_shop_counter>,
    MapSite<positions::ShopCounter_4, MapOperation_shop_counter>,
    MapSite<positions::ShopExit, MapOperation_leave_house>
>;
};
template <> struct MapHandlers<4> {
    using type = TypeList<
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
};
template <> struct MapHandlers<5> {
    using type = TypeList<
    MapSite<positions::LaserVaultBeam_0, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_1, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_2, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_3, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_4, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_5, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_6, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_7, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_8, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_9, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_10, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_11, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_12, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_13, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_14, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_15, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_16, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_17, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_18, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_19, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_20, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_21, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_22, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_23, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_24, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_25, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_26, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_27, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_28, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_29, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_30, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_31, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_32, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_33, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_34, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_35, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_36, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_37, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_38, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_39, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_40, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_41, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_42, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_43, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_44, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_45, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_46, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_47, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_48, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_49, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_50, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_51, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_52, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_53, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_54, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_55, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_56, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_57, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_58, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_59, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_60, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_61, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_62, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_63, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_64, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_65, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_66, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_67, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_68, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_69, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_70, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_71, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_72, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_73, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_74, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_75, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_76, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_77, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_78, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_79, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_80, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_81, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_82, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_83, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_84, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_85, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_86, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_87, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_88, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_89, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_90, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_91, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_92, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_93, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_94, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_95, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_96, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_97, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_98, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_99, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_100, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_101, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_102, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_103, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_104, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_105, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_106, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_107, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_108, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_109, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_110, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_111, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_112, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_113, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_114, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_115, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_116, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_117, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_118, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_119, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_120, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_121, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_122, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_123, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_124, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_125, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_126, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultBeam_127, MapOperation_laser_vault_beam>,
    MapSite<positions::LaserVaultChest, MapOperation_open_chest>,
    MapSite<positions::LaserVaultExit, MapOperation_take_passage>,
    MapSite<positions::LaserVaultFixedMirror, MapOperation_show_message>,
    MapSite<positions::LaserVaultGate, MapOperation_show_state>,
    MapSite<positions::LaserVaultMirrorA, MapOperation_laser_vault_mirror>,
    MapSite<positions::LaserVaultMirrorB, MapOperation_laser_vault_mirror>,
    MapSite<positions::LaserVaultMirrorC, MapOperation_laser_vault_mirror>,
    MapSite<positions::LaserVaultMirrorD, MapOperation_laser_vault_mirror>,
    MapSite<positions::LaserVaultPlaque, MapOperation_show_message>
>;
};
template <> struct MapHandlers<6> {
    using type = TypeList<
    MapSite<positions::InscriptionShrineChest, MapOperation_open_chest>,
    MapSite<positions::InscriptionShrineCircleClue_0, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineCircleClue_1, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineCircleSeal, MapOperation_inscription_shrine_seal>,
    MapSite<positions::InscriptionShrineCursedFloor_0, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_1, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_2, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_3, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_4, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_5, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_6, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_7, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_8, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_9, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_10, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_11, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_12, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_13, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_14, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_15, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_16, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_17, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_18, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_19, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_20, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_21, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_22, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_23, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineCursedFloor_24, MapOperation_inscription_shrine_cursed_floor>,
    MapSite<positions::InscriptionShrineDiamondClue_0, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineDiamondClue_1, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineDiamondSeal, MapOperation_inscription_shrine_seal>,
    MapSite<positions::InscriptionShrineEntrancePlaque, MapOperation_show_message>,
    MapSite<positions::InscriptionShrineHiddenWall, MapOperation_inscription_shrine_hidden_wall>,
    MapSite<positions::InscriptionShrineLadder, MapOperation_inscription_shrine_ladder>,
    MapSite<positions::InscriptionShrinePathA, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathB, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathC, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathD, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathE, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathF, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathG, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathH, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathI, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePathJ, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrinePedestal, MapOperation_inscription_shrine_pedestal>,
    MapSite<positions::InscriptionShrineSealPlaque, MapOperation_show_message>,
    MapSite<positions::InscriptionShrineShortcut, MapOperation_show_state>,
    MapSite<positions::InscriptionShrineSquareClue_0, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineSquareClue_1, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineSquareSeal, MapOperation_inscription_shrine_seal>,
    MapSite<positions::InscriptionShrineTrailA, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineTrailB, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineTrailC, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineTrailD, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineTrailE, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineTriangleClue_0, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineTriangleClue_1, MapOperation_inscription_shrine_rune>,
    MapSite<positions::InscriptionShrineTriangleSeal, MapOperation_inscription_shrine_seal>,
    MapSite<positions::InscriptionShrineVaultGate, MapOperation_show_state>
>;
};
template <> struct MapHandlers<7> {
    using type = TypeList<
    MapSite<positions::CrystalCaveChest, MapOperation_open_chest>,
    MapSite<positions::CrystalCaveExit, MapOperation_take_passage>,
    MapSite<positions::CrystalCavePlate, MapOperation_press_plate>,
    MapSite<positions::CrystalCavePulseA, MapOperation_crystal_cave_pulse_crystal>,
    MapSite<positions::CrystalCavePulseB, MapOperation_crystal_cave_pulse_crystal>,
    MapSite<positions::CrystalCaveShockwaves_0, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_1, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_2, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_3, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_4, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_5, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_6, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_7, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_8, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_9, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_10, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_11, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_12, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_13, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_14, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_15, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_16, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_17, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_18, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_19, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_20, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_21, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_22, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_23, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_24, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_25, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_26, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_27, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_28, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_29, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_30, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_31, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_32, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_33, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_34, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_35, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_36, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_37, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_38, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_39, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_40, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_41, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_42, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_43, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_44, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_45, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_46, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_47, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_48, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_49, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_50, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_51, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_52, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_53, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_54, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_55, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_56, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_57, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_58, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_59, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_60, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_61, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_62, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_63, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_64, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_65, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_66, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_67, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_68, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_69, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_70, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_71, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_72, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_73, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_74, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_75, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_76, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_77, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_78, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_79, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_80, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_81, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_82, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_83, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_84, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_85, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_86, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_87, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_88, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_89, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_90, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_91, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_92, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_93, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_94, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_95, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_96, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_97, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_98, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_99, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_100, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_101, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_102, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_103, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_104, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_105, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_106, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_107, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_108, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_109, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_110, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_111, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_112, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_113, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_114, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_115, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_116, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_117, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_118, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShockwaves_119, MapOperation_crystal_cave_shockwaves>,
    MapSite<positions::CrystalCaveShortcut, MapOperation_show_state>,
    MapSite<positions::CrystalCaveSpikesA_0, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesA_1, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesA_2, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesA_3, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesA_4, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesA_5, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesB_0, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesB_1, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesB_2, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesB_3, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesB_4, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesB_5, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesC_0, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesC_1, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesC_2, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesC_3, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesC_4, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesC_5, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesD_0, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesD_1, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesD_2, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesD_3, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesD_4, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveSpikesD_5, MapOperation_crystal_cave_spikes>,
    MapSite<positions::CrystalCaveStoneA, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneB, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneC, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneD, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneE, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneF, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneG, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneH, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneI, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneJ, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneK, MapOperation_crystal_cave_stone>,
    MapSite<positions::CrystalCaveStoneL, MapOperation_crystal_cave_stone>
>;
};
template <> struct MapHandlers<8> {
    using type = TypeList<
    MapSite<positions::WatchtowerCot_0, MapOperation_watchtower_cot>,
    MapSite<positions::WatchtowerCot_1, MapOperation_watchtower_cot>,
    MapSite<positions::WatchtowerExit, MapOperation_leave_house>
>;
};
template <> struct MapHandlers<9> {
    using type = TypeList<
    MapSite<positions::RunicCaveBoardStages_0, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_1, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_2, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_3, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_4, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_5, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_6, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_7, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_8, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_9, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_10, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_11, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_12, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_13, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_14, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_15, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_16, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_17, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_18, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_19, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_20, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_21, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_22, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_23, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_24, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_25, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_26, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_27, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_28, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_29, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_30, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_31, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_32, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_33, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_34, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_35, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_36, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_37, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_38, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_39, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_40, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_41, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_42, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_43, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_44, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_45, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_46, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_47, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_48, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_49, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_50, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_51, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_52, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_53, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_54, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_55, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_56, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_57, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_58, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_59, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_60, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_61, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_62, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_63, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_64, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_65, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_66, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_67, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_68, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_69, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_70, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_71, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_72, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_73, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_74, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_75, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_76, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_77, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_78, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_79, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_80, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_81, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_82, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_83, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_84, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_85, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_86, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_87, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_88, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_89, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_90, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_91, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_92, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_93, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_94, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_95, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_96, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_97, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_98, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_99, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_100, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_101, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_102, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_103, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_104, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_105, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_106, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_107, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_108, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_109, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_110, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_111, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_112, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_113, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_114, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_115, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_116, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_117, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_118, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveBoardStages_119, MapOperation_runic_cave_board>,
    MapSite<positions::RunicCaveChest, MapOperation_open_chest>,
    MapSite<positions::RunicCaveExit, MapOperation_take_passage>,
    MapSite<positions::RunicCaveGate, MapOperation_show_state>,
    MapSite<positions::RunicCaveReset, MapOperation_runic_cave_reset>
>;
};
template <> struct MapHandlers<10> {
    using type = TypeList<
    MapSite<positions::BarnCrateAside, MapOperation_barn_crate_aside>,
    MapSite<positions::BarnExit, MapOperation_leave_house>,
    MapSite<positions::BarnHatch, MapOperation_barn_hatch>
>;
};
template <> struct MapHandlers<11> {
    using type = TypeList<
    MapSite<positions::BarnCellarChest, MapOperation_open_chest>,
    MapSite<positions::BarnCellarEastSaw, MapOperation_barn_cellar_saw>,
    MapSite<positions::BarnCellarGate, MapOperation_show_state>,
    MapSite<positions::BarnCellarLadder, MapOperation_take_passage>,
    MapSite<positions::BarnCellarNeckSaw, MapOperation_barn_cellar_saw>,
    MapSite<positions::BarnCellarNorthSaw, MapOperation_barn_cellar_saw>,
    MapSite<positions::BarnCellarPlaque, MapOperation_show_message>,
    MapSite<positions::BarnCellarPlate, MapOperation_press_plate>,
    MapSite<positions::BarnCellarSouthSaw, MapOperation_barn_cellar_saw>
>;
};
template <> struct MapHandlers<12> {
    using type = TypeList<
    MapSite<positions::SouthernMineExit, MapOperation_take_passage>,
    MapSite<positions::SouthernMineGoblinChest, MapOperation_open_chest>,
    MapSite<positions::SouthernMineLightsOutChest, MapOperation_open_chest>,
    MapSite<positions::SouthernMineLightsOutGate, MapOperation_show_state>,
    MapSite<positions::SouthernMineLightsOutPlates_0, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_1, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_2, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_3, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_4, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_5, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_6, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_7, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_8, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_9, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_10, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_11, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_12, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_13, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_14, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineLightsOutPlates_15, MapOperation_mine_lights_out_plate>,
    MapSite<positions::SouthernMineShortcutGate, MapOperation_show_state>,
    MapSite<positions::SouthernMineShortcutPlate, MapOperation_press_plate>
>;
};
