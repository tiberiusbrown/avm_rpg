#include "npc.h"
#include "chunk.h"
#include "encounter.h"
#include "logic/enemy_catalog.h"
#include "logic/npc_logic.h"
#include "tile_ids.h"

#include <string.h>

#ifndef RPG_AVM
unsigned npc_site_checks;
#endif

Npc* npc_find(NPC_ID id) {
    if(id)
        for(auto& n : game.npcs.actors) {
            if(!n.id)
                break;
            if(n.id == id)
                return &n;
        }
    return nullptr;
}

void npc_recruit(NPC_ID id) {
    if(!id)
        return;
    auto& pool = game.npcs;
    if(Npc* actor = npc_find(id)) {
        if(actor->policy_pending & NPC_FLAG_MANUAL)
            return;
        npc_on_retire(*actor, NPC_RETIRED_PARTY);
        uint8_t slot = (uint8_t)(actor - pool.actors);
        while(slot + 1 < NPC_CAPACITY && pool.actors[slot + 1].id) {
            pool.actors[slot] = pool.actors[slot + 1];
            ++slot;
        }
        pool.actors[slot] = {};
    }
}

// draw_actors uses the 16x16 ACTOR_SPRITES at actor.x/y, without an offset.
// The next view can move with both the player and the look-ahead offset on each axis.
static constexpr uint8_t ADMISSION_CLEARANCE = PLAYER_PIXELS_PER_FRAME + CAMERA_OFFSET_STEP;

static bool sprite_intersects(uint16_t x, uint16_t y, Camera camera, uint8_t clearance) {
    // Bias each axis by the sprite's overhang so both edges share one unsigned check.
    uint16_t const margin = TILE - 1 + clearance;
    return (uint16_t)(x - camera.x + margin) < 128 + clearance + margin &&
           (uint16_t)(y - camera.y + margin) < 64 + clearance + margin;
}

bool npc_visible(uint16_t x, uint16_t y) {
    return sprite_intersects(x, y, camera, 0);
}

static bool protected_view(uint16_t x, uint16_t y) {
    return sprite_intersects(x, y, game_camera(), ADMISSION_CLEARANCE);
}

bool npc_overlap(uint16_t x, uint16_t y, uint16_t ox, uint16_t oy) {
    // Both use the same 8x8 foot box at (4,8), so its offsets cancel here.
    return (uint16_t)(x - ox + FOOT_WIDTH - 1) < 2 * FOOT_WIDTH - 1 &&
           (uint16_t)(y - oy + FOOT_HEIGHT - 1) < 2 * FOOT_HEIGHT - 1;
}


void npc_begin_frame() {
    for(auto& n : game.npcs.actors) {
        // Occupied slots come first, so the first empty slot ends the scan.
        // Activation clears the entire slot before reuse.
        if(!n.id)
            break;
        NPC_STATE const state = n.state;
        if(state & NPC_PUSHED) {
            n.state = state & ~NPC_PUSHED;
        } else if(n.push || (state & NPC_CAN_DETOUR)) {
            n.push = 0;
            n.state = state & ~NPC_CAN_DETOUR;
        }
        if((state & NPC_PASS_PLAYER) &&
           !npc_overlap(n.actor.x, n.actor.y, game.player.x, game.player.y))
            n.state &= ~NPC_PASS_PLAYER;
    }
}

static void saturate(uint8_t& value) {
    if(value != 255)
        ++value;
}

// A static NPC is a kinematic object: it fills the 16x16 square at its position, and moves
// wherever its handler logic sends it, through terrain and actors alike.
static RPG_NOINLINE bool body_is_object(NPC_ID id) {
    auto def = npc_definition(id);
    return def && def->body == NPC_BODY_STATIC;
}

// Positions are map pixels, so two squares overlap when each offset is under a tile either way.
static bool squares_overlap(uint16_t x, uint16_t y, uint16_t ox, uint16_t oy) {
    return (uint16_t)(x - ox + TILE - 1) < 2 * TILE - 1 &&
           (uint16_t)(y - oy + TILE - 1) < 2 * TILE - 1;
}

// Whether the NPC n fills any of the foot box at (x, y): its own foot box, or a static NPC's
// whole square.
static bool square_blocks_foot(uint16_t sx, uint16_t sy, uint16_t x, uint16_t y) {
    // The offsets are unsigned, so a foot box left of or above the square wraps out of range.
    return (uint16_t)(x + FOOT_RIGHT - sx) < TILE + FOOT_WIDTH - 1 &&
           (uint16_t)(y + FOOT_BOTTOM - sy) < TILE + FOOT_HEIGHT - 1;
}

static bool npc_blocks_foot(Npc const& n, uint16_t x, uint16_t y) {
    if(!(n.policy_pending & NPC_FLAG_STATIC))
        return npc_overlap(x, y, n.actor.x, n.actor.y);
    return square_blocks_foot(n.actor.x, n.actor.y, x, y) ||
           ((n.policy_pending & NPC_FLAG_RESERVED_SQUARE) &&
            square_blocks_foot(n.target.x, n.target.y, x, y));
}

bool npc_square_occupied(PixelPos position) {
    for(auto const& n : game.npcs.actors) {
        if(!n.id)
            break;
        if(n.policy_pending & NPC_FLAG_STATIC) {
            if(squares_overlap(position.x, position.y, n.actor.x, n.actor.y) ||
               (((n.policy_pending & NPC_FLAG_RESERVED_SQUARE) || n.behavior == NPC_TARGET) &&
                squares_overlap(position.x, position.y, n.target.x, n.target.y)))
                return true;
        } else if(square_blocks_foot(position.x, position.y, n.actor.x, n.actor.y)) {
            return true;
        }
    }
    return false;
}

// Whether a character at (x, y) is free of the player and the other NPCs. Terrain is not checked.
static bool character_space_clear(Npc const* self, uint16_t x, uint16_t y) {
    if((!self || !(self->state & NPC_PASS_PLAYER)) &&
       npc_overlap(x, y, game.player.x, game.player.y))
        return false;
    for(auto const& other : game.npcs.actors) {
        if(!other.id)
            break;
        if(&other != self && npc_blocks_foot(other, x, y))
            return false;
    }
    return true;
}

// Whether a character can stand at (x, y).
static bool position_clear(Npc const* self, uint16_t x, uint16_t y) {
    return terrain_clear(x, y) && character_space_clear(self, x, y);
}

// Whether a one-pixel step of n to (x, y) is clear. Known-clear feet need only the tiles the step
// enters; otherwise the whole footprint is checked.
static bool step_clear(Npc const& n, uint16_t x, uint16_t y, DIRECTION dir) {
    if(n.policy_pending & NPC_FLAG_STATIC)
        return true;
    bool const known = (n.policy_pending & NPC_FLAG_CLEAR) && !game.npcs.terrain_dirty;
    bool terrain = known ? terrain_step_clear(x, y, dir) : terrain_clear(x, y);
    if(!terrain)
        return false;
    if(npc_is_enemy(n.id) && npc_overlap(x, y, game.player.x, game.player.y)) {
        for(auto const& other : game.npcs.actors) {
            if(!other.id)
                break;
            if(&other != &n && npc_blocks_foot(other, x, y))
                return false;
        }
        encounter_contact(n.id);
        return false;
    }
    return character_space_clear(&n, x, y);
}

