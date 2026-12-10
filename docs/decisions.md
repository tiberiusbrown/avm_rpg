# Technical decisions

This log records decisions in their original development context. See
[game logic](game_logic.md) for current gameplay and save contracts.

## M1.5 world architecture

Current world behavior is specified in [chunk_world.md](chunk_world.md) and
authoring/build behavior in [tiled_pipeline.md](tiled_pipeline.md). Tiled is the
map authority; generated map catalogs and C++20 policy sites associate each footprint with all
intersecting chunks. Moving an anchor moves its constants and dispatch without
handwritten ownership changes. No custom interpreter or runtime registry exists.

The sole resident tile cache is 11x7 bytes (the 9x5 view span plus a margin tile on every
side) with byte origins, fully reloaded every
simulation frame. Map tiles remain row-major in PROGMEM; 8x4 chunks determine
handler dispatch, independently of tile storage. Byte tile/chunk/map dimensions enforce
the 240x248 limit, while pixels and flattened indices use uint16_t. Logical
bounds clip map reads and camera edges. Active area dimensions are cached in
Game's existing two-byte MapDimensions on entry or
cross-area teleport. Runtime camera, chunk, cache, setter and membership bounds
use those RAM values; save validation still checks the candidate area before
committing. The cache adds no RAM or save fields. Every live chunk completes its
`STAGE_GAMEPLAY` gameplay stage before cache reload and the `STAGE_TILES` terrain
stage. Then `STAGE_NPCS` completes chunk-local discovery and active simulation before
`STAGE_DIALOG` runs blocking interactions. The exporter generates Tag<POS, STAGE>, stage aliases,
generic empty handler functions, dependent dispatch helpers and a forwarding
Handler<POS, STAGE> interface. Ordinary overloads in handler_impl supply behavior
for a stage, position or exact pair; unimplemented combinations remain no-ops.
Tile setters and input/teleport helpers access globals directly.
TileContext, ChunkContext and WorldState have been removed. The tile stage reads
the gameplay flags/time and produces consistent terrain during the same update.
Dialog terrain changes take effect on the next tile pass unless explicitly
refreshed with refresh_tile_cache().

Tile reads are cache-only; misses return the solid outside sentinel. Rectangles
expand into independent tile specializations, with no runtime region ownership
or dedup table. The three map stages derive from one generated ordered handler catalog; a fourth NPC
stage derives from location policies. Overlapping
handlers execute in that order; persistent guards protect shared rewards.
Global `teleported` ends outgoing gameplay; destination tiles still all run.

M1.6 essential NPC ownership and implementation are documented in [essential_npcs.md](essential_npcs.md). Ordinary chunk
handlers retain the lantern choice, gate/bridge controls and paired teleports.
Map objects carry optional names and native handler references, with no types.
All coordinates are TilePos values. C++20 structural non-type template parameters
bind each tile by value; named rectangles also retain optional contains-query metadata.
Equal area/X/Y values share a specialization, and inline or local constexpr
TilePos arguments do not require an exported object's identity or linkage.
Unnamed handlers use private constexpr positions with no public location names. Walking-entry, facing-A and
teleport helpers replace exported portal routing and interaction registries. Point markers
are centered; tile regions include all tiles partially overlapped by a rectangle.
Generated area IDs use AREA_. Chunk origins trust validated exporter output.

Indexed quest flags use a bitset sized by FLAG_COUNT, with getter/setter/clearer/
toggler methods; player region checks share Game::player_is_in_region. Save
version 11 saves quest flags in the live `Game` layout. Older versions are rejected;
active NPC actors, terrain cache and timers are reconstructed on load.
See current [measurements](m1_6_measurements.md) for resource proofs and margins.

