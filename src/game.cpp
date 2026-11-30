#include "rpg.h"
#include "hazard.h"
#include "map_positions.h"
#include "npc.h"
#include "quest.h"

#include <string.h>

#ifdef RPG_AVM
Game game __attribute__((section(".saved"))){};
#else
Game game{};
#endif

bool save_exists;

bool party_contains(NPC_ID id) {
    for(uint8_t i = 0; i < game.party.count; ++i)
        if(game.party.members[i].id == id)
            return true;
    return false;
}

bool party_add(PartyMember member) {
    for(uint8_t stored : member.equipment)
        if(stored)
            return false;
    if(game.party.count >= PARTY_CAPACITY || member.id == NPC_NONE || member.id >= NPC_ID_LIMIT ||
       !party_progress_valid(member) || member.movement_class >= MOVEMENT_CLASS_COUNT ||
       member.attack_class >= ATTACK_CLASS_COUNT || member.hp > party_max_hp(member) ||
       member.ap > party_max_ap(member) || party_contains(member.id))
        return false;
    game.party.members[game.party.count++] = member;
    npc_recruit(member.id);
    if(member.id != NPC_ALDEN)
        party_joined(member.id);
    return true;
}

bool shop_requested;

void game_start() {
    shop_requested = false;
    AudioOptions options = game.options;
    memset(&game, 0, sizeof(game));
    game.options = options;

    game.save_version = SAVE_VERSION;
    game.rng = 0xbabe;
    quest_reset();
    // The traveler occupies the first slot from the start. Recruitment is for NPCs.
    game.party.members[0] = party_new_member(NPC_ALDEN, MOVEMENT_STEP, ATTACK_STRIKE);
    game.party.count = 1;
    game.level = 1;

    // The story opens with the traveler waking from a nap, facing the player.
    Area const PROGMEM* area = world_area(AREA_OUTDOOR);
    world_place(AREA_OUTDOOR, area->spawn.x, area->spawn.y, SOUTH);
}

// Out of line: a probe that starts a game from its setup would otherwise carry the world update's
// whole frame in its own, on top of whatever deep path it measures.
RPG_NOINLINE void game_new() {
    game_start();
    update_visible_world(0, false);
}

static DIRECTION direction(uint8_t held) {
    bool vup = (held & BTN_UP) != 0, vdown = (held & BTN_DOWN) != 0;
    bool left = (held & BTN_LEFT) != 0, right = (held & BTN_RIGHT) != 0;

    if(vup != vdown)
        return vup ? NORTH : SOUTH;
    if(left != right)
        return right ? EAST : WEST;
    return STILL;
}

// The pixel one step from (x, y) in dir. False at the top or left edge.
static bool next_pixel(uint16_t x, uint16_t y, DIRECTION dir, uint16_t& nx, uint16_t& ny) {
    nx = x;
    ny = y;
    if(dir == NORTH) {
        if(!y)
            return false;
        --ny;
    }
    if(dir == SOUTH)
        ++ny;
    if(dir == WEST) {
        if(!x)
            return false;
        --nx;
    }
    if(dir == EAST)
        ++nx;
    return true;
}

// The pixels of the foot box's newly covered line where terrain blocks the player's one-pixel
// step in dir to (x, y). From a clear position nothing else can block, since the rest of the box
// was there before. A player whom terrain has closed on, until the next frame's repair, may only
// step wholly clear, and otherwise every pixel counts as blocked. Out of line: movement is inlined
// into the exploration loop, whose frame every deep path stands on.
RPG_NOINLINE static uint8_t player_blocked_line(uint16_t x, uint16_t y, DIRECTION dir,
                                                bool from_clear) {
    if(!game.dimensions.pixel_bounds(x, y))
        return 0xFF;
    if(!from_clear)
        return player_terrain_clear(x, y) ? 0 : 0xFF;
    return player_step_edge(x, y, dir);
}

// Moves the player to a position that a step check has found clear.
static void place_checked(uint16_t x, uint16_t y) {
    game.player.x = x;
    game.player.y = y;
    player_remember_clear();
}

static_assert(CORNER_ASSIST_PIXELS < FOOT_WIDTH, "sidestep shifts stay within the line");

// A sidestep of `shift` pixels toward side 0 (north or west) keeps the part of the forward line
// before the shift from its end, which therefore must be clear. Side 1 (south or east) keeps the
// part past the shift.
static bool sidestep_admissible(uint8_t ahead, uint8_t shift, uint8_t side) {
    if(side == 0)
        return (ahead & ((1u << (FOOT_WIDTH - shift)) - 1)) == 0;
    return (ahead >> shift) == 0;
}