static bool foot_cached_at(uint16_t x, uint16_t y) {
    // Normalize the top-left foot pixel; two unsigned range checks cover both
    // edges of each axis, including a footprint before the cache origin.
    uint16_t dx = (uint16_t)(x + FOOT_LEFT - (uint16_t)cache.origin_tx * TILE);
    uint16_t dy = (uint16_t)(y + FOOT_TOP - (uint16_t)cache.origin_ty * TILE);
    return dx <= CACHE_WIDTH * TILE - FOOT_WIDTH && dy <= CACHE_HEIGHT * TILE - FOOT_HEIGHT;
}

// A static object reads the tiles under its whole square.
static bool square_cached_at(uint16_t x, uint16_t y) {
    uint16_t dx = (uint16_t)(x - (uint16_t)cache.origin_tx * TILE);
    uint16_t dy = (uint16_t)(y - (uint16_t)cache.origin_ty * TILE);
    return dx <= (CACHE_WIDTH - 1) * TILE && dy <= (CACHE_HEIGHT - 1) * TILE;
}

// Whether the cache holds the terrain that the NPC's movement reads.
static bool foot_cached(Npc const& n) {
    return n.policy_pending & NPC_FLAG_STATIC ? square_cached_at(n.actor.x, n.actor.y)
                                              : foot_cached_at(n.actor.x, n.actor.y);
}

// A scene casts its NPCs when it is entered. Afterwards a cast may happen only out of view, so an
// NPC is never seen appearing. Off-cache travel completes through safe unloading;
// cached simulation moves only one pixel per step.
// Casts id at its home. A home that is blocked, or in view after entry, waits until it is clear
// and out of view. The lifecycle functions stay out of line so their frames do not grow the frame
// of update_visible_world, which the stack budget counts on every path.
// Whether a body can be cast at its site now: cached, out of view after entry, and clear.
static bool site_clear(NPC_ID id, TilePos site) {
    uint16_t x = (uint16_t)site.x * TILE, y = (uint16_t)site.y * TILE;
    bool object = body_is_object(id);
    return (object ? square_cached_at(x, y) : foot_cached_at(x, y)) &&
           (game.npcs.entering || !protected_view(x, y)) && !tile_portal(cached_tile(site)) &&
           (object || position_clear(nullptr, x, y));
}

// The flags that content decides for as long as an actor holds its slot.
static uint8_t content_flags(NPC_ID id, NPC_BODY body) {
    return (uint8_t)((npc_location_is_fixed(id) ? NPC_FLAG_FIXED_SITE : 0) |
                     (body == NPC_BODY_STATIC ? NPC_FLAG_STATIC | NPC_FLAG_IMMOVABLE : 0) |
                     (body == NPC_BODY_FIXED ? NPC_FLAG_IMMOVABLE : 0));
}

static bool candidate_clear(NPC_ID id, TilePos site) {
    return site.area == game.area && !party_contains(id) && !npc_find(id) && site_clear(id, site);
}

static bool cast_npc(NPC_ID id, TilePos home, bool revalidate) {
    auto& pool = game.npcs;
    // The first cast uses admission's world state. Every successful cast invokes a hook:
    // subsequent casts must recheck policy, party, camera, terrain and all occupancy.
    Npc* slot = nullptr;
    for(auto& n : pool.actors)
        if(!n.id) {
            slot = &n;
            break;
        }
    if(!slot) {
        saturate(pool.activation_deferrals);
        return false;
    }
    if(revalidate && (npc_location(id) != home || !candidate_clear(id, home))) {
        saturate(pool.activation_deferrals);
        return false;
    }
    auto stored = npc_definition(id);
    if(!stored)
        return false;
    // One read of the definition, which would otherwise cost a program-memory read per field.
    NpcDefinition def;
    memcpy_P(&def, stored, sizeof(def));
    uint16_t x = (uint16_t)home.x * TILE, y = (uint16_t)home.y * TILE;
    *slot = {};
    slot->id = id;
    slot->assigned_site = home;
    slot->policy_pending = (uint8_t)(content_flags(id, def.body) | NPC_FLAG_CLEAR);
    slot->actor = {x, y, def.facing, 0};
    slot->behavior = def.behavior;
    if(slot->behavior == NPC_CHASE) {
        slot->behavior = NPC_WANDER;
        slot->policy_pending |= NPC_FLAG_PURSUIT;
    }
    slot->route = def.route;
    npc_on_activate(*slot);
    if(slot->behavior == NPC_ROUTE)
        slot->state |= NPC_ROUTE_PENDING;
    return true;
}

// Walks an NPC that overlaps solid terrain one pixel toward the nearest clear spot along a
// cardinal ray. The distance to that spot drops by one per step, so the NPC walks out without a
// jump. Other NPCs and the player still block the step.
__attribute__((noinline)) static bool escape_step(Npc& n) {
    int16_t x = (int16_t)n.actor.x, y = (int16_t)n.actor.y;
    for(int16_t radius = 1; radius <= TILE; ++radius)
        for(DIRECTION dir = NORTH; dir <= WEST; dir = (DIRECTION)(dir + 1)) {
            int16_t dx = dir == EAST ? 1 : dir == WEST ? -1 : 0;
            int16_t dy = dir == SOUTH ? 1 : dir == NORTH ? -1 : 0;
            if(!terrain_clear((uint16_t)(x + dx * radius), (uint16_t)(y + dy * radius)))
                continue;
            int16_t nx = x + dx, ny = y + dy;
            if(!character_space_clear(&n, (uint16_t)nx, (uint16_t)ny))
                return false;
            n.policy_pending &= (uint8_t)~NPC_FLAG_CLEAR;
            n.actor.x = (uint16_t)nx;
            n.actor.y = (uint16_t)ny;
            n.actor.facing = dir;
            return true;
        }
    return false;
}

// Whether the terrain cache reaches any tile of the chunk that holds a site.
static bool chunk_cached(TilePos site) {
    uint8_t right = (uint8_t)(site.x | (CHUNK_WIDTH - 1));
    uint8_t bottom = (uint8_t)(site.y | (CHUNK_HEIGHT - 1));
    return (uint8_t)(right - cache.origin_tx) < CHUNK_WIDTH - 1 + CACHE_WIDTH &&
           (uint8_t)(bottom - cache.origin_ty) < CHUNK_HEIGHT - 1 + CACHE_HEIGHT;
}

static bool same_chunk(TilePos a, TilePos b) {
    return a.area == b.area && a.x / CHUNK_WIDTH == b.x / CHUNK_WIDTH &&
           a.y / CHUNK_HEIGHT == b.y / CHUNK_HEIGHT;
}

namespace {
void retire_slot(uint8_t index, NPC_RETIRE_REASON reason = NPC_RETIRED_UNLOADED) {
    auto& pool = game.npcs;
    if(!(pool.actors[index].policy_pending & NPC_FLAG_MANUAL))
        npc_on_retire(pool.actors[index], reason);
    while(index + 1 < NPC_CAPACITY && pool.actors[index + 1].id) {
        pool.actors[index] = pool.actors[index + 1];
        ++index;
    }
    pool.actors[index] = {};
}
} // namespace

