#ifndef NPC_H
#define NPC_H

#include "rpg.h"

enum NPC_EVENT : uint8_t {
    NPC_EVENT_ROUTE_STARTED,
    NPC_EVENT_ROUTE_COMPLETED,
    NPC_EVENT_ROUTE_INVALID,
    NPC_EVENT_TARGET_REACHED,
    NPC_EVENT_TARGET_FAILED,
    NPC_EVENT_BUMPED // The player walked into a character that holds its ground.
};

// Recruitment removes a map actor immediately; scene exit retires the remaining actors.
enum NPC_RETIRE_REASON : uint8_t { NPC_RETIRED_RESET, NPC_RETIRED_PARTY, NPC_RETIRED_UNLOADED, NPC_RETIRED_ENCOUNTER };

// How an NPC stands in the world.
enum NPC_BODY : uint8_t {
    NPC_BODY_CHARACTER, // An actors16 sprite with an 8x8 foot box. It steps aside for the player.
    NPC_BODY_FIXED,     // A character that holds its ground: it never yields or lets anyone pass.
    NPC_BODY_STATIC     // A kinematic object from npc_static.png, as large as its 16x16 image.
};

inline constexpr uint8_t NPC_MAX_TALK_RANGE = 24;

struct NpcDefinition {
    NPC_BEHAVIOR behavior;
    DIRECTION facing;
    // Frames per movement step; pause and walk are frame counts.
    uint8_t period, pause, walk, leash_x, leash_y, priority, route;
    // The actors16 row of a character, or the npc_static frame of a static object.
    uint8_t sprite_row = 0;
    // Whether A while facing the NPC reaches its content: a conversation, or what an object does.
    bool talkable = true;
    NPC_BODY body = NPC_BODY_CHARACTER;
    uint8_t talk_range = NPC_MAX_TALK_RANGE; // Forward distance in pixels for a character.
};

static_assert(sizeof(NpcDefinition) == 13, "compact program-memory NPC definition");

// Bits of Npc::policy_pending.
inline constexpr uint8_t NPC_FLAG_PENDING = 1;    // The policy assigned a new site.
inline constexpr uint8_t NPC_FLAG_FIXED_SITE = 2; // The policy has one site, so it never moves.
inline constexpr uint8_t NPC_FLAG_CLEAR = 4;      // The position is known to be clear of terrain.
inline constexpr uint8_t NPC_FLAG_PURSUIT = 8;    // An enemy that chases the player.
inline constexpr uint8_t NPC_FLAG_STATIC = 16;    // NPC_BODY_STATIC, cached from the definition.
inline constexpr uint8_t NPC_FLAG_IMMOVABLE = 32; // NPC_BODY_FIXED or NPC_BODY_STATIC.
inline constexpr uint8_t NPC_FLAG_MANUAL = 64;
inline constexpr uint8_t NPC_FLAG_RESERVED_SQUARE = 128;

struct StaticNpcSpawn {
    PixelPos position;
    uint8_t frame;
};

struct RoutePoint {
    uint8_t x, y;
};

static_assert(sizeof(RoutePoint) == 2, "byte tile-coordinate route points");

struct NpcRoute {
    RoutePoint const PROGMEM* points;
    uint8_t count;
    NPC_ROUTE_MODE mode;
    uint8_t pause, area;
};

// Display name in program memory; unknown IDs have no name.
char const PROGMEM* npc_name(NPC_ID id);
NpcDefinition const PROGMEM* npc_definition(NPC_ID id);
uint8_t npc_sprite_row(Npc const& npc);
NpcRoute const PROGMEM* npc_route(uint8_t id);
#ifndef RPG_AVM
extern unsigned npc_site_checks;
#endif
TilePos npc_location(NPC_ID id);
// Derived policy metadata, queried once when activating a slot.
bool npc_location_is_fixed(NPC_ID id);
void npc_stage_begin(Camera view = game_camera());
void npc_stage_end();
Npc* npc_find(NPC_ID id);

