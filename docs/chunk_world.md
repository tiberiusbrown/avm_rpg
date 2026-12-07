# Chunk world — 16x16 conversion

The world uses finite TMX areas with 16x16 terrain and characters. Immutable
map data stores one byte per tile in contiguous rows in PROGMEM, without padding.
Logic chunks cover 8x4 tiles (128x64 pixels) and determine handler dispatch only;
they never become RAM objects. An 11x7 effective tile cache covers the 9x5 view span
plus one margin tile on every side: 77 entries, two byte origins and a tileset byte, 80
bytes total. The margin lets walking NPCs leave view before the cache edge. It replaces the
former 155-byte cache.

The tileset is that of the area whose tiles the cache holds. Every window load sets it, for
exploration and cutscenes alike, and collision, terrain ambient effects, sprites and
ambient sounds read it, which costs a RAM load rather than a lookup of the area.

Area IDs, tile coordinates, chunk coordinates and logical dimensions remain
bytes; actor/camera coordinates remain 16-bit pixels. Maximum logical dimensions
remain 240x248 tiles. The largest chunk grid is 30x62: final chunk index 1859,
final stored byte offset 59519. Chunk indices and map offsets widen to uint16_t.
Outside-map, out-of-window and wrong-area reads use TILE_OUTSIDE=0xFF. Usable
atlas IDs are 0x00..0xFE; the final atlas cell is reserved and has no sprite frame.

`game.dimensions` caches the active logical width/height. Camera, movement, bounds,
cache loading, tile setters and save validation use those dimensions.
The camera frames the 16-pixel character with up to 16 pixels of horizontal look-ahead
or 8 pixels of vertical look-ahead. Four consecutive forward steps establish the direction.
The offset accelerates up to three eighths of a pixel per frame and slows as it approaches its
target. When forward travel on an axis stops, that axis brakes and holds for 36 frames (720 ms)
from the last step, then eases toward center at up to one quarter pixel per frame. Each axis
times its own hold, so a right-angle turn can begin revealing the new direction before the old
axis recenters. The camera rounds to a whole pixel when framing the view, so the displayed
offset changes by at most one pixel per frame. Map bounds limit the view. Dialog keeps the
current offset while framing the uncovered rows. Scene entry, loads, and workspace reclaim
start from center.

The loader fills the cache with the sentinel, then computes the clipped row count, byte count
and starting pointers once. Each row uses one PROGMEM copy with source stride equal to map
width and destination stride equal to CACHE_WIDTH. All consumers read through
`cached_tile()`; there is no offscreen projection or arbitrary PROGMEM tile lookup API.

## Frame order

1. Reset fresh input, teleport state and interaction hint. Expose the previous
   movement's tile-entry information.