Gameplay uses one unconditional `Game game`, defined in game.cpp and declared in
rpg.h, in native and AVM builds. Engine, screen, render and save functions access
it directly. Tests reset the singleton and use host-only snapshots for
deterministic comparisons. Frame events are transient globals outside Game.
Single-tile projection queries and direct PROGMEM tile lookup APIs remain absent.
Saves validate structure/bounds, then load the cache and repair blocked positions.
See [four-stage dispatch](chunk_world.md#frame-order).
Full LTO checks the singleton and rejects surviving Game-reference helpers or
stored map position objects. The save schema is independent of this API change.

## Historical M0/M1 decisions

The following records describe the preserved starting point. M1.5 supersedes
their direct-map rendering, actor simulation, save schema, explicit Game arguments
and no-cache decisions.

## Shared deterministic C++17 rules

`Game` owns durable character/world fields and fixed-capacity transient actors.
`game_update(Game&, held_buttons)` advances exploration rules without drawing,
waiting or performing IO. Screen functions call save/load directly. The same `game.cpp`, `world.cpp`,
`dialog.cpp`, `save.cpp` are linked into native tests and the guest. Areas and NPCs
have explicit stable IDs. Immutable ROM definitions are read directly, so map
size affects program space rather than guest RAM. Only the active area's NPCs
are simulated. Player/actor facing, walking and coordinates are independent.

Pass state by `Game&` / `const Game&` to keep native tests independent. The AVM
guest has one global `Game`, so full LTO specializes the rules to it. Guest links
inspect optimized LLVM IR and fail if a game-reference argument survives. In the
linked guest, source/debug names still describe C++ reference signatures while
the actual calls omit the game reference. Exact retained signatures are recorded
in `build/artifacts/*.elf.lto.json`. The save format is independent of struct layout.

Use `PROGMEM` for assets and `F()` for flash strings. Native builds define these
macros in `rpg.h`. Structs use CamelCase, enum types/values and constants use
ALL_CAPS, and functions/variables use snake_case. `.clang-format` encodes the
four-space formatting rules in `AGENTS.md`.

## Pixel exploration and pacing

Positions are unsigned 16-bit pixels; player speed is 1 px per 20 ms frame
(50 px/s), NPC speed 1 px per walking step. Movement tests every intermediate
pixel, including all terrain tiles touched by a 6×5-foot collision box at
sprite offset (1,3). It cannot tunnel even if a future action requests a large
step. Opposing directions cancel per axis; if both remaining axes are held,
vertical takes precedence. There is no diagonal speed boost. Facing changes
when blocked; walking animation occurs only on successful displacement.

Use SDK `avm_set_frame_rate(50)` and `avm_next_frame`, rather than an additional
timer. Motion is independent of workload while frames meet the 20 ms deadline.
There is no catch-up after an overloaded frame; blocking safe-point operations
may stall simulation. The 20 FPS M1 workload, including 12 NPCs, met its deadline.
The 50 FPS device QA requires every exploration frame under the 320,000-cycle
budget, so additional timing infrastructure is unwarranted.

## Camera, content and actors

The outdoor is 256×160 px; the interior is 128×80. Camera follows at approximately
(60,28), clamps to world edges, and renders partial tiles with signed coordinates
and AVM sprite clipping. Background assets are 8×8 program sprites. Empty paths
and interior floors are skipped on the cleared buffer. NPCs draw a small overhead
bar to distinguish them from the player. Simple actor animation uses two leg
phases per facing. No caching/compression/dirty rectangles were needed to pass
50 FPS; decorative detail can be added only with new measurements.

Active capacity is 12 actors, eight guest bytes each. Normal gameplay uses three
outdoor walkers and one stationary interior caretaker. The stress build activates
12 outdoor walkers. Walkers choose facing/wait/walk on 48..63-frame timers, then
advance pixel by pixel until blocked or out of their authored rectangle. They
never occupy the required doorway or its approach. Collision includes player
and other NPCs; blocked walkers wait then reconsider. No pathfinding, recursion,
off-area schedules or persistent ambient positions are necessary. Area entry
reconstructs from definitions and relocates spawns if they overlap the player.
Rowan's roaming rectangle includes a two-tile stone post; tests verify stopping
at the post and walking around its side.

Paired portals trigger on the player's foot-center tile. The destination is a
passable position outside the return portal. A latch must first observe a
non-portal position before another transition, including after a load. Stats,
flags and RNG survive transitions; NPC scratch does not.

## UI and saves

`title_screen`, `explore`, `menu_screen`, and `status_screen` own their input,
rendering, and display loops. Exploration calls the menu, which calls status;
returning resumes the caller. Selections, animation position and feedback are local variables.
Startup opens a silent pre-title with the Venlor logo and developer credit centered as a group. B toggles
the same audio setting as the Audio panel. A moves the logo to its title position with
smoothstep while the credit and audio hint fade away. The title scene then fades in under
the logo. The title song starts after the transition if audio is enabled.
The title has no menu: it animates a scene (`src/title.h`, stateless rules of a local frame
counter) under the name Venlor until A or B. The title fades to black, then the game loads the
save if `save_exists` is set or starts a new game. Exploration fades in after the destination
cache is ready, and the area's song takes over through a music fade.
The pause panel eases halfway in from the left each frame while the world fades to 50% black;
closing reverses both effects. Up/down selects Resume, Save, Party, Journal, Map, Audio or Load. Map is
visible only in the overworld; Load uses the global `save_exists` flag. Party calls status;
Journal and Map are placeholders. A selects and B resumes. Load eases the panel
out while fading fully to black, then returns to exploration to restore and refresh the
saved world while hidden, keeping that work off the menu's stack. The restored world fades
completely back in before simulation resumes.
Audio returns from the pause loop after its panel eases off the left edge, then enters
its own loop with an 88-pixel panel easing in from the right. Both use the battle cursor's
half-distance easing, with a steady half-faded world during handoff. Enable sits above the Music
and SFX rows. A toggles it, stopping playback or restarting the requested song. Up and down select
rows. Left and right adjust the selected slider and repeat while held. The graphical sliders span
levels 0–15, mapping to native attenuation 0–255. Both default to 15 (100%), with the native master
gain at its default of 128. B closes Audio directly to gameplay, easing the world back to full
brightness. The toggle and slider levels live in `Game::options` and are saved with progress. Startup applies valid
saved values or defaults; a new game and later loads preserve the current values. Finishing
an outstanding song fade before a music-volume edit prevents its saved gain undoing the edit.

Exploration and battle share `menu_screen`, item filtering and the panel renderer. Battle
passes its existing local `BattleScreen` for the frozen background; there is no global battle
state or separate menu loop. On player turns, B cancels a selected unit or opens the menu
when nothing is selected. Battle items are Resume, Audio, Pass, Load when a save exists,
and New Game. Pass and New Game open centered black/white/black confirmation
panels over the paused menu. A requires a fresh press after a 12-frame (240 ms) guard;
early presses are consumed, holding A never accepts, and B cancels immediately. The existing
menu loop holds the local confirmation countdown, without nesting another screen loop.
Load and confirmed New Game fade through black and return control to the shared game startup
path. Load restores the save, and New Game opens the cutscene while keeping the save available.
Confirmed Pass consumes one activation and damages
every living teammate by 1, regardless of whether it is voluntary or forced. Paused-board rendering omits
selection-target enumeration to keep the deeper menu path within the guest stack budget.
The encounter runs its victory hooks only after an acknowledged victory.
Every AI search ply also lists a voluntary Pass for its acting side. The unused packed
self-target value represents Pass without changing unit-action enumeration or destination
markers. The shared action stack grows from 80 to 82 bytes so two plies of four rogues per
side still fit, including each side's pass. A completed Pass result is accepted by the enemy
controller; it is distinct from an incomplete search by the returned depth.

`Game` contains no mode, pending command, or input/UI bookkeeping.
`input_wait_press` requires release before a fresh press; `input_wait_frame`
uses the SDK frame limiter. Exploration uses `input_pressed` for actions and
`input_held` for movement. Returning from a screen synchronizes button edges.

`dialog_show(game, F("..."))` and `dialog_ask(game, F("..."))` are blocking
calls usable from game logic. They render a fixed lower
overlay over the frozen world, wrap and paginate flash text using the runtime
font, and return to their caller. Text types out letter by letter with a blip per
letter. A during typing finishes the current page; A at a prompt advances or
confirms, but is ignored for half a second after the prompt appears. B dismisses
or declines at a prompt. Each prompt requires a fresh press. Five-byte text scratch lives in shallow
helpers that return before input waits; no page buffer or glyph table is stored.
Facing plus proximity identifies an NPC on an A edge; `npc_talk` records the request
and `npc_dialog` shows that NPC's line in the Dialog phase. Iona's ordinary function
calls show an introduction, ask a question, and apply its result; accepting sets
the lantern flag and grants five gold once. An NPC's portrait is a 32x32 tab above the
dialog panel, not inside it, so the text keeps its full 124-pixel width: beside a portrait
the column would hold about 30% fewer characters per page, and dialog is expected to grow
longer and span several pages. The panel is 31 pixels tall with four text lines; the prompt
shares the last line, as an indicator at its right end, instead of taking a line of its own. Menu B opens/closes;
A activates the selected pause item. Startup loads and validates the physical record to set
`save_exists`, then prepares new-game defaults without clearing that flag. Save writes once
and sets the flag immediately, without reading the record back. Menu visibility uses the
flag without further storage access.

Save version 7 places the entire pointer-free `Game` object in `.saved`; the live state is
the save storage, so no duplicate static buffer or serialization step is required. A layout
version is part of `Game`; changes to its byte layout require a version bump. There is no
checksum. Load checks the version, stats, flags, bounds and quest flags before entering
the world, then reconstructs transient NPC/cache state and repairs blocked player positions.
A rejected load clears the flag and prepares a new game. Existing version-1–6 records are
incompatible. The global flag is ordinary `.data` and is never persisted.

## Future strategic combat boundary (M3)

Add an encounter-entry function that receives a stable encounter ID and captures
the exploration area, pixel return position and facing. Call a tactical screen
that owns its input/display loop and returns when finished; exploration stays
paused in its caller. Battle rules operate on a separate
small structure with grid-cell unit coordinates, turn state and explicit input
actions; they share character statistics, flags, RNG and stable entity IDs with
the durable world. Returning applies native outcomes and restores exploration.
Do not convert overworld actors into board cells or add tile-stepped exploration.

The platform adapter can reuse button abstraction, sprites, text and rectangle
services. Shared pure rules remain host-testable. Save-format changes must decide
whether saving is restricted to exploration safe points or serializes a bounded
battle state. Turn order, AP, range, damage and initiative are deliberately open.
Likely costs are unit occupancy, range/line-of-sight scratch, combat UI, extra
stack depth and audio interrupts. A lifetime-scoped union can eventually share NPC
scratch with battle scratch once their lifetimes are tested. Use the current
link-time static and stack reports when planning additions; measure each battle
path and avoid deep action/AI dispatch chains.

## Font preference

Use the SDK's BR5D variable-width font for game UI and the M0 proof. Its compact
glyph advances allow more text within the 128-pixel display; descenders and a
seven-pixel line height preserve readability. Dialog measures chunks with the
runtime text renderer and reads its line height from the SDK font. There is no
copied font-metrics fixture or native test for authored dialog fit.

## M1.6 essential character decisions

Stable IDs select PROGMEM definitions; quest flags derive canonical named placement
even when destination chunks are offscreen. Native generated chunk handlers only
request admission. Eight 18-byte live records preserve physical state across
repeated frames and chunk crossings. Visible incumbents are retained; requests
prioritize definition priority then ID, with explicit saturating overflow evidence.

Use authored tile-coordinate polyline routes with exporter-assigned named IDs and two-axis steering with bounded stuck
time. Finish dispatched courier travel logically when it leaves view; defer visible
inter-area guard relocation until offscreen. Retain transient live pixels only in RAM.
Four appended quest flags (relocation, arrival, absence and dispatch) fit the
existing save byte/version/24-byte record. Saving a dispatched journey completes
it logically at the destination on reconstruction.

Preserve terrain authority and the 17x9 cache. After sixteen push frames, check two
short player walkaround lanes. If either is clear, the NPC holds its position and
ordinary collision. Otherwise plan a side step and animate one pixel per update;
if no step is safe or it becomes blocked, allow only that player/NPC relationship
to overlap until separation. This guarantees progress without immediate jumping.
Story barriers use terrain/quest logic. Character definitions, placement, initial
behavior, dialog and lifecycle handlers belong in `src/logic/npcs`. A single
native roster produces direct identity dispatch without callbacks stored in RAM.
The engine reports typed movement events and retirement reasons; it retains
generic movement, targeting and input consumption. Restore hooks resolve durable
quest state after pool reconstruction, including saves with no live actor.
No enemy, ambient spawning, general pathfinding or scripting systems are introduced.
Current measurements and exact commands are in
[m1_6_measurements.md](m1_6_measurements.md).

## 16x16 content reset (2026-10-18)

This decision supersedes the M1.5/M1.6 map/cache/art/content examples above.
Adopt supplied tiles16.png and actors16.png at native resolution. Use 8x4 tile
chunks, a 9x5 scrolling cache, 12x10 actor foot boxes and 16-pixel tile coordinates.
Reserve atlas cell 255 for TILE_OUTSIDE; retain black cells and row-major IDs.
Actor masks come from per-frame alpha, including opaque black silhouette pixels.
Use character rows and the 1,2,1,3 directional gait for both player and NPCs.

Replace all demonstration maps/quests with Nocturne Grove, its sign (0x41) and two
simple villagers. Keep generic staged handlers, NPC movement/routes, flags and
saves. SAVE_VERSION=4 deliberately rejects prior worlds instead of attempting to
reinterpret their pixels/flags. No schema migration is promised for this content
reset. The cache alone saves 108 RAM bytes; current link/emulator evidence is in
tiles16_measurements.md. Performance comparisons also reflect the smaller content
and different NPC workload, so they do not isolate the effect of tile size.

## Smaller foot boxes and actor depth (2026-10-18)

Use an 8x8 collision footprint at (4,8) within every 16x16 character sprite.
Derive bounds and center from its dimensions; player and NPC terrain/collision,
cache clipping and detour checks share the same constants. Keep the full 15-pixel
packed yield range because an offset eight-pixel contact can need that much space.
Aligned actors may now walk around each other within a single 16-pixel floor lane.

Draw player and visible NPCs in ascending Y through stable insertion sort of at
most nine byte slot indices. Equal-depth ties keep NPC slot order, then player.
This is bounded to 36 comparisons/shifts and nine scratch bytes without moving
the simulation pool or adding persistent state. Equal sprite heights make origin
Y equivalent to foot Y. Saves retain version 4 and the existing Game layout.

## Cache margin for NPC exits

The effective cache is 11x7 tiles: the 9x5 view span plus one margin tile on every side.
Its origin trails the clamped camera by one tile, and its far edge may extend past the map,
where the sentinel tile remains. A walking NPC simulates only inside the cache, so the
former 9x5 cache stalled NPCs at its edge while the player stood still. With the margin, an
NPC reaches the view edge first and leaves view by itself. The renderer reads the view from
inside the cache, and the host chunk trace holds nine chunks per window.

Measured in the device QA (30 FPS, 533k cycles per frame): `idle_grove` averages 236k cycles
before and 247k after, reloads grow from about 9.9k to 12.2k cycles, and RAM grows by 32 bytes.
Pixel and dense scrolling change by about one percent. The NPC QA shuttle now passes with the
player standing still. Current evidence is regenerated by `tools/collect_evidence.py`.

## NPC continuity and reusable actors

Activation after scene entry requires a cached, collision-free site outside the guarded view.
Actors retire only when uncached and safely offscreen, preserving visible continuity while
allowing more persistent identities than live slots. Full records compact without losing
other actors' movement state. Scripted targets and routes pin their actors until completion.
Travel completes logically off cache and releases the slot; subsequent destination casting
still obeys visibility and collision rules. No per-identity physical coordinate is retained.

The random-play property tests allow retirement but reject visible disappearance, appearance
and jumps. Terrain edits still use one-pixel escape steps. The declarative policy and
four-stage dispatch decision below describes the current ownership model.

## NPC detours around obstacles (2026-11-09)

A blocked NPC used to stand still until its target failed, or wait on the spot for a route
segment to retry. The sample villager stopped at a tree clump on its way to the east corner and
never arrived.

Choice. A blocked steering NPC waits 12 frames, then sidesteps around the obstacle, toward its
target across the way ahead when that side is clear, and rejoins the way ahead as soon as it is
clear again. A wanderer does the same on its heading, toward home. Every sidestep is one pixel,
so the continuity guarantees in `essential_npcs.md` still hold. The leash and the terrain cache are
limits, not obstacles: an NPC waits at them instead of detouring, so the cache edge does not make
NPCs jitter out of sight.

Alternatives considered:
- Route planning on a grid around the NPC. Rejected for now: the search needs stack and RAM the
  AVM budget does not have to spare, and the leash and cache already bound the problem.
- Wall-following without a side choice. Rejected: it cannot pick the side that leads toward the
  target, so it wanders.

Budget. The detour state packs into the record's former reserved byte, so `Npc` stays 18 bytes
and `NpcPool` stays 156. A sidestep is at most 15 pixels, and a leg allows three detours. That
bounds the loop of a target inside an obstacle, which fails after its third detour.

Verification. `tests/test_npc_detour.cpp` (1,815 checks): a villager goes around a tree after a
12-frame pause, a target inside a tree fails within its budget, a boxed-in NPC holds its place and
fails, and a wanderer goes under a tree within its leash. The continuity property test still
passes (5,447 moves in 16,120 frames). The AVM probes pass, and the NPC probe's stack bound is
243 bytes against 256.

## Animated rendering optimization (2026-11-13)

Select the terrain tileset and animation phase before entering the tile loop. Template
specializations make each phase's bounds and frame offset constants, and phase zero omits the
animation test. The ambient pass computes its camera/cache view and flash class-table pointer
once, then shares them with its slots. Birds outside the horizontal view return before their
second hash. Animation formulas, drawing order, assets and gameplay stay unchanged.

Compile-time lookup tables add 896 flash bytes for visible gust runs and 128 bytes for
transposed collision quadrants. Each gust plan is copied as one small block before drawing;
the collision probe reads runs of pixels from a row or column instead of testing each pixel.
Slot-index specialization folds constant seed arithmetic. Keeping generated chunk handlers
out of line avoids cold handler locals on empty chunk visits, and complete cache windows skip
the sentinel clear before copying every cell. Seed-table and chunk-dispatch LUT trials
increased cycles, so only the small gust and collision tables remain.

Measured on the normal and FXC packages with identical initial state and five consecutive
256-frame input sequences. The last sequence crosses the 16-bit animation tick wrap. Values
are average emulated cycles per frame, including audio interrupt costs:

| Workload | Frame before | Frame after | Render/display before | Render/display after |
|---|---:|---:|---:|---:|
| Idle | 338,264 | 296,360 | 233,555 | 195,170 |
| Scroll down | 336,047 | 293,724 | 222,560 | 184,954 |
| Scroll right | 337,919 | 271,968 | 215,768 | 176,385 |
| Scroll up | 319,366 | 279,821 | 220,529 | 183,970 |
| Idle across tick wrap | 304,274 | 264,135 | 222,116 | 184,290 |

Across these equally sized workloads, total frame work falls 14.1% and render/display work
falls 17.0%. The LUT/specialization follow-up cuts total work another 5.5% relative to the
initial optimization pass. Frames above 320,000 cycles fall from 777 to 48 out of 1,280.
The worst observed frame falls from 402,358 to 368,356 cycles (25.15 to 23.02 ms); the strict 20 ms full-device
budget still fails. Profiling measurements retain these misses instead of relaxing that test.
The shipping ELF uses the same 477 static RAM bytes and has a complete 243-byte maximum stack
bound against 256 bytes. Text grows by 3,210 bytes and read-only data by 1,024 bytes.

Verification compares all ordered drawing commands for 1,665,024 synthetic frames, covering
both tilesets, every tile ID and camera pixel alignment, chunk boundaries, all tick values at
eight locations, ambient effects and actor layering. All 857,148,438 command bytes match.
Full-device hashes of the Game and OLED RAM frame sequences also match in both packages.
Source profiles, ELF/resource snapshots, comparison harnesses and frame measurements
are retained under ignored `build/animation-optimization/`.

QA waits for completed frame markers and the following serial update, rather than polling a
16-bit serial that the guest writes one byte at a time. At a carry, serial polling could count
the same frame twice; returning before the update could also expose the previous serial.
The SDK pause check samples frozen ticks after the pause input has been consumed, allowing
an in-flight exploration frame to finish first. The world and NPC guest probes pass (18,538
and 4,264 checks), as do all 17 native/content tests. The native world checks include random
collision masks, map edges, quadrant boundaries and coordinate wrapping. Full-device QA passes
the Audio, pause and initial battle UI checks before stopping at the strict exploration frame budget.

## Environment animation design (2026-11-14)

Goal: atmospheric animation wherever the player goes, with no static RAM and a bounded
per-frame cost. `src/ambient.h` holds every rule as a constant expression of the game tick and a
world position, so nothing is stored or saved and a frozen tick shows a frozen scene.

- **Tile phases use one sheet per phase.** The first version kept the phase frames of a span of
  tiles in the tileset's sheet and tested every drawn tile against that span (specialized per
  tileset and phase in the pass above). The test still cost about 13,000 cycles a frame. Each
  phase now has a whole sheet and the tile loop is the pre-animation loop: 66,600 cycles
  against 65,500 measured before animation. The price is read-only data: three 8,162-byte
  sheets per tileset, 48,972 bytes for the two tilesets in use. A phase with no art shares an
  earlier sheet.
