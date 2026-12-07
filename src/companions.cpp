#include "companions.h"
#include "npc.h"
#include "runtime_workspace.h"
#include "world_assets.h"

#include <bit>
#include <string.h>

namespace {

struct TileCoordinates {
    uint8_t x, y;

    PixelPos pixels() const {
        return {(uint16_t)(x * TILE), (uint16_t)(y * TILE)};
    }

    bool operator==(TileCoordinates const&) const = default;
};

TileCoordinates coordinates(TilePos tile) {
    return {tile.x, tile.y};
}

// A planned step always ends on a tile origin. An interrupted step can stop anywhere.
inline constexpr uint8_t NO_TARGET = UINT8_MAX;
static_assert(MAX_MAP_WIDTH < NO_TARGET);

struct Follower {
    Actor actor;
    TileCoordinates next;
    bool use_exit : 1;
    bool idle_stay : 1;
    bool settled : 1;
    uint8_t sprite_row : std::bit_width(((unsigned)ACTOR_ROW_COUNT - 1) | 1u);
};

Follower followers[COMPANION_CAPACITY];
constexpr CompanionRouting& routing = runtime_workspace.explore.companions;
constexpr CompanionSearch& search = routing.search;
constexpr auto& formation = routing.formation;
DIRECTION formation_facing;
TileCoordinates exclusion_entry, exclusion_exit;
constexpr uint8_t IDLE_PAUSE = 125;
uint8_t idle_frames, idle_slot;

TileCoordinates feet(uint16_t x, uint16_t y) {
    return {(uint8_t)((x + FOOT_CENTER_X) >> TILE_SHIFT),
            (uint8_t)((y + FOOT_CENTER_Y) >> TILE_SHIFT)};
}

TileCoordinates feet(Actor const& actor) {
    return feet(actor.x, actor.y);
}

inline __attribute__((always_inline)) TileCoordinates adjacent(TileCoordinates tile, uint8_t direction) {
    if(direction & 1)
        tile.x = (uint8_t)(tile.x + (direction == EAST ? 1 : -1));
    else
        tile.y = (uint8_t)(tile.y + (direction == SOUTH ? 1 : -1));
    return tile;
}
static_assert(NORTH == 0 && EAST == 1 && SOUTH == 2 && WEST == 3);

bool excluded_at(CompanionExclusionMap const& map, TileCoordinates tile) {
    uint8_t const x = (uint8_t)(tile.x - map.x), y = (uint8_t)(tile.y - map.y);
    return x < map.width && y < map.height && map.cells[(uint16_t)y * map.width + x];
}

bool walkable(TileCoordinates tile) {
    uint8_t const terrain = cached_tile(tile.x, tile.y);
#ifdef RPG_AVM
    if(TILE_COMPANION_BLOCKED[(uint16_t)((uint16_t)cache.tileset << 8 | terrain)])
        return false;
#else
    if(terrain == TILE_OUTSIDE || tile_solid(terrain) || tile_portal(terrain))
        return false;
#endif
    return !routing.cache_has_exclusion || !excluded_at(routing.exclusions, tile);
}

bool in_cache(TileCoordinates tile) {
    return (uint8_t)(tile.x - cache.origin_tx) < CACHE_WIDTH &&
           (uint8_t)(tile.y - cache.origin_ty) < CACHE_HEIGHT;
}

bool near_cache(TileCoordinates tile) {
    // An actor a tile outside the window can still walk straight into a cached tile.
    return (uint8_t)(tile.x - cache.origin_tx + 1) < CACHE_WIDTH + 2 &&
           (uint8_t)(tile.y - cache.origin_ty + 1) < CACHE_HEIGHT + 2;
}

bool feet_on(TileCoordinates tile, uint16_t x, uint16_t y) {
    return (x + FOOT_CENTER_X) >> TILE_SHIFT == tile.x &&
           (y + FOOT_CENTER_Y) >> TILE_SHIFT == tile.y;
}

bool claimed(TileCoordinates tile, uint8_t index) {
    for(uint8_t i = 0; i < companion_count(); ++i) {
        Follower const& other = followers[i];
        if(i != index && (other.next == tile || feet_on(tile, other.actor.x, other.actor.y)))
            return true;
    }
    return false;
}

bool preferred(TileCoordinates tile, uint8_t index) {
    if(claimed(tile, index))
        return false;
    // Resident sprites are a spacing preference. Routes use terrain alone so a moving
    // resident cannot obstruct a companion's search or close a narrow corridor.
    for(Npc const& npc : game.npcs.actors) {
        if(!npc.id)
            break;
        if(feet_on(tile, npc.actor.x, npc.actor.y))
            return false;
    }
    return true;
}

DIRECTION arrival_side(PixelPos origin) {
    // Compare the distance past each edge, using the centers of the ranges
    // in which any of the old sprite could still intersect the display.
    constexpr int16_t WIDTH = DISPLAY_TILE_WIDTH * TILE, HEIGHT = DISPLAY_TILE_HEIGHT * TILE;
    int16_t const dx = (int16_t)origin.x - (int16_t)camera.x - (WIDTH - TILE) / 2;
    int16_t const dy = (int16_t)origin.y - (int16_t)camera.y - (HEIGHT - TILE) / 2;
    int16_t const ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if(ax > ay + (WIDTH - HEIGHT) / 2)
        return dx < 0 ? WEST : EAST;
    return dy < 0 ? NORTH : SOUTH;
}

RPG_NOINLINE bool arrive(Follower& follower, TileCoordinates player, uint8_t index) {
    if(npc_visible(follower.actor.x, follower.actor.y))
        return false;

    PixelPos origin{follower.actor.x, follower.actor.y};
    if(follower.use_exit) {
        origin = exclusion_exit.pixels();
        if(npc_visible(origin.x, origin.y))
            return false;
    }
    DIRECTION const side = arrival_side(origin);
    bool const horizontal = side == WEST || side == EAST;
    // Try one lane per visit. Checking it from Alden outwards keeps the arrival on connected
    // floor, including when a locked gate or a timed crossing sits just outside the view.
    static constexpr int8_t LANES[] PROGMEM = {0, 1, -1, 2, -2};
    int8_t const offset = LANES[(game.ticks >> 2) % 5];
    DIRECTION const along_edge = (DIRECTION)((side + (offset < 0 ? 3 : 1)) & 3);
    uint8_t const lane_offset = (uint8_t)(offset < 0 ? -offset : offset);
    TileCoordinates lane = player;
    for(uint8_t i = 0; i < lane_offset; ++i)
        lane = adjacent(lane, along_edge);
    uint16_t const axis = horizontal ? camera.x : camera.y;
    uint8_t const span = horizontal ? DISPLAY_TILE_WIDTH : DISPLAY_TILE_HEIGHT;
    uint8_t const edge = side == WEST || side == NORTH
                             ? (uint8_t)((axis >> TILE_SHIFT) - 1)
                             : (uint8_t)(((axis + TILE - 1) >> TILE_SHIFT) + span);
    // If the lane itself is offscreen on the perpendicular axis, its first step can arrive.
    PixelPos const lane_pos = lane.pixels();
    bool const out_along_edge = !npc_visible(lane_pos.x, lane_pos.y);
    TileCoordinates const landing = out_along_edge ? adjacent(lane, side)
                                                   : TileCoordinates{horizontal ? edge : lane.x,
                                                                     horizontal ? lane.y : edge};
    if(!in_cache(landing) || claimed(landing, index) || !walkable(player))
        return false;
    TileCoordinates tile = player;
    for(uint8_t i = 0; i < lane_offset; ++i) {
        tile = adjacent(tile, along_edge);
        if(!walkable(tile))
            return false;
    }
    do {
        tile = adjacent(tile, side);
        if(!walkable(tile))
            return false;
    } while(tile != landing);

    PixelPos const spot = landing.pixels();
    DIRECTION const inward = (DIRECTION)((side + 2) & 3);
    follower.actor = {spot.x, spot.y, inward, 0};
    follower.next = adjacent(landing, inward);
    follower.use_exit = follower.idle_stay = follower.settled = false;
    routing.routes[index].length = 0;
    return true;
}

RPG_NOINLINE TileCoordinates formation_spot(TileCoordinates player, uint8_t index) {
    uint8_t const behind = (formation_facing + 2) & 3;
    uint8_t const side =
        index == COMPANION_CAPACITY - 1 ? behind : (formation_facing + (index ? 1 : 3)) & 3;
    TileCoordinates const rear = adjacent(player, behind);
    TileCoordinates const wing = adjacent(player, side);
    TileCoordinates const ideal = adjacent(rear, side);
    bool const rear_clear = walkable(rear);
    bool wing_clear = !rear_clear && behind != side && walkable(wing);
    // A formation slot on the other side of a wall pulls a follower away from the group.
    bool const ideal_clear = (rear_clear || wing_clear) && walkable(ideal);
    if(ideal_clear && preferred(ideal, index))
        return ideal;
    if(rear_clear)
        wing_clear = behind == side || walkable(wing);
    bool const rear_free = rear_clear && preferred(rear, index);
    if(wing_clear && (index == 1 || !rear_free) && preferred(wing, index))
        return wing;
    if(rear_free)
        return rear;
    if(ideal_clear)
        return ideal;
    return rear_clear ? rear : wing_clear ? wing : player;
}

uint8_t distance(uint8_t a, uint8_t b) {
    // Coordinates may be one or two cells outside the map when choosing a formation spot.
    int8_t const delta = (int8_t)(a - b);
    return (uint8_t)(delta < 0 ? -delta : delta);
}

constexpr uint8_t SEARCH_STEPS_PER_FRAME = 4;
// Pack the column in the low nibble so the incremental search can step between cells without
// division or remainder. Unused columns let a horizontal step wrap safely into a rejected key.
constexpr uint8_t SEARCH_STRIDE = COMPANION_SEARCH_STRIDE;
constexpr int8_t SEARCH_DELTA[] PROGMEM = {-SEARCH_STRIDE, 1, SEARCH_STRIDE, -1};
static_assert(CACHE_WIDTH < SEARCH_STRIDE && SEARCH_STRIDE * CACHE_HEIGHT < 256);

// The shared queue is relative to the window where the search started. Each discovered tile
// still has to be present and open in the current world window.
uint8_t search_key(TileCoordinates tile) {
    uint8_t const x = (uint8_t)(tile.x - search.origin_x);
    uint8_t const y = (uint8_t)(tile.y - search.origin_y);
    if(x >= CACHE_WIDTH || y >= CACHE_HEIGHT)
        return UINT8_MAX;
    return (uint8_t)(y * SEARCH_STRIDE + x);
}

// Queue keys have a gap at the end of each row. The two grids pack only valid cells.
uint8_t grid_cell(uint8_t key) {
    return (uint8_t)((key / SEARCH_STRIDE) * CACHE_WIDTH + (key & (SEARCH_STRIDE - 1)));
}

uint8_t tile_distance(TileCoordinates from, TileCoordinates to) {
    return (uint8_t)(distance(from.x, to.x) + distance(from.y, to.y));
}

void aim(Follower& follower, TileCoordinates start, TileCoordinates next) {
    PixelPos const aligned = start.pixels();
    bool const centered = follower.actor.x == aligned.x && follower.actor.y == aligned.y;
    follower.next = centered ? next : start;
}

RPG_NOINLINE void take_route_step(uint8_t index, TileCoordinates start) {
    auto& follower = followers[index];
    auto& route = routing.routes[index];
    uint8_t const step_index = (uint8_t)(route.length - 1);
    DIRECTION const step =
        (DIRECTION)((route.steps[step_index >> 2] >> ((step_index & 3) * 2)) & 3);
    TileCoordinates const next = adjacent(start, step);
    if(!walkable(next)) {
        route.length = 0;
        return;
    }
    PixelPos const aligned = start.pixels();
    if(follower.actor.x == aligned.x && follower.actor.y == aligned.y) {
        --route.length;
        follower.next = next;
    } else {
        follower.next = start;
    }
}

RPG_NOINLINE void plan_step(uint8_t index, TileCoordinates start, TileCoordinates want) {
    auto& follower = followers[index];
    int8_t const dx = (int8_t)(want.x - start.x), dy = (int8_t)(want.y - start.y);
    if(!dx && !dy) {
        follower.use_exit = false;
        follower.settled = true;
        return;
    }

    // Only the directions toward the target can make direct progress. Try those in the same
    // N/E/S/W order as the detour search, favoring an unclaimed next tile when there's a choice.
    DIRECTION const horizontal = dx < 0 ? WEST : dx > 0 ? EAST : STILL;
    DIRECTION const vertical = dy < 0 ? NORTH : dy > 0 ? SOUTH : STILL;
    DIRECTION const first = horizontal < vertical ? horizontal : vertical;
    DIRECTION const second = horizontal < vertical ? vertical : horizontal;
    TileCoordinates const next = adjacent(start, first);
    bool const direct = walkable(next);
    if(direct && (second == STILL || !claimed(next, index))) {
        aim(follower, start, next);
        return;
    }
    if(second != STILL) {
        TileCoordinates const alternate = adjacent(start, second);
        if(walkable(alternate) && (!direct || !claimed(alternate, index))) {
            aim(follower, start, alternate);
            return;
        }
    }
    if(direct) {
        aim(follower, start, next);
        return;
    }

    if(search.slot)
        return;
    uint8_t const separation = tile_distance(start, want);
    if(separation < 2)
        return;
    search.origin_x = cache.origin_tx;
    search.origin_y = cache.origin_ty;
    uint8_t const key = search_key(start);
    if(key == UINT8_MAX)
        return;
    search.want_x = want.x;
    search.want_y = want.y;
    search.slot = (uint8_t)(index + 1);
    search.head = search.direction = 0;
    search.tail = 1;
    search.distance = separation;
    search.grid = {};
    search.queue[0] = key;
    search.grid.visited.set_flag(grid_cell(key));
}

RPG_NOINLINE void keep_route(CompanionRoute& detour, uint8_t key) {
    // Store the walk backwards, two bits per step. Taking the whole detour avoids immediately
    // reversing its first step when that step temporarily takes us farther from Alden.
    uint8_t const root = search.queue[0];
    for(uint8_t length = 0; key != root; ++length) {
        uint8_t const dir = search.grid.parent_direction(grid_cell(key));
        if(!(length & 3))
            detour.steps[length >> 2] = 0;
        detour.steps[length >> 2] |= (uint8_t)(dir << ((length & 3) * 2));
        detour.length = (uint8_t)(length + 1);
        key = (uint8_t)(key - SEARCH_DELTA[dir]);
    }
}

RPG_NOINLINE void advance_search() {
    uint8_t probes = 3;
    for(uint8_t i = 0; i < SEARCH_STEPS_PER_FRAME && search.slot; ++i) {
        uint8_t const from = search.queue[search.head];
        uint8_t const dir = search.direction;
        uint8_t const key = (uint8_t)(from + SEARCH_DELTA[dir]);
        uint8_t const cell = grid_cell(key);
        if((key & (SEARCH_STRIDE - 1)) < CACHE_WIDTH && key < SEARCH_STRIDE * CACHE_HEIGHT &&
           search.grid.visited.set_flag(cell)) {
            --probes;
            TileCoordinates const next{(uint8_t)(search.origin_x + (key & (SEARCH_STRIDE - 1))),
                                       (uint8_t)(search.origin_y + key / SEARCH_STRIDE)};
            if(walkable(next)) {
                search.grid.set_parent(cell, dir);
                if(tile_distance(next, {search.want_x, search.want_y}) < search.distance) {
                    keep_route(routing.routes[search.slot - 1], key);
                    search.slot = 0;
                    return;
                }
                search.queue[search.tail++] = key;
            }
        }

        if(++search.direction == STILL) {
            search.direction = 0;
            ++search.head;
        }
        if(search.head == search.tail || search.tail == COMPANION_SEARCH_LIMIT)
            search.slot = 0;
        if(!probes)
            return;
    }
}

bool foot_clear(PixelPos pos, DIRECTION direction) {
    // Only the two tiles along the newly entered edge can obstruct an orthogonal step.
    static_assert(PLAYER_PIXELS_PER_FRAME == 1);
    if(direction == EAST || direction == WEST) {
        uint16_t const edge = pos.x + (direction == EAST ? FOOT_RIGHT : FOOT_LEFT);
        if((edge & (TILE - 1)) != (direction == EAST ? 0 : TILE - 1))
            return true;
        uint8_t const x = (uint8_t)(edge >> TILE_SHIFT);
        uint8_t const top = (uint8_t)((pos.y + FOOT_TOP) >> TILE_SHIFT);
        uint8_t const bottom = (uint8_t)((pos.y + FOOT_BOTTOM) >> TILE_SHIFT);
        return walkable({x, top}) && (top == bottom || walkable({x, bottom}));
    }

    uint16_t const edge = pos.y + (direction == SOUTH ? FOOT_BOTTOM : FOOT_TOP);
    if((edge & (TILE - 1)) != (direction == SOUTH ? 0 : TILE - 1))
        return true;
    uint8_t const y = (uint8_t)(edge >> TILE_SHIFT);
    uint8_t const left = (uint8_t)((pos.x + FOOT_LEFT) >> TILE_SHIFT);
    uint8_t const right = (uint8_t)((pos.x + FOOT_RIGHT) >> TILE_SHIFT);
    return walkable({left, y}) && (left == right || walkable({right, y}));
}

RPG_NOINLINE void advance(Follower& follower, CompanionRoute& route) {
    auto& actor = follower.actor;
    PixelPos const target = follower.next.pixels();
    PixelPos step{actor.x, actor.y};
    if(step.x != target.x) {
        actor.facing = step.x < target.x ? EAST : WEST;
        step.x = (uint16_t)(step.x + (actor.facing == EAST ? 1 : -1));
    } else {
        actor.facing = step.y < target.y ? SOUTH : NORTH;
        step.y = (uint16_t)(step.y + (actor.facing == SOUTH ? 1 : -1));
    }
    if(!foot_clear(step, actor.facing)) {
        actor.walking = 0;
        follower.next.x = NO_TARGET;
        route.length = 0;
        return;
    }
    actor.x = step.x;
    actor.y = step.y;
    actor.walking = 1;
    // The arrival tile is still claimed by the follower's feet. Clear the target so
    // subsequent frames don't need to convert and compare both pixel coordinates.
    if(step.x == target.x && step.y == target.y)
        follower.next.x = NO_TARGET;
}

RPG_NOINLINE void idle_step(Follower& follower, TileCoordinates player, uint8_t index) {
    TileCoordinates const start = feet(follower.actor);
    PixelPos const aligned = start.pixels();
    if(routing.routes[index].length || tile_distance(start, player) > 2 || follower.actor.x != aligned.x ||
       follower.actor.y != aligned.y)
        return;

    // Try a short reposition, then stay there until Alden walks or this follower's next turn.
    uint8_t const first = (uint8_t)((game.ticks >> 5) & 3);
    for(uint8_t i = 0; i < STILL; ++i) {
        DIRECTION const dir = (DIRECTION)((first + i) & 3);
        TileCoordinates const next = adjacent(start, dir);
        if(next != player && tile_distance(next, player) <= 2 && walkable(next) &&
           preferred(next, index)) {
            follower.next = next;
            follower.idle_stay = true;
            follower.settled = false;
            return;
        }
    }
}

void place(uint8_t index, Actor const& actor) {
    auto& follower = followers[index];
    follower.actor = actor;
    follower.actor.walking = 0;
    follower.next.x = NO_TARGET;
    follower.use_exit = follower.idle_stay = follower.settled = false;
    routing.routes[index].length = 0;
    follower.sprite_row = npc_definition(companion_id(index))->sprite_row;
}

} // namespace