NPC_ID npc_static_spawn(StaticNpcSpawn const* spawns, uint8_t count) {
    auto& actors = game.npcs.actors;
    uint8_t used = 0;
    while(used < NPC_CAPACITY && actors[used].id)
        ++used;
    if(!count || count > NPC_CAPACITY - used)
        return NPC_NONE;
    for(uint8_t i = 0; i < count; ++i)
        if(spawns[i].frame & NPC_STATIC_ACTOR
               ? (uint8_t)(spawns[i].frame & ~NPC_STATIC_ACTOR) >= ACTOR_ROW_COUNT
               : spawns[i].frame >= NPC_STATIC_COUNT)
            return NPC_NONE;

    // Choose a free run independently of actor slots, which may compact during the group's life.
    unsigned first = NPC_MANUAL_FIRST;
    for(uint8_t i = 0; i < used;) {
        unsigned id = actors[i].id;
        if(id >= first && id < first + count) {
            first = id + 1;
            i = 0;
        } else {
            ++i;
        }
    }
    if(first + count > NPC_MANUAL_END)
        return NPC_NONE;
    for(uint8_t i = 0; i < count; ++i) {
        Npc& n = actors[used + i];
        n = {};
        n.actor = {spawns[i].position.x, spawns[i].position.y, NORTH, 0};
        n.id = (NPC_ID)(first + i);
        n.waypoint = spawns[i].frame;
        n.policy_pending = NPC_FLAG_STATIC | NPC_FLAG_IMMOVABLE | NPC_FLAG_MANUAL;
    }
    return (NPC_ID)first;
}

static Npc* manual_static(NPC_ID id) {
    return id >= NPC_MANUAL_FIRST ? npc_find(id) : nullptr;
}

bool npc_static_place(NPC_ID id, PixelPos position) {
    if(Npc* n = manual_static(id)) {
        n->actor.x = position.x;
        n->actor.y = position.y;
        return true;
    }
    return false;
}

bool npc_static_retire(NPC_ID id) {
    if(Npc* n = manual_static(id)) {
        retire_slot((uint8_t)(n - game.npcs.actors));
        return true;
    }
    return false;
}

bool npc_static_reserve(NPC_ID id, PixelPos position) {
    if(Npc* n = manual_static(id)) {
        n->target = position;
        n->policy_pending |= NPC_FLAG_RESERVED_SQUARE;
        return true;
    }
    return false;
}

void npc_retire_enemy(NPC_ID id) {
    if(npc_is_enemy(id))
        if(auto* actor = npc_find(id))
            retire_slot((uint8_t)(actor - game.npcs.actors), NPC_RETIRED_ENCOUNTER);
}

void npc_leave_scene(NPC_ID id) {
    if(id != NPC_NONE && id < NPC_ID_LIMIT && npc_location(id).area != game.area)
        if(auto* actor = npc_find(id))
            retire_slot((uint8_t)(actor - game.npcs.actors));
}

bool npc_depart(NPC_ID id) {
    Npc* n = npc_find(id);
    if(!n || id >= NPC_ID_LIMIT || protected_view(n->actor.x, n->actor.y))
        return false;
    TilePos site = npc_location(id);
    if(site.area == game.area &&
       protected_view((uint16_t)((uint16_t)site.x * TILE), (uint16_t)((uint16_t)site.y * TILE)))
        return false;
    retire_slot((uint8_t)(n - game.npcs.actors));
    return true;
}

RPG_NOINLINE void npc_stage_begin(Camera view) {
#ifndef RPG_AVM
    npc_site_checks = 0;
#endif
    candidate_count = 0;
    auto shown = [view](Actor const& actor) {
        return sprite_intersects(actor.x, actor.y, view, ADMISSION_CLEARANCE);
    };
    auto& pool = game.npcs;
    Npc* current = pool.actors;
    uint8_t i = 0;
    for(; i < NPC_CAPACITY && current->id;) {
        auto& n = *current;
        if(n.policy_pending & NPC_FLAG_MANUAL) {
            ++i;
            ++current;
            continue;
        }
        // Resolving a policy costs more than the rest of an actor's upkeep, so each actor's is
        // read on one frame in eight. Those are even frames, which leaves the odd ones to the
        // followers' planning. A scene being entered or prepared reads them all.
        bool const review =
            game.npcs.entering || !frame_simulating || !((uint8_t)(game.ticks + 2 * i) & 7);
        // A prowler reads no terrain, so nothing needs its place tested between reviews.
        if(!review && n.behavior == NPC_PROWL) {
            ++i;
            ++current;
            continue;
        }
        if(npc_is_enemy(n.id)) {
            if(!shown(n.actor) &&
               ((review && npc_location(n.id) != n.assigned_site) ||
                (!foot_cached(n) && !foot_cached_at((uint16_t)n.assigned_site.x * TILE,
                                                    (uint16_t)n.assigned_site.y * TILE)))) {
                retire_slot(i);
                continue;
            }
            ++i;
            ++current;
            continue;
        }
        // An object never leaves the chunk of its site, and the objects of a chunk unload
        // together once the cache has left it, so an arrangement of them is never rebuilt in part.
        // One whose site changes does not walk there: it is cast there afresh.
        if(n.policy_pending & NPC_FLAG_STATIC) {
            bool stays = !review || (n.policy_pending & NPC_FLAG_FIXED_SITE) ||
                         npc_location(n.id) == n.assigned_site;
            if((!stays || !chunk_cached(n.assigned_site)) &&
               !shown(n.actor)) {
                retire_slot(i);
                continue;
            }
            ++i;
            ++current;
            continue;
        }
        // A one-site essential policy can reuse its initialized snapshot.
        if(review && !(n.policy_pending & NPC_FLAG_FIXED_SITE)) {
            TilePos site = npc_location(n.id);
            if(site != n.assigned_site) {
                n.assigned_site = site;
                n.policy_pending |= NPC_FLAG_PENDING;
            }
        }
        // Scripted movement pins the actor until it completes, including off cache.
        if(n.behavior == NPC_TARGET || n.behavior == NPC_ROUTE) {
            ++i;
            ++current;
            continue;
        }
        if(n.policy_pending & NPC_FLAG_PENDING) {
            n.policy_pending &= (uint8_t)~NPC_FLAG_PENDING;
            n.behavior = n.assigned_site.area == game.area ? NPC_TRAVEL : NPC_STAND;
            n.timer = n.stuck = n.push = n.detour = 0;
            n.state = NPC_STATE_NONE;
        }
        if(!foot_cached(n) && !shown(n.actor)) {
            // A wanderer may leave the cache while its home is still local.
            // Keep its state and slot: npc_update freezes uncached feet. Retiring
            // here would immediately admit the same identity back at its home.
            // Travel must still complete and emit its event before unloading.
            if((n.behavior == NPC_STAND || n.behavior == NPC_WANDER || n.behavior == NPC_PROWL) &&
               n.assigned_site.area == game.area &&
               foot_cached_at((uint16_t)n.assigned_site.x * TILE,
                              (uint16_t)n.assigned_site.y * TILE)) {
                ++i;
                ++current;
                continue;
            }
            if(n.behavior == NPC_TRAVEL) {
                n.behavior = NPC_STAND;
                n.actor.walking = 0;
                n.timer = n.stuck = n.push = n.detour = 0;
                n.state = NPC_STATE_NONE;
                npc_on_event(n, NPC_EVENT_TARGET_REACHED);
                // Movement hooks may start another script; keep its full state pinned.
                if(n.behavior == NPC_TARGET || n.behavior == NPC_ROUTE) {
                    ++i;
                    ++current;
                    continue;
                }
            }
            retire_slot(i);
            continue;
        }
        ++i;
        ++current;
    }
}

