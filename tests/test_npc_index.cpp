#include "rpg.h"
#include "chunk.h"
#include "npc.h"
#include "tile_ids.h"
#include "cast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned checks;
static constexpr int VIEW_CLEARANCE = PLAYER_PIXELS_PER_FRAME + CAMERA_OFFSET_STEP;
#define CHECK(value)                                                                               \
    do {                                                                                           \
        ++checks;                                                                                  \
        if(!(value)) {                                                                             \
            fprintf(stderr, "FAIL %s:%d %s\n", __FILE__, __LINE__, #value);                        \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

// Two dynamic NPCs with their own logic, so casting is exercised without the content NPCs.
// This file replaces the logic library entirely.
NpcDefinition const PROGMEM* npc_definition(NPC_ID id) {
    static constexpr NpcDefinition PROGMEM ONE{NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 3, 0};
    static constexpr NpcDefinition PROGMEM TWO{NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 2, 0};
    return id == NPC_VILLAGER ? &ONE : id == NPC_WANDERER ? &TWO : nullptr;
}

static unsigned activations;

void npc_on_activate(Npc&) {
    ++activations;
}

static unsigned target_events;

void npc_on_event(Npc&, NPC_EVENT event) {
    if(event == NPC_EVENT_TARGET_REACHED)
        ++target_events;
}
void npc_on_retire(Npc const&, NPC_RETIRE_REASON) {}
void npc_logic_restore() {}
void npc_talk(NPC_ID) {}
void npc_dialog() {}

// The sign handler in the chunk dispatch references the overlay; these tests never open it.
bool dialog_show(char const PROGMEM*) {
    return true;
}

bool dialog_show(NPC_ID id, char const PROGMEM* words) {
    (void)id;
    return dialog_show(words);
}

// The test overlay declines questions.
bool dialog_ask(char const PROGMEM*) {
    return false;
}

bool dialog_ask(NPC_ID id, char const PROGMEM* question) {
    (void)id;
    return dialog_ask(question);
}

static void place_player(uint8_t tx, uint8_t ty) {
    game.player.x = (uint16_t)tx * TILE;
    game.player.y = (uint16_t)ty * TILE;
    game.player.walking = 0;
}

// Entry casts a resident at its home when the home is cached. The villager's home lies outside
// the start cache, so it is not cast until the cache covers it.
static void test_entry_casts_residents() {
    game_new();
    Npc* wanderer = npc_find(NPC_WANDERER);
    CHECK(wanderer);
    CHECK(wanderer->actor.x == sites::LANE.x * TILE && wanderer->actor.y == sites::LANE.y * TILE);
    CHECK(!npc_find(NPC_VILLAGER));
}

// After entry, a spot in view is never cast into, and a home beyond the cache stays empty. A cached
// spot out of view also casts once it is clear. The camera follows the player, and the map's border
// keeps it from clamping at a corner, so no interior spot is cached yet off screen. That case is
// left to the corner-free scenarios.
static void test_casts_wait_for_spots_out_of_view() {
    game_new();
    game.set_flag(TEST_FLAG_B);
    place_player(sites::WELL.x - 1, sites::WELL.y);
    update_visible_world(0, false); // Refreshes the cache for this view before the edits below.
    npc_reset();
    memset(cache.tiles, TILE_TREE, sizeof(cache.tiles));
    note_tile_edit();
    npc_stage_begin();
    process_all_chunks<STAGE_NPCS>();
    npc_stage_end(); // Entry finds no clear spot.
    CHECK(!npc_find(NPC_VILLAGER) && !npc_find(NPC_WANDERER));
    memset(cache.tiles, TILE_GRASS_06, sizeof(cache.tiles));
    note_tile_edit();
    npc_stage_begin();
    process_all_chunks<STAGE_NPCS>();
    npc_stage_end(); // The villager's home is in view, so it waits. The wanderer's is not cached.
    CHECK(!npc_find(NPC_VILLAGER) && !npc_find(NPC_WANDERER));
}

// Real world refresh, NPC simulation, then player movement: admission must happen
// before the next draw, even at every fractional camera phase and chunk crossing.
static void test_four_direction_approaches() {
    constexpr uint8_t BUTTONS[] = {BTN_UP, BTN_RIGHT, BTN_DOWN, BTN_LEFT};
    for(unsigned dir = 0; dir < 4; ++dir)
        for(unsigned phase = 0; phase < TILE; ++phase) {
            game_new();
            for(unsigned tile = 0; tile < 256; ++tile)
                tile_collision_override((uint8_t)tile, 0);
            npc_reset();
            game.npcs.entering = 0;
            int x = sites::LANE.x * TILE;
            int y = sites::LANE.y * TILE;
            int dx = dir == EAST ? -1 : dir == WEST ? 1 : 0;
            int dy = dir == SOUTH ? -1 : dir == NORTH ? 1 : 0;
            int distance = (dx ? 160 : 112) + phase;
            game.player.x = (uint16_t)(x + dx * distance + (dx ? 0 : 8));
            game.player.y = (uint16_t)(y + dy * distance + (dy ? 0 : 8));
            bool activated = false, seen = false;
            for(int frame = 0; frame < distance - 32; ++frame) {
                bool before = npc_find(NPC_WANDERER) != nullptr;
                game_update(BUTTONS[dir]);
                Npc* n = npc_find(NPC_WANDERER);
                Camera c = camera;
                if(n && !before) {
                    CHECK(!activated);
                    activated = true;
                    CHECK(!(x < c.x + 128 + VIEW_CLEARANCE && x + TILE > c.x - VIEW_CLEARANCE &&
                            y < c.y + 64 + VIEW_CLEARANCE && y + TILE > c.y - VIEW_CLEARANCE));
                }
                if(activated)
                    CHECK(n);
                c = game_camera();
                bool visible = x < c.x + 128 && x + TILE > c.x &&
                               y < c.y + 64 && y + TILE > c.y;
                if(visible) {
                    CHECK(n);
                    seen = true;
                }
            }
            CHECK(activated && seen);
            tile_collision_reset();
        }
}

static void test_exact_clearance_and_clipped_retirement() {
    for(unsigned edge = 0; edge < 4; ++edge)
        for(int offset = -2; offset <= 2; ++offset) {
            game_new();
            npc_reset();
            game.npcs.entering = 0;
            TilePos site = sites::LANE;
            int x = site.x * TILE, y = site.y * TILE;
            int cx = x - 56, cy = y - 24;
            if(edge == 0)
                cx = x - 128 - VIEW_CLEARANCE + offset;
            if(edge == 1)
                cx = x + TILE + VIEW_CLEARANCE + offset;
            if(edge == 2)
                cy = y - 64 - VIEW_CLEARANCE + offset;
            if(edge == 3)
                cy = y + TILE + VIEW_CLEARANCE + offset;
            game.player.x = cx + 56;
            game.player.y = cy + 24;
            cache.origin_tx = site.x - 1;
            cache.origin_ty = site.y - 1;
            memset(cache.tiles, TILE_GRASS_06, sizeof(cache.tiles));
            note_tile_edit();
            npc_stage_begin();
            npc_offer_candidate(NPC_WANDERER, site);
            npc_stage_end();
            bool guarded = x < cx + 128 + VIEW_CLEARANCE && x + TILE > cx - VIEW_CLEARANCE &&
                           y < cy + 64 + VIEW_CLEARANCE && y + TILE > cy - VIEW_CLEARANCE;
            CHECK((npc_find(NPC_WANDERER) != nullptr) == !guarded);
        }
    game_new();
    Npc* n = npc_find(NPC_WANDERER);
    CHECK(n);
    Camera c = game_camera();
    n->actor.x = c.x + 127;
    n->actor.y = c.y + 20;
    n->behavior = NPC_STAND;
    // Only the leftmost sprite column remains onscreen; its feet are uncached.
    cache.origin_tx = (n->actor.x + FOOT_RIGHT) / TILE + 1;
    npc_stage_begin();
    CHECK(npc_find(NPC_WANDERER));
    npc_stage_end();
    // Clamping must not wrap the protected rectangle at the top/left map edge.
    npc_reset();
    game.player.x = game.player.y = 0;
    CHECK(game_camera().x == 0 && game_camera().y == 0);
    camera = game_camera();
    CHECK(npc_visible(0, 0));
    CHECK(!npc_visible(128, 0));
    CHECK(!npc_visible(0, 64));
    game.player.x = game.dimensions.width_tiles * TILE - TILE;
    game.player.y = game.dimensions.height_tiles * TILE - TILE;
    c = game_camera();
    CHECK(c.x == game.dimensions.width_tiles * TILE - 128);
    CHECK(c.y == game.dimensions.height_tiles * TILE - 64);
}

// Frame 180's lifecycle case: feet cross the top cache boundary, but the
// logical home remains fully cached and offscreen. No retirement/recasting.
static void test_uncached_wanderer_retains_local_home() {
    game_new();
    TilePos home = sites::LANE;
    game.player.x = home.x * TILE + 4 * TILE;
    game.player.y = home.y * TILE + 3 * TILE;
    update_visible_world(0, false);
    Npc* n = npc_find(NPC_WANDERER);
    CHECK(n);
    n->actor.x = home.x * TILE - TILE;
    n->actor.y = home.y * TILE - 12;
    n->behavior = NPC_WANDER;
    n->timer = 7;
    n->detour = 0x31;
    n->state = NPC_WALK_PHASE;
    Npc saved = *n;
    unsigned before = activations;
    for(unsigned frame = 0; frame < 4; ++frame) {
        update_visible_world(0, false);
        CHECK(npc_find(NPC_WANDERER) == n);
        npc_update();
        CHECK(memcmp(n, &saved, sizeof(saved)) == 0);
        CHECK(activations == before);
        ++game.ticks;
    }
    // Scripted travel is not retained by the home rule.
    n->behavior = NPC_TRAVEL;
    unsigned events_before = target_events;
    npc_stage_begin();
    CHECK(!npc_find(NPC_WANDERER));
    CHECK(target_events == events_before + 1);
    npc_stage_end();
    // Reenter, then move far enough that actor and home both leave the cache.
    game_new();
    game.player.x = home.x * TILE + 4 * TILE;
    game.player.y = home.y * TILE + 3 * TILE;
    update_visible_world(0, false);
    n = npc_find(NPC_WANDERER);
    CHECK(n);
    n->actor.x = home.x * TILE - TILE;
    n->actor.y = home.y * TILE - 12;
    n->behavior = NPC_WANDER;
    game.player.x += CACHE_WIDTH * TILE;
    game.player.y += CACHE_HEIGHT * TILE;
    update_visible_world(0, false);
    CHECK(!npc_find(NPC_WANDERER));
}

int main() {
    test_uncached_wanderer_retains_local_home();
    test_exact_clearance_and_clipped_retirement();
    test_four_direction_approaches();
    test_entry_casts_residents();
    test_casts_wait_for_spots_out_of_view();
    printf("npc index checks passed: %u\n", checks);
    return 0;
}