// A step that terrain blocks sidesteps by up to CORNER_ASSIST_PIXELS toward a clear position, as
// a one-pixel move in that direction. Walking on from there takes it past a corner a few pixels
// deep. Deeper overlaps stay blocked.
//
// `ahead` is the blocked line of the forward step to (x, y). The position `shift` pixels aside of
// that one covers everything that a smaller shift newly covers aside, so each side needs only its
// smallest admissible shift checked: if that fails, every larger one does. `ahead_clear` reports
// whether the forward step is open from where the sidestep leaves the player.
__attribute__((noinline)) static bool sidestep_corner(DIRECTION dir, uint16_t x, uint16_t y,
                                                      uint8_t ahead, bool& ahead_clear) {
    // Every pixel ahead is blocked, so no sidestep up to the assist distance clears it.
    if(ahead == 0xFF)
        return false;
    bool horizontal = dir == EAST || dir == WEST;
    bool tried[2] = {false, false};
    for(uint8_t shift = 1; shift <= CORNER_ASSIST_PIXELS; ++shift) {
        for(uint8_t side = 0; side < 2; ++side) {
            if(tried[side] || !sidestep_admissible(ahead, shift, side))
                continue;
            tried[side] = true;
            int16_t offset = side ? shift : -shift;
            if(!player_terrain_clear(horizontal ? x : (uint16_t)(x + offset),
                                     horizontal ? (uint16_t)(y + offset) : y))
                continue;
            DIRECTION sidestep = horizontal ? (side ? SOUTH : NORTH) : (side ? EAST : WEST);
            uint16_t sx, sy;
            if(!next_pixel(game.player.x, game.player.y, sidestep, sx, sy) ||
               player_blocked_line(sx, sy, sidestep, true) ||
               !npc_player_clear(sx, sy, sidestep, false))
                continue;
            // The forward step from here goes one pixel aside of (x, y). The checks above covered
            // what the box newly covers aside; the rest of that position is level with `ahead`.
            ahead_clear = sidestep_admissible(ahead, 1, side);
            place_checked(sx, sy);
            return true;
        }
    }
    // The checks above remembered other positions; the player still stands clear where they were.
    player_remember_clear();
    return false;
}

static bool player_move(DIRECTION dir, uint8_t pixels) {
    bool moved = false;
    bool from_clear = player_stands_clear();
    while(pixels--) {
        uint16_t x, y;
        if(!next_pixel(game.player.x, game.player.y, dir, x, y))
            break;
        uint8_t ahead = player_blocked_line(x, y, dir, from_clear);
        if(!ahead) {
            if(!npc_player_clear(x, y, dir))
                break;
            place_checked(x, y);
        } else {
            bool ahead_clear;
            if(!sidestep_corner(dir, x, y, ahead, ahead_clear))
                break;
            // The sidestep uses this pixel, and the forward pixel is taken if it is now clear.
            if(ahead_clear && next_pixel(game.player.x, game.player.y, dir, x, y) &&
               npc_player_clear(x, y, dir))
                place_checked(x, y);
        }
        moved = from_clear = true;
    }
    return moved;
}

bool actor_move(Actor* a, DIRECTION dir, uint8_t pixels) {
    bool moved = false;

    a->walking = 0;
    if(dir == STILL)
        return false;

    a->facing = dir;

    if(a == &game.player) {
        moved = player_move(dir, pixels);
    } else {
        // Any other actor treats a tile with collision as solid, and never sidesteps.
        uint16_t x, y;
        while(pixels-- && next_pixel(a->x, a->y, dir, x, y) && terrain_clear(x, y)) {
            a->x = x;
            a->y = y;
            moved = true;
        }
    }

    a->walking = (uint8_t)moved;
    return moved;
}

Camera game_camera(uint8_t view_height) {
    int16_t x = (int16_t)game.player.x - (128 - TILE) / 2,
            y = (int16_t)game.player.y - ((int16_t)view_height - TILE) / 2;
    int16_t mx = (int16_t)game.dimensions.width_tiles * TILE - 128;
    int16_t my = (int16_t)game.dimensions.height_tiles * TILE - view_height;
    Camera c;

    if(mx < 0)
        mx = 0;
    if(my < 0)
        my = 0;

    if(x < 0)
        x = 0;
    if(y < 0)
        y = 0;

    if(x > mx)
        x = mx;
    if(y > my)
        y = my;

    c.x = (uint16_t)x;
    c.y = (uint16_t)y;
    return c;
}

bool game_update(uint8_t held, uint8_t pressed) {
    bool did_teleport = update_visible_world(pressed);
    // A defeated traveler takes no step, and the clock holds the hazard that took them.
    if(player_defeated())
        return false;
    // A runs ordinary chunk logic, including blocking dialog, with movement paused.
    if(pressed & BTN_A)
        return did_teleport;
    RPG_PHASE(6);
    npc_player_begin(direction(held));
    if(!did_teleport)
        actor_move(&game.player, direction(held), PLAYER_PIXELS_PER_FRAME);
    RPG_PHASE(0);
    ++game.ticks;
    return did_teleport;
}