RPG_NOINLINE void npc_detail::offer_candidate(NPC_ID id, TilePos site) {
    // After entry a body appears only out of view. An absent NPC is offered on every frame, so
    // refuse it here, before reading its definition.
    if(!game.npcs.entering &&
       protected_view((uint16_t)((uint16_t)site.x * TILE), (uint16_t)((uint16_t)site.y * TILE)))
        return;
    auto def = npc_definition(id);
    if(!def)
        return;
    uint8_t priority = def->priority;
    // After scene entry, a frame casts only the best candidate: casting several at once can overrun
    // it. The others are offered again while their sites are out of view, which a newly cached
    // site stays for several frames.
    uint8_t const limit = game.npcs.entering ? NPC_CAPACITY : 1;
    uint8_t at = 0;
    while(at < candidate_count) {
        auto const& c = candidates[at];
        if(c.id == id)
            return;
        if(c.priority < priority || (c.priority == priority && c.id > id))
            break;
        ++at;
    }
    if(at == limit || !site_clear(id, site))
        return;
    if(candidate_count < limit)
        ++candidate_count;
    for(uint8_t i = candidate_count - 1; i > at; --i)
        candidates[i] = candidates[i - 1];
    candidates[at] = {id, site, priority};
}

RPG_NOINLINE void npc_stage_end() {
    bool revalidate = false;
    for(uint8_t i = 0; i < candidate_count; ++i)
        if(cast_npc(candidates[i].id, candidates[i].site, revalidate))
            revalidate = true;
    candidate_count = 0;
    game.npcs.entering = 0;
}

void npc_reset() {
    for(auto const& n : game.npcs.actors) {
        if(!n.id)
            break;
        if(!(n.policy_pending & NPC_FLAG_MANUAL))
            npc_on_retire(n, NPC_RETIRED_RESET);
    }
    memset(&game.npcs, 0, sizeof(game.npcs));
    candidate_count = 0;
    game.npcs.push_direction = STILL;
    game.npcs.entering = 1;
    npc_logic_restore();
}

bool npc_saved_state_valid(MapDimensions dimensions) {
    NpcPool const& pool = game.npcs;
    if(pool.entering > 1 || pool.push_direction > STILL)
        return false;
    bool ended = false;
    for(auto const& n : pool.actors) {
        if(!n.id) {
            ended = true;
            continue;
        }
        // Occupied slots come first, and each holds a different known actor from outside the
        // party. Only an enemy has pursuit rules, and a facing or a yield names a direction.
        bool pursues = n.behavior == NPC_CHASE || n.behavior == NPC_RETURN ||
                       (n.policy_pending & NPC_FLAG_PURSUIT);
        if(ended || n.id >= NPC_MANUAL_FIRST ||
           (n.policy_pending & (NPC_FLAG_MANUAL | NPC_FLAG_RESERVED_SQUARE)) ||
           !npc_definition(n.id) || party_contains(n.id) || npc_find(n.id) != &n ||
           n.behavior > NPC_PROWL || (pursues && !npc_is_enemy(n.id)) || n.actor.facing > WEST ||
           ((n.state & NPC_YIELDING) && (n.stuck >> 4) > WEST) ||
           !dimensions.pixel_bounds(n.actor.x, n.actor.y))
            return false;
    }
    return true;
}

void npc_resume() {
    for(auto& n : game.npcs.actors) {
        if(!n.id)
            break;
        // Content may have changed since the save. No actor keeps known-clear feet either.
        n.policy_pending = (uint8_t)((n.policy_pending & (NPC_FLAG_PENDING | NPC_FLAG_PURSUIT)) |
                                     content_flags(n.id, npc_definition(n.id)->body));
    }
    candidate_count = 0;
    npc_logic_restore();
}

static uint16_t distance(uint16_t x, uint16_t y, PixelPos target) {
    return (x > target.x ? x - target.x : target.x - x) +
           (y > target.y ? y - target.y : target.y - y);
}

static PixelPos home_pixel(Npc const& n) {
    return {(uint16_t)(n.assigned_site.x * TILE), (uint16_t)(n.assigned_site.y * TILE)};
}

static bool leashed(Npc const& n, uint16_t x, uint16_t y) {
    if(n.behavior == NPC_WANDER) {
        PixelPos home = home_pixel(n);
        auto def = npc_definition(n.id);
        uint8_t const leash_x = def->leash_x;
        if((uint16_t)(x - home.x + leash_x) > 2u * leash_x)
            return false;
        uint8_t const leash_y = def->leash_y;
        return (uint16_t)(y - home.y + leash_y) <= 2u * leash_y;
    }
    if(n.behavior == NPC_CHASE || n.behavior == NPC_RETURN)
        return distance(x, y, home_pixel(n)) <= enemy_pursuit(n.id).leash;
    return true;
}

static bool step(Npc& n, DIRECTION dir) {
    int16_t x = (int16_t)n.actor.x, y = (int16_t)n.actor.y;
    n.actor.facing = dir;
    if(dir == NORTH)
        --y;
    if(dir == EAST)
        ++x;
    if(dir == SOUTH)
        ++y;
    if(dir == WEST)
        --x;
    if(x < 0 || y < 0 || !leashed(n, (uint16_t)x, (uint16_t)y) ||
       !step_clear(n, (uint16_t)x, (uint16_t)y, dir))
        return false;
    n.policy_pending |= NPC_FLAG_CLEAR;
    n.actor.x = (uint16_t)x;
    n.actor.y = (uint16_t)y;
    n.actor.walking = 1;
    n.state &= ~NPC_CAN_DETOUR;
    return true;
}

static bool steer(Npc& n, PixelPos target) {
    // Two attempts maximum; alternate the preferred axis after obstruction.
    DIRECTION dx = target.x > n.actor.x ? EAST : WEST;
    DIRECTION dy = target.y > n.actor.y ? SOUTH : NORTH;
    if(n.stuck & 1) {
        if(target.y != n.actor.y && step(n, dy))
            return true;
        return target.x != n.actor.x && step(n, dx);
    }
    if(target.x != n.actor.x && step(n, dx))
        return true;
    return target.y != n.actor.y && step(n, dy);
}

// A detour packs into Npc::detour: sidestep pixels left (bits 0-3), detours begun on this leg
// (bits 4-5), and the side (bits 6-7). Sidesteps left above zero means a detour is under way.
static uint8_t detour_left(Npc const& n) {
    return n.detour & 15;
}

static uint8_t detour_used(Npc const& n) {
    return (n.detour >> 4) & 3;
}

static DIRECTION detour_side(Npc const& n) {
    return (DIRECTION)(n.detour >> 6);
}

static void detour_pack(Npc& n, uint8_t left, uint8_t used, DIRECTION side) {
    n.detour = (uint8_t)(left | used << 4 | side << 6);
}

static DIRECTION opposite(DIRECTION dir) {
    return (DIRECTION)((dir + 2) & 3);
}

