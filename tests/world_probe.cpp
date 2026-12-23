#include "battle.h"
#include "chunk.h"
#include "cast.h"
#include "tile_ids.h"
#include "sfx.h"
#include <avm.h>
#include <string.h>

volatile uint8_t world_phase;
volatile uint16_t probe_checks, probe_failure;
// LLDB enables the exhaustive geometry matrix before setup in full verification.
volatile bool probe_exhaustive;
volatile uint32_t probe_collision_hash;

void fade_world_out() {}

void fade_world_in() {}

void dialog_close() {}

// Content that holds a screen for some frames shows none here.
void input_wait_frame() {}

uint8_t dialog_options_ex(char const PROGMEM* const PROGMEM*, uint8_t, bool) { return 0; }

void party_joined(NPC_ID) {}

// The probes make no sound.
void sfx_play(SFX, SFX) {}

void sfx_ambient(SFX) {}

bool dialog_show(char const PROGMEM*) {
    return true;
}

bool dialog_show(NPC_ID id, char const PROGMEM* words) {
    (void)id;
    return dialog_show(words);
}

bool dialog_ask(char const PROGMEM*) {
    return true;
}

bool dialog_ask(NPC_ID id, char const PROGMEM* question) {
    (void)id;
    return dialog_ask(question);
}

// The probes do not run the battle screen. Every battle is a win.
PLAY_EXIT battle_show(BattleEncounter const PROGMEM*) {
    return PLAY_CONTINUE;
}

static void check(bool value, uint16_t line) {
    probe_checks = (uint16_t)(probe_checks + 1);
    if(!value && !probe_failure)
        probe_failure = line;
}

#define CHECK(value) check((value), __LINE__)
#include "world_scenarios.h"

extern "C" RPG_NOINLINE void probe_done() {
    avm_debug_break();
}

// Verify the step-line probe against independent per-pixel geometry on the
// actual guest, including quadrant/tile boundaries and the map's far corner.
RPG_NOINLINE static void run_edge_probe() {
    static constexpr PixelPos PROGMEM POSITIONS[] = {{0, 0},   {4, 0},   {7, 7},  {8, 8},  {12, 9},
                                                     {15, 15}, {16, 16}, {23, 7}, {32, 16}};
    game.dimensions = {3, 2};
    cache.origin_tx = cache.origin_ty = 0;
    uint32_t hash = 2166136261u;
    for(uint8_t area = 1; area <= NUM_AREAS; ++area) {
        game.area = area;
        // No window is loaded here, so give the window the area's tileset.
        cache.tileset = area_tileset(area);
        // Areas with one tileset have the same collision masks, so check their geometry once.
        bool checked = false;
        for(uint8_t previous = 1; !probe_exhaustive && previous < area; ++previous)
            checked |= area_tileset(previous) == cache.tileset;
        for(uint16_t tile = 0; tile < 256; ++tile) {
            uint16_t mask = tile_collision((uint8_t)tile);
            // Independently compared with TSX metadata by the host, for every tile
            // in every area, including the outside sentinel.
            hash = (hash ^ (uint8_t)mask) * 16777619u;
            hash = (hash ^ (uint8_t)(mask >> 8)) * 16777619u;
            if(checked)
                continue;
            bool seen = false;
            // Scan the existing table rather than allocating a second copy in
            // the guest's limited RAM/stack. Most duplicates match the first IDs.
            for(uint16_t previous = 0; !probe_exhaustive && previous < tile; ++previous) {
                if(tile_collision((uint8_t)previous) == mask) {
                    seen = true;
                    break;
                }
            }
            if(!probe_exhaustive && seen)
                continue;
            memset(cache.tiles, tile, sizeof(cache.tiles));
            for(uint8_t position = 0; position < sizeof(POSITIONS) / sizeof(POSITIONS[0]);
                ++position) {
                uint16_t x = POSITIONS[position].x, y = POSITIONS[position].y;
                for(DIRECTION dir = NORTH; dir <= WEST; dir = (DIRECTION)(dir + 1)) {
                    bool horizontal = dir == EAST || dir == WEST;
                    uint8_t expected = 0;
                    for(uint8_t i = 0; i < 8; ++i) {
                        uint16_t wx =
                            (uint16_t)(horizontal ? x + (dir == EAST ? FOOT_RIGHT : FOOT_LEFT)
                                                  : x + FOOT_LEFT + i);
                        uint16_t wy =
                            (uint16_t)(horizontal ? y + FOOT_TOP + i
                                                  : y + (dir == SOUTH ? FOOT_BOTTOM : FOOT_TOP));
                        uint8_t id = cached_tile(
                            {game.area, (uint8_t)(wx >> TILE_SHIFT), (uint8_t)(wy >> TILE_SHIFT)});
                        if(collision_pixel_solid(tile_collision(id), wx & 15, wy & 15))
                            expected |= (uint8_t)(1u << i);
                    }
                    CHECK(player_step_edge(x, y, dir) == expected);
                }
            }
        }
    }
    probe_collision_hash = hash;
}

extern "C" void setup() {
    run_world_scenarios();
    game_new();
    game.gold = 19;
    CHECK(save_restore() && game.gold == 19 && game.player.x == sites::PLAYER_START.x * TILE);
    game.save_version = 3;
    CHECK(!save_restore());
    run_edge_probe();
    probe_done();
}

extern "C" void loop() {
    avm_idle();
}
