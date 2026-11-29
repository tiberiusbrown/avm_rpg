/* Generated from TMX/TSX; do not edit. */

#pragma once
#include "chunk.h"
#include "map_positions.h"
namespace handler_impl {
struct EmptyHandler {};
template <typename T> inline constexpr bool authored_handler = false;
template <> inline constexpr bool authored_handler<void> = true;
template <TilePos POS, HandlerStage STAGE> struct Tag {};
template <TilePos POS> using Gameplay = Tag<POS, STAGE_GAMEPLAY>;
template <TilePos POS> using Tiles = Tag<POS, STAGE_TILES>;
template <TilePos POS> using Dialog = Tag<POS, STAGE_DIALOG>;
template <TilePos POS, HandlerStage STAGE>
EmptyHandler enter_house(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler laser_vault_beam(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler laser_vault_mirror(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler leave_house(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler lights_out_cave_entrance(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler lights_out_cave_plate(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler open_chest(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler show_message(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler show_state(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
EmptyHandler take_passage(Tag<POS, STAGE>) { return {}; }
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_enter_house() {
    return authored_handler<decltype(enter_house(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_enter_house() {
    enter_house(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_laser_vault_beam() {
    return authored_handler<decltype(laser_vault_beam(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_laser_vault_beam() {
    laser_vault_beam(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_laser_vault_mirror() {
    return authored_handler<decltype(laser_vault_mirror(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_laser_vault_mirror() {
    laser_vault_mirror(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_leave_house() {
    return authored_handler<decltype(leave_house(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_leave_house() {
    leave_house(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_lights_out_cave_entrance() {
    return authored_handler<decltype(lights_out_cave_entrance(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_lights_out_cave_entrance() {
    lights_out_cave_entrance(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_lights_out_cave_plate() {
    return authored_handler<decltype(lights_out_cave_plate(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_lights_out_cave_plate() {
    lights_out_cave_plate(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_open_chest() {
    return authored_handler<decltype(open_chest(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_open_chest() {
    open_chest(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_show_message() {
    return authored_handler<decltype(show_message(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_show_message() {
    show_message(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_show_state() {
    return authored_handler<decltype(show_state(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_show_state() {
    show_state(Tag<POS, STAGE>{});
}
template <TilePos POS, HandlerStage STAGE>
constexpr bool implemented_take_passage() {
    return authored_handler<decltype(take_passage(Tag<POS, STAGE>{}))>;
}
template <TilePos POS, HandlerStage STAGE>
void dispatch_take_passage() {
    take_passage(Tag<POS, STAGE>{});
}
}
template <TilePos POS, HandlerStage STAGE>
struct Handler {
    void enter_house() {
        handler_impl::dispatch_enter_house<POS, STAGE>();
    }
    void laser_vault_beam() {
        handler_impl::dispatch_laser_vault_beam<POS, STAGE>();
    }
    void laser_vault_mirror() {
        handler_impl::dispatch_laser_vault_mirror<POS, STAGE>();
    }
    void leave_house() {
        handler_impl::dispatch_leave_house<POS, STAGE>();
    }
    void lights_out_cave_entrance() {
        handler_impl::dispatch_lights_out_cave_entrance<POS, STAGE>();
    }
    void lights_out_cave_plate() {
        handler_impl::dispatch_lights_out_cave_plate<POS, STAGE>();
    }
    void open_chest() {
        handler_impl::dispatch_open_chest<POS, STAGE>();
    }
    void show_message() {
        handler_impl::dispatch_show_message<POS, STAGE>();
    }
    void show_state() {
        handler_impl::dispatch_show_state<POS, STAGE>();
    }
    void take_passage() {
        handler_impl::dispatch_take_passage<POS, STAGE>();
    }
};