// Starts a detour around the obstacle ahead. The first sidestep goes toward preferred when that
// is clear, and away from it otherwise.
__attribute__((noinline)) static bool detour_begin(Npc& n, DIRECTION ahead, DIRECTION preferred) {
    uint8_t used = detour_used(n);
    if(used >= NPC_DETOURS_PER_LEG)
        return false;
    DIRECTION side = preferred;
    if(!step(n, side)) {
        side = opposite(preferred);
        if(!step(n, side))
            return false;
    }
    n.actor.facing = ahead;
    detour_pack(n, NPC_DETOUR_MAX - 1, used + 1, side);
    return true;
}

// Continues a detour. The NPC rejoins its way ahead as soon as that is clear; until then it
// sidesteps, while its budget lasts.
__attribute__((noinline)) static bool detour_continue(Npc& n) {
    DIRECTION ahead = n.actor.facing, side = detour_side(n);
    uint8_t left = detour_left(n), used = detour_used(n);
    if(step(n, ahead)) {
        detour_pack(n, 0, used, side);
        return true;
    }
    if(left && step(n, side)) {
        n.actor.facing = ahead;
        detour_pack(n, left - 1, used, side);
        return true;
    }
    n.actor.facing = ahead;
    detour_pack(n, 0, used, side);
    return false;
}

// The way a steering NPC is heading: along its longer axis toward the target.
static DIRECTION toward_ahead(Npc const& n, PixelPos target) {
    int dx = (int)target.x - (int)n.actor.x, dy = (int)target.y - (int)n.actor.y;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if(ax >= ay)
        return dx < 0 ? WEST : EAST;
    return dy < 0 ? NORTH : SOUTH;
}

// The side to sidestep to: toward the target across the way ahead, positive when level with it.
static DIRECTION toward_side(Npc const& n, PixelPos target, DIRECTION ahead) {
    if(ahead == EAST || ahead == WEST)
        return target.y < n.actor.y ? NORTH : SOUTH;
    return target.x < n.actor.x ? WEST : EAST;
}

// Whether the pixel one step ahead lies inside the NPC's limits: its leash, and the terrain cache
// that its feet need. Past either one, the limit is not an obstacle, so an NPC waits or stops
// instead of detouring.
static bool ahead_within_limits(Npc const& n, DIRECTION dir) {
    int16_t x = (int16_t)n.actor.x, y = (int16_t)n.actor.y;
    if(dir == NORTH)
        --y;
    if(dir == EAST)
        ++x;
    if(dir == SOUTH)
        ++y;
    if(dir == WEST)
        --x;
    return x >= 0 && y >= 0 && leashed(n, (uint16_t)x, (uint16_t)y) &&
           foot_cached_at((uint16_t)x, (uint16_t)y);
}

// A steering NPC walks straight at its target. Blocked for a brief pause, it detours around the
// obstacle instead of standing until the target fails.
__attribute__((noinline)) static bool steer_or_detour(Npc& n, PixelPos target, uint8_t period) {
    if(detour_left(n)) {
        if(n.behavior != NPC_CHASE || n.actor.facing == toward_ahead(n, target))
            return detour_continue(n);
        n.detour = 0;
    }
    if(steer(n, target))
        return true;
    if(n.stuck + period < NPC_DETOUR_FRAMES)
        return false;
    DIRECTION ahead = toward_ahead(n, target);
    if(!ahead_within_limits(n, ahead))
        return false; // Waiting for the cache to cover the way ahead is not a detour.
    return detour_begin(n, ahead, toward_side(n, target, ahead));
}

// A wanderer keeps its heading. Blocked, it pauses briefly, then walks around the obstacle toward
// its home. It stops walking only when no detour is possible.
// A prowler paces east from its site and back, resting at each end with its authored facing. Its
// beat holds nothing that it could walk into, so a step checks only the player, and the definition
// is read only at the end of a leg. Npc::stuck counts the pixels left of a leg, Npc::timer the
// steps left of a rest, and Npc::detour holds the direction of the leg.
static constexpr uint8_t PROWL_PERIOD = 4; // Frames per step.

__attribute__((noinline)) static void prowl(Npc& n) {
    n.actor.walking = 0;
    if(n.timer) {
        --n.timer;
        return;
    }
    if(!n.stuck) {
        auto def = npc_definition(n.id);
        n.stuck = def->walk;
        n.timer = def->pause + ((uint8_t)rng_next() & 7);
        n.actor.facing = def->facing;
        n.detour = n.actor.x == (uint16_t)n.assigned_site.x * TILE ? EAST : WEST;
        return;
    }
    n.actor.facing = (DIRECTION)n.detour;
    uint16_t const x = n.actor.x + (n.detour == EAST ? 1 : -1);
    if(npc_overlap(x, n.actor.y, game.player.x, game.player.y))
        return;
    n.actor.x = x;
    n.actor.walking = 1;
    --n.stuck;
}

__attribute__((noinline)) static bool wander_walk(Npc& n, uint8_t period) {
    if(detour_left(n))
        return detour_continue(n);
    if(step(n, n.actor.facing)) {
        n.stuck = 0;
        return true;
    }
    if(!ahead_within_limits(n, n.actor.facing))
        return false;
    if(n.stuck + period < NPC_DETOUR_FRAMES) {
        n.stuck += period;
        return true;
    }
    TilePos home = n.assigned_site;
    PixelPos anchor = {(uint16_t)(home.x * TILE), (uint16_t)(home.y * TILE)};
    DIRECTION ahead = n.actor.facing;
    if(!detour_begin(n, ahead, toward_side(n, anchor, ahead)))
        return false;
    n.stuck = 0;
    return true;
}

bool npc_move_to(NPC_ID id, uint16_t x, uint16_t y) {
    Npc* n = npc_find(id);
    if(!n || (n->policy_pending & NPC_FLAG_MANUAL) || !game.dimensions.pixel_bounds(x, y))
        return false;
    n->policy_pending &= (uint8_t)~NPC_FLAG_CLEAR;
    n->target = {x, y};
    n->behavior = NPC_TARGET;
    n->timer = n->stuck = 0;
    n->detour = 0;
    n->state &= ~(NPC_TARGET_FAILED | NPC_YIELDING | NPC_CAN_DETOUR | NPC_ROUTE_PENDING);
    n->push = 0;
    return true;
}

bool npc_follow_route(NPC_ID id, uint8_t route) {
    Npc* n = npc_find(id);
    auto path = npc_route(route);
    if(!n || (n->policy_pending & NPC_FLAG_MANUAL) || !path || path->area != game.area)
        return false;
    n->policy_pending &= (uint8_t)~NPC_FLAG_CLEAR;
    n->route = route;
    n->behavior = NPC_ROUTE;
    n->waypoint = n->timer = n->stuck = 0;
    n->detour = 0;
    n->state &= ~(NPC_BACKWARD | NPC_TARGET_FAILED | NPC_YIELDING | NPC_CAN_DETOUR);
    n->state |= NPC_ROUTE_PENDING;
    n->push = 0;
    return true;
}