- **One ambient slot per chunk, found by a short loop.** Three slots per chunk with two hash
  rounds each cost about 54,000 cycles a frame. Each chunk in view now has one slot whose pick
  is one add, one shift, one multiply and a fold, with the seed stepped from chunk to chunk.
  Only a slot whose tile is in view calls the out-of-line function that reads the tile's class
  and computes the effect.
- **One bird lane per frame.** Lanes are bands at the top of every 128 pixels of world height,
  so a 64-pixel view shows at most one, and the test for a bird in view is one multiply and a
  few adds before any hash.
- **Gusts are one tile wide and slow.** A line redraws at most five tiles in a frame. The
  renderer rejects a frame with no gust in view from the camera's tile alone, before the call.
- **Organic motion.** Fliers follow two slow waves with per-instance speeds and phases under an
  envelope that pins both ends of the flight to the tile, plus a small quick orbit (the flutter
  of a butterfly, the spiral of a moth, the shiver of a bee). The waves are parabolic arcs, not
  triangles, so turns ease. Birds flap and climb, then glide and sink, and followers repeat
  the leader's rise and fall a little later. A bird that visits a perch arrives as a distant
  speck on a swooping path, so nothing pops into view.
- **Stack.** The render passes are separate out-of-line functions so that only one pass's
  locals are live, and the status screen draws only terrain and actors under its panel. The
  bound is 243 bytes, unchanged by this round.

