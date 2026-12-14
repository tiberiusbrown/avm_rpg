#ifndef OVERLAY_H
#define OVERLAY_H

#include "rpg.h"

// The overlay: a transparent layer of 16x16 sprite frames over the terrain and its effects, and
// under the actors. It holds one entry for each tile that the view can show, and every tile pass
// builds it anew, so whatever shows on it follows from the game as it stands. It animates in the
// phases of the tile cycle, a sheet for each phase, as the terrain does.
//
// It is only a picture. Collision, cached terrain, casting, saves and game rules never read it.

// An entry that shows nothing, which the draw call skips.
inline constexpr uint8_t OVERLAY_EMPTY = 0xFF;

// The frames of overlay16.png and its phase layers, in sheet order. The generated sheets assert
// the count, which stays below OVERLAY_EMPTY.
//
// The beam pieces are named for the sides of the cell that the beam touches: two straight runs and
// their crossing, the four corners, a node that ends a beam at a source in the middle of its cell,
// and an impact where a beam comes in and strikes. Nodes, impacts and receptors follow the
// DIRECTION of that side, so a piece is the family's north frame plus the side.
//
// A tee is a beam that splits: it touches three sides of the cell, and it is named for the side
// that it leaves dark, in the same order.
//
// The laser vault's frames cover their cells whole: a turning mirror either way, bare or with the
// beam turning on one of its faces, and the crystal receptor lit by a beam from one side.
//
// The inscription shrine's frames are the markings that its lantern reveals, in the order of
// SHRINE_SEAL for the symbols and counting up for the numbers, and the flame that stands over a
// lit seal.
//
// The crystal cave's frames are the crest of a shockwave as it passes over a tile, bowing away
// from its crystal in eight directions clockwise from north, and the motes that rise from a tile
// that the next wave will cross.
//
// The stone guardian of the south road: standing, half gathered from the fallen rock, and the
// rubble that it falls to.
//
// Ground decorations cover their cells: scorch marks, the quarry track ends, turn, and rut, and
// the two parts of the trail from the old camp (logic/ground_decor.h).
enum OVERLAY_FRAME : uint8_t {
    OVERLAY_BEAM_HORIZONTAL,
    OVERLAY_BEAM_VERTICAL,
    OVERLAY_BEAM_CROSS,
    OVERLAY_BEAM_NORTH_EAST,
    OVERLAY_BEAM_SOUTH_EAST,
    OVERLAY_BEAM_SOUTH_WEST,
    OVERLAY_BEAM_NORTH_WEST,
    OVERLAY_BEAM_NODE_NORTH,
    OVERLAY_BEAM_NODE_EAST,
    OVERLAY_BEAM_NODE_SOUTH,
    OVERLAY_BEAM_NODE_WEST,
    OVERLAY_BEAM_IMPACT_NORTH,
    OVERLAY_BEAM_IMPACT_EAST,
    OVERLAY_BEAM_IMPACT_SOUTH,
    OVERLAY_BEAM_IMPACT_WEST,
    OVERLAY_MIRROR_SLASH,
    OVERLAY_MIRROR_SLASH_NORTH_WEST,
    OVERLAY_MIRROR_SLASH_SOUTH_EAST,
    OVERLAY_MIRROR_BACKSLASH,
    OVERLAY_MIRROR_BACKSLASH_NORTH_EAST,
    OVERLAY_MIRROR_BACKSLASH_SOUTH_WEST,
    OVERLAY_RECEPTOR_NORTH,
    OVERLAY_RECEPTOR_EAST,
    OVERLAY_RECEPTOR_SOUTH,
    OVERLAY_RECEPTOR_WEST,
    OVERLAY_RUNE_PATH,
    OVERLAY_RUNE_PASSAGE,
    OVERLAY_RUNE_DIAMOND,
    OVERLAY_RUNE_CIRCLE,
    OVERLAY_RUNE_TRIANGLE,
    OVERLAY_RUNE_SQUARE,
    OVERLAY_RUNE_ONE,
    OVERLAY_RUNE_TWO,
    OVERLAY_RUNE_THREE,
    OVERLAY_RUNE_FOUR,
    OVERLAY_SEAL_LIT,
    OVERLAY_WAVE_NORTH,
    OVERLAY_WAVE_NORTH_EAST,
    OVERLAY_WAVE_EAST,
    OVERLAY_WAVE_SOUTH_EAST,
    OVERLAY_WAVE_SOUTH,
    OVERLAY_WAVE_SOUTH_WEST,
    OVERLAY_WAVE_WEST,
    OVERLAY_WAVE_NORTH_WEST,
    OVERLAY_WAVE_OMEN,
    OVERLAY_GUARDIAN,
    OVERLAY_GUARDIAN_GATHERING,
    OVERLAY_GUARDIAN_RUBBLE,
    OVERLAY_SCORCH_NORTH_WEST,
    OVERLAY_SCORCH_NORTH_EAST,
    OVERLAY_SCORCH_SOUTH_WEST,
    OVERLAY_SCORCH_SOUTH_EAST,
    OVERLAY_RAIL_END_NORTH,
    OVERLAY_RAIL_END_SOUTH,
    OVERLAY_RAIL_END_EAST,
    OVERLAY_RAIL_END_WEST,
    OVERLAY_RAIL_EAST_NORTH,
    OVERLAY_BEAM_TEE_NORTH,
    OVERLAY_BEAM_TEE_EAST,
    OVERLAY_BEAM_TEE_SOUTH,
    OVERLAY_BEAM_TEE_WEST,
    OVERLAY_CAMP_FOOTPRINTS,
    OVERLAY_CAMP_BOOTPRINTS,
    OVERLAY_WHEEL_RUT,
    OVERLAY_FRAME_COUNT
};