static void waypoint_reached(Npc& n, NpcRoute const PROGMEM* path) {
    n.timer = path->pause;
    if(n.state & NPC_BACKWARD) {
        if(n.waypoint)
            --n.waypoint;
        else {
            n.state &= ~NPC_BACKWARD;
            n.waypoint = 1;
        }
    } else if(n.waypoint + 1 < path->count) {
        ++n.waypoint;
    } else if(path->mode == ROUTE_LOOP) {
        n.waypoint = 0;
    } else if(path->mode == ROUTE_REVERSE) {
        n.state |= NPC_BACKWARD;
        --n.waypoint;
    } else {
        n.behavior = NPC_STAND;
        npc_on_event(n, NPC_EVENT_ROUTE_COMPLETED);
    }
}

bool npc_start_pursuit(NPC_ID id) {
    Npc* n = npc_find(id);
    if(!n || !npc_is_enemy(id))
        return false;
    n->policy_pending |= NPC_FLAG_PURSUIT;
    return true;
}

bool npc_push(NPC_ID id, DIRECTION dir, TileRegion bounds) {
    Npc* n = npc_find(id);
    if(!n || !(n->policy_pending & NPC_FLAG_STATIC) || (n->policy_pending & NPC_FLAG_MANUAL) ||
       n->behavior != NPC_STAND || dir > WEST ||
       (n->actor.x & (TILE - 1)) || (n->actor.y & (TILE - 1)))
        return false;
    int16_t tx = (int16_t)(n->actor.x >> TILE_SHIFT), ty = (int16_t)(n->actor.y >> TILE_SHIFT);
    if(dir == NORTH)
        --ty;
    if(dir == EAST)
        ++tx;
    if(dir == SOUTH)
        ++ty;
    if(dir == WEST)
        --tx;
    if(tx < 0 || ty < 0 || tx > 255 || ty > 255)
        return false;
    TilePos destination{game.area, (uint8_t)tx, (uint8_t)ty};
    uint16_t x = (uint16_t)tx * TILE, y = (uint16_t)ty * TILE;
    // An object stays in the chunk of its site, which it unloads with. Only terrain and other
    // objects can refuse the tile: authored puzzles keep characters away from objects, and the
    // player who pushes stands on the other side.
    if(!bounds.contains(destination) || !same_chunk(destination, n->assigned_site) ||
       tile_solid(cached_tile(destination)))
        return false;
    for(auto const& other : game.npcs.actors) {
        if(!other.id)
            break;
        // A sliding object holds the tile that it is entering as well.
        if(&other != n && (other.policy_pending & NPC_FLAG_STATIC) &&
           (squares_overlap(x, y, other.actor.x, other.actor.y) ||
            (other.behavior == NPC_TARGET &&
             squares_overlap(x, y, other.target.x, other.target.y))))
            return false;
    }
    return npc_move_to(id, x, y);
}

// Returning home must finish before detection resumes, including when the player
// waits just beyond the leash.
static RPG_NOINLINE void update_pursuit(Npc& n, uint8_t pause) {
    EnemyPursuit rules = enemy_pursuit(n.id);
    PixelPos home = home_pixel(n);
    PixelPos player{game.player.x, game.player.y};
    uint16_t range = distance(n.actor.x, n.actor.y, player);
    uint16_t from_home = distance(n.actor.x, n.actor.y, home);
    if(n.behavior == NPC_WANDER && range <= rules.detect &&
       distance(player.x, player.y, home) <= rules.leash) {
        n.behavior = NPC_CHASE;
        n.timer = n.stuck = n.detour = 0;
        n.state = NPC_STATE_NONE;
    }
    if(n.behavior == NPC_CHASE && (range > rules.disengage || from_home >= rules.leash)) {
        n.behavior = NPC_RETURN;
        n.stuck = n.detour = 0;
    }
    if(n.behavior == NPC_RETURN && !from_home) {
        n.behavior = NPC_WANDER;
        n.timer = pause;
    }
}

// The unsigned offsets wrap far out of range on the low side, so one comparison tests both.
static bool within_contact_range(Actor const& actor) {
    constexpr uint16_t SPAN = 2 * ENEMY_CONTACT_RANGE;
    return (uint16_t)(actor.x - game.player.x + ENEMY_CONTACT_RANGE) <= SPAN &&
           (uint16_t)(actor.y - game.player.y + ENEMY_CONTACT_RANGE) <= SPAN;
}

