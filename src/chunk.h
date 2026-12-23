#ifndef CHUNK_H
#define CHUNK_H

#include "rpg.h"
#include "npc.h"
#include "runtime_workspace.h"

enum HandlerStage : uint8_t { STAGE_GAMEPLAY, STAGE_TILES, STAGE_DIALOG, STAGE_NPCS };

// Frame events are shared by gameplay handlers and reset for each update.
extern uint8_t frame_pressed;
extern bool frame_simulating;
// Keeps the traveler still for this frame, while something that was set going plays out. Gameplay
// handlers call it on each such frame.
void hold_player();
// Moves the camera toward a place that is so many pixels from the traveler, for this frame, and
// lets it go back to them afterward. A gameplay handler calls it on each frame on which something
// else is worth seeing, and holds the traveler still meanwhile.
void camera_watch(int8_t x, int8_t y);
extern bool teleported;

void set_tile(TilePos pos, uint8_t tile);
// Records that the cache's tile data changed, so cached terrain answers no longer hold.
void note_tile_edit();

// The selected cells of a small rectangle take one tile. The bits are in row
// order from its northwest corner.
template <TileRegion REGION> void set_tiles(uint16_t cells, uint8_t tile) {
    static_assert(REGION.width <= 8 && REGION.width * REGION.height <= 16);
    if(!cells || REGION.origin.area != game.area)
        return;
    uint8_t const left = (uint8_t)(REGION.origin.x - cache.origin_tx);
    uint8_t const top = (uint8_t)(REGION.origin.y - cache.origin_ty);
    bool edited = false;
    for(uint8_t row = 0; row < REGION.height; ++row, cells >>= REGION.width) {
        uint8_t const y = (uint8_t)(top + row);
        if(y >= CACHE_HEIGHT)
            continue;
        uint8_t* const line = cache.tiles + y * CACHE_WIDTH;
        uint8_t bits = (uint8_t)cells;
        for(uint8_t x = left, columns = REGION.width; columns; --columns, ++x, bits >>= 1) {
            if((bits & 1) && x < CACHE_WIDTH) {
                line[x] = tile;
                edited = true;
            }
        }
    }
    if(edited)
        note_tile_edit();
}

template <TilePos POS> void set_tile(uint8_t tile) {
    if(POS.area != game.area || POS.x >= game.dimensions.width_tiles ||
       POS.y >= game.dimensions.height_tiles)
        return;
    uint16_t x = (uint16_t)(POS.x - cache.origin_tx);
    uint16_t y = (uint16_t)(POS.y - cache.origin_ty);
    if(x < CACHE_WIDTH && y < CACHE_HEIGHT) {
        note_tile_edit();
        cache.tiles[y * CACHE_WIDTH + x] = tile;
    }
}

template <TilePos POS> bool player_is_walking_onto() {
    return game.player.walking && game.player_is_on_tile<POS>() &&
           (game.previous_player_tile.area != POS.area || game.previous_player_tile.x != POS.x ||
            game.previous_player_tile.y != POS.y);
}

template <TilePos POS> bool player_just_interacted() {
    // Most sites share the cache window but are several tiles from the player. Compare the
    // foot's pixel range to the constant site first, before resolving a facing and map bounds.
    if((uint16_t)(game.player.y + FOOT_CENTER_Y + TILE - POS.y * TILE) >= 3 * TILE ||
       (uint16_t)(game.player.x + FOOT_CENTER_X + TILE - POS.x * TILE) >= 3 * TILE ||
       POS.area != game.area || !game.dimensions.pixel_bounds(game.player.x, game.player.y))
        return false;
    int16_t x = (int16_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
            y = (int16_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
    switch(game.player.facing) {
        case NORTH:
            --y;
            break;
        case EAST:
            ++x;
            break;
        case SOUTH:
            ++y;
            break;
        case WEST:
            --x;
            break;
        default:
            return false;
    }
    if(x < 0 || y < 0 || x >= game.dimensions.width_tiles || y >= game.dimensions.height_tiles ||
       x != POS.x || y != POS.y)
        return false;
    game.can_interact = true;
    if(!(frame_pressed & BTN_A))
        return false;
    frame_pressed &= (uint8_t)~BTN_A;
    return true;
}

template <TilePos TARGET> bool teleport_player(DIRECTION facing = STILL) {
    if(teleported || facing > STILL)
        return false;
    MapDimensions dimensions = game.dimensions;
    if(TARGET.area != game.area) {
        Area const PROGMEM* a = world_area(TARGET.area);
        if(!a)
            return false;
        dimensions = {a->width, a->height};
    }
    if(TARGET.x >= dimensions.width_tiles || TARGET.y >= dimensions.height_tiles)
        return false;
    // Keep the old area/cache intact until the outgoing world has disappeared. The frame's
    // update_visible_world reveals the destination after its tile and actor updates finish.
    fade_world_out();
    // The screen stays black from here until that reveal, so state that the outgoing scene was
    // drawn from changes unseen.
    game.area = TARGET.area;
    npc_reset();
    game.transient_bits.reset();
    game.dimensions = dimensions;
    game.player = {(uint16_t)((uint16_t)TARGET.x * TILE), (uint16_t)((uint16_t)TARGET.y * TILE),
                   facing == STILL ? game.player.facing : facing, 0};
    game.previous_player_tile.area = TARGET.area;
    game.previous_player_tile.x = TARGET.x;
    game.previous_player_tile.y = TARGET.y;
    game.can_interact = false;
    frame_pressed = 0;
    teleported = true;
    return true;
}

template <HandlerStage STAGE> void run_chunk(uint8_t area, uint8_t x, uint8_t y);

template <HandlerStage STAGE> inline void run_chunk(ChunkCoord coord) {
    run_chunk<STAGE>(coord.area, coord.x, coord.y);
}
template <HandlerStage STAGE> void process_all_chunks();
void refresh_tile_cache();

#ifndef RPG_AVM
// Test-only trace: no guest storage or per-feature registry.
// A scrolling window intersects at most 3x3 chunks.
inline constexpr uint8_t CHUNK_TRACE_CAPACITY = 9;
extern uint16_t chunk_trace[4][CHUNK_TRACE_CAPACITY];
extern uint8_t chunk_trace_count[4];
extern unsigned feature_trace_count[4];
#endif

#endif