Measured with full-device QA on the QA guest (average and worst cycles per frame, budget
320,000; "before" is the build without animation):

| Workload | Frame before | Frame now | Render and display before | Render and display now |
|---|---:|---:|---:|---:|
| Idle grove | 207,701 / 236,442 | 246,312 / 278,634 | 105,047 | 147,554 |
| Pixel scroll | 211,580 / 227,802 | 254,830 / 281,052 | 105,294 | 151,988 |
| Dense collision | 210,534 / 221,368 | 250,616 / 263,116 | 101,421 | 145,449 |

Full-device QA passes in the normal and FX-C packages. The remaining cost is mostly drawn
sprites, not selection: a 16x16 plus-mask sprite costs 5,000 to 8,000 cycles, the same as an
actor, and the measured scenes show one or two ambient sprites and often a flock of two or
three birds. The idle ambient loop is about 7,000 cycles and the idle gust and bird tests
under 2,000. The clearest remaining saving is an 8x8 sheet for the small creatures.

Resources of the shipping guest against the build without animation: static RAM 477 bytes
(unchanged), stack bound 243 (was 240), code 37,857 bytes (was 34,764), read-only data 178,827
bytes (was 123,901).

## Further animation optimization (2026-11-14)

This pass starts from `ccfb2ad` with the new phase sheets, wandering flights and bird
flocks already present. It preserves the animation rules, drawing commands, gameplay,
capacities and static RAM. Builds use RelWithDebInfo and full LTO.

The source profiles and guest disassemblies led to these changes:

- Pass the three chunk-coordinate bytes separately inside chunk dispatch. Keep the
  `ChunkCoord` overload as an inline interface. This removes aggregate packing, unpacking,
  saved registers and the dispatcher epilogue; handler calls become tail jumps. Stored
  coordinates and code pointers retain their existing representations.
