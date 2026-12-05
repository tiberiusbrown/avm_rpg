#include "companions.h"
#include "npc.h"
#include "runtime_workspace.h"

#include <string.h>

namespace {

constexpr uint8_t SEARCH_LIMIT = 28;

struct Follower {
    Actor actor;
    PixelPos next;
    bool use_exit, idle_stay;
    uint8_t route_length;
    uint8_t route[SEARCH_LIMIT / 4];
};

Follower followers[COMPANION_CAPACITY];
DIRECTION formation_facing;
PixelPos exclusion_entry, exclusion_exit;
constexpr uint8_t IDLE_PAUSE = 125;
uint8_t idle_frames, idle_slot;

constexpr int8_t DX[] PROGMEM = {0, 1, 0, -1};
constexpr int8_t DY[] PROGMEM = {-1, 0, 1, 0};

TilePos feet(uint16_t x, uint16_t y) {
    return {game.area, (uint8_t)((x + FOOT_CENTER_X) >> TILE_SHIFT),
            (uint8_t)((y + FOOT_CENTER_Y) >> TILE_SHIFT)};
}

TilePos feet(Actor const& actor) {
    return feet(actor.x, actor.y);
}

PixelPos center(TilePos tile) {
    return {(uint16_t)(tile.x * TILE), (uint16_t)(tile.y * TILE)};
}

TilePos adjacent(TilePos tile, uint8_t direction) {
    return {tile.area, (uint8_t)(tile.x + DX[direction]), (uint8_t)(tile.y + DY[direction])};
}

bool walkable(TilePos tile) {
    uint8_t const terrain = cached_tile(tile);
    if(terrain == TILE_OUTSIDE || tile_solid(terrain) || tile_portal(terrain))
        return false;
    if(companion_excluded(tile))
        return false;
    return !game.npcs.actors[0].id || !npc_square_occupied(center(tile));
}

bool in_cache(TilePos tile) {
    return (uint8_t)(tile.x - cache.origin_tx) < CACHE_WIDTH &&
           (uint8_t)(tile.y - cache.origin_ty) < CACHE_HEIGHT;
}

bool claimed(TilePos tile, uint8_t index) {
    for(uint8_t i = 0; i < companion_count(); ++i) {
        if(i != index && (tile == feet(followers[i].actor) ||
                          tile == feet(followers[i].next.x, followers[i].next.y)))
            return true;
    }
    return false;
}

DIRECTION arrival_side(PixelPos origin) {
    // Pick the edge the old sprite is furthest past. Its world position stays available even
    // after the terrain window has scrolled away from it.
    int16_t const left = (int16_t)camera.x - (int16_t)origin.x - TILE;
    int16_t const right = (int16_t)origin.x - (int16_t)camera.x - DISPLAY_TILE_WIDTH * TILE;
    int16_t const above = (int16_t)camera.y - (int16_t)origin.y - TILE;
    int16_t const below = (int16_t)origin.y - (int16_t)camera.y - DISPLAY_TILE_HEIGHT * TILE;
    int16_t const horizontal = left > right ? left : right;
    int16_t const vertical = above > below ? above : below;
    if(horizontal > vertical)
        return left > right ? WEST : EAST;
    return above > below ? NORTH : SOUTH;
}

RPG_NOINLINE bool arrive(Follower& follower, TilePos player, uint8_t index) {
    if(npc_visible(follower.actor.x, follower.actor.y) || !walkable(player))
        return false;

    PixelPos origin{follower.actor.x, follower.actor.y};
    if(follower.use_exit) {
        origin = exclusion_exit;
        if(npc_visible(origin.x, origin.y))
            return false;
    }
    DIRECTION const side = arrival_side(origin);
    // Try one lane per visit. Checking it from Alden outwards keeps the arrival on connected
    // floor, including when a locked gate or a timed crossing sits just outside the view.
    static constexpr int8_t LANES[] PROGMEM = {0, 1, -1, 2, -2};
    int8_t const offset = LANES[(game.ticks >> 2) % 5];
    TilePos tile = player;
    DIRECTION const along_edge = (DIRECTION)((side + (offset < 0 ? 3 : 1)) & 3);
    for(uint8_t i = 0; i < (uint8_t)(offset < 0 ? -offset : offset); ++i) {
        tile = adjacent(tile, along_edge);
        if(!walkable(tile))
            return false;
    }
    for(uint8_t i = 0; i < CACHE_WIDTH; ++i) {
        tile = adjacent(tile, side);
        if(!walkable(tile))
            return false;
        PixelPos const spot = center(tile);
        if(!npc_visible(spot.x, spot.y)) {
            if(claimed(tile, index))
                return false;
            DIRECTION const inward = (DIRECTION)((side + 2) & 3);
            follower = {
                {spot.x, spot.y, inward, 0}, center(adjacent(tile, inward)), false, false, 0, {}};
            return true;
        }
    }
    return false;
}

TilePos formation_spot(TilePos player, uint8_t index) {
    uint8_t const behind = (formation_facing + 2) & 3;
    uint8_t const side =
        index == COMPANION_CAPACITY - 1 ? behind : (formation_facing + (index ? 1 : 3)) & 3;
    TilePos const rear = adjacent(player, behind);
    TilePos const wing = adjacent(player, side);
    TilePos const ideal = adjacent(rear, side);
    bool const rear_clear = walkable(rear);
    bool const wing_clear = behind == side ? rear_clear : walkable(wing);
    // A formation slot on the other side of a wall pulls a follower away from the group.
    bool const ideal_clear = (rear_clear || wing_clear) && walkable(ideal);
    if(ideal_clear && !claimed(ideal, index))
        return ideal;
    bool const rear_free = rear_clear && !claimed(rear, index);
    if(wing_clear && (index == 1 || !rear_free) && !claimed(wing, index))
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

constexpr uint8_t SEARCH_STEPS_PER_FRAME = 6;
constexpr uint8_t NO_ROUTE = 5;

// A single detour search is shared. The queue uses the window origin at the start of the search;
// each discovered tile still has to be present and open in the current world window.
struct Search {
    TilePos want;
    uint8_t slot, origin_x, origin_y;
    uint8_t head, tail, direction, distance;
    uint8_t routes[CACHE_WIDTH * CACHE_HEIGHT];
    uint8_t queue[SEARCH_LIMIT];
};

Search search;

uint8_t search_key(TilePos tile) {
    uint8_t const x = (uint8_t)(tile.x - search.origin_x);
    uint8_t const y = (uint8_t)(tile.y - search.origin_y);
    if(x >= CACHE_WIDTH || y >= CACHE_HEIGHT)
        return UINT8_MAX;
    return (uint8_t)(y * CACHE_WIDTH + x);
}

uint8_t tile_distance(TilePos from, TilePos to) {
    return (uint8_t)(distance(from.x, to.x) + distance(from.y, to.y));
}

void aim(Follower& follower, TilePos start, DIRECTION step) {
    PixelPos const aligned = center(start);
    bool const centered = follower.actor.x == aligned.x && follower.actor.y == aligned.y;
    follower.next = step != STILL && centered ? center(adjacent(start, step)) : aligned;
}

void take_route_step(Follower& follower, TilePos start) {
    uint8_t const step_index = (uint8_t)(follower.route_length - 1);
    DIRECTION const step =
        (DIRECTION)((follower.route[step_index >> 2] >> ((step_index & 3) * 2)) & 3);
    if(!walkable(adjacent(start, step))) {
        follower.route_length = 0;
        return;
    }
    PixelPos const aligned = center(start);
    if(follower.actor.x == aligned.x && follower.actor.y == aligned.y)
        --follower.route_length;
    aim(follower, start, step);
}

RPG_NOINLINE void plan_step(uint8_t index, TilePos want) {
    auto& follower = followers[index];
    TilePos const start = feet(follower.actor);
    if(follower.route_length) {
        take_route_step(follower, start);
        return;
    }
    uint8_t const separation = tile_distance(start, want);
    if(!separation) {
        follower.use_exit = false;
        return;
    }

    // The usual case takes one clear step toward the formation without starting a search.
    DIRECTION direct = STILL;
    for(uint8_t dir = 0; dir < STILL; ++dir) {
        TilePos const next = adjacent(start, dir);
        if(tile_distance(next, want) >= separation || !walkable(next))
            continue;
        if(direct == STILL)
            direct = (DIRECTION)dir;
        if(!claimed(next, index)) {
            direct = (DIRECTION)dir;
            break;
        }
    }
    if(direct != STILL) {
        aim(follower, start, direct);
        return;
    }

    if(search.slot || separation < 2)
        return;
    search.origin_x = cache.origin_tx;
    search.origin_y = cache.origin_ty;
    uint8_t const key = search_key(start);
    if(key == UINT8_MAX)
        return;
    search.want = want;
    search.slot = (uint8_t)(index + 1);
    search.head = search.direction = 0;
    search.tail = 1;
    search.distance = separation;
    memset(search.routes, 0, sizeof(search.routes));
    search.queue[0] = key;
    search.routes[key] = NO_ROUTE;
}

RPG_NOINLINE void keep_route(Follower& follower, TilePos tile, uint8_t key) {
    // Store the walk backwards, two bits per step. Taking the whole detour avoids immediately
    // reversing its first step when that step temporarily takes us farther from Alden.
    for(uint8_t length = 0; search.routes[key] != NO_ROUTE; ++length) {
        uint8_t const dir = (uint8_t)(search.routes[key] - 1);
        if(!(length & 3))
            follower.route[length >> 2] = 0;
        follower.route[length >> 2] |= (uint8_t)(dir << ((length & 3) * 2));
        follower.route_length = (uint8_t)(length + 1);
        tile = adjacent(tile, (dir + 2) & 3);
        key = search_key(tile);
    }
}

RPG_NOINLINE void advance_search() {
    for(uint8_t i = 0; i < SEARCH_STEPS_PER_FRAME && search.slot; ++i) {
        uint8_t const cell = search.queue[search.head];
        TilePos const from{game.area, (uint8_t)(search.origin_x + cell % CACHE_WIDTH),
                           (uint8_t)(search.origin_y + cell / CACHE_WIDTH)};
        uint8_t const dir = search.direction;
        TilePos const next = adjacent(from, dir);
        uint8_t const key = search_key(next);
        if(key != UINT8_MAX && !search.routes[key]) {
            search.routes[key] = NO_ROUTE;
            if(walkable(next)) {
                search.routes[key] = (uint8_t)(dir + 1);
                if(tile_distance(next, search.want) < search.distance) {
                    keep_route(followers[search.slot - 1], next, key);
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
        if(search.head == search.tail || search.tail == SEARCH_LIMIT)
            search.slot = 0;
    }
}

bool foot_clear(Actor const& actor, PixelPos pos) {
    // Only the two tiles along the newly entered edge can obstruct an orthogonal step.
    if(pos.x != actor.x) {
        uint8_t const edge = pos.x > actor.x ? FOOT_RIGHT : FOOT_LEFT;
        uint8_t const x = (uint8_t)((pos.x + edge) >> TILE_SHIFT);
        if(x == (actor.x + edge) >> TILE_SHIFT)
            return true;
        uint8_t const top = (uint8_t)((pos.y + FOOT_TOP) >> TILE_SHIFT);
        uint8_t const bottom = (uint8_t)((pos.y + FOOT_BOTTOM) >> TILE_SHIFT);
        return walkable({game.area, x, top}) && (top == bottom || walkable({game.area, x, bottom}));
    }

    uint8_t const edge = pos.y > actor.y ? FOOT_BOTTOM : FOOT_TOP;
    uint8_t const y = (uint8_t)((pos.y + edge) >> TILE_SHIFT);
    if(y == (actor.y + edge) >> TILE_SHIFT)
        return true;
    uint8_t const left = (uint8_t)((pos.x + FOOT_LEFT) >> TILE_SHIFT);
    uint8_t const right = (uint8_t)((pos.x + FOOT_RIGHT) >> TILE_SHIFT);
    return walkable({game.area, left, y}) && (left == right || walkable({game.area, right, y}));
}

bool at_target(Follower const& follower) {
    return follower.actor.x == follower.next.x && follower.actor.y == follower.next.y;
}

RPG_NOINLINE void advance(Follower& follower) {
    auto& actor = follower.actor;
    actor.walking = 0;
    if(at_target(follower))
        return;

    PixelPos step{actor.x, actor.y};
    if(step.x != follower.next.x) {
        actor.facing = step.x < follower.next.x ? EAST : WEST;
        uint16_t const remaining =
            step.x < follower.next.x ? follower.next.x - step.x : step.x - follower.next.x;
        uint16_t const stride =
            remaining < PLAYER_PIXELS_PER_FRAME ? remaining : PLAYER_PIXELS_PER_FRAME;
        step.x = (uint16_t)(step.x + DX[actor.facing] * stride);
    } else {
        actor.facing = step.y < follower.next.y ? SOUTH : NORTH;
        uint16_t const remaining =
            step.y < follower.next.y ? follower.next.y - step.y : step.y - follower.next.y;
        uint16_t const stride =
            remaining < PLAYER_PIXELS_PER_FRAME ? remaining : PLAYER_PIXELS_PER_FRAME;
        step.y = (uint16_t)(step.y + DY[actor.facing] * stride);
    }
    if(!foot_clear(actor, step)) {
        follower.next = {actor.x, actor.y};
        follower.route_length = 0;
        return;
    }
    actor.x = step.x;
    actor.y = step.y;
    actor.walking = 1;
}

RPG_NOINLINE void idle_step(Follower& follower, TilePos player, uint8_t index) {
    TilePos const start = feet(follower.actor);
    PixelPos const aligned = center(start);
    if(follower.route_length || tile_distance(start, player) > 2 || follower.actor.x != aligned.x ||
       follower.actor.y != aligned.y)
        return;

    // Try a short reposition, then stay there until Alden walks or this follower's next turn.
    uint8_t const first = (uint8_t)((game.ticks >> 5) & 3);
    for(uint8_t i = 0; i < STILL; ++i) {
        DIRECTION const dir = (DIRECTION)((first + i) & 3);
        TilePos const next = adjacent(start, dir);
        if(next != player && tile_distance(next, player) <= 2 && walkable(next) &&
           !claimed(next, index)) {
            aim(follower, start, dir);
            follower.idle_stay = true;
            return;
        }
    }
}

void place(Follower& follower, Actor const& actor) {
    follower = {actor, {actor.x, actor.y}, false, false, 0, {}};
    follower.actor.walking = 0;
}

} // namespace

Actor const& companion_actor(uint8_t index) {
    return followers[index].actor;
}

void companion_join() {
    uint8_t const count = companion_count();
    if(!count)
        return;
    uint8_t const index = (uint8_t)(count - 1);
    auto& follower = followers[index];
    if(Npc const* resident = npc_find(companion_id(index)))
        place(follower, resident->actor);
    else
        place(follower, game.player);
}

void companion_remove(uint8_t index) {
    search.slot = 0;
    for(uint8_t i = index; i + 1 < companion_count(); ++i)
        followers[i] = followers[i + 1];
}

void companions_regroup() {
    formation_facing = game.player.facing;
    search.slot = 0;
    exclusion_entry.x = UINT16_MAX;
    idle_frames = idle_slot = 0;
    for(uint8_t i = 0; i < companion_count(); ++i)
        place(followers[i], game.player);
}

RPG_NOINLINE void companions_update() {
    if(!companion_count())
        return;

    TilePos const player = feet(game.player);
    bool const excluded = companion_excluded(player);
    if(player != game.previous_player_tile &&
       excluded != companion_excluded(game.previous_player_tile)) {
        search.slot = 0;
        if(excluded)
            exclusion_entry = center(game.previous_player_tile);
        else
            exclusion_exit = center(player);
        for(uint8_t i = 0; i < companion_count(); ++i) {
            auto& follower = followers[i];
            if(!excluded)
                follower.use_exit =
                    exclusion_entry.x != exclusion_exit.x || exclusion_entry.y != exclusion_exit.y;
            follower.route_length = 0;
            follower.next = {follower.actor.x, follower.actor.y};
        }
    }

    bool const resting = !excluded && !game.player.walking;
    if(!resting)
        idle_frames = 0;
    else if(idle_frames < IDLE_PAUSE)
        ++idle_frames;
    if(idle_slot >= companion_count())
        idle_slot = 0;

    if(camera_follow.steps == CAMERA_CONFIRM_STEPS)
        formation_facing = camera_follow.direction;

    for(uint8_t i = 0; i < companion_count(); ++i) {
        auto& follower = followers[i];
        if(!resting)
            follower.idle_stay = false;
        if((game.ticks & 3) == i) {
            bool const idle_turn = idle_frames == IDLE_PAUSE && i == idle_slot;
            if(idle_turn) {
                idle_frames = (uint8_t)((game.ticks >> 3) & 15);
                ++idle_slot;
            }
            if(at_target(follower) && search.slot != i + 1) {
                if(!excluded && !in_cache(feet(follower.actor)) && arrive(follower, player, i))
                    continue;
                if(idle_turn)
                    idle_step(follower, player, i);
                if(!follower.idle_stay && (!excluded || exclusion_entry.x != UINT16_MAX)) {
                    TilePos const want = excluded ? feet(exclusion_entry.x, exclusion_entry.y)
                                                  : formation_spot(player, i);
                    plan_step(i, want);
                }
            }
        }
        advance(follower);
    }
    if(search.slot)
        advance_search();
}