// Manual bodies use the static sprite sheet and full-square collision, including on screen.
// A group is allocated atomically and returns its first of count consecutive IDs, or NPC_NONE.
NPC_ID npc_static_spawn(StaticNpcSpawn const* spawns, uint8_t count);
inline NPC_ID npc_static_spawn(StaticNpcSpawn spawn) {
    return npc_static_spawn(&spawn, 1);
}

// A frame with this bit draws the actors16 row in its other bits, with the body's facing and walk,
// in place of an image from the static sheet.
inline constexpr uint8_t NPC_STATIC_ACTOR = 0x80;
static_assert(NPC_STATIC_COUNT <= NPC_STATIC_ACTOR && ACTOR_ROW_COUNT <= NPC_STATIC_ACTOR);
bool npc_static_place(NPC_ID id, PixelPos position);
bool npc_static_retire(NPC_ID id);
// Reserve an additional 16x16 square without drawing anything there, until this body retires.
bool npc_static_reserve(NPC_ID id, PixelPos position);
bool npc_square_occupied(PixelPos position);

namespace npc_detail {
// Admission's slow path; the public front door has already checked these identities.
void offer_candidate(NPC_ID id, TilePos site);
} // namespace npc_detail

// Keep cheap rejection at the admission boundary, where site IDs are constants.
// Active residents need no slow-path call, definition lookup or collision work.
inline void npc_offer_candidate(NPC_ID id, TilePos site) {
    if(site.area == game.area && !npc_find(id) && !party_contains(id))
        npc_detail::offer_candidate(id, site);
}

// Called after adding a party member. Retires its map actor, preserving the occupied prefix.
void npc_recruit(NPC_ID id);
void npc_retire_enemy(NPC_ID id);
// Finish a scripted departure once the NPC policy assigns it outside this area.
void npc_leave_scene(NPC_ID id);
// Lets an active essential NPC who is walking go once neither they nor, in this area, their
// policy's site can be seen. They are then cast at that site as usual. Returns whether they went.
bool npc_depart(NPC_ID id);
bool npc_visible(uint16_t x, uint16_t y);
bool npc_overlap(uint16_t x, uint16_t y, uint16_t other_x, uint16_t other_y);
void npc_reset();
// A save holds the pool as it stands. Validation accepts one that the update code can run, and
// resuming takes up its actors where they were, on a terrain window that is about to be rebuilt.
bool npc_saved_state_valid(MapDimensions dimensions);
void npc_resume();
void npc_begin_frame();
void npc_update();
// Finds what the player faces among the actors, and lets A reach it at once if it is an object on
// the faced tile or a character short of that tile. A press for a character in or past the tile is
// returned instead, for npc_interact_beyond once the tile has had its turn.
NPC_ID npc_interact();
void npc_interact_beyond(NPC_ID id);
void npc_player_begin(DIRECTION dir);
// Whether the NPCs let the player take a one-pixel step in dir to (x, y), after a step check has
// found it clear of terrain. A character in the way is pushed.
bool npc_player_clear(uint16_t x, uint16_t y, DIRECTION dir, bool actual_step = true);
// Tells the characters that hold their ground that the step to (x, y), which was refused, ran into
// them.
void npc_player_bumped(uint16_t x, uint16_t y);
bool npc_move_to(NPC_ID id, uint16_t x, uint16_t y);

template <TilePos POS> bool npc_move_to(NPC_ID id) {
    return POS.area == game.area && npc_move_to(id, (uint16_t)POS.x * TILE, (uint16_t)POS.y * TILE);
}

bool npc_follow_route(NPC_ID id, uint8_t route);
// Makes an active enemy chase the player, with the pursuit rules of its spawn.
bool npc_start_pursuit(NPC_ID id);
// Slides a resting static NPC one tile in dir, if the destination lies in bounds and in the
// chunk of the object's site, and its tile is passable and neither holds nor awaits another
// static NPC. Nothing else is consulted, and the slide ignores collision: see the authoring
// constraints for pushable objects. The object keeps its place while the terrain cache reaches
// that chunk; once cast again, it is back at its policy site.
bool npc_push(NPC_ID id, DIRECTION dir, TileRegion bounds);

#endif