bool companion_excluded(TilePos tile) {
    if(tile.area > NUM_AREAS)
        return false;
    CompanionExclusionMap map;
    memcpy_P(&map, &COMPANION_EXCLUSIONS[tile.area], sizeof(map));
    return excluded_at(map, coordinates(tile));
}

Actor const& companion_actor(uint8_t index) {
    return followers[index].actor;
}

uint8_t companion_sprite_row(uint8_t index) {
    return followers[index].sprite_row;
}

void companion_join() {
    uint8_t const count = companion_count();
    if(!count)
        return;
    uint8_t const index = (uint8_t)(count - 1);
    if(Npc const* resident = npc_find(companion_id(index)))
        place(index, resident->actor);
    else
        place(index, game.player);
}

void companion_remove(uint8_t index) {
    search.slot = 0;
    formation = {};
    for(uint8_t i = index; i + 1 < companion_count(); ++i) {
        followers[i] = followers[i + 1];
        routing.routes[i] = routing.routes[i + 1];
    }
}

void companions_regroup() {
    formation_facing = game.player.facing;
    routing.reset();
    exclusion_entry.x = NO_TARGET;
    idle_frames = idle_slot = 0;
    for(uint8_t i = 0; i < companion_count(); ++i)
        place(i, game.player);
}

