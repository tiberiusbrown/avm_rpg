#include "overlay.h"
#include "runtime_workspace.h"

#include <string.h>

// What a layer without a frame holds.
static constexpr auto EMPTY_LAYER PROGMEM = [] {
    TileOverlay empty{};
    for(uint8_t& frame : empty.frames)
        frame = OVERLAY_EMPTY;
    return empty;
}();

void overlay_clear() {
    if(!tile_overlay.used)
        return;
    tile_overlay.used = false;
    memset(tile_overlay.frames, OVERLAY_EMPTY, sizeof(tile_overlay.frames));
}

void overlay_invalidate() {
    tile_overlay.used = true;
}

// The tile at the view's top-left corner, which the entries are laid from.
static uint8_t view_left() {
    return (uint8_t)(camera.x >> TILE_SHIFT);
}

static uint8_t view_top() {
    return (uint8_t)(camera.y >> TILE_SHIFT);
}

// Marks the layer as holding frames, laid over the current view.
static void show(uint8_t left, uint8_t top) {
    tile_overlay.left = left;
    tile_overlay.top = top;
    tile_overlay.used = true;
}

// A view starts at most a view short of the far edge of the largest map, so the byte offset of a
// tile west or north of it wraps past the view too.
static_assert(MAX_MAP_WIDTH - DISPLAY_TILE_WIDTH + VIEW_SPAN_WIDTH <= 256 &&
                  MAX_MAP_HEIGHT - DISPLAY_TILE_HEIGHT + VIEW_SPAN_HEIGHT <= 256,
              "byte offsets into the view tell a tile before it from a tile inside it");

void set_overlay(TilePos pos, uint8_t frame) {
    if(pos.area != game.area)
        return;
    uint8_t const left = view_left(), top = view_top();
    uint8_t x = (uint8_t)(pos.x - left), y = (uint8_t)(pos.y - top);
    if(x >= VIEW_SPAN_WIDTH || y >= VIEW_SPAN_HEIGHT)
        return;
    tile_overlay.frames[(uint8_t)(y * VIEW_SPAN_WIDTH + x)] = frame;
    if(frame != OVERLAY_EMPTY)
        show(left, top);
}

// A region lies on its map and a view ends at most a view past the far edge of the largest map,
// so the first and the past-last tiles of what they share fit in bytes.
static_assert(MAX_MAP_WIDTH + VIEW_SPAN_WIDTH <= 256 && MAX_MAP_HEIGHT + VIEW_SPAN_HEIGHT <= 256,
              "byte tiles past the far edge of a region and of a view");

static uint8_t later(uint8_t a, uint8_t b) {
    return a > b ? a : b;
}

static uint8_t earlier(uint8_t a, uint8_t b) {
    return a < b ? a : b;
}

// The tiles that a region and the view share.
struct SharedTiles {
    uint8_t* entries;    // The layer's entry for the first of them.
    uint8_t column, row; // Where that first tile lies in the region.
    uint8_t width, height;
    uint8_t view_x, view_y;
};

static inline bool shared_tiles(TileRegion region, SharedTiles& out) {
    if(region.origin.area != game.area)
        return false;
    uint8_t const view_x = view_left(), view_y = view_top();
    uint8_t const left = later(region.origin.x, view_x), top = later(region.origin.y, view_y),
                  right = earlier((uint8_t)(region.origin.x + region.width),
                                  (uint8_t)(view_x + VIEW_SPAN_WIDTH)),
                  bottom = earlier((uint8_t)(region.origin.y + region.height),
                                   (uint8_t)(view_y + VIEW_SPAN_HEIGHT));
    if(left >= right || top >= bottom)
        return false;
    out.entries = &tile_overlay.frames[(uint8_t)((uint8_t)(top - view_y) * VIEW_SPAN_WIDTH +
                                                 (uint8_t)(left - view_x))];
    out.column = (uint8_t)(left - region.origin.x);
    out.row = (uint8_t)(top - region.origin.y);
    out.width = (uint8_t)(right - left);
    out.height = (uint8_t)(bottom - top);
    out.view_x = view_x;
    out.view_y = view_y;
    return true;
}

// A layer that holds no frame is not drawn, and one comparison tells whether a copy left it so.
static inline void show_copied(SharedTiles const& shared) {
    if(!tile_overlay.used &&
       memcmp_P(tile_overlay.frames, EMPTY_LAYER.frames, sizeof(tile_overlay.frames)) != 0)
        show(shared.view_x, shared.view_y);
}

void overlay_copy(TileRegion region, uint8_t const PROGMEM* frames, uint8_t stride) {
    SharedTiles shared;
    if(!shared_tiles(region, shared))
        return;
    frames += (uint16_t)shared.row * stride + shared.column;
    uint8_t* entries = shared.entries;
    for(uint8_t rows = shared.height; rows; --rows) {
        memcpy_P(entries, frames, shared.width);
        entries += VIEW_SPAN_WIDTH;
        frames += stride;
    }
    show_copied(shared);
}

void overlay_copy_rows(TileRegion region, uint8_t const PROGMEM* order,
                       uint8_t const PROGMEM* rows) {
    SharedTiles shared;
    if(!shared_tiles(region, shared))
        return;
    // The numbers of the rows in view, in one read: each read of program memory costs a seek.
    uint8_t numbers[VIEW_SPAN_HEIGHT];
    memcpy_P(numbers, order + shared.row, shared.height);
    uint8_t* entries = shared.entries;
    for(uint8_t i = 0; i < shared.height; ++i) {
        memcpy_P(entries, rows + (uint16_t)(numbers[i] * region.width + shared.column),
                 shared.width);
        entries += VIEW_SPAN_WIDTH;
    }
    show_copied(shared);
}

bool overlay_first_in(TileRegion region, TileRegion part) {
    if(region.origin.area != game.area)
        return false;
    uint8_t const x = later(region.origin.x, view_left()), y = later(region.origin.y, view_top());
    return (uint8_t)(x - part.origin.x) < part.width && (uint8_t)(y - part.origin.y) < part.height;
}

bool overlay_in_view(TileRegion region) {
    uint8_t const x = view_left(), y = view_top();
    return region.origin.area == game.area && region.origin.x < (uint8_t)(x + VIEW_SPAN_WIDTH) &&
           x < (uint8_t)(region.origin.x + region.width) &&
           region.origin.y < (uint8_t)(y + VIEW_SPAN_HEIGHT) &&
           y < (uint8_t)(region.origin.y + region.height);
}
