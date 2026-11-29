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
template <> struct MapHandlers<1> {
    using type = TypeList<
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
    MapSite<positions::LaserVaultEntrance, MapOperation_take_passage>,
    MapSite<positions::LightsOutCaveEntrance, MapOperation_lights_out_cave_entrance>,
    MapSite<positions::NorthHouseDoor, MapOperation_show_message>,
    MapSite<positions::NorthHouseSign, MapOperation_show_message>,
    MapSite<positions::ShopDoor, MapOperation_enter_house>,
    MapSite<positions::ShopSign, MapOperation_show_message>,
    MapSite<positions::SouthHouseDoor, MapOperation_show_message>,
    MapSite<positions::SouthHouseSign, MapOperation_show_message>
>;
};
template <> struct MapHandlers<2> {
    using type = TypeList<
    MapSite<positions::AldenExit, MapOperation_leave_house>,
    MapSite<positions::ElizaExit, MapOperation_leave_house>,
    MapSite<positions::InnExit, MapOperation_leave_house>,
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