- Filter NPC interaction geometry before fetching the NPC definition from flash. Compute
  facing axes once per interaction pass, preserving range boundaries and nearest/tie rules.
- Clamp the camera once when reloading the game cache. Retain clamping for the public
  arbitrary-window helper. Unroll the common complete-window copy; partial map windows
  retain their sentinel fill and bounded copy.
- Keep partial-mask collision work outside the common empty/full-tile path. A constexpr
  23 by 23 table stores the triangles intersected by every prefix, suffix and full foot
  span. Direct tile-relative offsets select a 16-bit entry without clipping or a row scan.
  The table occupies 1,058 flash bytes. Leading-edge collision probes retain their existing
  row/column tables and behavior.
- Precompute the 256 bird poses as packed vertical offset/frame words, using 512 flash
  bytes. This removes pose arithmetic and lowers the bird pass's local stack use.

A general sine LUT, scaled leaf-wave LUT, manually shifted signed flight divisions,
outlined packed shader returns, packed ambient positions, broader generated handler
shortcuts and redundant-gust calculations were also measured. They increased cost,
regressed some workloads or saved too little to justify the change. In particular, the
first collision LUT formulation increased hot-function spills. The retained formulation
indexes the table directly inside the cold helper and improves both ordinary movement
and repeated shaped collisions.

Timing uses completed QA frame markers and a host instruction-boundary observer, with
no additional guest markers or RAM. Every frame's component cycle counts must sum exactly
to its measured frame work. Native drawing, display transfer and audio interrupt costs are
included; waiting for the next 50 Hz frame boundary is excluded. An independent eight-second
shipping-guest replay profile (after one second of warmup) identifies source hotspots.
Before/after shipping disassemblies and targeted function disassemblies are retained.

Each workload below has 1,024 frames, covering a complete gust period. The first eight are
representative workloads weighted equally in the headline average. Scrolling sequences run
consecutively; the tick-wrap sequence starts at tick 65,400. The field and interior sequences
reset to the same archived initial state and generated map markers. The last row is a
separate forced stress test: reset the player beside an authored shaped tree before every
frame and hold east. This repeatedly exercises collision resolution rather than allowing
the player to walk away. Results are emulated milliseconds at 16 MHz:

| Workload | Mean before | Mean after | Worst before | Worst after |
|---|---:|---:|---:|---:|
| Idle grove | 15.120 | 14.383 | 17.765 | 16.963 |
| Scroll down | 15.674 | 14.616 | 18.750 | 17.863 |
| Scroll right | 14.519 | 13.634 | 16.130 | 15.277 |
| Scroll up | 14.047 | 13.239 | 15.999 | 15.110 |
| Tick wrap | 12.555 | 11.948 | 14.608 | 13.994 |
| Remote field | 13.381 | 12.615 | 15.119 | 14.381 |
| Interior idle | 11.610 | 11.197 | 12.510 | 12.088 |
| Interior scroll | 13.384 | 12.740 | 14.018 | 13.370 |
| Forced shaped collision | 21.085 | 19.349 | 23.233 | 21.550 |

Average frame work over the eight representative workloads falls from **13.7864 to
13.0466 ms (5.37%)**, saving 0.7398 ms. Their worst observed frame falls from 18.750 to
17.863 ms, and both versions have zero frames over 20 ms in these workloads. The
start-to-start period remains 19.9999 ms: the game still runs at its 50 Hz cap.
The forced collision workload improves 8.23%; frames above 20 ms fall from **987 to 165
out of 1,024**, so that stress workload still has budget misses. Normal and FXC packages
were measured independently and produce the same rounded timings and miss counts.

Average frame-time breakdown for the eight representative workloads, in milliseconds:

| Component | Before | After |
|---|---:|---:|
| Other update work | 0.3739 | 0.3741 |
| Tile cache reload | 0.7484 | 0.6090 |
| Chunk handler stages | 2.4562 | 2.0138 |
| Movement, collision and NPCs | 2.1389 | 1.9836 |
| Terrain drawing | 4.0957 | 4.0993 |
| Gusts | 0.1395 | 0.1397 |
| Ambient tile effects | 1.4151 | 1.4171 |
| Actors | 0.5832 | 0.5832 |
| Birds | 0.1947 | 0.1877 |
| Other rendering | 0.2081 | 0.2088 |
| OLED display | 1.4328 | 1.4303 |
| **Total** | **13.7864** | **13.0466** |

Remaining cost is concentrated in the native sprite drawing and display services.
The shipping profile's terrain pass remains approximately 65,000 cycles per frame.
Gameplay chunk dispatch falls from approximately 12,200 to 7,300 cycles per frame,
cache refresh from 14,700 to 11,900, and the common player terrain check from 8,800 to
6,900. These profile figures use the replay's workload mix; the table above uses the
fixed frame workloads instead.

Shipping resources: static RAM **477 to 477 bytes**, complete maximum stack bound **243 to
241 bytes**, text **37,857 to 37,556 bytes**, read-only data **178,827 to 180,397 bytes**.
The lookup tables add 1,570 read-only bytes while text shrinks by 301 bytes. Full LTO
checks retain one global Game, no game-reference helper arguments and no map tile-position
storage. Both playable root packages are updated.

Verification includes all 17 native/content tests, 1,231,526 world checks, 9,227,197
ambient checks and 9,686 NPC dialog checks. The world checks cover every individual
triangle against all 529 foot windows, random combined masks, map edges and coordinate
wrapping. All ordered render commands match over **1,665,024 synthetic frames and
850,874,601 command bytes**, including both tilesets, all tile IDs, camera alignments,
all tick values at eight locations, ambient effects and actor layering. Game and OLED
sequence hashes match across all nine 1,024-frame workloads in both normal and FXC
packages. Full-device SDK integration also checks world/NPC probes, pause, sign dialog,
menus, battles, save/restart and scrolling without relaxing its frame-budget assertions.

The archived ELFs, resources, source profiles, disassemblies, observer source and fixtures,
raw frame breakdowns, exact command comparison and `comparison.json`/`comparison.md` are
under ignored `build/exhaustive-optimization/`. Baseline measurements use
`baseline-shipping/`; final measurements use `direct-foot-lut/`. The frame observer can be
rerun with `python3 build/exhaustive-optimization/measure.py LABEL --frames 1024`, adding
`--mode fxc` for FXC. `summarize.py` reconciles components and checks sequence hashes before
writing the comparison.

## Sound design (2026-11-17)

Sound effects now cover menus, mechanisms, doors and the environment, not only battles. The
catalog grows from 21 to 58 effects and its compiled data from 1,929 to 7,307 bytes. Against the
build before the change, shipping resources are: static RAM **606 to 607 bytes** (the one byte is
`sfx_waiting` in `src/platform_avm.cpp`), complete stack bound **235 to 235 bytes**, text
**52,336 to 54,763 bytes** and read-only data **306,217 to 311,848 bytes**. Idle exploration frames
cost about 700 cycles more on average (0.3 percent, with the worst idle frame unchanged); a frame
that starts a sound costs about 12,000 more, and the cave's heaviest 30-frame window stays below
233,000 of the 320,000-cycle budget.