// The entries cover the view from its top-left tile, row by row.
struct TileOverlay {
    // The view's top-left tile, set with the first frame that the layer holds.
    uint8_t left, top;
    // Whether an entry holds a frame. A layer that holds none is not drawn, and every one of its
    // entries is empty, so it costs nothing to rebuild.
    bool used;
    uint8_t frames[VIEW_SPAN_WIDTH * VIEW_SPAN_HEIGHT];
};

static_assert(sizeof(TileOverlay) == 3 + VIEW_SPAN_WIDTH * VIEW_SPAN_HEIGHT, "byte entries");

// Empties the overlay. refresh_tile_cache calls it ahead of every tile pass, so content sets its
// frames from a tile handler, on the camera's view.
void overlay_clear();
// The workspace that holds the overlay was used for something else: the next clear empties every
// entry. World setup and the reclaim after a battle call it.
void overlay_invalidate();
// Shows a frame on a world tile until the next tile pass; the last frame set on a tile wins. A tile
// of another area, or outside the view, is ignored.
void set_overlay(TilePos pos, uint8_t frame);
// The same for a whole rectangle of tiles at once, from a picture in program memory: `frames`
// is the entry of the region's top-left tile, and each row of the region starts `stride` entries
// after the last. Every tile of the region that lies in the view takes its entry, an empty one
// included. This is much cheaper than a call for each tile.
void overlay_copy(TileRegion region, uint8_t const PROGMEM* frames, uint8_t stride);
// The same from a picture held as rows that pictures share, each as wide as the region: the
// region's row `r` is the row that `order[r]` numbers among `rows`.
void overlay_copy_rows(TileRegion region, uint8_t const PROGMEM* order,
                       uint8_t const PROGMEM* rows);
// Whether the first tile of `region` that the view shows lies in `part` of it. A region that spans
// chunks gives a handler to each chunk's part of it, and the one whose part this answers draws the
// whole region: it is then drawn once a frame, whichever chunks are in view.
bool overlay_first_in(TileRegion region, TileRegion part);
// Whether the view shows any tile of `region`. overlay_first_in answers for a region that the view
// misses too, so content whose drawing is costly asks this first.
bool overlay_in_view(TileRegion region);

#endif