RPG_NOINLINE void companions_update() {
    uint8_t const count = companion_count();
    if(!count)
        return;

    // The map is fixed per area. Empty windows skip the tile query during route and step checks.
    bool const window_shifted = cache.origin_tx != routing.last_cache_x ||
                                cache.origin_ty != routing.last_cache_y;
    auto& exclusions = routing.exclusions;
    if(window_shifted) {
        if(routing.last_cache_x == UINT8_MAX)
            memcpy_P(&exclusions, &COMPANION_EXCLUSIONS[game.area], sizeof(exclusions));
        routing.last_cache_x = cache.origin_tx;
        routing.last_cache_y = cache.origin_ty;
        routing.cache_has_exclusion = exclusions.width && cache.origin_tx < exclusions.x + exclusions.width &&
                                      cache.origin_ty < exclusions.y + exclusions.height &&
                                      cache.origin_tx + CACHE_WIDTH > exclusions.x &&
                                      cache.origin_ty + CACHE_HEIGHT > exclusions.y;
    }
    TileCoordinates const player = feet(game.player);
    bool const same_area = game.previous_player_tile.area == game.area;
    TileCoordinates const previous = coordinates(game.previous_player_tile);
    bool const player_moved = !same_area || player != previous;
    bool const excluded = routing.cache_has_exclusion && excluded_at(exclusions, player);
    if(player_moved &&
       excluded != (same_area && excluded_at(exclusions, previous))) {
        search.slot = 0;
        formation.pending = false;
        if(excluded)
            exclusion_entry = previous;
        else
            exclusion_exit = player;
        for(uint8_t i = 0; i < count; ++i) {
            auto& follower = followers[i];
            if(!excluded)
                follower.use_exit = exclusion_entry != exclusion_exit;
            routing.routes[i].length = 0;
            follower.next.x = NO_TARGET;
            follower.actor.walking = 0;
        }
    }

    // The crossing needs no follower simulation. Keep their last positions until Alden
    // reaches ordinary ground, then use the same following and catch-up as everywhere else.
    if(excluded) {
        idle_frames = 0;
        return;
    }

    bool const resting = !game.player.walking;
    if(!resting)
        idle_frames = 0;
    else if(idle_frames < IDLE_PAUSE)
        ++idle_frames;
    if(idle_slot >= count)
        idle_slot = 0;

    bool const turned =
        camera_follow.steps == CAMERA_CONFIRM_STEPS && camera_follow.direction != formation_facing;
    if(turned)
        formation_facing = camera_follow.direction;

    if(player_moved || turned)
        formation.pending = false;
    if(formation.slot >= count)
        formation = {};
    bool planned = false;
    // Plan one part on an odd tick. Choosing a formation goal and finding the
    // next step can both be expensive, so a follower fetches the step next turn.
    static_assert(COMPANION_CAPACITY == 3);
    bool const planning_tick = !window_shifted && (game.ticks & 1);
    uint8_t const planner = formation.slot;
    for(uint8_t i = 0; i < count; ++i) {
        auto& follower = followers[i];
        auto& route = routing.routes[i];
        bool stopped = follower.next.x == NO_TARGET;
        if(stopped)
            follower.actor.walking = 0;
        if(player_moved || turned)
            follower.settled = false;
        if(!resting)
            follower.idle_stay = false;
        // Keep walking when the cache scrolls, but leave route planning to a frame that
        // doesn't also rebuild the tile window and its chunk plan.
        if(planning_tick && planner == i) {
            bool const pending = formation.pending;
            formation.pending = false;
            formation.slot = i + 1 < count ? i + 1 : 0;
            bool const idle_turn = idle_frames == IDLE_PAUSE && i == idle_slot;
            if(idle_turn) {
                idle_frames = (uint8_t)((game.ticks >> 3) & 15);
                ++idle_slot;
            }
            if(stopped && search.slot != i + 1) {
                TileCoordinates const start = feet(follower.actor);
                if(!in_cache(start)) {
                    planned = true;
                    if(arrive(follower, player, i))
                        continue;
                    if(!near_cache(start))
                        continue;
                }
                if(idle_turn) {
                    planned = true;
                    idle_step(follower, player, i);
                }
                if(!follower.settled && !follower.idle_stay) {
                    planned = true;
                    if(route.length) {
                        take_route_step(i, start);
                    } else if(pending) {
                        plan_step(i, start, {formation.goal_x, formation.goal_y});
                    } else {
                        TileCoordinates const goal = formation_spot(player, i);
                        if(start == goal) {
                            follower.use_exit = false;
                            follower.settled = true;
                        } else {
                            formation.goal_x = goal.x;
                            formation.goal_y = goal.y;
                            formation.slot = i;
                            formation.pending = true;
                        }
                    }
                }
                stopped = follower.next.x == NO_TARGET;
            }
        }
        if(!stopped)
            advance(follower, route);
    }
    if(planning_tick && !planned && search.slot)
        advance_search();
}