2. Enumerate live chunks in row-major order and finish STAGE_GAMEPLAY. Native
   handlers perform nonblocking changes, and obstacles judge the player
   ([environmental defeat](game_logic.md#77-environmental-defeat)). A simulated frame that
   defeated the player runs the tile pass and ends there: the world freezes as it struck.
3. Recompute the camera and reload all 77 cache entries.
4. Empty the [overlay](#overlay), then finish STAGE_TILES over all live chunks, clipping tile
   overrides to the cache and overlay frames to the view.
5. Repair blocked player terrain; complete `STAGE_NPCS` over cached chunks, then
   update each active NPC once. Fresh A freezes ordinary simulation. NPC targeting
   can consume A.
6. Finish STAGE_DIALOG after the complete cache exists. Blocking dialog
   uses local screen loops. Flag changes affect the next tile pass unless a
   handler explicitly refreshes the cache.
7. Move the player one pixel per update, checking every intermediate pixel
   against terrain and NPCs. Advance the look-ahead for the next view from the result of the step.
   Fresh A or a teleport pauses movement/time.
8. Advance the tick and render opaque terrain from the sheet of the current animation phase,
   then the wind gust and the ambient effects that lie on the terrain, then the overlay, then all
   alpha-masked actors in ascending foot Y, from the fixed camera/cache. Lower actors cover higher
   actors, including the player. The next frame follows the updated player.

The collision footprint is 8x8 pixels at sprite offset (4,8), inclusive
bounds (4..11,8..15): centered horizontally and flush with the sprite bottom.
Tile membership and facing interactions use foot center
(8,12). Overlap repair tries N/E/S/W at distances 1..16, then the authored safe
spawn. NPC yielding retains its packed nibble distance (at most 15 pixels),
enough to separate even offset 8x8 contacts; unsafe yields allow temporary passage until
separation. Cache clipping, bounds and camera edges are covered by host and AVM tests.

Actor rendering uses stable insertion sort over at most nine byte slot indices
(eight NPCs and the player). Only visible NPCs enter the list. Equal Y preserves
NPC slot order and puts the player last. Nine local scratch bytes and at most
36 comparisons/shifts avoid heap or persistent RAM and leave NPC simulation order
unchanged. All sprites have equal height, so sorting origin Y also sorts feet Y.

## Overlay

The overlay (`src/overlay.h`) is a transparent layer over the terrain and its ambient effects,
under the actors: one byte for each tile of the 9x5 view, a frame of the overlay sheet or
`OVERLAY_EMPTY` (0xFF), which shows nothing. It lives in the exploration share of the runtime
workspace (`TileOverlay`, 48 bytes), so it adds no static RAM, and it is only a picture:
collision, cached tiles, NPC clearance, saves and rules never read it.

- `refresh_tile_cache` empties it ahead of every tile pass, which every frame, teleport, load and
  return from a battle or a cutscene runs through, so content rebuilds it from the game's state
  each time. A layer that held nothing is already empty and costs one test. World setup and the
  reclaim of the workspace call `overlay_invalidate`, since another user may have overwritten it.
- Tile handlers write it: `set_overlay(pos, frame)` places one frame by world tile, and
  `overlay_copy(region, frames, stride)` copies a rectangle from a picture in program memory in one
  row copy per view row, much cheaper than a call for each tile. Both ignore other areas and clip
  to the view.
- `overlay_copy_rows(region, order, rows)` copies a picture held as rows that pictures share: the
  region's row `r` is row `order[r]` of `rows`. The sunken hall's light chamber keeps each distinct
  row once, which holds its 192 arrangements in 1.7 KB where whole pictures take 24 KB. Drawing
  takes about 2,100 cycles more a frame.
- The crystal cave copies the picture of the wave abroad, or of the motes that foretell one, onto
  the overlay the same way; its picture of each ring also tells which tiles the wave strikes.
- A picture larger than a chunk needs a handler in every chunk that it crosses, because only the
  chunks of the tile window run. `overlay_first_in(region, part)` picks one of them each frame: the
  one whose part holds the region's first tile in view. The laser vault puts one handler on its
  whole region, keeps it for the first tile of each chunk's part with a `requires` clause, and
  copies its whole beam once a frame from whichever chunk leads. `overlay_first_in` answers for a
  region that the view misses too, so a handler whose drawing is costly asks
  `overlay_in_view(region)` first. Single marks, such as the inscription shrine's hidden markings,
  take a tile handler on each of their cells instead.
- `rpg_render_world` draws it with `avm_draw_tilemap_u8_plus_mask_skip` only while it holds a
  frame, using the sheet of the current animation phase (`overlay_phase_sprites`), as terrain does.
  It is placed by the world tiles it was laid over, so a dialog's shorter, shifted view shows the
  same picture. Cutscene scenes do not draw it.

## Compile-time dispatch and singleton state

`src/game.cpp` owns one `Game game`. Helpers access it directly; no Game-reference
context is passed through engine/screen APIs. Generated `Handler<POS, STAGE>`
methods select ordinary `handler_impl` tag overloads with empty fallbacks.
Rectangles expand into independently owned tile calls. Full LTO verifies one
Game, no retained Game-reference helper arguments and no stored TilePos constants.

Python exports each area's map sites as `MapHandlers<area>` in `map_handler_catalog.h` and
compile-time area dimensions in `world_assets.h`. `src/chunk_dispatch.cpp` combines these with
the automatically enumerated NPC policies, filtered by area. At compile time, each area's active
sites are grouped by chunk once per stage. Occupancy comes from those groups. Empty chunks
contribute null pointers, and occupied chunks instantiate calls for their sites in the original
order. Each stage has one dense immutable ROM function-pointer table for the
chunks of every area, an area's chunks following those of the areas before it. A record per area
gives its first chunk, grid and chunk lists, so selecting an area costs the same however many
there are. Lookup validates the area and byte coordinates and uses a 16-bit flattened index.
The link proves stack use through these tables however large they grow, since AVM's stack analysis
takes a constant function table as a whole.
Generated fallback handlers return a marker, while authored overloads return void. Dependent
call traits omit no-op stages without a separately authored stage mask. Authored ordering and
teleport short-circuiting are preserved. Tile and NPC stages always finish destination work.

Named rectangles additionally export query-only TileRegion metadata. `set_tile`
validates logical area/bounds and clips against the resident cache. `set_tiles` writes a small
rectangle's chosen cells in one pass with one note of the edit, far cheaper than a call for each
cell. A scrolling
viewport touches at most nine chunks. Gameplay derives its window from the current
player camera. Tile, NPC, and dialog stages use the loaded cache origin. Teleports stop outgoing gameplay/dialog,
clear the NPC pool and rebuild destination tiles and the full NPC stage; destination gameplay begins
on the next update. A load keeps the saved pool and uses the same cache-based terrain repair.

The window's chunks do not change from frame to frame, so each stage does not walk them. The
`ChunkPlan` in the runtime workspace lists, per stage and in chunk order, the window's chunks that
have a handler. It is keyed by area and cache origin, and `plan_window` rebuilds it when the key
changes: one read of the area's record, one of the block's four occupancy masks (compile-time, per
chunk, covering that chunk and the eight after it) and one of the matching ordered list per occupied
stage. A window reaches a third chunk column from its sixth tile of a chunk and a third row from its
third, which selects the masks that apply. A stage then calls `functions[first + offset]` for each
listed chunk, where `first` is the window's first chunk in the tables, so the order and teleport
short-circuiting hold. The lists depend only on an area's width in chunks, so areas of one width
share them, and an area without handlers has none. They hold at most `CHUNK_PLAN_CAPACITY` (6)
chunks per stage, checked at compile time against every window of every area. Native builds still
record the requested window's chunks, empty ones included, for tests.

**Six is the limit, and it stays six.** It is a limit that maps are authored around, not an engine
setting: never raise it to make a map fit. `src/chunk_limit.h` pins the value, and the build fails
for any map with more than six chunks with handlers for one stage in a block of three by three
chunks, naming the area, stage, block, and count. The `chunk_limit_validation` test checks that
both a seventh chunk and a larger limit are rejected. See
[map performance](../assets/maps/AUTHORING.md#performance).

## Encounter and save boundary

Enemy catalog sites join essential NPC policy sites in the compile-time NPC stage. Active
actors and the player's movement can report hostile contact. Exploration handles the lowest
contacting identity after the full world update returns. The battle screen gives back the
result while the display is black. Victory records defeat and retires the actor before
the world cache is rebuilt and faded in. Defeat ends exploration and returns through the
outer loop to the title.

The save stores the live pointer-free `Game` in `.saved`. It includes defeated-enemy
flags, a 16-bit countdown and the NPC pool. Older records are rejected. The tile window
and camera are not saved: they live in the runtime workspace (`src/runtime_workspace.h`) and
are rebuilt from the world and flags. Loads validate version, stats, party, flags, bounds and
the pool before placing the player. The saved actors resume where they stood. Ticks and
candidate scratch start again, and blocked player positions use cache-based overlap repair.