RPG_NOINLINE void npc_update() {
    // Called once after the complete effective cache, never from a chunk handler.
    for(auto& n : game.npcs.actors) {
        if(!n.id)
            break;
        if(n.policy_pending & NPC_FLAG_MANUAL)
            continue;
        if(n.behavior == NPC_PROWL) {
            // Neighboring prowlers step on different frames, and only on even ones, which leaves
            // the odd ones to the followers' planning.
            if(!((uint8_t)(game.ticks + 2 * n.id) & (PROWL_PERIOD - 1)))
                prowl(n);
            continue;
        }
        // Check between actors as well: an event hook may edit terrain while
        // this update is in progress. Reloads also invalidate discarded edits.
        if(game.npcs.terrain_dirty) {
            for(auto& other : game.npcs.actors) {
                if(!other.id)
                    break;
                other.policy_pending &= (uint8_t)~NPC_FLAG_CLEAR;
            }
            game.npcs.terrain_dirty = 0;
        }
        // Coming near is enough to start a battle, whichever of the two moved.
        if(npc_is_enemy(n.id) && within_contact_range(n.actor))
            encounter_contact(n.id);
        // A settled actor with known-clear feet has no movement or timer work this frame.
        if(n.behavior == NPC_STAND && (n.policy_pending & NPC_FLAG_CLEAR) &&
           !(n.policy_pending & NPC_FLAG_PURSUIT) && !(n.state & NPC_YIELDING) &&
           !n.actor.walking && !n.timer)
            continue;
        // A clipped sprite may still be visible after its feet leave the cache.
        // Freeze that sliver until cached again or fully offscreen; never eject it
        // against the outside sentinel or simulate uncached terrain.
        if(!foot_cached(n)) {
            n.actor.walking = 0;
            continue;
        }
        // A paused, stationary actor with clear feet can count down without reading
        // the movement period. Pursuit, yielding, and an ongoing wander still run.
        if(n.timer && !n.actor.walking && (n.policy_pending & NPC_FLAG_CLEAR) &&
           !(n.policy_pending & NPC_FLAG_PURSUIT) && !(n.state & NPC_YIELDING) &&
           (n.behavior != NPC_WANDER || !(n.state & NPC_WALK_PHASE))) {
            --n.timer;
            continue;
        }
        auto def = npc_definition(n.id);
        // An NPC steps once every def->period frames. Its walk pose holds between steps.
        // Give wandering residents different steps within their existing period.
        // Two neighbors pacing through the same view need not both step on one tick.
        uint16_t clock = game.ticks;
        if(n.behavior == NPC_WANDER && !npc_is_enemy(n.id))
            clock += (uint8_t)n.id;
        bool step_frame = !(clock & (def->period - 1));
        if(step_frame)
            n.actor.walking = 0;
        // A tile change can leave an NPC overlapping solid terrain. It walks out one pixel at a
        // time, never in a jump. If it cannot move, its ordinary logic still runs, so a blocked
        // target can still fail.
        // An object stays where it is: nothing pushes it out of terrain.
        if(step_frame && !(n.policy_pending & NPC_FLAG_CLEAR)) {
            if((n.policy_pending & NPC_FLAG_STATIC) || terrain_clear(n.actor.x, n.actor.y)) {
                n.policy_pending |= NPC_FLAG_CLEAR;
            } else if(escape_step(n)) {
                n.actor.walking = 1;
                continue;
            }
        }
        if((n.policy_pending & NPC_FLAG_PURSUIT) && step_frame)
            update_pursuit(n, def->pause);
        if(n.state & NPC_YIELDING) {
            if(!step_frame)
                continue;
            // A compact interruption: high nibble is direction, low is distance.
            // Preserve the ordinary behavior, route/target and pause timer.
            uint8_t remaining = n.stuck & 15;
            if(remaining && step(n, (DIRECTION)(n.stuck >> 4))) {
                --n.stuck;
                if(remaining != 1)
                    continue;
            } else {
                // A dynamic obstruction must not turn a planned yield into a trap.
                n.state |= NPC_PASS_PLAYER;
            }
            n.state &= ~NPC_YIELDING;
            n.stuck = 0;
            continue;
        }
        if(n.timer) {
            --n.timer;
            if(n.behavior != NPC_WANDER || !(n.state & NPC_WALK_PHASE))
                continue;
        }
        if(!step_frame)
            continue;
        if(n.behavior == NPC_WANDER) {
            if(!n.timer) {
                n.state ^= NPC_WALK_PHASE;
                uint8_t random = (uint8_t)rng_next();
                n.actor.facing = (DIRECTION)(random & 3);
                // Jitter doubles from 0 to 7 ticks to 0 to 15 frames.
                n.timer = (n.state & NPC_WALK_PHASE ? def->walk : def->pause) + (random & 15);
                n.stuck = 0;
                n.detour = 0;
            }
            if((n.state & NPC_WALK_PHASE) && !wander_walk(n, def->period)) {
                n.state &= ~NPC_WALK_PHASE;
                n.timer = def->pause;
                n.stuck = 0;
            }
        } else if(n.behavior == NPC_TARGET || n.behavior == NPC_ROUTE || n.behavior == NPC_TRAVEL ||
                  n.behavior == NPC_CHASE || n.behavior == NPC_RETURN) {
            PixelPos target;
            auto path = n.behavior == NPC_ROUTE ? npc_route(n.route) : nullptr;
            if(n.behavior == NPC_ROUTE) {
                if(!path || path->area != game.area || n.waypoint >= path->count) {
                    n.behavior = NPC_STAND;
                    n.state &= ~NPC_ROUTE_PENDING;
                    npc_on_event(n, NPC_EVENT_ROUTE_INVALID);
                    continue;
                }
                if(n.state & NPC_ROUTE_PENDING) {
                    n.state &= ~NPC_ROUTE_PENDING;
                    npc_on_event(n, NPC_EVENT_ROUTE_STARTED);
                    // A hook may replace the behavior/route. Simulate it next frame.
                    if(n.behavior != NPC_ROUTE || npc_route(n.route) != path ||
                       (n.state & NPC_ROUTE_PENDING))
                        continue;
                }
                target = {(uint16_t)((uint16_t)path->points[n.waypoint].x * TILE),
                          (uint16_t)((uint16_t)path->points[n.waypoint].y * TILE)};
            } else if(n.behavior == NPC_TRAVEL || n.behavior == NPC_RETURN) {
                target = home_pixel(n);
            } else if(n.behavior == NPC_CHASE) {
                target = {game.player.x, game.player.y};
            } else {
                target = n.target;
            }
            if(n.actor.x == target.x && n.actor.y == target.y) {
                n.stuck = 0;
                n.detour = 0;
                if(path)
                    waypoint_reached(n, path);
                else {
                    n.behavior = NPC_STAND;
                    npc_on_event(n, NPC_EVENT_TARGET_REACHED);
                }
            } else if(steer_or_detour(n, target, def->period)) {
                n.stuck = 0;
            } else if((n.stuck += def->period) >= NPC_STUCK_FRAMES) {
                n.stuck = 0;
                n.detour = 0;
                if(path)
                    n.timer = def->pause; // Bounded wait, retry this authored segment.
                else if(n.behavior == NPC_TARGET) {
                    n.behavior = NPC_STAND;
                    n.state |= NPC_TARGET_FAILED;
                    npc_on_event(n, NPC_EVENT_TARGET_FAILED);
                }
            }
        }
    }
}

void npc_player_begin(DIRECTION dir) {
    if(dir != game.npcs.push_direction || dir == STILL) {
        for(auto& n : game.npcs.actors) {
            if(!n.id)
                break;
            n.push = 0;
            n.state &= ~NPC_CAN_DETOUR;
        }
    }
    game.npcs.push_direction = dir;
}

static bool player_position_clear(uint16_t x, uint16_t y) {
    if(!terrain_clear(x, y))
        return false;
    for(auto const& n : game.npcs.actors) {
        if(!n.id)
            break;
        if(!(n.state & NPC_PASS_PLAYER) && npc_blocks_foot(n, x, y))
            return false;
    }
    return true;
}

static bool player_segment(int16_t& x, int16_t& y, DIRECTION dir, uint8_t pixels) {
    while(pixels--) {
        if(dir == NORTH)
            --y;
        if(dir == EAST)
            ++x;
        if(dir == SOUTH)
            ++y;
        if(dir == WEST)
            --x;
        if(x < 0 || y < 0 || !player_position_clear((uint16_t)x, (uint16_t)y))
            return false;
    }
    return true;
}

__attribute__((noinline)) static bool player_can_detour(Npc const& n, DIRECTION dir) {
    // Two fixed three-segment lanes around this foot box; no path search/grid.
    bool horizontal = dir == EAST || dir == WEST;
    int16_t forward = (int16_t)(horizontal ? n.actor.x : n.actor.y);
    forward += (dir == EAST || dir == SOUTH ? 1 : -1) * (horizontal ? FOOT_WIDTH : FOOT_HEIGHT);
    int16_t advance = forward - (int16_t)(horizontal ? game.player.x : game.player.y);
    if(advance < 0)
        advance = -advance;
    for(uint8_t side = 1; side <= 3; side += 2) {
        DIRECTION escape = (DIRECTION)((dir + side) & 3);
        int16_t offset = (int16_t)(horizontal ? n.actor.y : n.actor.x);
        offset +=
            (escape == EAST || escape == SOUTH ? 1 : -1) * (horizontal ? FOOT_HEIGHT : FOOT_WIDTH);
        offset -= (int16_t)(horizontal ? game.player.y : game.player.x);
        if(offset < 0)
            offset = -offset;
        int16_t x = (int16_t)game.player.x, y = (int16_t)game.player.y;
        if(player_segment(x, y, escape, (uint8_t)offset) &&
           player_segment(x, y, dir, (uint8_t)advance) &&
           player_segment(x, y, (DIRECTION)((escape + 2) & 3), (uint8_t)offset))
            return true;
    }
    return false;
}