Two things held the stack bound and the frame cost down, and both are easy to undo by accident.
First, the first build of the change raised the stack bound to 251: link-time inlining folded the
soundscape into `explore()`, whose frame every path through the game's deepest calls stands on.
`ambient_sound_now`, `sfx_ambient` and `sfx_update` are therefore out of line, which keeps
`explore()` at its 16 bytes. Second, the guest pays dozens of cycles for each instruction and
dozens more for each call, so a check that looks free costs real frame time: a two-round 16-bit
hash and two calls on every frame added 3,900 cycles. The soundscape now judges every eighth tick,
`explore()` makes that one-instruction test itself, and the hash runs once per epoch.

- **The environment's sounds follow its animation's rules.** `src/soundscape.h` is a pure function
  of the game tick, the area and a tile, so it adds no state and nothing to the save. An epoch of
  256 ticks holds at most one sound, due at an offset that eight-bit invertible steps derive from
  the epoch's number, so every grain of the epoch comes round and consecutive epochs are not a fixed
  distance apart. Only grain ticks (multiples of eight, the gusts' step) are judged, and a frozen
  tick repeats one answer. `explore()` asks once per simulated frame, so a moment is judged exactly
  once. The tick's wrap (65,536) is a multiple of the epoch, so the pattern has no seam. The sound
  is chosen by the ambient class of the first of three tiles near the player that has a voice,
  because those classes already say what each place contains. The rates (about eight sounds a minute
  outdoors, five in the cave, three in the dungeon and two in a house, standing still) were
  measured with a probe over four 65,536-tick cycles at one spot of each area, and tuned for
  variety, not silence; ambient effects peak at a quarter to a half of the level of the effects that
  answer the player, which the sample-accurate renderer measures without clipping.
- **Wind and the steam vent follow their visuals exactly.** A gust is heard on the tick when its
  first line reaches the player's tile, the tick that the grass there bends. A vent hisses on the
  tick it starts to blow, so the hiss also warns that the vent is about to become solid. These
  are the only sounds that come from a pass other than the soundscape, and both are ambient:
  they never replace another effect.
- **Ambient sounds never interrupt.** `sfx_ambient` plays only when no effect is playing or waiting,
  and runs only from exploration. Menus, dialog and battles are silent apart from their own
  effects.
- **A muted SFX option plays nothing.** A muted effect still owns the music's harmony and noise
  voices, so every effect, new and old, is skipped while the option is zero. Without this, each
  chirp would silence the music's harmony voice for its length.
- **Mechanism kinds generalize levers and plates.** The first field of a table row is a kind, and
  `mechanism_traits` gives each kind its input (face and press A, stand on it, or none), whether a
  second operation toggles, and its sounds. All operations go through `switch_mechanism`, so no
  handler writes a flag directly, and a handler on a row of the wrong kind fails to compile. The
  handler names stay as they are in the maps, because `test_content.py` checks each against the
  tile that it sits on. A load or a test that sets a flag directly makes no sound.
- **A trigger is heard, and then what it moves.** A lever clicks and then its gate grinds; a plate
  sinks and then the bridge runs out. One effect plays at a time, so `sfx_play(effect, then)`
  chains them: the platform keeps the follow-up in one byte and starts it from `input_wait_frame`
  when the first ends, which every loop that shows frames waits in. Runes are silent so that the
  vault door is what is heard after the orb's chime.
- **Menu ticks are random and keep no state.** The pause menu and the Audio screen pick one of
  five ticks from `ambient_hash(avm_millis())`. A press lands on a frame boundary plus jitter, so
  the clock is effectively random, and unlike `avm_random` and the game's own generator it adds
  no RAM and does not disturb replays. A slider at its end bumps once per press, so a held
  direction does not buzz.
- **Tests.** The host tests check which effects each mechanism asks for (`tests/test_world.cpp`,
  through the request log in `tests/story_stub.*`), that loading a flag is silent, the soundscape's
  moments, rates, voices and places (`tests/test_soundscape.cpp`), that every score is played
  and declares `sfx` (`tests/test_content.py`), and, at compile time, that every sound group is
  contiguous in the generated catalog. The device mode `sounds` runs on both interpreters: a menu
  ticks once per move and cancels with the longer note, a gust is heard as a long soft effect and a
  muted option is silent, and a lever plays two effects with a gap under 60 ms.

## Policy-derived NPC locations and static chunk dispatch

Persistent identities outnumber eight reusable live actors. `AtOneOf` and ordered `When`
cases define both runtime locations and the complete compile-time site catalog. Quest flags
replace stored coordinates; Iona's first talk chooses east and later talks alternate west/east.
Silas keeps a fixed wandering anchor; recruited Rowan is excluded by party membership.

Python emits ordered map sites and validated area dimensions. C++20 specialization combines
these with automatically enumerated NPC policies into four dense ROM dispatch tables per
area. Null entries avoid empty chunk calls. Handler fallback markers allow stage detection
without Python masks. Index arithmetic remains 16-bit and code pointers remain 24-bit.

After gameplay, cache reload, tiles and overlap repair, the full NPC stage runs every frame.
It examines only eight active actors plus sites in cached chunks, then updates motion before
dialog. Entry permissions span the full stage even when teleporting. Uncached offscreen
ordinary actors retire and compact the pool; travel finishes logically without offscreen
terrain reads. Unfinished scripted targets/routes remain pinned. Candidates are bounded to
eight, ordered by priority and stable ID; visibility and collision constraints defer admission.

Save version 11 resets transient actors and reconstructs locations from saved quest flags.
Portrait bounds and party names no longer imply one art row per identity. The 64-identity
native fixture compiles its own policies and dispatcher independently of production content.

## Runtime workspace shared by exploration and battle (2026-11-19)

Exploration's tile window, camera, NPC admission list and foot collision cache (131 bytes) and
the battle search's positions, plies, killers and action stack (226 bytes) are never active at
once, so they share one union. The names `cache`, `camera`, `candidates`, `ply_state` and the rest
are constexpr references into it, which cost no RAM or loads.

The window and camera are derived from the world assets and the persistent flags, so they leave the
saved `Game`. A battle exit reconstructs them with the same reload and tile pass the game runs every
frame; tile changes persist only through flags that the tile pass reapplies. Cached collision
answers are invalidated, including the NPCs' known-clear feet, which is why the device check that
battle exit does not advance the world ignores those derived bits. Dialog opened during a battle
draws the battlefield behind it, through its background in `dialog_overlay.cpp`, which leaves the
world renderer's per-frame cost unchanged. The battle screen stays outside the union, so that dialog
can still draw it.

The device harness reads the view through the runtime workspace address, passed as its thirteenth
argument. Saves from before this change are rejected (SAVE_VERSION 13).

## Exploration keeps its chunk plan and window validity in the workspace (2026-11-24)

Two things that exploration used to recompute every frame now live in its share of the runtime
workspace, which grows from 131 to 166 bytes. The share stays within the 270 bytes that the battle
search sizes, so static RAM is unchanged at 721 bytes.

`ChunkPlan` lists, per stage, the chunks of the cache window that have a handler, in chunk order. It
is keyed by the area and the cache origin, and rebuilt from compile-time per-block occupancy masks
only when the camera moves into different chunks. Each stage still reads its handler from the
dense ROM function table by chunk index. The plan stores indices, not pointers, on purpose: the
link-time stack analysis proves indirect calls only through immutable pointer tables, and a RAM
array of function pointers (or a byte-offset read from the table) leaves the bound incomplete.

`tile_area` records the area whose tiles the window holds. A reload is skipped when the window is
unflagged by `set_tile`, in the same area, and at the origin the reload would use. Every change to
the window goes through `set_tile`, so the skipped reload would have rebuilt identical bytes.

A battle takes the whole workspace. `world_reclaim_workspace` and `world_place` clear both keys
before any traversal or reload, because a lost battle returns to the title, not through reclaim.
The plan is only a cache of what the chunk tables say: any stale or cleared plan rebuilds to the
same lists, which the host golden traces check by clobbering the workspace between frames.

## Kinematic static objects and line-based player movement (2026-11-28)

Choice. A static NPC ignores collision and fills its whole 16x16 square. The logic that moves it
decides from tiles whether a move is legal, under the
[pushable-object constraints](content_authoring.md#pushable-objects). The player collides with it
in the same check as a character that never yields, so the corner assist concerns terrain only
and no longer slides around objects. A player's step from a clear position tests only the line of
pixels that it newly covers.

Why. Objects exist as actors only so that their movement can be animated. Per-pixel object masks,
object checks inside every corner-assist candidate and per-pixel checks of sliding objects put
exploration frames over budget.

Alternatives considered: keeping the masks with faster checks, which left frames over budget; and
a mask of the object-filled tiles around the player inside the terrain check, which the owner
rejected as the wrong model for objects.

## Overlay layer and compiled beam pictures (2026-11-29)

Choice. A transparent layer of one frame per view tile, in spare bytes of the exploration share of
the runtime workspace, is rebuilt by every tile pass and drawn over the terrain and under the
actors ([chunk world](chunk_world.md#overlay)). The laser vault compiles the picture of every
mirror arrangement into program memory and copies the part in view onto it. One chunk of the room
does the copy, chosen each frame by `overlay_first_in`.

Why. Walking the beam in the guest cost about 42,000 cycles a frame, and showing turned mirrors as
tile edits reloaded the tile window every frame. A beam wider than the view crosses several
chunks, and a handler runs only while its chunk is in the tile window.

Alternatives considered: one handler on the source, which works only while its chunk stays in the
window; a copy by every visible chunk of its own part, which cost about 32,000 cycles; and an
engine hook outside chunk dispatch.

## Inscription shrine, inn and villagers (2026-11-29)

Choice. The shrine uses only existing mechanisms. Each hidden marking has a tile handler that
places an overlay frame while the lantern reaches it. A visit keeps the lantern, the open wall and
the lit seals in transient bits, and every later state follows from one solved flag. The cursed
floor moves the player back within the room and sets `teleported`, which ends the frame without a
step and fades the room in, so the visit goes on. The inn and the shop are ordinary handlers and
fixed keepers. Guests and villagers are fixed characters.

Why. `teleport_player` clears the transient bits, which would end the visit on every wrong step.
A push against a character that yields runs a pixel-by-pixel search for a way around it, which
took up to 730,000 cycles in a frame on outdoor ground.

Alternatives considered: saved positions or flags for the lantern, wall and seals, which the
puzzle does not need once solved; and a cheaper yield search in the NPC engine, which is engine
work outside this content change.

## Environmental defeat and the crystal cave (2026-11-29)

Choice. A map obstacle judges the player in its gameplay handler from `game.ticks` and the player's
position, and calls `player_defeat()`. A simulated frame that struck the player runs the tile pass
and nothing after it, and the exploration loop ends the game as a lost battle does. The flag lives
in the exploration share of the runtime workspace, so static RAM is unchanged. The blink hides the
player by drawing them a screen's height below the frozen view. The obstacles keep no state. Their
pictures and reach (waves, charge motes) are compiled into program memory, and the picture of a
wave is also its rule for what it strikes.

Why. The gameplay stage precedes the tile reload and the overlap repair, so a stone that vanishes
beneath the player is judged before the repair could move them to safety. A test of the player's
hidden state in the actor renderer cost about 450 cycles in every exploration frame, and the
displaced drawing costs nothing outside the defeat.

Alternative considered: judging in the tile pass, which also runs in prepared scenes and after
battles.

## Saving by area (2026-11-29)

Choice. The pause menu offers Save outdoors and in friendly interiors only
(`area_allows_saving`, `src/save_areas.h`). Every other area, so every puzzle dungeon, has no Save
row. A new area allows no saving until it is listed. A load resumes the saved tick counter.

Why. The owner would not make a dungeon easier so that it could be saved in. A save made as an
obstacle was about to strike would defeat the player on every load.

Alternatives considered: answering "Unsafe" wherever an obstacle can strike; resuming the clock and
moving it on when a load would resume into a strike, which needed a rest of 96 ticks after every
such load and so eased the cave; and moving a loaded player to a checkpoint, which needs saved
state. A TMX map property for the rule was passed over: it would add a field to the area catalog
for what two areas need.

## No side exit pieces (2026-11-29)

Choice. The interior tilesets have no `EDGE_LEFT_EXIT`, `EDGE_RIGHT_EXIT` or
`EDGE_LEFT_RIGHT_EXIT`. A passage through an east or west wall is floor with a wall face above it.

Why. The owner found that an opening drawn into a side wall breaks the 3/4 view, which shows a wall
face on the north side of every floor.

## Obstacle clock (2026-11-29)

Choice. Timed obstacles share `src/logic/obstacle_clock.h`. A cycle's phase is `game.ticks * rate`
in 16 bits, its clock the high byte less a delay, so a cycle lasts 65536 / rate ticks. A mark is
reached on the one tick whose phase lies less than one advance past it.

Why. It gives each obstacle its own period with no state and nothing saved, so the handlers of every
stage and chunk agree. The product is periodic over the tick counter's 65536 values at any rate, so
no cycle skips at the wrap. At rate 256, the crystal cave's, it compiles to the plain subtraction
and comparison that the cave used before.

Alternatives considered: `ticks % period`, which allows any whole period but costs a 120 to 250
cycle remainder and skips at the wrap unless the period divides 65536; powers of two only, too
coarse a choice of periods; and a counter for each obstacle, which takes RAM and has to advance
exactly once a frame.

## Sunken hall: pieces, beams, and exclusions (2026-12-06)

Choice. A pushed block, shutter or mirror is a tile at rest and a manual static NPC while it
slides. The pictures of all 192 arrangements of the light chamber are compiled into program memory,
as the laser vault's are, but stored as shared rows. Companions are excluded from the block board,
the light floor, the web arch and the nine plates. Jory's cell lies a column away from the plates,
and Jory never walks or stands on excluded floor, nor before the cell's door. A Jory who is turned
down stays put until unseen. The chambers stand 4 to 8 cells apart.

Why. A tile costs nothing to draw and collides by itself, and only the piece in motion needs an
actor. Whole beam pictures took 24 KB, of which 88% was blank, with only 61 distinct rows. A
companion cannot walk off an excluded tile on their own, so a character who can join must never stop
on one. A character who stays put never yields, so they must not stop in a doorway either. Walking
Jory home took frames that the cell's hall does not have. Chambers that stand against one another
show each other past their walls and run each other's handlers.

Cost. Shared rows take about 2,100 cycles more a frame to draw than whole pictures. With two or
three companions the cell's hall still runs over the frame budget
([performance](performance.md#sunken-hall-2026-12-06)).

Alternatives considered: whole pictures, or each distinct picture once, at 24 KB and 9 KB;
excluding the whole of the cell's hall, which stays within the budget but leaves Jory standing where
he joins; and letting a companion walk out of an exclusion, a change to the exclusion rules.

## Six chunks with handlers is the limit (2026-12-06)

Choice. No block of three by three chunks of any map holds more than six chunks with handlers for
one stage. `src/chunk_limit.h` pins `CHUNK_PLAN_CAPACITY` at six, the build names the map and block
that break the limit, and the limit is never raised. Maps are authored around it
([map performance](../assets/maps/AUTHORING.md#performance)).

Why. Each chunk that a window collects costs about 1,500 cycles to call for each stage, besides its
handlers' own work. The sunken hall's chambers first stood against one another, which filled all
nine chunks of a window and put exploration frames over the budget.

Alternatives considered: a capacity of nine, tried for that first hall and withdrawn, and a capacity
for each area, which would let a map pass the limit unnoticed.

## A duel is an encounter with no pay and no Game Over (2026-12-09)

Choice. `BattleEncounter::duel` fights only the first party member, and `battle_show` returns
`PLAY_DUEL_LOST` on a loss. `battle_finish_duel` gives no experience, gold, equipment or AP and
restores the member's health, and `encounter_run` hands the loss to `EnemyHooks::after_loss` and
returns to exploration. Voss's duel is an actorless catalog spawn (index 35) that his conversation
starts with `encounter_contact`, so a won duel is its ordinary defeat bit
(`enemy_defeated_flag_at(35)`), and that bit is what lets him join.

Why. The duel needed a battle that costs nothing to lose and that the story can repeat. A new
encounter flag reuses the whole battle screen, the search and the formation, and a defeat bit for
the win adds no flag of its own. The post-battle branch moved out of line into `finish_battle`:
inlined in `encounter_run`, the guest's complete stack bound reached 255 bytes of 256, and out of
line it is 251.

Cost. Two saved bytes (the 207-flag set takes 26 bytes), one byte of static RAM (`duel_ap`, the AP
the duel gives back) and 2,451 bytes of text. A lone traveler against the veteran wins 21% of the
time at level 3 with no equipment, and 47% with the Hunter's Blade and Leather Jerkin.

Alternatives considered: a flag for the win, which would repeat the defeat bit's meaning; a
separate duel screen, which would have copied the battle screen; and restoring AP to full, which
would make the duel a free refill.

## A scene is asked for by a flag, and a mark asks when it is stepped on (2026-12-09)

Choice. A cutscene may not start from a handler or a conversation, because its script would stack on
their frames, so whoever wants one sets `FLAG_CUTSCENE_PENDING`, and the exploration loop plays the
scene of the traveler's area once the frame or conversation is over (`story_cutscene_due`). The scene
ends in `story_cutscene_played`, which clears the flag and sets the scene's fact, so a skipped scene
still leaves the story where it would have taken it. Rubbings uses it three ways: stepping onto a
burned mark with the paper asks for the rubbing scene; Ulf's forge conversation asks for the forging,
and a second word with him brings the fang (`FLAG_COLD_IRON_FORGED`); Anselm's reward conversation
asks for the scene in which he carries the copies out.

A mark is four cells whose `decor_scorch_*` handlers lay the overlay frames in the tiles stage. The
top-left cell's handler also has a dialog-stage overload that asks for the scene when the quest has
started, the mark is not copied and the traveler's foot is in the mark's two by two
(`src/logic/area_marks.h`). A scorch cell outside the four marks fails to compile.

Why. A traveler should not have to guess that a mark answers A, so stepping on it is the whole of it,
as on the plates of the puzzle caves. A flag keeps the scene out of every handler's frame without a
new `Game` field (the flag costs a bit of the 27 bytes that were not full), and naming the scene by
area keeps one flag enough for all of them. The map previews draw any point whose handler starts with
`decor_`, so the marks still show in them, and the dialog stage is where chunk handlers already run: a
mark costs a flag read a frame before the quest, and nothing in the other three cells.

Cost. Two bits of saved flags (216 bits, which fill 27 bytes), and a dialog-stage check in the chunk
of each of the four marks. With three companions and the creatures beside the mark, the meadow's
worst frame is 255,361 cycles. The stage grew by a three-byte decal, because a scene runs no handlers
and so cannot draw the mark itself, and stayed within the runtime workspace, so static RAM is 809 bytes
as before. The guest's complete stack bound is 254 bytes of 256.

Alternatives considered: an A-press on the mark, which a traveler must discover and which the first
version had; a position test in `story_cutscene_due`, which would run in every exploration frame; a
handler of each mark's own, which would lose the previews; and a flag for each scene's pending state,
which would take four bits for what the area already says.

## The main line reaches Stonehaven by a quest, and the town's people wander (2026-12-09)

Decision. Bram's report of The Missing Watchman starts The Reader of Marks, which has Alden ask in
Stonehaven who can read the burned marks, and Edda's first conversation ends it and starts Rubbings in
the same conversation. The way there has no marker: Bram and Garrick say "southeast along the south
road", and the stone guardian is the normal path, with the way around it unmentioned. In the town,
six townspeople name Odile, the scholar at the village inn (four of them), or Edda (two), a notice
on the Town Hall's council table names Edda, and Odile, asked, names Edda. The marker follows the
lead that was heard last, and the townspeople wander about their sites.

Why. The two quests were in the main line with nothing between them, so a traveler who finished
the watchman's had to guess to go to Stonehaven and ask. A person who comes to the Archive with no
lead meets Edda all the same, so the quest ends there however the traveler came, and nothing is lost by
skipping the request. The leads are three flags (Odile, Edda, reported) beside the quest's own, since
what the traveler has heard decides the marker and the Journal's words.

Cost. Four world flags (220 bits, which fill 28 bytes), six NPC identities (which move every enemy
identity up by six) and `SAVE_VERSION` 44. Static RAM is 812 bytes against 809, and the saved bytes
323 against 322. The guest's complete stack bound is 252 bytes for the shipped image and 256 of 256
for the QA images, against 254 for all of them before. The longest path is `story_talk`, Edda's talk
and a dialog box. The townspeople take no
chunk handler, and the notice is a dialog-stage handler of one cell in the interiors. With three
companions the worst frames on the roads of the town are 304,126 (the road in from the gate),
274,260 (the market street) and 247,475 (the bank), against 301,162, 265,659 and 240,486 with the
same people standing still.

Alternatives considered: a back-and-forth route for each townsperson, which was the first version.
Scripted movement pins an actor in the pool until it completes, and a route that goes back and forth
never does, so five of the six were still in the pool at the abbey's court after the traveler had
gone on, and the court's worst frame with three companions rose from 291,051 to 334,345 cycles, over
the budget. A wanderer leaves the pool once it is out of the cache and out of view. The routes also
measured worse in the market street (313,845 cycles, against 274,260 with a leash of 16 pixels). A
marker for the journey, which the quest's design rules out. A new `Game` field for what the traveler
has heard, which the three flags do without.