__attribute__((noinline)) static bool plan_yield(Npc& n, uint16_t px, uint16_t py, DIRECTION dir) {
    // Offset contacts can need almost two foot widths to separate. Keep the
    // complete 1..15 range available, including off-center 8x8 encounters.
    uint8_t max_distance = 2 * (dir == EAST || dir == WEST ? FOOT_HEIGHT : FOOT_WIDTH) - 1;
    static_assert(2 * FOOT_WIDTH - 1 <= 15 && 2 * FOOT_HEIGHT - 1 <= 15,
                  "yield distance fits the low nibble of stuck");
    // Validate a short side step without moving the actor in the collision call.
    for(uint8_t side = 1; side <= 3; side += 2) {
        DIRECTION escape = (DIRECTION)((dir + side) & 3);
        int16_t x = (int16_t)n.actor.x, y = (int16_t)n.actor.y;
        for(uint8_t distance = 1; distance <= max_distance; ++distance) {
            if(escape == NORTH)
                --y;
            if(escape == EAST)
                ++x;
            if(escape == SOUTH)
                ++y;
            if(escape == WEST)
                --x;
            if(x < 0 || y < 0 || !leashed(n, (uint16_t)x, (uint16_t)y) ||
               !position_clear(&n, (uint16_t)x, (uint16_t)y))
                break;
            if(!npc_overlap(px, py, (uint16_t)x, (uint16_t)y)) {
                n.stuck = (uint8_t)((escape << 4) | distance);
                n.detour = 0;
                n.state |= NPC_YIELDING;
                return true;
            }
        }
    }
    return false;
}

// Out of line, and apart from the check that every step makes: only a refused step comes here.
RPG_NOINLINE void npc_player_bumped(uint16_t x, uint16_t y) {
    for(auto& n : game.npcs.actors) {
        if(!n.id)
            break;
        if((n.policy_pending & NPC_FLAG_IMMOVABLE) && npc_blocks_foot(n, x, y))
            npc_on_event(n, NPC_EVENT_BUMPED);
    }
}

bool npc_player_clear(uint16_t x, uint16_t y, DIRECTION dir, bool actual_step) {
    bool clear = true;
    for(auto& n : game.npcs.actors) {
        if(!n.id)
            break;
        if(n.policy_pending & NPC_FLAG_IMMOVABLE) {
            // Neither yields. One that the player already overlaps does not hold the player.
            if(npc_blocks_foot(n, x, y) && !npc_blocks_foot(n, game.player.x, game.player.y)) {
                clear = false;
            }
            continue;
        }
        if(!npc_overlap(x, y, n.actor.x, n.actor.y))
            continue;
        if(npc_is_enemy(n.id)) {
            if(actual_step)
                encounter_contact(n.id);
            clear = false;
            continue;
        }
        if(n.state & NPC_PASS_PLAYER)
            continue;
        if(!(n.state & NPC_PUSHED)) {
            n.state |= NPC_PUSHED;
            if(!(n.state & NPC_YIELDING)) {
                ++n.push;
                if(n.push >= NPC_PUSH_FRAMES &&
                   (!(n.state & NPC_CAN_DETOUR) || !(n.push & (NPC_PUSH_FRAMES - 1)))) {
                    n.push = NPC_PUSH_FRAMES;
                    if(player_can_detour(n, dir)) {
                        n.state |= NPC_CAN_DETOUR;
                    } else {
                        n.state &= ~NPC_CAN_DETOUR;
                        if(!plan_yield(n, x, y, dir)) {
                            n.state |= NPC_PASS_PLAYER;
                            continue;
                        }
                    }
                }
            }
        }
        clear = false;
    }
    return clear;
}

static void answer(Npc& n) {
    frame_pressed &= (uint8_t)~BTN_A;
    if(!(n.policy_pending & NPC_FLAG_STATIC))
        n.actor.facing = (DIRECTION)((game.player.facing + 2) & 3);
    npc_talk(n.id);
}

// Ranks every character in or beyond the faced tile after everything that answers at once.
static constexpr uint16_t BEYOND = 0x8000;

// Out of line, which keeps its locals out of the frame that updates every NPC.
RPG_NOINLINE NPC_ID npc_interact() {
    DIRECTION facing = game.player.facing;
    if(facing > WEST)
        return NPC_NONE;
    bool horizontal = facing == EAST || facing == WEST;
    bool reverse = facing == NORTH || facing == WEST;
    uint16_t const player_along = horizontal ? game.player.x : game.player.y;
    uint16_t const player_across = horizontal ? game.player.y : game.player.x;
    bool const pressed = (frame_pressed & BTN_A) != 0;
    Npc* best = nullptr;
    uint16_t nearest = 65535;
    for(auto& n : game.npcs.actors) {
        if(!n.id)
            break;
        if(n.policy_pending & NPC_FLAG_MANUAL)
            continue;
        // A character answers only from within its talk range on both axes. Most are refused
        // here, before the axes are turned to the player's facing.
        if(!(n.policy_pending & NPC_FLAG_STATIC) &&
           ((uint16_t)(n.actor.x - game.player.x + NPC_MAX_TALK_RANGE) > 2 * NPC_MAX_TALK_RANGE ||
            (uint16_t)(n.actor.y - game.player.y + NPC_MAX_TALK_RANGE) > 2 * NPC_MAX_TALK_RANGE))
            continue;
        uint16_t const along = horizontal ? n.actor.x : n.actor.y;
        int16_t const forward = reverse ? (int16_t)(player_along - along)
                                        : (int16_t)(along - player_along);
        bool const object = (n.policy_pending & NPC_FLAG_STATIC) != 0;
        if(!object && (uint16_t)(forward - 1) >= NPC_MAX_TALK_RANGE)
            continue;
        uint16_t const across = horizontal ? n.actor.y : n.actor.x;
        int16_t const side = (int16_t)(across - player_across);
        uint8_t ahead = 0;
        if(object || pressed) {
            uint8_t const center = horizontal ? FOOT_CENTER_X : FOOT_CENTER_Y;
            ahead = (uint8_t)(((player_along + center) >> TILE_SHIFT) + (reverse ? -1 : 1));
        }
        if(object) {
            // An object answers only when its center is in the tile the player faces.
            uint8_t const cross_center = horizontal ? FOOT_CENTER_Y : FOOT_CENTER_X;
            if((uint8_t)((along + TILE / 2) >> TILE_SHIFT) != ahead ||
               (uint8_t)((across + TILE / 2) >> TILE_SHIFT) !=
                   (uint8_t)((player_across + cross_center) >> TILE_SHIFT))
                continue;
        } else if((uint16_t)(side + 10) > 20) {
            continue;
        }
        auto const* definition = npc_definition(n.id);
        if(!definition->talkable || (!object && forward > definition->talk_range))
            continue;
        if(!pressed) {
            game.can_interact = true;
            return NPC_NONE;
        }
        uint16_t distance = (uint16_t)forward * TILE + (uint16_t)(side < 0 ? -side : side);
        if(!object) {
            uint16_t const center = along + (horizontal ? FOOT_CENTER_X : FOOT_CENTER_Y);
            uint8_t tile = (uint8_t)(center >> TILE_SHIFT);
            if(reverse ? tile <= ahead : tile >= ahead)
                distance |= BEYOND;
        }
        if(distance < nearest || (distance == nearest && best && n.id < best->id)) {
            best = &n;
            nearest = distance;
        }
    }
    if(!best)
        return NPC_NONE;
    game.can_interact = true;
    if(nearest & BEYOND)
        return best->id;
    answer(*best);
    return NPC_NONE;
}

void npc_interact_beyond(NPC_ID id) {
    if(!id || !(frame_pressed & BTN_A))
        return;
    // A dialog may have moved the actors between slots.
    if(Npc* n = npc_find(id))
        answer(*n);
}
