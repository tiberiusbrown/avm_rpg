# Performance evidence

## Shared companion and battle workspace

The RelWithDebInfo guest shares 388 bytes between exploration and battle.
Exploration uses 260 bytes for its existing workspace and 128 for companion
routing. Battle uses 270 bytes for search and 118 for its screen. Both modes
take ownership after the outgoing fade. Follower positions and their current
step targets sit outside the workspace, so a cutscene can discard route plans
and preserve the sprites shown on return.

| Guest | Static RAM at `7224a06` | Static RAM after sharing and packing | Free of 1,024 B | Complete stack |
| --- | ---: | ---: | ---: | ---: |
| Shipping and debug | 944 B | 797 B | 227 B | 254 B |
| Device QA | 952 B | 805 B | 219 B | 256 B |
| Journal stress | 1,015 B | 878 B | 146 B | 256 B |

Sharing accounts for 128 bytes in the shipping build. Tile coordinates save
10 more bytes across follower targets and crossing positions. Packing each
follower's sprite row and three flags into a byte saves another 9. Saved
`Game` occupies 313 bytes.

Normal and FXC each completed 18,221 three-companion exploration frames with
zero overruns. The Crystal Cave peaks at 317,113 cycles across four starting
phases. The village market peaks at 315,293 cycles. Device integration also
checks victory with all three follower slots filled, and the native cave test
checks that a cutscene handoff keeps the companions in place.

The separate strict full-game replay stops at serial 82 in the opening outdoor
area. This frame takes 329,109 cycles in the archived `7224a06` QA guest and
329,102 cycles in the updated QA guest. The integration suite and the companion
replays run independently of that failure.

### Packed companion search

The 77-cell search grid now uses 10 bytes for visited tiles and 20 bytes for
parent directions, down from 56 bytes. `CompanionSearch` shrinks from 94 to
68 bytes. The queue still holds 28 tile keys. Blocked tiles are marked visited,
and backtracking ends at the first queued tile.

Exploration uses 362 bytes in the shipping guest and 387 bytes in the Journal
stress guest. The 388-byte battle workspace sets the union size in both builds.
Shipping static RAM is 797 bytes. The Journal stress guest drops from 878 to
853 bytes, with 171 bytes free.

Normal and FXC each completed 18,221 three-companion frames with zero overruns.
The peak across four Crystal Cave starting phases was 317,055 cycles, down from
317,113 at `a51460f`. The busiest market frame rose from 315,293 to 315,372
cycles. Both workloads fit the 320,000-cycle budget.

Instruction traces of the phase-64 cave and village replays recorded 31 search
slices and four backtracks in each build. Exclusive cycles in these two functions
fell from 762,199 to 755,272 across those calls.

## Exploration with three companions

The device replay uses Garrick, Eliza, and Brenna. It walks to the Crystal Cave
vault and back, and separately walks and idles around Alden's house and the village
market. The baseline is `fe90f0b`. Both builds were measured from each frame's
clock tick to its next wait, with a 320,000-cycle budget.

| Workload | Frames | Baseline peak | Optimized peak | Over budget, before → after |
| --- | ---: | ---: | ---: | ---: |
| Crystal Cave round trip, phase 64 | 4,419 | 365,558 | 314,526 | 72 → 0 |
| Crystal Cave entrance | 240 | 260,776 | 241,267 | 0 → 0 |
| Alden's house and surrounding paths | 320 | 349,542 | 272,304 | 1 → 0 |
| Village market | 144 | 386,290 | 315,283 | 17 → 0 |

Normal and FXC produced the same figures. Starting the cave round trip at phases
0, 150, and 201 added 13,098 frames per emulator, all within budget. The highest
of those frames took 314,421 cycles. The optimized shipping guest uses 936 bytes
of static RAM, including 313 saved bytes, and has a complete 256-byte stack bound.
The longest matched frame dropped by 71,007 cycles.

Companions use cached terrain and exclusions for passability, with other sprites
as a spacing preference. They wait during excluded crossings, then resume
following or catch up from offscreen. One companion can choose a step per frame.
The shared detour search uses the remaining turns and packs two cells per byte.
Existing steps continue while the tile window scrolls. Outdoor discovery reuses
the probes from the player's last successful step, and actor sorting reuses the
depth of actors already in the draw list.

Run from the workspace root with the RelWithDebInfo RPG guest and native
test executables already built:

```sh
build/avm_rpg_native/rpg_crystal_cave_tests --companion-replay build/cave-replay.bin 64
python3 projects/avm_rpg/tools/profile_frames.py \
  --sdk build/avm-sdk-install --artifacts build/avm_rpg_native/artifacts \
  --build build/avm_rpg_native --output build/companion-cave-normal \
  --mode normal --strict --scenario companions --companion-replay build/cave-replay.bin
```

Use a fresh output directory on each run. Use `--mode fxc` for the second emulator
and omit `--companion-replay` for the village, market, and cave entrance workloads.

After adding puzzle exclusions, the asset exporter combines each area's rectangles
into a tile grid cropped to their bounds. Exploration loads the area's grid metadata
once and skips tile lookups when the cache window misses its bounds. Each tile check
takes one lookup regardless of the rectangle count. The updated shipping guest uses
944 bytes of static RAM and retains the 256-byte stack bound. The three-companion
market peak is 315,325 cycles, and the four Crystal Cave replays peak at 317,093.
Both emulators finish those workloads with zero over-budget frames.

## Millcross quest integration

The RelWithDebInfo shipping guest uses 580 bytes of static RAM, including
261 saved bytes. Full LTO verifies a complete 251-byte stack bound, 24-bit
dispatch pointers, and no stored map positions.

| Device workload | Worst exploration cycles | Budget |
| --- | ---: | ---: |
| Full replay | 317,332 | 320,000 |
| Sound and mechanism replay | 316,621 | 320,000 |
| Millcross quest replay | 312,152 | 320,000 |

Normal and FXC produced the same peaks. A cached chunk can contain an NPC site
outside the tile window. The site now checks its tile against the cache before
evaluating the policy or requesting admission. This removes redundant admission
work while preserving the offscreen guard and actor-pool priority.

The `rpg_integration` CMake target retains logs, timing measurements, and captures in
`build/verification-*`.


## Exploration regression diagnosis and correction (2026-11-18)

The starting RPG checkout is `6d57b70` (the previous NPC fixes, committed by the
repository owner before this follow-up). Archived pre-fix packages correspond to
`824452b`. This work leaves changes uncommitted. Both archives identify the same
AVM Clang 24 compiler build, `4b9f44402c8c3bcc40b921827e03e196b213c690`, with
`-O2 -flto=full`, RelWithDebInfo and the existing generator. The installed compiler
binary, interpreter firmware, Ardens library, guest ELF/package hashes and checkout
revisions are recorded in workspace `build/npc-regression/provenance.json`.
The source checkout's LLVM revision is not substituted for the installed compiler's
actual build identifier.

The device configuration is unchanged: 16 MHz AVR, deterministic initial state,
Cathy3K USB handoff, observed SPI writes, and normal or FXC/PORTE2 firmware. The
320,000-cycle exploration limit and the replay inputs remain unchanged.

### Demonstrated causes

The old global maximum was frame **90**, 323,373 cycles. The post-fix maximum was
frame **180**, 357,776 cycles; these are different workloads. Frame 0 was 307,312
cycles after the previous fix, with its three actors already cast during entry.
Frame 74 had the same three actor identities, positions and states in both archives.
Its 2,173-cycle regression was not an additional sprite or activation: source/PC
attribution shows the populated NPC chunk plus admission calls increasing from
4,869 to 8,218 attributed cycles. Previously active identities were rejected in the
specialized site; after centralization they made three generic admission calls.
There was still only one eligibility check per identity. Other code-generation and
interrupt-alignment differences partially offset that call-path cost.

Frame 180 moves the test player from (432,416) to (448,432). Camera changes from
(376,392) to (392,408), and cache origin from (22,23) to (23,24). Silas is at
(368,372), fully offscreen with uncached feet, while his home (384,384) has cached
feet and is safely offscreen. Both archives retire him. Only the corrected guard
permits immediate readmission at home; the newly initialized wanderer then steps to
(384,385). The old executable ends with two actors, the corrected executable with
three. That extra actor is **not drawn**: its sprite is vertically outside the view.
Actors/collision increases by **40,639 cycles** (88,129 to 128,768), whereas rendering
increases by only **343** (168,492 to 168,835). At equivalent frame 180, total cost
increases from 316,821 to 357,776. This establishes a lifecycle cost, rather than
attributing the 34,403-cycle change between different global maxima to rendering.

### Measured changes

1. Ordinary standing/wandering actors retain their slot and movement state while
   their same-area logical home's footprint is cached. Uncached feet freeze through
   the existing update path; once actor and home both leave the cache, safe retirement
   frees the slot. Policy changes are processed first. Targets/routes remain pinned;
   `NPC_TRAVEL` still completes and emits its event even with a cached destination.
   This removes frame 180's retirement/readmission rather than postponing activation.
2. Compile-time per-stage row spans bound dense chunk-table traversal to the first
   and last potentially occupied columns in each row. Empty entries outside those
   spans cannot run a handler. Cached-window intersection, ordering, dense 24-bit
   function tables and declarative policies remain intact. Native tests exercise the
   same bounds; their instrumentation still reports the requested cache window.
3. `terrain_clear()` selects the area's collision-atlas base once per footprint,
   retaining `cached_tile()` and its row-major short circuit for up to four cells.
   This removes three repeated area switches/address-base calculations in the
   four-cell case. Native collision overrides retain their original path.
4. `npc_offer_candidate()` owns an inline area/party/active-identity front door;
   `npc_detail::offer_candidate()` owns the outlined definition/cache/visibility/
   collision/priority work. Constant site IDs permit cheap rejection without a generic
   admission call for active residents. `NpcSite::run()` still checks only policy and
   offers the site. Eligibility is not duplicated; post-hook revalidation is unchanged.

All timings in this experiment table use ordinary device stepping:

| Experiment | Frame 74 | Main scenario maximum | Serial | Code | Read-only | Static RAM | Complete stack |
|---|---:|---:|---:|---:|---:|---:|---:|
| Starting NPC fixes | 322,592 | 357,776 | 180 | 57,471 | 329,581 | 668 | 231 |
| Row spans only | 311,027 | 343,961 | 180 | 57,735 | 330,063 | 668 | 233 |
| Lifecycle only | 323,037 | 325,727 | 90 | 57,561 | 329,581 | 668 | 231 |
| Lifecycle + row spans | 311,442 | 317,829 | 892 | 57,825 | 330,063 | 668 | 233 |
| Plus collision-atlas hoisting | 310,822 | 318,582 | 892 | 57,703 | 330,063 | 668 | 233 |
| Plus inline admission front door | 307,388 | 316,673 | 892 | 58,225 | 330,063 | 668 | 233 |

The full integration target exposed an additional **sounds** replay failure not
contained in the main scenario: frame 226, 322,476 cycles. It has no lifecycle churn,
but performs player overlap validation and NPC collision. Atlas hoisting lowers this
to 320,525; the inline admission front door lowers the sounds maximum to **316,022**.
Atlas hoisting is retained for the worse sounds workload despite its intermediate
main-scenario maximum increasing by 753 cycles. Both final workloads improve; an
improved frame 74 alone was never used as the acceptance criterion.

The final main maximum is **316,673 cycles at serial 892**, in both normal and FXC
modes: **3,327 cycles** below the unchanged limit. The sounds maximum is **316,022**.
Saved Game remains 309 bytes. Relative to the starting fixes, code grows 754 bytes,
read-only data grows 482 bytes (row metadata), static RAM is unchanged at 668 bytes,
and complete stack grows two bytes to **233/256**. QA uses 675 static bytes and the
same complete stack bound. No heap, identity-wide production arrays, dirty-chunk
state, actor/save-layout change or new eviction policy is introduced. The ROM tradeoff
is deliberate: predictable frame cost takes priority over code size.

### Final frame contexts and attribution

The ordinary marker breakdowns are directly comparable with the previous timings:

| Frame | Total | Render/display | Reload | Chunks | Actors/collision | Other |
|---|---:|---:|---:|---:|---:|---:|
| Prior fixes, 74 | 322,592 | 164,850 | 12,192 | 44,362 | 92,734 | 8,454 |
| Final, 74 | 307,388 | 164,495 | 12,254 | 37,773 | 84,200 | 8,666 |
| Prior fixes, 180 | 357,776 | 168,835 | 12,205 | 39,461 | 128,768 | 8,507 |
| Final, 180 | 287,803 | 167,690 | 12,262 | 28,007 | 71,593 | 8,251 |
| Final maximum, 892 | 316,673 | 176,221 | 12,724 | 37,841 | 82,714 | 7,173 |

Frame 74 retains Iona (496,416), Rowan (464,432), and Silas (383,372). Final frame 180
retains Silas at (368,372), without activation/retirement; his state is preserved.
Frame 892 is at player (496,400), camera (440,376), cache (26,22), with Iona traveling
at (580,442) and Rowan standing at (464,432). Neither that frame nor frame 74 has
lifecycle churn. All three frames visit four indexed sites. Frames 74 and 180 have
zero admission slow-path entries. Frame 892 has one, for uncached Silas, rejected
before terrain/collision work. Existing residents are rejected by the inline front door. Counter metadata in each profiling report identifies
whether `candidate_offers` counts the former generic function or the new slow path.

`tools/profile_frames.py` records every exploration frame's serial, elapsed cycles,
area/player/camera/cache, actor identities/positions/state, activation/retirement counts,
site checks and execution-region costs. Guest-PC histograms retain frame 74, frame 180,
all new maxima and frames over 310,000 cycles. DWARF inline ranges distinguish gameplay,
tiles, dialog, NPC dispatch, overlap repair, lifecycle, simulation, movement/collision,
interaction, terrain/actor/overlay drawing and display. Categories are **exclusive**;
shared collision helpers have separate rows, and interrupt time is charged to the
interrupted guest instruction. Function size is not used as a proxy for hotness.

Instruction attribution explicitly restores Ardens `no_merged` after display captures
reset it. This changes peripheral/marker sampling slightly: final instruction profiles
peak at **316,678** at frame 892, versus **316,673** with ordinary stepping. Earlier
experiments differed by up to 1,526 cycles at that frame. `--frame-only` observes ordinary
stepping without PC attribution; `--no-trace` and `--strict` run ordinary tests. Final
budget claims use ordinary stepping and unchanged strict assertions, not diagnostic
figures. Both normal/FXC instruction profiles reconcile every frame's region and PC
cycles to its total.

At the final instruction-profile maximum, the largest exclusive regions are terrain
rendering 70,189, overlays 61,359, display submission 23,548, gameplay dispatch 16,222,
NPC dispatch 18,746, NPC simulation 13,548, NPC movement/collision 13,943 and shared
terrain collision 11,463 cycles. Actor drawing is 10,560. The remaining cost is now
predominantly rendering, not repeated NPC activation. Full region/function/line tables
are retained in the profiling summaries rather than inferred from the old source profile.

Native verification passes all 22 tests, including the 64-identity/128-site fixture,
all-direction fractional-camera approaches and the 16,120-frame continuity run.
New regression cases check retained identity/slot/timer/detour state and no activation
hook, eventual unloading, cached-destination travel events, and a saturated eight-slot
pool retaining ordinary residents while a higher-priority candidate waits.

Raw evidence, immutable experiment packages and final disassemblies are retained under
workspace `build/npc-regression/`. Final ordinary context is in `optimized-ordinary`,
instruction/source profiles in `fast-normal` and `fast-fxc`, and the sounds diagnosis
in `sounds-baseline` and `fast-sounds-profile`. The complete strict integration log is
`optimized-integration.log`; the final package inputs are `fast-admission-artifacts`.
Both playable packages are refreshed. The complete `rpg_integration_full` target
passes, including normal/FXC main and sounds strict replays, guest geometry/lookup
checks and fresh AVM source/native profiles. Existing 24-bit code pointers and complete
LTO stack/resource checks pass. The final formatting rebuild has byte-identical
allocated code/data sections to the measured packages; only embedded debug/source
metadata differs (`format-equivalence.json`).

Reproduce a diagnostic run from the workspace root (use a fresh output directory):

```sh
python3 projects/avm_rpg/tools/profile_frames.py \
  --artifacts projects/avm_rpg/build/artifacts --build projects/avm_rpg/build \
  --sdk build/avm-sdk-install --dwarfdump build/llvm-build/bin/llvm-dwarfdump \
  --output build/frame-profile --mode normal
```

Use `--mode fxc` for FXC, `--scenario sounds` for the separate sounds replay,
`--frame-only` for ordinary marker/context tracing, or `--strict` for unchanged timing
checks without tracing. Diagnostic timing is disabled only in the explicit functional
modes. No production instructions are added for profiling.

## NPC admission continuity and validation (2026-11-18)

Comparable local RelWithDebInfo builds use the existing `-O2 -flto=full` AVM settings.
Shipping resources, before and after this change:

| Resource | Before | After | Difference |
|---|---:|---:|---:|
| Saved live Game | 309 | 309 | 0 |
| Ordinary static RAM | 351 | 359 | +8 |
| Total static RAM / 1024 | 660 | 668 | +8 |
| Code | 58,104 | 57,471 | -633 |
| Read-only data | 329,581 | 329,581 | 0 |
| Complete stack bound / 256 | 231 | 231 | 0 |

The eight additional bytes cache candidate priorities. There is no heap allocation,
identity-sized production array or save-layout change. QA uses 675 static bytes with
the same complete 231-byte stack bound. Both playable packages were regenerated.

Optimized disassembly is retained in the workspace's `build/npc-before.asm` and
`build/npc-after.asm`. Site functions inline into chunk dispatch: the populated
`StaticChunk<0u, 183u, (HandlerStage)3>::run()` shrinks from 235 instructions to 27.
It contains policy flag checks and candidate calls, with no party or active-slot scans.
Admission performs one active-identity scan and one actor-collision scan for a clear
candidate. Sorting uses cached priorities, and duplicate/full-buffer rejection precedes
terrain work. `cast_npc` inlines into `npc_stage_end`; the first cast bypasses terrain
and actor revalidation, while later casts revalidate after hooks (including policy and
identity eligibility). Relative to the old site/admission/cast pipeline, active-slot
scan count does not increase. A full pool rejects casts before terrain revalidation.
Visibility uses signed map-coordinate differences and comparisons without divisions
or general geometry calls. The bounded 64-identity/128-site fixture also exercises hooks
that invalidate terrain, player, quest, party and actor-occupancy eligibility.

The complete native suite passes all 22 tests, including the scaling fixture and
16,120-frame continuity run. Device functional replays use the existing `functional`
mode (timing enforcement disabled); strict replays retain the 320,000-cycle limit.
Normal and FXC packages produce identical measurements in these replays:

| Workload | Before average / worst | After average / worst |
|---|---:|---:|
| Idle Grove | 280,130 / 299,155 | 282,368 / 301,340 |
| Pixel scroll | 289,783 / 297,962 | 290,925 / 298,916 |
| Dense collision | 294,223 / 300,566 | 295,741 / 302,378 |
| Cave music | 200,631 / 215,045 | 200,800 / 217,598 |
| Complete scenario: worst exploration | 323,373 | 357,776 |

Both functional scenarios pass, but the worst exploration cost **increases
by 34,403 cycles**. Strict replay still fails first at serial 74: **322,592 cycles**
(render 164,850; reload 12,192; chunks 44,362; actors/collision 92,734), versus the
baseline's 320,419 (render 165,708; reload 11,985; chunks 44,823; actors/collision
89,419). This change does **not** establish frame-budget compliance or an end-to-end
speedup. Corrected admission/retirement also changes which actors participate in the
replay; the existing counters combine NPC discovery with other chunk work, and NPC
movement with player collision. They cannot attribute the remaining cost to these
functions alone. No unrelated movement/render optimization was attempted.

Raw before/after disassemblies, resources and device logs are retained under the
workspace's `build/npc-*` paths; final replay inputs are copied to
`build/npc-final-artifacts`, with logs/captures in `build/npc-final-device`.

## Policy-derived NPC dispatch (2026-11-17)

RelWithDebInfo, full LTO, current AVM SDK built from this checkout. Shipping resources:

| Resource | Before | After |
|---|---:|---:|
| Saved live Game | 289 | 309 |
| Ordinary static RAM | 318 | 351 |
| Total static RAM / 1024 | 607 | 660 |
| Code | 55,373 | 58,104 |
| Read-only data | 311,848 | 329,581 |
| Complete stack bound / 256 | 233 | 231 |

RAM growth is fixed: 20 bytes in the reusable actor pool and 33 bytes of candidate scratch.
It does not depend on the identity count. The QA guest uses 667 static bytes and has the
same complete 231-byte stack bound. Optimized-IR checks verify immutable program-memory
chunk/resolver tables, 24-bit code pointers, one saved Game and no stored map-position objects.
The SDK stack analysis now resolves nonwrapping whole-element loads from immutable pointer
arrays, including packed arrays produced by constant splitting. The RPG raises analysis-only
target/iteration limits to 256/2048; it retains the 256-byte runtime stack limit.

Native tests include 64 identities with 128 policy-derived sites, reversed chunk traversal,
priority/ID selection and an eight-actor limit. Separate AVM compilation verifies render,
dialog and existing portrait assets with 65 as the identity limit. Portrait art is unchanged.

Device-emulator functional verification passes in normal and FXC modes with timing enforcement
explicitly disabled for that diagnostic run. Observed QA workloads in either mode:

| Workload | Average cycles | Worst sampled cycles |
|---|---:|---:|
| Idle Grove | 280,130 | 299,155 |
| Pixel scroll | 289,783 | 297,962 |
| Dense collision | 294,223 | 300,566 |
| Cave music | 200,631 | 215,045 |

The complete functional scenario observed **323,373 exploration cycles**, exceeding the
320,000-cycle target. The ordinary strict integration target still fails its unchanged timing
assertion (first observed miss: 320,419 cycles). Performance optimization is explicitly deferred;
these results do not establish compliance with the 50 Hz worst-case target. No global settled
shortcut or camera/dirty-chunk skip is used for NPC discovery. The NPC stage runs each frame;
work depends on cached chunk sites and the fixed active pool.

The 22 native/asset tests, handler fixture, AVM builds, 184 AVM backend tests and 39 AVM
linker tests pass separately from this outstanding timing failure. The device QA executable's
`functional` mode records `within_frame_budget` while continuing behavior checks; its normal
and FXC modes retain strict timing assertions. Instruction, C and C++ benchmarks retain their generated
disassemblies and results in the normal benchmark reference location. These are emulator and
link-time measurements, not physical-device measurements.

## Historical M0/M1 evidence

The measurements below are retained historical evidence. Current 16x16 resource,
stage-cost and full-device results are in [tiles16_measurements.md](tiles16_measurements.md)
and [tiles16_evidence.json](tiles16_evidence.json). Reproduce them with the commands
in [tiled_pipeline.md](tiled_pipeline.md). The current sample has two NPCs and a sign.

Measured 2026-10-15 on Windows x64; MSVC 19.51.36260.0; Ninja; RelWithDebInfo. Exact input schedules,
ELF/image/interpreter hashes, section sizes, source fingerprint and native test
results are generated locally in `build/evidence.json`. Source fingerprint for this
documented measurement: `61bbfda485bc2dba8c2bbd3dd1222e3185b669b442b493f68526d6f225f98221`.
AVM revision: `3ceedda679c03c00a24d0353be2bedce0478ed4e`. RPG changes remain uncommitted.

## Memory and complete link-time stack bounds

The version-6 save refactor places the live `Game` directly in `.saved`, eliminating the
29-byte serialization buffer. A layout-version byte and the ordinary `save_exists` flag
left total static RAM 27 bytes lower than the pause-menu build. The version-7 Audio
menu adds three saved slider levels. Voluntary Pass adds two bytes to the shared search
action stack, leaving total shipping static RAM 22 bytes below the pause-menu build. Current RelWithDebInfo
links retain full LTO and report complete stack bounds, with the sole saved object verified
in optimized IR:

| Guest | .saved | ordinary .data | total static / 1024 | code | read-only data | stack / 256 |
|---|---:|---:|---:|---:|---:|---:|
| rpg | 268 | 211 | 479 | 44441 | 253075 | 242 |
| rpg_qa | 268 | 217 | 485 | 44582 | 253075 | 244 |

The cave and the dungeon add two bytes of static RAM: a second byte of world flags for their
ten mechanism flags, and the `cache_edited` byte, which the linker kept out while no handler
edited tiles. Their tilesets, phase sheets and maps are read-only data, and their handlers and
ambient effects are code.

The earlier M1 baseline below predates the current world, battle and save implementations:

| Guest | .saved | ordinary .data | total static / 1024 | code | read-only data | stack / 256 |
|---|---:|---:|---:|---:|---:|---:|
| m0_proof | 0 | 12 | 12 | 489 | 1017 | 30 |
| rpg | 24 | 131 | 155 | 5427 | 2739 | 172 |
| rpg_stress | 24 | 131 | 155 | 5422 | 2739 | 172 |

All three links report **complete bound: yes**, with zero analysis gaps. The
M1 maximum path is CRT -> loop -> save_decode -> game_new -> world_enter ->
position_clear; its 172-byte bound includes spills, outgoing arguments and
three-byte return records. SYS native AVR stack is outside the guest stack.
The framebuffer is a separate 1024 bytes. Guest Game is 123 bytes, NPC 8 bytes,
and all 12 NPC slots are reserved even in the normal build. Host Game is 124
bytes; no host sizeof value is used as guest resource evidence. No heap exists
in guest rules. M1 leaves 869 static bytes and 84 stack bytes of margin.

All game rules and native C++ tests use C++20. Guest full LTO specializes the
shared Game references to the single global object: game_new and save_decode
retain no arguments, world_enter retains area/position/facing, and position_clear
retains position/actor-ignore values. Other rules are inlined. Each link saves
optimized LLVM IR and checks that the Game reference is absent from retained
rule signatures. Each link records the exact signatures in its
`build/artifacts/*.elf.lto.json` report.

## Full-frame costs (elapsed emulated AVR cycles)

The clock is 16 MHz; the 20 FPS / 50 ms budget is **800,000 cycles**. These are
actual interpreter/device costs including interrupts and OLED transfers, not
guest opcode counts or host wall-clock times. Markers bracket accepted simulation
frames; pacing wait between frames is excluded. Render/display markers include
the full screen render and avm_display(true), with tiny marker overhead. FPS is
measured from the interval between frame beginnings, including pacing wait.

| Workload | Samples | Average cycles | Worst observed cycles | Average render + display | Emulated FPS |
|---|---:|---:|---:|---:|---:|
| m0_proof | 120 | 33,630 | 33,655 | 19,095 | 20 |
| stationary_world | 120 | 417,963 | 438,144 | 366,294 | 20 |
| dialog | 60 | 318,667 | 318,673 | 314,702 | 20 |
| area_transitions | 2 | 369,314 | 447,755 | — | single operation |
| save_and_readback | 1 | 543,773 | 543,773 | — | single operation |
| continue_load | 1 | 522,475 | 522,475 | — | single operation |
| pixel_scroll | 70 | 415,637 | 466,359 | 348,197 | 20 |
| dense_collision | 120 | 391,078 | 428,048 | 332,527 | 20 |
| twelve_npcs_stationary | 240 | 564,570 | 664,255 | 387,770 | 20 |
| twelve_npcs_collision | 120 | 564,790 | 638,554 | 390,873 | 20 |

Normal exploration and the 12-NPC workload sustain **20 FPS** in these windows.
The observed maxima are samples, not a mathematical universal worst-case bound.
Safe-point saving/loading were measured separately, on an initially erased save
sector. Saving is deliberate rather than performed every frame.

The full-device scenario exercises stationary display, intermediate player pixels,
scrolling, NPC movement, dense terrain collision, dialog/choices, both portals,
menu/status, saving, a new emulator instance loading the physical sector, changed
dialog after restart, and corrupt-data startup. Native tests additionally cover
unsupported formats, bounds/corners, directions, deterministic wandering/limits,
spawn relocation, UI freeze, refusal choices, checksum failures and unchanged
state after failed load. CTest has four passing tests; exact rule-check counts are
in the local evidence report. An independent build/repro directory also built and passed all four,
and its playable package is byte-for-byte identical to the primary package.

## Source profiling and asset access

Each SDK profile uses one second of warmup and an eight-second measurement
window with tests/replays/exploration.json, deterministic named-button events
at cycle offsets. M0, normal and 12-NPC profiles all completed. The normal
window contains 128,000,000 reconciled cycles, 160 displayed frames, zero
partial cycles and zero discontinuities. Native active/waiting costs are
separate from guest-PC attribution. Optimized inline sites retain source
identity; an unmapped source row does not mean an unaccounted cycle.

Within that normal eight-second profile:

* Direct AS1 program-load instructions: 7,834,375 cycles across
  27,320 executions (286.8 cycles/execution).
  This includes map bytes, area descriptors and NPC definitions, with interpreter
  dispatch/interrupt intervals; it is not isolated flash chip latency.
* Background sprite SYS calls: 11,971,114 cycles / 21,717
  calls (551.2 cycles/call). Sprite FX reads and
  native blits are included here, not in the direct guest program-load count.
* Display SYS calls: 2,982,767 cycles / 160 calls
  (18642.3 cycles/call). This excludes argument
  setup but includes the native transfer and interrupt activity.

The map loop and sprite rendering dominate useful frame work. Selected-sprite
services and skipping blank path/interior tiles already avoid needless transfers.
No cache, compression, dirty rectangle scheme or lower frame rate was necessary.
The 12-NPC test remains within budget with pixel motion intact. Further detail,
audio or battle rendering requires new profiles; current timings are not reserved
capacity for those additions.

## Battle search

### Head-to-head tactical search (2026-12-02)

The replay used the existing 10,000 seeds, team sizes, equipment and HP handicaps from
the calibrated retreat study. It preserved the original class draws after the class ID
reorder. Each deployment ran twice, switching the candidate between party and enemy.
Both sides used the same action policy for their role, including the party's automatic
special spending in the harness. The original party-policy strata supplied the starting
handicaps. Both sides searched in every replay. The frozen control against itself split
every pair, with 6,364 wins for the party side and 3,636 for the enemy side.

| Candidate against the frozen control | Wins out of 20,000 | Win rate |
|---|---:|---:|
| Finish depth two after the normal ordering pass | 10,002 | 50.01% |
| Start at depth two | 10,099 | 50.50% |
| Static exchange estimate from normal-attack impact and return damage | 10,122 | 50.61% |
| One reply at critical leaves | 10,140 | 50.70% |
| Finish depth two and raise the enemy HP weight from 90 to 150 | 10,195 | 50.98% |
| **Shipped combination with critical replies** | **10,546** | **52.73%** |

The shipped search visits at most one extra child at a critical leaf. The reply must
target the last attacker or take a shot newly opened by the last move. A position must
beat the current threshold before trying the reply, which can only lower its score.
The reply consumes one position from the existing budget and reuses the leaf's state
slot. The regular depth-two iteration can exceed the normal budget. This happened on
122 of 344,297 candidate turns in the original replay. Every candidate decision
completed depth two. Static exchange inside the full positional evaluator exceeded the
256-byte AVM stack limit.

The shipped candidate won 3,811 battles on the enemy side and 6,735 on the party side.
Average battle length fell from 35.62 to 34.43 activations, and the candidate's
non-damaging retreats on the enemy side fell from 12.78% to 12.06% of enemy turns.
A second 20,000-battle replay used fresh deployment seeds with the same strata and
handicaps. The shipped candidate won 10,558 battles, or 52.79%.

Across 17 AVM decision fixtures, mean decision time increased from 0.312 to 0.358 s
at 16 MHz. The slowest measured decision increased from 0.800 to 1.051 s. The
shipping guest has a complete 255-byte stack bound and 719 bytes of static RAM.

The build workspace keeps the fixture manifest, frozen control, comparison harness,
and per-battle CSVs under `build/ai-strength/`. Run
`python3 build/ai-strength/run.py stock production` after building the harness
targets. Add `--seed-offset 4000` for the fresh replay.

### Low-HP valuation and initiative (2026-12-02)

The follow-up froze the tactical-search commit (`b1a5210`) as its control. On the
same 20,000 side-swapped battles, lowering a unit's survival bonus by 90 utility
per HP below 4 increased the candidate's win rate to 51.97%. Tripling the strike
weight for the side to act, up from doubling it, won 50.40% on its own. The two
changes together won 10,478 battles (52.39%), including 3,750 on the enemy side
against a control mirror of 3,481. A fresh 20,000-battle replay returned 52.48%.

The pilot also screened stronger elimination bonuses, stored AP, attack damage
estimates, approach weights, deepening reserves, and selective reply changes.
Larger elimination bonuses lost strength. Smaller deepening reserves spent more
nodes without a clear gain in the pilot. The follow-up reuses the root action's
existing stack entry during reply unwinding, lowering the complete shipping stack
bound from 255 to 251 bytes.

AVM time at 16 MHz, including the thinking indicator

| Decision fixtures | Measure | Control | Follow-up |
|---|---|---:|---:|
| Original 17 | Mean | 358 ms | 356 ms |
| Original 17 | 95th percentile | 756 ms | 775 ms |
| Original 17 | Slowest | 1,051 ms | 1,026 ms |
| 80 fixed opening, mid-battle, and high-work positions | Mean | 572 ms | 546 ms |
| 80 fixed positions | 95th percentile | 1,353 ms | 1,328 ms |
| 80 fixed positions | Slowest | 1,469 ms | 1,466 ms |

Five of the 80 individual positions took over 15% longer. A change to the
position score can change which deepening iterations a given board finishes.
The aggregate timings and fixed-position measurements are in
`build/ai-strength-next/` with the original and fresh-seed battle results.

### Attack ordering and bounded leaf scoring (2026-11-30)

At a non-root node with a finite cutoff score and multiple unit actions, the search tries an
attack before ordering the rest. It prefers more predicted kills, then higher net damage. The
existing action list holds the remaining attack count in the Pass slot until Pass is restored.
When the first attack cuts off the node, the rest of the ordering work is skipped.

Leaf scoring uses the material score and conservative bounds on the remaining strike and gap
terms. The root's living unit counts bound every descendant. When the bounds settle the
alpha-beta comparison, the search skips the exact positional score. Comparing this change
against attack ordering alone across 95,326 simulated enemy decisions gave identical actions,
scores, completed depths and work counts.

RelWithDebInfo with full LTO, measured across the same 17 AVM decision fixtures at 16 MHz.
All 17 actions and completed depths matched across the three versions.

| AVM probe metric | Before | Attack ordering | Both changes |
|---|---:|---:|---:|
| Mean decision | 0.882 s | 0.845 s | 0.796 s |
| Opening | 0.832 s | 0.782 s | 0.770 s |
| Three a side, the slowest fixture | 1.924 s | 1.897 s | 1.927 s |
| Shipping static RAM | 708 B | 708 B | 708 B |

The combined build has complete stack bounds of 245 bytes at the normal start and 253 bytes
with Guardian Veteran selected.

In 8,000 paired simulations, the combined changes won 2,108 battles against the baseline's
2,110. Against the search-based party alone, the win count was 242 versus 243. The simulations
used random, greedy and search-based party play with available specials.

Two other ideas were tested in host prototypes. Adding one party special that improved the
immediate score and changed a kill or enemy displacement won 2,139 of 8,000 battles, including
245 against the search-based party. Selecting the extra reply required about eleven additional
action simulations per enemy decision. Accepting a challenger from an unfinished deeper
iteration won 2,097 battles, including 236 against the search-based party.

### Starting deeper iterations (2026-11-30)

Each iteration starts when the remaining node budget covers twice the nodes used by the last
completed iteration. Starting depth three or four also requires a reserve per legal root action,
including Pass. The reserve is five nodes per action, or twenty if the last two iterations picked
the same action. A repeated choice is a stronger fallback. The root list already holds the action
count, so the estimate uses no additional static RAM. The deepest completed iteration supplies the
choice, and the hard node budget still bounds total work.

Flat multipliers, previous growth and root action counts were compared on positions from 4,000
generated battles. On 9,640 positions from 2,000 separate battles, the selected rule reduced
visited nodes by 16.6% and changed 1.3% of choices. Paired simulations of the compiled policies
used another 8,000 seeds against random, greedy and search-based party play, with the party
using its available specials:

| Paired simulation metric | Doubling rule | With reserve |
|---|---:|---:|
| Mean nodes per enemy decision | 225.7 | 185.0 |
| Decisions that exhausted the budget | 12,042 / 95,288 | 6,042 / 95,163 |
| Enemy wins | 2,206 / 8,000 | 2,183 / 8,000 |
| Enemy wins against search-based party play | 272 / 2,668 | 257 / 2,668 |

Across the 17 AVM timing fixtures, all chosen actions and completed depths matched. Six decisions
previously exhausted the budget in an unfinished iteration. The reserve skipped all six attempts.

| AVM probe metric | Doubling rule | With reserve |
|---|---:|---:|
| Mean enemy decision | 1.46 s | 0.88 s |
| Slowest enemy decision | 2.63 s | 1.92 s |
| Opening decision | 2.45 s | 0.83 s |
| Shipping static RAM | 708 B | 708 B |
| Shipping complete stack bound | 251 B | 253 B |

With the Guardian Veteran debug start, the stack checker counted 261 bytes through a special
attack's shared move-or-attack dispatcher. Passing the validated target directly to the attack
resolver removes the movement edge. Both the shipping and QA guests have complete 252-byte
bounds with the Veteran start selected and 244-byte bounds with the normal start.

### Enemy decision optimization (2026-11-30)

The search reads each living unit's attack class, movement speed and extended attack eligibility
once per decision. The material pass also identifies the living units for positional scoring.
Approach ordering keeps each actor's original attack gap on the stack, and action enumeration
reads only the movement or attack rules needed for each pass.

RelWithDebInfo with full LTO. Timings cover the 17 decision fixtures in
`tests/battle_probe.cpp`, measured with `avm time` between the paired probe marks at 16 MHz.
The timings include the thinking indicator. The probe returned identical actions, work
counters and progress steps, and its four fixed-depth searches returned identical scores.
A native differential run over 1,200 randomized battle positions also matched scores, action
ordering and search results.

| Metric | Before | After |
|---|---:|---:|
| Mean enemy decision | 1.63 s | 1.46 s |
| Slowest enemy decision | 2.90 s | 2.63 s |
| Shipping static RAM | 708 B | 708 B |
| Shipping complete stack bound | 244 B | 251 B |

Sixteen decisions improved. The one-action winning sacrifice took 0.11 ms longer.

Six probe decisions exhausted their budget and discarded the unfinished iteration.
An opening decision spent 302 of its 480 nodes on the unfinished fourth iteration. Improving
the estimate of the next iteration's cost could avoid much of that time, with a risk of skipping
iterations that would have finished on other boards. The existing search budget and deepening
criteria still apply.

### Combat class measurements

RelWithDebInfo with full LTO. Both builds use the same 82-byte action scratch and
226-byte battle search workspace. The shipping guest has a complete stack bound.

| Shipping guest resource | Before | After |
|---|---:|---:|
| Saved bytes | 261 | 261 |
| Static RAM, including saved data | 580 | 580 |
| Maximum provable stack bytes | 251 | 251 |
| Code bytes | 94,688 | 96,844 |
| Flash bytes (`.text` + `.rodata` + `.flash`) | 460,568 | 464,594 |

The AVM battle probe measured 15 existing search fixtures. Their decision costs
rose by 0.8–4.5%. The slowest increased from 35.22 to 36.72 million cycles
(2.20 to 2.30 seconds at 16 MHz). Two additional probe fixtures took 0.60
seconds for mixed four-on-four combat and 0.78 seconds for two-on-two combat
with Drain and Recoil. The search continues to use a deterministic node budget.

The standard and FX-C device tests exercised all seven classes through the normal
battle input loop. Each action averaged 319,032–320,000 cycles between display
presentations. The longest observed interval was 355,404 cycles (22.2 ms) at the
transition from Recoil to the enemy turn.

The second-rank perk update added 926 flash bytes. The shipping guest uses 580
bytes of static RAM and has a complete 255-byte stack bound. The slowest result
in the same AVM search probe rose from 2.30 to 2.32 seconds.

Completing rank 2 across all tracks added 1,602 flash bytes. The shipping guest
uses 580 bytes of static RAM and has a complete 256-byte stack bound. The longest
decision in the same probe took 2.35 seconds.

The rank-3 perks and Reach's Short Grip added 4,479 flash bytes. The shipping
guest uses 580 bytes of static RAM and has a complete 250-byte stack bound.
The longest of the same 17 timing-probe decisions took 2.52 seconds.

### Earlier battle measurements

The search and simulation figures below predate Rend's victim-dependent damage (2, or 4 below half HP),
which changes the wolf's attacks. Re-measure them with the probes and `tests/battle_simulation.cpp` before
comparing with them.

The original benchmark used three movement classes and five attack classes. The fixed
`BATTLE_TEST_GROVE` fixture fields a rogue and an archer against a wolf and a brute. Each activation
in that fixture reduces total living HP, which caps the run at 40 activations. The
[class catalog](game_logic.md#52-battle-movement-classes) describes the current rules.

The enemy chooses with a non-recursive negamax search with alpha-beta pruning (`src/battle_ai.cpp`),
deepened one ply at a time under a deterministic node budget: 480 positions with up to four living
units, scaled by four over the living units beyond that (320 with six, 240 with eight). Only a completed
iteration's choice is used; with none, the greedy choice is. Every guest link reports a complete stack
bound. In the earlier measurements, the budget allowed up to two seconds per enemy move: a position costs about 3.7 ms with four
living units, 5.4 ms with six, and 7.9 ms with eight, so a spent budget takes 1.75 to 1.9 s. It was
240 (160, 120), which kept every decision under a second.

While the budgeted search runs it reports progress every budget / 10 positions, the first after one
interval, so a spent budget gives ten steps, about five a second, and a decision under 0.2 s gives
none. Each step calls `battle_think_progress` (`src/battle_thinking.cpp`), which redraws only a 21x9
box at the screen's center over the board already in the display buffer, lights one more of its three
dots, and pushes the buffer with `avm_display(false)`. A step costs about 25 thousand cycles (1.6 ms),
under 1.5 percent of the search. The countdown is one byte of the search's frame, and the interval and
step number come from the budget and the positions already counted, so the indicator takes no static
RAM.

Measured on the AVM emulator with `tests/battle_probe.cpp` (`avm time` at each probe mark, the
progress steps drawn), and on the host with `rpg_battle_bench`. "Before" is the 240-position budget.
The opening has the enemy to act before any party move. The in-play position is the first enemy turn
after the archer's opening shot at the brute. The engagement positions put the wolf one run from one
party unit, or from a cell beside both; the sacrifice gives the 1 HP wolf a run beside the party's last
unit, a 1 HP archer. The four-a-side position is fighter, rogue, archer, and spearman against wolf,
brute, archer, and fighter, four columns apart; three a side drops each side's last unit; "in contact"
moves the enemy line two columns closer.

| Position | Before (seconds, nodes) | After (cycles, seconds) | Nodes | Deepest completed | Budget reached | Progress steps | Host µs |
|---|---:|---:|---:|---:|---|---:|---:|
| Initial encounter (opening) | 0.55 s, 149 | 25,642,951 (1.60 s) | 407 | 4 | no | 8 | 13.9 |
| In-play first enemy turn | 0.55 s, 149 | 25,642,918 (1.60 s) | 407 | 4 | no | 8 | 13.1 |
| Mid-battle adjacent combat | 0.75 s, 209 | 12,074,459 (0.75 s) | 209 | 3 | no | 4 | 6.4 |
| Many ranged options (archers and a spearman) | 0.81 s, 219 | 13,137,527 (0.82 s) | 219 | 4 | no | 4 | 7.1 |
| Wolf sprint options (two wolves) | 0.71 s, 199 | 11,396,685 (0.71 s) | 199 | 3 | no | 4 | 6.4 |
| Knockback available (rogue beside the brute) | 0.61 s, 167 | 29,997,341 (1.87 s) | 480 | 3 | yes | 10 | 16.3 |
| One engagement target | 0.62 s, 174 | 30,365,671 (1.90 s) | 480 | 3 | yes | 10 | 16.9 |
| Two engagement targets | 0.48 s, 130 | 26,495,381 (1.66 s) | 408 | 4 | no | 8 | 14.4 |
| 1 HP sacrifice that wins | 0.009 s, 1 | 139,232 (0.009 s) | 1 | 1 | no | 0 | 0.1 |
| Opening after 19 activations | 0.55 s, 149 | 25,642,924 (1.60 s) | 407 | 4 | no | 8 | 14.2 |
| Adjacent combat after 21 activations | 0.75 s, 209 | 12,074,459 (0.75 s) | 209 | 3 | no | 4 | 6.3 |
| One survivor per side | 0.34 s, 119 | 5,420,353 (0.34 s) | 119 | 4 | no | 2 | 3.0 |
| Four a side (budget 240) | 0.49 s, 75 | 26,107,383 (1.63 s) | 240 | 2 | yes | 10 | 13.7 |
| Three a side (budget 320) | 0.86 s, 160 | 22,212,066 (1.39 s) | 260 | 3 | no | 8 | 12.7 |
| Four a side in contact (budget 240) | 0.95 s, 120 | 27,873,675 (1.74 s) | 224 | 3 | no | 9 | 14.7 |

Every measured decision takes under 1.9 s. The opening, in-play, and two-engagement positions now
complete depth four (1.6 to 1.7 s), and the three-a-side and in-contact positions depth three. Where
the doubling rule predicts that depth four would not fit (adjacent combat, the wolf sprint), the
search stops at depth three as before, so those decisions are unchanged. The knockback and one-target
positions start depth four and run out of budget, so they spend 1.9 s and keep depth three's choice.
The activation count does not change the rules, so the late positions search exactly like the early
ones. Over 300 random enemy-to-act positions from Grove play, the bounded search visits 373 positions
on average, completes depth four in 167 and depth three in 133, and reaches the budget in 73. A
complete depth-four search there averages 363 positions (at most 662).

The complete search at each depth on the in-play position: depth one 0.49 M cycles (9 nodes), depth
two 1.83 M (30), depth three 7.51 M (128), depth four 19.34 M (302 nodes, 1.21 s). The deepening run
needs more, 407 positions, because each iteration repeats the shallower ones.

Terrain costs the rules little. `Battlefield` holds a four-byte blocked mask, one byte per row, and a
compile-time 128-byte table of the cell pairs that terrain screens, so a line check adds one
program-memory load and the enumerator starts its occupancy masks from the blocked mask. Both are
derived from the battlefield's tiles at compile time; the tests check them against the tiles'
collision in the world tileset.

### Search structure

* One canonical enumerator (`battle_actions`) lists every legal action exactly once: attacks first, by
  attacker and victim, then moves, by unit, along four rays or eight knight offsets. Player input,
  rendering, the greedy fallback, and the search all use it.
* Actions are packed into one byte: the destination in bits 0 to 4 and the unit in bits 5 to 7. Every
  byte value names an action, so a node with no legal action stores nothing: its plies record marks its
  one forced pass as pending (next one past end) and taken (two past end).
* The plies share one action stack, `battle_action_scratch` (80 bytes); each ply's list starts where its
  parent's ends. The battle screen's destination markers, `battle_can_act`, and the greedy choice use the
  same buffer between searches, so none of them keeps a list on its own frame.
* The stack's depth is set per search from the living units at the root: sides alternate and never gain
  units, so the per-type action limits bound every list below it. The limits come from the rules and the
  8x4 board at compile time: 4 for a fighter or brute, 7 for an archer, spearman, or wolf, and 10 for a
  rogue (at most six leaps on four rows), each capped by its moves plus its opponents. 80 bytes hold
  four plies of any two-on-two battle (the Grove needs 50), three of a mixed four-on-four battle, and two
  of any battle of up to four a side, even four rogues each (`battle_search_depth_limit`).
* Ordering: wins first, then other kills, then the remaining attacks, whether the defeats come from an
  attack or from a move's engagement; then, at nodes whose children are not all leaves, moves that
  engage an enemy, then quiet moves that shrink the mover's attack gap, then other quiet moves. Two
  four-byte row masks per node mark the cells beside an opponent and beside an opponent at 1 HP, so a
  move's engagement is one bit test; without a 1 HP opponent no move can kill, and that pass is skipped.
  At nodes whose children are all leaves the moves after the attacks stay unordered: on the AVM,
  ordering them there cost more than the leaves it saved (the in-play decision was 1.5 percent slower).
  Each ply keeps one killer move, recorded from the child that cut the node off and promoted only among
  the next node's unordered or quiet moves, so an engaging move is never treated as a quiet one. The
  root tries the previous iteration's choice first.
* The search fails hard, so a ply keeps only its alpha and two indices: its beta is its parent's alpha
  negated, which cannot change while the ply is searched. An immediate win ends a node at once, and a
  decided score ends the deepening.
* The earlier measurements used twice the last completed iteration's nodes as the minimum budget
  for starting the next one. Predicting from the growth of the last two instead gave up depth four
  in over half of the random two-on-two positions where it would have finished. The current
  [estimate](#starting-deeper-iterations-2026-11-30) also uses the root's action count and the last
  two preferred actions.

### Evaluation

The utility keeps its weights for units, HP and strikes. Full-byte HP is accumulated as a signed
health difference before multiplying by the common HP weight. Material and final static scores
saturate at +/-19,999, below terminal scores, without overflowing int16_t; tests cover 255 HP. It has no
movement term: `battle_apply` already charges the blood price and deals the engagement damage, so the
search sees both, and an extra penalty would count the price twice. Its positional term is the attack
gap: the cells a unit must still travel to line up on a row or column and come within its attack
range, ignoring blockers. A fast mover (wolf, rogue) counts one half-move per cell, others two. Strikes
count each opposing pair on one row or column whose distance is in range with nothing between (the
rules' `battle_line_blocked`). A compile-time table of the distance outside each type's range replaces
the range arithmetic, and every term is added to one sum as it is found.

The greedy fallback scores a win (by attack or engagement, a winning sacrifice included) above
everything and a move that costs the side's last unit without winning below everything; otherwise the
net exchange, 100 per opponent defeated and 10 per HP dealt, less 10 for the blood price and 100 when
the mover falls, then the move's attack gap.

### Costs per operation

Per call on the AVM, copy overhead removed, on the in-play position: evaluation 33.8 thousand cycles
(31.9 thousand on the open field), enumeration 46.4 thousand (43.2), ordering with approach moves 84.0
thousand (90.5; terrain leaves fewer moves to order), and an action's apply 9.4 thousand. Terrain adds
one screening load to each line check and seeds the enumerator's occupancy from the blocked mask. Cells are adjacent when they differ by a row (8) or by
one within a row, a cheaper test than comparing columns and rows. Unlike RAM, a load from a constant
object costs 230 to 320 cycles on the AVM, because every constant object sits in program memory.

### Memory and stack

| Guest | Static RAM | Code | Read-only data | Stack / 256 |
|---|---:|---:|---:|---:|
| rpg | 473 → 501 | 24,393 → 28,945 | 121,449 → 121,869 | 243 → 232 |
| rpg_qa | 477 → 505 | 24,549 → 29,101 | 121,449 → 121,869 | 245 → 234 |

The damage indicators add 149 bytes of code (31,527 → 31,676) and 578 of read-only data (nine 16x16
burst sprites with masks) to the build they were measured against, and no static RAM (500). The stack
bound rises from 240 to 244: the screen keeps each unit's lost HP in four bits, four bytes of
`BattleScreen`, which is live on the deepest path.

The thinking indicator and the arcing leap add 269 bytes of code (28,676 → 28,945) and no static RAM
or read-only data. The stack bound rises from 228 to 232: the progress countdown and the values that
number a step stay live in deepen's frame (40 → 44 bytes), which lies on the deepest path. Keeping the
countdown, interval, and step in statics instead saved two of those bytes for three bytes of static
RAM. The indicator's own calls run from deepen and stay shallower than the evaluation below it.

Terrain and the arrow animation leave static RAM at 501 bytes. They add 266 bytes of code (28,410 →
28,676) and 394 of read-only data (the four 16x16 arrow sprites with masks, 256 bytes, and the
battlefield's blocked mask and screening table, 132), and the stack bound rises from 219 to 228: the
terrain check makes `battle_line_blocked` a 14-byte out-of-line frame below the evaluation. Walking
the blocked mask cell by cell instead of the screening table cost 229 to 238 bytes depending on
inlining, and inlining `battle_line_blocked` with the table saved one byte (227) for 256 bytes more
code. The blood-price update changed neither static RAM nor the stack
bound; its code was 1,574 bytes, mostly the engagement-aware ordering and greedy choice.
`BattleUnit` uses four bytes for board cell/team metadata, HP, source ID and remaining enemy AP.
An enemy's ID indexes the six-byte `EnemyInfo` ROM record with maximum HP, class IDs, sprite row,
packed ranks and starting AP. A source ID with its high bit set references the saved party member
for classes, maximum HP and AP. `BattleState` holds eight slots in 39 bytes, including a uint16
activation counter.
The separate movement/attack tables, derived rule combinations, gap table and action limits stay
in program memory. Search state uses 258 bytes for four four-byte plies, four killers, the 82-byte
shared action scratch and four 39-byte child positions. The ordering masks add 12 bytes to the
shared workspace. The blocking battle screen reuses a fixed
static workspace to keep the complete guest stack bound below 256 bytes. The shipping build measured at that point used 585 bytes of static
RAM (289 saved, 296 ordinary) with a 220-byte stack bound. Battle results
write only ally HP back to the saved party. Work counters remain limited to host/probe builds.

The deepest shipping path is explore → update_visible_world → run_chunk (14 bytes)
→ resolve (30) → draw_board (45) → battle_enumerate (40). The arrow's flight never overlaps the
search. Search positions and the single blocking battle screen are static workspaces; ordinary
frame-local input, animation and evaluation temporaries remain on the stack.

**Runtime workspace (2026-11-19).** `src/runtime_workspace.h` overlays exploration and battle
in one 226-byte union, and only one of them is active at a time. Exploration's share is the tile
window (79 bytes), camera (4), NPC admission list (41) and foot collision cache (7): 131 bytes.
Battle's share is the search positions (124), ply records (16), killer moves (4) and the shared
action stack (82): 226 bytes. A battle fades the world out, takes the block, and on exit fades to
black, reloads the camera and tile window through the ordinary reload and tile pass, invalidates
the cached foot and NPC collision answers, and fades back in. The window and camera leave the saved
`Game`, which shrinks by 83 bytes (SAVE_VERSION 13). Shipping static RAM falls from 669 to 538 bytes
(saved 310 to 227, ordinary data 359 to 311), and the QA guest from 676 to 545. The complete stack
bound rises from 239 to 243 bytes, below the 256-byte limit: the `update_visible_world` frame grows
from 38 to 42 bytes; the dialog path through `rpg_render_world` is unchanged at 8 bytes.
Per-frame work is unchanged within measurement noise. Against clean HEAD on the full device
suite, the idle grove average goes from 275,942 to 275,805 cycles, pixel scrolling from 275,946
to 275,921, and the cave music average from 183,682 to 184,108. Battle entry and exit keep their
worst frames near 321.5 thousand cycles, as before. Dialog draws the battlefield through its own
background, so exploration's renderer carries no battle check.

### Decisions

The enemy-behavior tests in `tests/test_battle.cpp` check that the search discovers each mechanic from
the rules: a lone wolf closes two cells in one run; the brute's blow knocks a fighter away from a
cornered 3 HP ally and saves it; an enemy beside an archer strikes it instead of stepping into its
line; a wounded wolf leaves a spearman's two-cell reach; an injured enemy leaves an archer's open line;
a healthy enemy beside a hero attacks and takes a kill; the party's rogue leaps over its own fighter and
the enemy brute, engaging the brute, to win in three plies; a 1 HP wolf runs beside the party's last
1 HP archer to win by engagement; and a 1 HP last wolf beside a sturdy archer bites rather than move
into a losing sacrifice. Four-a-side tests cover an eight-unit encounter, the per-type limits, the depth
limits, and the search against the reference.

### Simulations

`tests/battle_simulation.cpp` plays the enemy against five party policies on the Grove battle. Random
plays 64 seeded games; rows are averages per game, pairs are party/enemy, and the wins, losses, and
longest retreat run are totals or maxima. An engaging move is one that damaged an opponent; the price
is the HP movers paid; a sacrifice is a move by a 1 HP unit, and a sacrifice win is one whose engagement
won the battle. Every simulated activation is checked to lower the total HP, and every battle to end
within its starting HP. The "240 budget" rows are the same games under the one-second budget.

| Party policy | Activations | Attacks | Moves | Engaging moves | Engagement damage | Price | Sacrifices | Sacrifice wins | Passes | Damage taken | Enemy retreats | Party wins / losses |
|---|---:|---|---|---|---|---|---|---|---|---|---:|---:|
| Aggressive | 24 | 3 / 2 | 9 / 10 | 2 / 2 | 2 / 2 | 9 / 10 | 0 / 1 | 0 / 0 | 0 / 0 | 16 / 21 | 7 | 1 / 0 |
| Defensive | 30 | 2 / 0 | 13 / 15 | 0 / 5 | 0 / 5 | 13 / 15 | 0 / 2 | 0 / 0 | 0 / 0 | 18 / 21 | 8 | 1 / 0 |
| Greedy | 23 | 3 / 3 | 9 / 8 | 1 / 1 | 1 / 1 | 9 / 8 | 1 / 1 | 0 / 0 | 0 / 0 | 19 / 18 | 5 | 0 / 1 |
| Search | 24 | 4 / 2 | 8 / 10 | 1 / 1 | 1 / 1 | 8 / 10 | 1 / 1 | 0 / 0 | 0 / 0 | 15 / 21 | 3 | 1 / 0 |
| Random (64 games) | 18.1 | 0.5 / 2.8 | 8.7 / 6.1 | 1.5 / 3.0 | 1.5 / 3.1 | 8.7 / 5.8 | 0.5 / 0.1 | 0 / 0 | 0 / 0 | 19.0 / 8.7 | 0.9 | 0 / 64 |
| 240 budget: aggressive | 27 | 3 / 3 | 11 / 10 | 1 / 0 | 1 / 0 | 11 / 10 | 1 / 1 | 0 / 0 | 0 / 0 | 19 / 20 | 7 | 0 / 1 |
| 240 budget: defensive | 34 | 1 / 0 | 16 / 17 | 0 / 3 | 0 / 3 | 16 / 16 | 1 / 1 | 0 / 1 | 0 / 0 | 19 / 19 | 1 | 0 / 1 |
| 240 budget: greedy | 25 | 4 / 3 | 9 / 9 | 1 / 1 | 1 / 1 | 9 / 9 | 1 / 0 | 0 / 0 | 0 / 0 | 19 / 20 | 5 | 0 / 1 |
| 240 budget: search | 24 | 4 / 2 | 8 / 10 | 1 / 1 | 1 / 1 | 8 / 10 | 1 / 1 | 0 / 0 | 0 / 0 | 15 / 21 | 3 | 1 / 0 |
| 240 budget: random | 17.9 | 0.5 / 2.9 | 8.5 / 5.9 | 1.6 / 2.7 | 1.7 / 2.9 | 8.5 / 5.6 | 0.5 / 0.0 | 0 / 0 | 0.1 / 0 | 18.9 / 8.5 | 1.0 | 0 / 64 |

Terrain narrows the field to the lane through rows 1 and 2, so few moves engage and the blood price
makes up much of the damage. Each deterministic policy plays a single game, so one changed enemy
choice can flip its result: under the larger budget the aggressive and defensive parties now win,
while the random party still loses all 64 games, and the enemy's engagement damage against the
defensive party rises from 3 to 5. Device QA wins with an eight-action plan found by breadth-first
search against the real enemy (`GROVE_VICTORY_PLAN` in `tests/device_tests.cpp`); its last turn
leaves the 1 HP brute with moves but no attack, so it must pay its last HP.

## Reproduce

From the RPG root with SDK on PATH and a matching MSVC developer environment:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DAVM_SDK_ROOT=/path/to/sdk
cmake --build build --config RelWithDebInfo --parallel 4
ctest --test-dir build -C RelWithDebInfo --output-on-failure
```

For complete visible/persistence/per-frame QA, configure the existing matching
AVM source/build library with -DAVM_SOURCE_ROOT=/path/to/avm and
-DAVM_BUILD_ROOT=/path/to/avm/build, then build. The core installed-SDK command is:

```sh
python tests/guest_integration.py --sdk /path/to/sdk --build build
python tools/collect_evidence.py --sdk /path/to/sdk --build build
```

The collector writes `evidence.json`, `revisions.json`, and `performance.md` under
the ignored build directory. It collects revision metadata from local checkouts;
the reports are not inputs to the build or tests. This document retains the
summary of the measurement above.

The integration script creates a fresh directory, launches actual ELF and package
guests and runs frame-based input scenarios. The `rpg_integration` target runs
representative guest geometry, all-tile lookup validation and the device scenarios that
watch the frame budget, within 30 seconds. `latest-verification.txt` points to the most
recent run. The collector reads that run and records 8-second avm-prof traces with HTML
reports. Device battle scenarios wait for instrumented input/result readiness with
bounded deadlines rather than spending a fixed 120 million cycles after every action.
The run reports stage and total wall times.
Pause opening, closing, and loading checks verify gameplay behavior and frame time,
without comparing framebuffer contents or prescribing animation steps. Each observed
interaction must finish within one second, and its frames are held to the
[frame budget](#frame-budget-2026-11-28). Display captures remain available for visual review.

Raw evidence for this run is `verification-ior6tcas` under build/. SDK-only users
can execute the LLDB checks, but device per-frame/restart checks are explicitly skipped
without the optional harness.

Limitations: Windows/MSVC and emulated device verified; physical hardware, other
host platforms and audio-enabled workloads remain unverified. The installed SDK's unfiltered visible buffer can be
stale, so full-device QA refreshes it using Ardens advance(0). No VM/toolchain
source changes were made to work around that capture issue.

## Village shop and victory rewards (2026-11-20)

The shipping AVM guest uses RelWithDebInfo and full LTO.

| Resource | Before | After | Change |
|---|---:|---:|---:|
| Saved Game | 256 B | 256 B | 0 B |
| Static RAM, including saved Game | 572 B | 573 B | +1 B |
| Code (`.text`) | 80,451 B | 82,741 B | +2,290 B |
| Read-only data (`.rodata`) | 337,302 B | 337,465 B | +163 B |
| Complete stack bound | 251 B | 252 B | +1 B |

The transient counter request accounts for the RAM byte. The save format remains
version 18. The shop view lives on the stack, and the linker reports a complete
bound within the 256-byte limit.

The existing AVM battle probe recorded identical elapsed cycles between all 33
sampled phase marks before and after the change. The opening enemy decision took
33,938,584 cycles in both builds. Gold is calculated on battle finalization,
outside enemy decisions and ordinary battle frames.

The shop device replay's 16-frame battle exit peaked at 320,669 cycles on both
standard and FXC packages, within the existing 336,000-cycle transition check.

## Overworld encounters

RelWithDebInfo builds measured the following shipping-guest resources. Flash is the
sum of the program sections `.flash`, `.text` and `.rodata`.

| Resource | Before | With encounters |
| --- | ---: | ---: |
| Saved RAM | 256 B | 258 B |
| Other static RAM | 317 B | 319 B |
| Total static RAM | 573 B | 577 B |
| Program flash | 420,529 B | 424,648 B |
| Complete stack bound | 252 B | 251 B |

The three defeat flags fit in the existing flag bytes. `Npc` is 22 bytes and
`NpcPool` is 180 bytes. The normal and FX-C soundscape replays peaked at 308,179
cycles per exploration frame, compared with 309,450 before the change. Over 550 idle
frames at the starting spot, the average fell from 280,210 to 277,658 cycles and the
peak changed from 317,400 to 317,439. A 20-frame Hollow Mine replay with the scout
pursuing the player averaged 239,507 cycles and peaked at 244,854. The exploration
budget is 320,000 cycles at 50 FPS.

The full FX and FX-C gameplay replays peaked at 313,383 exploration cycles.
The separate audio timing replay stopped on a 321,620-cycle exploration frame.

## Exploration optimization round (2026-11-24)

Starting point: RPG HEAD `35fd00d` with the installed AVM compiler rebuilt from the workspace
sources (`-O2 -flto=full`, RelWithDebInfo). Goal: cut exploration frame cost without changing
behavior or static RAM. The baseline was already at the budget: the strict main replay peaked at
319,995 of 320,000 cycles, 126 of 1,419 frames were above 300,000, and the audio timing replay
stopped on an over-budget frame (320,345 at serial 388).

### Method

`tools/profile_frames.py` replays the device scenarios with per-instruction attribution. Two
opt-in environment switches were added to `tests/device_tests.cpp`: `RPG_FRAME_ALL=1` keeps the PC
histogram of every exploration frame (otherwise only the worst frames, serial 74 and 180), which
allows an average per-function and per-line profile over a whole replay, and
`RPG_NO_TIMING_CHECK=1` lets a manual measurement run past an over-budget frame.
Interrupt time lands on whichever guest instruction it interrupts, so a single instruction can
show a spike; averages over all frames are the reliable view. Baseline cost by region, averaged over
1,126 frames of the main scenario (250,639 cycles per frame):

| Region | Cycles | Share |
| --- | ---: | ---: |
| Terrain drawing (45 `draw_overwrite` calls, about 1,100 cycles each) | 67,716 | 27% |
| Overlay passes (gusts, birds, ambient creatures) | 27,839 | 11% |
| Display submission | 23,215 | 9% |
| Chunk stage traversal and handlers (gameplay, tiles, dialog, NPC dispatch) | 48,545 | 19% |
| Tile window reload | 12,961 | 5% |
| NPC begin, update, movement, interaction | 29,497 | 12% |
| Actor drawing | 11,601 | 5% |

The chunk traversal was the largest guest-controlled cost. Every frame, each of the four stages
recomputed the window's chunk bounds, read two row-span bytes per row from program memory, and read
a 24-bit function pointer for every chunk in the span, empty or not. A program-memory read costs
about 300 cycles and an ordinary instruction about 40.

### Changes

1. **Chunk plan** (`src/chunk_dispatch.cpp`, `src/runtime_workspace.h`). The runtime workspace now
   holds a `ChunkPlan`: per stage, the window's chunks that have a handler, as byte distances from
   the window's first chunk. It is keyed by area and cache origin and rebuilt only when that key
   changes (and the chunks differ). The rebuild reads one 8-byte record of four 9-bit occupancy
   masks per block (compile time, per chunk) and one 7-byte ordered list per occupied stage.
   Handlers are still read from the dense ROM function tables by index, in the same chunk order,
   with the same teleport short-circuiting.
2. **Tile window reload skip** (`src/world.cpp`). `reload_tile_cache` keeps the window when no
   `set_tile` edit has been flagged since the last reload, the area is unchanged, and the origin
   is where the reload would put it. A one-byte `tile_area` in the workspace records the window's
   area. Every window change goes through `set_tile`, so the skipped reload would have produced
   identical bytes.
3. **`game_new` out of line** (`src/game.cpp`). The plan code changed the inlined frame of
   `update_visible_world` by two bytes, which pushed the battle probe guest `m17_battle_probe`
   (whose `setup` inlined `game_new`) from 254 to 258 bytes of stack. Outlining `game_new` brings
   that probe to 240.

Both caches are exploration-lifetime state in the workspace. A battle overwrites the workspace,
so `world_reclaim_workspace` and `world_place` clear `chunk_plan.area` and `tile_area` before any
traversal or reload (a lost battle returns to the title and re-enters through `world_place`,
not through reclaim).

### Results

Static RAM is unchanged: the exploration share of the 270-byte workspace grows from 131 to 166
bytes (104 bytes remain free for exploration-only state) and the union stays the battle search's
size.

| Resource (shipping guest) | Before | After | Change |
| --- | ---: | ---: | ---: |
| Static RAM (saved 265 + ordinary 456) | 721 B | 721 B | 0 |
| `.text` | 128,893 B | 129,531 B | +638 B |
| `.rodata` | 384,463 B | 414,387 B | +29,924 B |
| Complete stack bound | 254 B | 254 B (complete) | 0 |
| `m17_battle_probe` stack bound | 254 B | 240 B | -14 B |

The `.rodata` growth is the compile-time chunk tables: 8 bytes of occupancy per chunk
(2,033 chunks, 16.3 KB) and one 512-entry list table per area (3.6 KB each, 14.3 KB).
`rpg.arduboy` grows from 274,494 to 280,787 bytes.

Exploration frames, main device replay, ordinary stepping (cycles; budget 320,000):

| Metric | Before | After |
| --- | ---: | ---: |
| Mean | 258,394 | 223,147 |
| Median | 274,316 | 236,656 |
| 95th percentile | 307,602 | 268,427 |
| 99th percentile | 312,460 | 284,873 |
| Maximum | 319,995 | 307,658 |
| Frames above 300,000 | 126 | 2 |
| Frames above 310,000 | 35 | 0 |

FXC stepping gives the same distribution (mean 223,133, maximum 307,658). Over 1,418 frames with
identical area, player, camera and actors the mean saving is 35,337 cycles per frame, and the
mean render cost differs by 247 cycles, so the saving is not from different content.
Strict (asserting) replays: main 319,995 to 307,658 for both normal and FXC, sounds replay
317,498 to 298,945. The audio timing replay no longer stops on an over-budget frame during its
40-second idle phase (before: 320,345 at serial 388). It still fails afterwards with "Orrin did not
open his topics", which also happens on the baseline when the budget check is disabled.

Device workload rows (average / worst cycles, normal; FXC is within a few cycles):

| Workload | Before | After |
| --- | ---: | ---: |
| idle_grove | 288,710 / 303,353 | 249,152 / 263,511 |
| pixel_scroll | 273,909 / 281,975 | 239,599 / 246,701 |
| dense_collision | 278,504 / 290,740 | 235,883 / 259,297 |
| millcross_well | 253,782 / 266,638 | 223,167 / 245,964 |
| millcross_orchard | 235,786 / 249,343 | 217,214 / 235,539 |
| millcross_smithy | 235,067 / 240,885 | 196,785 / 201,124 |
| hollow_mine_mouth | 220,892 / 226,335 | 180,576 / 183,684 |
| hollow_mine_camp | 209,169 / 227,246 | 171,299 / 176,376 |
| cave_music | 200,379 / 205,322 | 164,446 / 171,273 |

The orchard row also shows 10,000 more render cycles than before: the workload's frames land on a
different animation phase, which the matched-frame comparison above separates out.
Average region costs: tile reload 12,961 to 4,231, gameplay stage 15,497 to 7,757, tile stage
8,643 to 2,887, dialog stage 11,366 to 4,839, NPC dispatch 13,039 to 6,440.
Fade, battle-transition and pause intervals (320,500 to 329,000 cycles) did not change: they are
50 Hz presentation intervals with jitter, checked against 336,000, and `pause_open` (328,968) is
the one that overruns the period.

The remaining worst frames (307,658 at serial 540, 306,032 at 1,037) are the harness's own
jumps: the frame that moves the player, so the chunk plan rebuilds (about 9,000 cycles), the window
reloads (about 13,500), the player is ejected from terrain and an NPC retires and is cast in the
same update (the NPC work alone is about 85,000). Steady frames now peak near 287,000.

### Equivalence evidence

* All 27 native tests pass, including the chunk-window trace test and the 16,120-frame
  NPC continuity run.
* `rpg_integration_full` passes (normal and FXC strict replays, sounds, battle, shop, persistence,
  geometry), run twice on the changed code.
* A host golden-trace probe (kept in the session scratchpad, not in the tree) drives
  `game_update` with seeded random walks, A presses, area jumps to map edges and tile edits, and
  hashes all simulation state (`Game`, camera, tile window, admission list, foot cache) after every
  frame. Six configurations (up to 600,000 frames, 3,039 distinct windows, 4.3% of frames with
  edited tiles, and a variant that overwrites the whole workspace with junk and calls
  `world_reclaim_workspace` as a battle exit would) give identical hash streams on the baseline
  tree and the changed tree.
* The guest's allocated sections were compared byte for byte before and after the final formatting
  pass, and the stack bound is complete (0 analysis gaps) in every guest link. The final build removes
one change that measured neutral (a `memmove` in `retire_slot`: the slot scan, not the copy,
dominates a retirement); the full device, native and golden checks were repeated without it.

### Experiments that failed

* Caching the 24-bit handler pointers in the workspace made the link-time stack bound
  incomplete ("unresolved indirect call target", 15 gaps): the analysis proves indirect calls only
  through immutable tables. Byte-offset reads from the table fail the same way. The plan therefore
  stores chunk distances and keeps reading the tables.
* The first plan rebuilds cost far more than the traversal they replaced: a four-stage append loop
  took about 35,000 cycles, a per-row mask walk about 33,000, per-stage pointer passes about
  50,000. The generated code spends about 40 cycles on each of the hundreds of instructions that
  nested bounded loops compile to. Precomputing the per-block masks and ordered lists at compile
  time makes the rebuild about 9,000 cycles.

### Opportunities not taken

Needing RAM in the exploration share of the workspace (104 bytes free, no static RAM growth):

* A per-slot copy of the NPC definition fields that run every frame (sprite row, period, pause,
  walk, leash, talkable; about 64 bytes, keyed by identity). The definitions live in program
  memory, so each lookup is a pointer read plus a field read, about 650 cycles. Drawing, updating
  and `leashed` perform them every frame for every NPC; estimated saving 4,000 to 6,000 cycles in
  busy windows. It needs the slot index in `leashed`/`step` and invalidation when slots compact.
* A per-window flag that the visible tiles contain no `TILE_OUTSIDE` (1 byte), invalidated by
  `set_tile`, so `draw_tiles` can skip the sentinel compare and branch for 45 tiles: about 3,000
  cycles. Maps are not guaranteed to be fully painted (the generator fills unpainted cells with
  255), so the flag has to be computed, not assumed.
* The ambient creature pick per visible chunk (about 4 bytes each): about 2,000 cycles.
* The tileset id of the current area (1 byte), which saves the area compare chain at about ten
  call sites: about 1,400 cycles, but it must follow every write of `game.area`, including the
  device harness's.

Needing new static RAM in the saved `Game`: the definition cache above as fields of `Npc` would be
eight bytes per slot (64 bytes), which only matters if the 104 workspace bytes are needed
elsewhere.

Needing no RAM:

* Use the workspace camera in `protected_view` instead of calling `game_camera()` for every
  enemy and every offer (about 1,500 to 2,000 cycles each). It requires proving the camera is
  current at every call, and several native tests set the player without a reload.
* Link-time support for proving a RAM function-pointer array (a callee-set annotation) would let
  the plan hold handler pointers: about 5,000 cycles per frame in flash reads and index arithmetic.
* Shrink the new tables: sharing one list table across areas with row and column kept in one byte
  saves 10.8 KB of flash for about 1,300 cycles per frame; packing the four masks into 5 bytes per
  chunk saves 6 KB.
* NPC lifecycle events (see below). `plan_yield` and `player_can_detour` never ran in any
  replay, so their cost is not measured.

### NPC lifecycle frames

Measured on the replays (per-instruction traces of every lifecycle frame) and a host census of
1.8 million random-walk frames:

* Retiring one NPC adds about 7,300 to 9,500 cycles to the NPC begin region: the out-of-cache
  decision path (cache, protected-view and policy checks) plus `retire_slot` itself, about 2,200
  with its occupied-prefix scan (about 1,100) and slot compaction.
* Admitting one NPC adds about 17,000 to 20,000: `offer_candidate` 7,500 to 10,800 (a
  `game_camera()` call, the definition reads, two collision checks and the sorted insert) plus
  `cast_npc` 9,300 to 9,700, plus the new actor's first update.
* The worst replay frames (serials 540, 493, 253, 708, 911) retire two or three NPCs at once
  because the harness moves the player more than 100 tiles inside one area without `npc_reset`.
  With the plan rebuild (about 9,000), window reload (about 13,000) and overlap repair (about
  15,000) they reach 280,000 to 309,000. A real teleport clears the pool with `npc_reset` (no
  compaction) behind a fade, and walking moves the window at most one tile per frame.
* Walking frames: 0.42% have a lifecycle event, 68 of 1.8 million (0.004%) have two or more, and
  none has four. The busiest steady window peaks near 287,000, so one admission leaves it near
  307,000, an admission with a retirement near 316,000, and two admissions would exceed 320,000.
  Scene entry admits every candidate in one update on purpose, behind a black screen.

Options: capping casts at one per frame outside scene entry (and, if wanted, retirements)
bounds the multi-event frames at the price of a one-frame delay in appearance or removal and
changed tick-level timing; it leaves the single-event cost alone.

#### Behavior-neutral savings (measured)

Three candidate savings were implemented and measured on the all-frame instruction traces
(RPG_FRAME_ALL, 1,125 frames of the main scenario):

| Change | Effect | Kept |
| --- | --- | --- |
| `cast_npc` reads the `NpcDefinition` once (`memcpy_P` of 11 bytes) instead of one program-memory read per field | `npc_end` per admission 7,241 to 6,778 cycles (-463); jump frames -442; `.text` -70 B | yes |
| `retire_slot` with a pointer scan, one `memmove` and a `memset` | single-retire frames +1,072 cycles in the NPC begin region (measured together with the camera key below, which can only lower that region) | no |
| `protected_view` uses the workspace camera when a key (player position and map size) shows it is current | `cache_reload` +791 per frame to store the key; `npc_stage_begin` unchanged (`protected_view` ran in only about 7% of frames); mean +1,288 per frame with the retire change | no |

The workspace camera alone is not exact: `repair_player_overlap` ejects the player after the
reload without refreshing it, and native tests move the player directly, so a plain "camera is
current" flag failed `npc_index`; the key version is exact but costs more than it saves. The
retire rewrite is slower because the SYS block moves and the record-sized pointer steps cost
more than the field copies they replace for the one- or two-slot shifts that occur.

With the cast change alone the main replay's mean is 223,147 to 223,032, its worst frame
307,658 to 306,628 (both within the noise from interrupt alignment), strict sounds 298,945
unchanged, static RAM 721 B unchanged, stack bound 254 B. An admission's NPC cost is still about
17,000 to 19,000 cycles: the remaining time is spread over many small lines (the free-slot scan,
the offer's collision checks, the sorted insert) with no further single saving above 500 cycles.

### Tile window scrolling: doesn't work (2026-11-24)

Result: **doesn't work**, reverted. The idea was to keep six of the window's seven rows when the
origin moves one tile up or down (one `memmove` of 66 bytes and one 11-byte row read) instead of
reloading all seven rows. It was exact: a native test compared the window with a full reload after
every pixel of walks in all eight directions along every map edge (1.2 million checks, and three
different broken versions of the scroll each failed it), the host golden traces were identical,
and all 27 native tests, the strict replays and the stack bound were unchanged.

It did not pay for itself:

* Only vertical steps can scroll. A sideways step needs a program-memory read per new tile, seven
  of them, which costs as much as rereading the rows, so it reloads in full.
* A vertical crossing frame's reload fell from about 14,200 to 10,850 cycles, not the 8,000
  hoped for: the camera, the area lookup and the setup code stay.
* The extra code in `reload_tile_cache` raised the cost of every unchanged frame by 160 to 700
  cycles depending on how it was written. The version that avoided that moved the loading out of
  line; that also made the unchanged frame cheaper than before (4,177 to 3,877), but it added about
  900 to 1,500 cycles to each sideways crossing frame, because the call and a second check are
  paid on top of the same reload.

Final measurements (device walks of 96 frames, 6 tile crossings; cycles, before / after):

| Workload | Average | Median | Worst |
| --- | ---: | ---: | ---: |
| walk_north | 228,629 / 228,119 | 226,263 / 225,601 | 292,899 / 289,564 |
| walk_south | 235,566 / 235,040 | 230,795 / 230,471 | 272,078 / 271,596 |
| walk_east | 262,391 / 262,178 | 263,929 / 263,337 | 292,911 / 294,454 |
| walk_west | 240,318 / 240,059 | 238,756 / 238,505 | 281,345 / 282,293 |
| pixel_scroll | 239,599 / 239,043 | 239,655 / 239,344 | 246,701 / 246,205 |
| Whole main replay (1,804 frames) | 227,012 / 226,472 | 237,606 / 237,032 | 306,628 / 307,322 |

Strict replays: main 307,322 (was 306,628), sounds 300,066 (was 298,945). The average and
median gains (0.1 to 0.25%) come mostly from moving the loading code out of the hot function, not
from scrolling, and the whole-replay worst frame and the horizontal walks' worst frames got
slightly worse. The change also added 294 bytes of `.text`. The walking workloads and a median column
for the workload summary were added to the device harness for this measurement and were reverted
with the rest; they are worth re-adding if scrolling is revisited.

### Reproduce

```sh
cmake --build projects/avm_rpg/build --parallel
python3 projects/avm_rpg/tools/profile_frames.py --artifacts projects/avm_rpg/build/artifacts \
  --build projects/avm_rpg/build --sdk build/avm-sdk-install \
  --dwarfdump build/llvm-build/bin/llvm-dwarfdump --output <fresh dir> --mode normal --frame-only
RPG_FRAME_ALL=1 python3 projects/avm_rpg/tools/profile_frames.py ... --mode normal   # all-frame profile
```


## Cutscene frames (2026-11-28)

A cutscene frame has the exploration budget of 320,000 cycles at 50 FPS, and the device suite
holds every one to it. The heaviest scene is the endless summoning at the end of the opening: the
room's tiles and ambient effects, the hooded figure and up to four creatures, nine orbiting motes,
six cascading sparks, bursts, arrivals and the A button, with the song and sound effects playing.

| Version of the summoning | Average busy cycles | Worst frame |
| --- | ---: | ---: |
| 16x16 particles, eight sparks, five creatures | about 295,000 | over 320,000 |
| 8x8 particles, tile window reloaded only when the view crosses a tile | about 266,000 | 318,901 |
| Also six sparks, four creatures, shifts in place of signed divisions | about 242,000 | 285,916 |

The averages come from 10-second `avm-prof` windows of the shipping guest. The worst frames are
from the device story scenario; the last row ran the summoning for 120 emulated seconds. Sparks
and motes are the cost to watch in a new scene: with 16x16 sprites, the swirl and the cascade
took about a third of the frame between them.

The scene's state is 263 bytes of the 270-byte runtime workspace. Cutscenes add one byte of
static RAM and leave the complete stack bound at 236 bytes.

### Scenes of Rubbings and Cold Iron (2026-12-09)

Three more scenes use the same stage and have no creatures or magic crowds: the rubbing at a burned
mark, Ulf's forging, and Anselm carrying the copies out. The worst frames of the device suite, which
include the exploration frame before each scene, the fades and the dialog panels over the scene:

| Scene | Frames | Average cycles | Worst frame |
| --- | ---: | ---: | ---: |
| Rubbing (the ruin's mark, with its line before the strokes) | 425 | 136,117 | 300,858 |
| Forging (Ulf, five blows, sparks) | 457 | 117,443 | 306,707 |
| Copies (the conversation, quest panels, and the scene: the room, the walk across the court, the abbot) | 3,379 | 73,530 | 305,359 |

The worst frames match the opening's 297,406, so they are the world's, not the scenes': the frame
that fades the world out and the frame with a dialog panel over the scene. The copies scene's walk
across the court scrolls the outdoor map for about nine seconds, one tile window reload for each
tile crossed, and costs no more than its dialog frames. The decal that shows a
mark is four overlay sprites drawn under the actors. The stage grew by three bytes for it, within
the share of the runtime workspace that the battle fixes, so static RAM stayed at 809 bytes, and the
complete stack bound stayed at 254 bytes. The 216 world flags still fill 27 bytes.

### A cutscene starts on its own frame (2026-12-14)

The rubbing scene's longest frame was 319,739 of 320,000 cycles. It was the exploration frame
that stepped onto the mark, followed in the same frame by `story_cutscene_due` and the fade out
of the world. The Chains Below added a check to `story_cutscene_due`, a branch to
`story_cutscene_played`, about 3 KB of code and 3 KB of read-only data, and the layout moved a few
instruction streams across flash-fetch boundaries. That frame cost 666 cycles more and went over the
budget at 320,405. A profile of the frame by guest PC put the exploration work at about 198,000
cycles and the fade out, with the start of the scene, at about 120,000.

`play_cutscene_from_exploration` now calls `input_wait_frame` first, so the fade out starts on the
frame after the one that found the scene. The scene starts one frame (20 ms) later, behind a frame
that has nothing else to wait for. The rubbing scene's longest frame fell to 214,881 cycles. The
forging scene's (309,221), the copies scene's and the other measured workloads did not change by
more than the code layout's noise.

### The Chains Below scenes (2026-12-14)

The two scenes of The Chains Below show their events, so they place more actors and props than the
other scenes: the descent has a hoist scene with Hale hauling at the winch, then the mine with a
drawn cage on its chain, the traveler, two goblins and a brute; the reunion has Marit, a pile of
chain, the cage and its rise, and the surface meeting. The device suite's `chains` scenario
plays both, with the dialog panels, from the exploration frame that asks for the scene:

| Scene | Frames | Average cycles | Worst frame |
| --- | ---: | ---: | ---: |
| Descent (hoist, cage drop, goblins and brute walking in) | 1,035 | 135,163 | 224,422 |
| Reunion (Marit, the ride up, Hale at the hoist) | 1,123 | 94,597 | 220,987 |

The fade out of the world before each scene is a marked transition frame (345,732 and 381,448
cycles) and is not in the worst frames. The cage and the chain pile are drawn by hand, like the
dragon: a black plate, white rails and posts, and a chain whose rungs are drawn only while the chain
is inside the view. The cage is about twenty draw calls and the chain pile ten, so a scene that holds
the cage, three actors and the map stays at about 70% of the budget.

### Screens follow one another from black (2026-12-14)

A scene ends on black, and so does a battle. The world used to fade in after each, and fade out
again if a scene or a battle followed at once: a scene that started a fight showed the world for
eight frames between them, and so did a fight that ended in a scene. `fade_world_out` now does
nothing for a world that is already hidden, and the reveals after a scene, a victory, and a teleport
wait for a scene or a battle that is asked for. The device suite's `chains` scenario counts the
times that the screen returns from black between the descent and the fight, and between the victory
and the reunion: each is one. The scenes no longer end with a bright frame after their fade out
either (the descent and the reunion each held one while they waited for their last actors). The
change costs one byte of static RAM (826 bytes in the shipping guest, from 825) and no stack, and the frames
between screens got shorter: the descent's transition frame (the work between the scene and the
battle) is now the only long frame there, at 478,327 cycles, behind a black screen.

### The mirror room and the wagon (2026-12-14)

The Hungry Mirror's room draws its beams from a table built at compile time, one picture per
arrangement of its eight bits of state, and The Moon Hunt paints its wagon into the south road. The
device suite's `mirror` and `moon` scenarios walk both and play their scenes:

| Workload | Frames | Worst frame |
| --- | ---: | ---: |
| Mirror room, the solving turn | 15 | 231,914 |
| Mirror room, solved, walking east, south, west and north | 80, 48, 80, 48 | 267,377 / 267,446 / 247,684 / 282,139 |
| The girl's scene in the house | 689 | 308,886 |
| The wagon scene (the wolves circling, the traveler walking in) | 705 | 249,984 |
| South road beside the wagon and its trader, walking south and north | 48, 48 | 273,046 / 260,716 |

The room's worst frame is the walk north, at 88% of the budget, with all of the beams in view. The
scenes cost no more than the other cutscenes (the forging scene's worst frame is 309,352 cycles).
The fade out of the world before each scene is a marked transition frame.

The scene at the wagon found a fault that the native tests could not: the exploration loop
refreshes the world between a scene and the fight that it starts, with the traveler still in the
wagon's region, and the region's handler asked for the scene again. A stale request would have
played the rubbing scene, which is what `story_cutscene_due` falls back to, after the victory. The
handler now waits while the fight is pending, and the story test refreshes the world there. Static RAM is 827 bytes in the shipping guest (from 826) and 835 in the QA
guest, with 335 saved bytes (from 334), and the complete stack bound is still 256 bytes. The extra byte is the flag ledger, which
the six flags of the two quests grow to 313 bits.

### Stonehaven's trades (2026-12-14)

The apothecary, cooperage and study each gained a resident (Alys, Nim and Orrin), and the
apothecary a shop. The device suite's three-companion scenario walks the party three tiles into each
room after the Archive:

| Room (three companions walking north) | Frames | Worst frame |
| --- | ---: | ---: |
| Apothecary (Alys behind the counter) | 48 | 254,970 |
| Cooperage (Nim, cast as the party walks in) | 48 | 273,565 |
| Study (Orrin, cast as the party walks in) | 48 | 267,833 |

The cooperage and study are the heavy rooms because Nim and Orrin stand beyond the first view and are
cast as the party reaches them; the Archive with the same party costs 258,859. None of the rooms
nears the budget. Worst frames elsewhere moved with the layout of the code, in both directions, and
not with the residents: against the run before this change, the road in from the gate rose from
306,495 to 308,893 cycles and the abbey's refectory from 293,225 to 301,430, while the market
street fell from 275,852 to 267,800, the banks from 248,876 to 241,784 and the meadow of the marks
from 241,916 to 220,819. The longest frame measured is still the forging scene's, at 309,580
(unchanged), and the gate road is the second, 11,107 under the budget; every other workload moved by
less than 700 cycles. Their talk is a `village_talk` case each, and Alys's is `apothecary_serve`, so the
`story_talk` chain is as it was.

The shop's stock became a bitmask (`shop_requested` grew from a flag to a `uint8_t`, which is the
same one byte of static RAM), and `ShopUi` gained a one-byte `stock` in the stack frame of
`shop_screen`. Static RAM is unchanged (826 bytes in the shipping guest, 834 in QA), the saved bytes
are 334 as before, and the complete stack bound of every image is as it was (256 for the QA image).
The three identities move the enemy identities up by three, which the fixture limit
(`RPG_NPC_ID_LIMIT=68`) absorbs. A capture of each room and of the shop screen on the guest shows the portraits, names
and one-line boxes, and the list with two rows under an "Apothecary" title.

### The wilderness (2026-12-19)

Fifty-one spawns (65 to 115, `src/logic/wilderness.h`) widened the flag set from 428 to 479 bits, a
fifty-fourth to a sixtieth byte. Static RAM is 854 bytes in the shipping guest (from 848) and 862 in
QA (from 856), and the complete stack bound is still 256 bytes in both.

The first build failed the device suite twice. The load of a save scans every spawn that the world
remembers (`defeated_respawnable`, one `get_flag` call of about 1,400 cycles each), and 51 more
spawns pushed the load frame to 655,078 and 707,637 cycles, past the 640,000 that a marked
transition may take. The wilderness's defeat bits are one run, so that scan and the
respawn reset (now Malrec's practice) now read and clear them sixteen at a time (`read_bits`, `write_bits`), and the load
is back inside the limit. The second failure was an exploration frame of 324,088 cycles on the
headland path with three companions, where a patrol, a hunter and a wanderer share the view. Moving
`HeadlandRoadGhost` east (to (111, 44)) cleared it. The worst device frame is still the knight's
scene at 316,664 cycles (99.0%). The device suite takes 22.4 s. The `wilderness` device scenario walks nine
stretches with the whole party (Venlor road, keep lawn, both halves of the east road, the east meadow,
the fork, the lake shore, the south road and the far north), and none meets a fight. The worst frames
are the far north's at 313,198 cycles (97.9%), the Venlor road's at 309,129 and the east meadow's at
306,027. The first east road walk found 327,672 cycles with five groups sharing the three-by-three
chunks around it, so `StonehavenNorthBrute`, the east meadow's mushrooms (then at the orchard's edge)
and `NortheastSnakes` were moved to leave at most four in any block.

### The ring around Venlor's castle (2026-12-20)

Fifteen four-creature groups (spawns 116 to 130) and five tougher enemy presets (§6.2's Venlor
kin) widened the flag set from 479 to 494 bits, a sixtieth to a sixty-second byte (359 saved bytes).
Static RAM is 856 bytes in the shipping guest, 864 in QA and 857 in the debug guest (from 854 and
862 in the first two), and the complete stack bound is 256 bytes in all three. The device suite takes 24.6 s
(the `wilderness` scenario, at 23.1 s, is now its longest).

**What a creature costs.** The first placement put six groups on the west bank near the bridge, and the
Venlor road walk with three companions averaged 321,599 cycles with a worst frame of 401,987, 43 of
95 frames over budget. A sweep of 61 standing positions across the west bank (40 frames each) put the
average at 206,000 cycles with nothing in view, 211,000 with one group, 243,000 with two, 257,000
with three and 274,000 with four, with worst frames up to 60,000 above the average. A frame trace of a position at the bridge (18 frames
over 310,000) put the cost in `update_visible_world` (45,700), `draw_tiles` (39,700),
`draw_actors` (29,900), `explore` (26,200), `step` (20,200), `companions_update` (12,300) and
the ambient effects (about 20,000), with the chunk dispatch itself only 17,800: an active creature
costs for its drawing, stepping and collision, not for its site. Making four of the groups stand
still changed the average by under 1% (321,599 to 318,908), so a standing group costs what a
wandering one does. A change of the enemy and NPC sites to run in the NPC stage alone (the only stage
that consumes their offers) changed no cycle count and was dropped.

The ring therefore keeps at most three groups in any 11-by-7 view (the tile cache) west of the
river and four in the castle's ground (where the base frame is lighter: 199,000 in the courtyard
with three companions), and none in the river corridor, which the toll guard, the road patrol and
the lake's ghosts fill. Density by that measure is highest at the bridge: 19 spawns lie within 25
tiles of it, against 15 around the most crowded place elsewhere, and the content test holds the
lead. The `wilderness` scenario's eight ring stretches (the courtyard road, the south corridor,
the courtyard, the lawn, the north cliff, the west road, the fork and the river bank) cost an
average of 198,955 to 254,253 cycles and a worst of 309,058, with the existing walks at a worst
of 313,457 (far north) and 310,559 (Venlor road).

The load of a save is as it was: the wild defeat run is still read sixteen bits at a time. The
integration run failed once on the battle scenario, whose pause-menu check pressed A and B for
exactly one frame (320,000 cycles): the extra sites shifted the frame clock, so no frame sampled the
press. The press now lasts two frames.

### Isolde and the companion records (2026-12-14)

Each dismissed companion's record grew from 12 to 16 bits, so that it keeps the experience toward
the next level, and Isolde added a seventh. The flag set went from 313 to 353 bits, a fortieth to a
forty-fifth byte: static RAM is 832 bytes in the shipping guest (from 827) and 840 in QA (from 835),
with 340 saved bytes (from 335), and the complete stack bound is still 256 bytes in every image.

The first build of it failed the device suite. `FlagSet::read_bits` read a run one bit at a time
through `get_flag`, and a call on the guest costs about 1,400 cycles, so the load of a save spent
`companion_records_valid` on 112 calls (72 before). The load frame rose from 588,565 to 643,709
cycles, past the 640,000 that a marked transition may take. `read_bits` and `write_bits` now work on
whole bytes, so a run costs the same at any width. The save's load frame fell to **510,744** cycles
(78,000 below what it was before this change), and every user of the runs (the sliding blocks, the
mirror room, the lights-out board, the companion records) is cheaper. `tests/test_flags.cpp` holds
both to a bit-by-bit reference at every position and width, past the end of the set included.

**Recruiting against declining.** The release's balance check, with the simulator
(`tools/simulate_balance.py`; `isolde` is now a member there): level-6 Alden with Hunter's Blade,
Leather Jerkin and Moon Shard, Garrick at level 5, and Isolde at level 4, the first-hire level for a
traveler of level 6. On three ordinary boards (a skeleton, a zombie and a bat; a brute, a goblin and a
beetle; a brute with three goblins), across all 50 traveler class pairs, the party that declines her
wins 100%, 100% and 99% on average (95% in its worst pair), and the party that recruits her wins 100% of
all three. A veteran with two brutes is 20 of 20 either way, so declining her locks nobody out of a
fight. Against the hardest board tried, two golems and a ghost on the ruined wall, her third body is the
difference. Wins in 20 battles, at 30,000 positions a choice:

| Traveler's class pair | Without Isolde | With Isolde |
| --- | ---: | ---: |
| Step / Strike | 1 | 18 |
| Leap / Shoot | 12 | 20 |
| Charge / Reach | 7 | 20 |

The device suite's `isolde` scenario plays the offer in her room (level 7 traveler, so the first hire
is level 5), walks the street with her following, and speaks to Dunn in the carriers' hall:

| Workload | Frames | Worst frame |
| --- | ---: | ---: |
| The offer, the announcement and the dialog in her room | 279 | 226,092 |
| The street with Isolde following, walking south and north | 48, 48 | 245,787 / 247,475 |
| The carriers' hall, both conversations | 483 | 230,921 |

The scenario adds under a second to the suite (25.5 s in all, 24.7 s before). The longest frames
are as they were: the forging scene at 309,352, the girl's scene at 308,886, and the gate road with
three companions at 308,869 (from 308,893). A first hire's level (`companion_first_level`) and the
record's experience bits add a few instructions to the recruit and the dismissal, which are dialog and
menu frames.

### The ford and the orchard (2026-12-15)

The Serpent of the Ford and The Briar Queen add two fixed characters (Piers and Tessa), two
actorless fights, two scenes and the finds and chest of the two places. Static RAM is 834 bytes in
the shipping guest (from 832), 842 in QA (from 840) and 886 in the probe image, with 342 saved bytes
(from 340), and the complete stack bound is 256 bytes in every image of the game (QA included). The
stack needed a fix: the new talks pushed the QA and probe images to 258 and 257 bytes, and
`ambient_drip` (`src/ambient.h`) is now `always_inline` on the guest, which gives back the bytes.
Inlining `bridge::accept` in `src/quests/shorter_road.cpp` instead moved the longest path to 257
through `fallen_oswin`, so that was reverted.

The device suite's `lowland` scenario plays both scenes from the pending flag, follows the scene
into the fight with one fade in, wins the fight, and walks away along the road that the traveler
takes (from the ford a step south and then west along the south bank to the bridge, from the
orchard gate south):

| Workload | Frames | Worst frame |
| --- | ---: | ---: |
| The ford's scene, from the pending flag to the fight | 642 | 260,350 |
| After the ford's fight, one step south and 48 frames west with Piers and Bram in view | 48 | 283,083 |
| The orchard's scene, from the pending flag to the fight | 408 | 213,442 |
| After the orchard's fight, 48 frames south | 48 | 222,249 |

The scenes cost less than the other cutscenes (the forging scene's worst frame is 309,486 cycles in
this run, 309,352 in the last). The fade-out frames that begin each scene are marked transitions of 510,788 and 464,812
cycles, under the 640,000 that a transition may take. The suite takes 27.7 s in all (24.8 s before
the scenario, which takes 3.1 s of it), still under 30.

**Two findings that changed the design.** The first device run failed on an over-budget frame of
326,649 cycles, one frame of the walk south from the ford. The trace named two causes:

- *Piers walked.* After the fight his policy site changed from the rock to the bench in the same area,
  so the NPC system made him walk (`NPC_TRAVEL`), and a walking NPC costs about 20,000 cycles
  more on every other frame than a standing one (the collision stage went from about 85,000 to about
  105,000 cycles on the frames that he stepped). Besides the cost, the way from the rock to the bench
  crosses water. Piers now stays on the rock until Hamlin has paid (`FLAG_FORD_REPORTED`) and
  is at the bench from then on. The change happens while the traveler is in the village, so no walk
  is seen, as in the earlier case of Jory. The bench's find follows the same flag.
- *The beetle of the east meadow.* The frame remained over budget at 326,847 cycles with Piers
  standing: it is the frame in which the beetle at `EastMeadowBeetle` (54, 35) is admitted, while
  Piers leaves, with a tile-cache reload (16,000 cycles against the usual 4,000) on the same frame. The
  per-PC profile against the frame before it adds `npc_stage_end` (+9,400), `step` (+9,600),
  `site_clear` (+5,000), `terrain_clear` (+4,600), `update_pursuit` (+4,100), `leashed` (+3,800)
  and `reload_tile_window_clamped` (+9,300). The beetle and its place are older than this change. **This
  frame is not fixed.** It occurs only on the walk straight south from the ford along tile column 51
  (player pixel (816, 498)), which is not the traveler's road to Hamlin, and a traveler who takes the
  road west does not meet it. Two standing NPCs, Piers and Bram, are in view of that frame. I did not
  isolate how much of the 6,800 cycles over budget is Piers's: an attempt to send him to the bench
  left him in view. The scenario therefore measures the road west.

A capture of each scene on the guest shows the boat, the snake and the slime at the ford, Piers's
words over his portrait, and the orchard's spider and mushrooms with Tessa's portrait. The longest frames
elsewhere are as they were (the gate road with three companions at 308,538, the girl's scene at
309,199).

### The Bell of the Dead (2026-12-15)

The Bell of the Dead adds three fixed characters (Cuthbert's new sprite, Jerome and Wilfrid), an
actorless fight with its scene and farewell, a garden fight with a lowland ghost and slime, the
workshop's table, the guest house's pillow and six equipment sources. Static RAM is 837 bytes in the
shipping guest (from 834), 845 in QA (from 842) and 889 in the probe image (from 886), with 345
saved bytes (from 342: three more flag bytes for four flags and Cuthbert's 16-bit record), and the
complete stack bound is 256 bytes in every image of the game (QA included), with no change to
the code to hold it. The suite takes 28.3 s in all (the `graveyard` scenario takes 9.9 s of it, in
parallel with the others), under 30.

The device suite's `graveyard` scenario plays the scene from the pending flag, follows it into the
fight with one fade in, wins the fight, and follows the victory into the farewell from black with one
fade in and no word before it. It runs twice. The first pass has the quest asked and the sound on; the
second has it unasked, so the quest starts after the farewell, with a notice that offers tracking,
and has the sound turned off on the Audio screen first:

| Workload | Frames | Worst frame |
| --- | ---: | ---: |
| The scene, sound on, from the pending flag to the fight | 1,025 | 291,880 |
| The farewell, sound on | 580 | 239,113 |
| After the fight, 48 frames south, sound on | 48 | 190,233 |
| The scene, sound off | 1,024 | 252,541 |
| The farewell, sound off | 578 | 289,043 |
| After the fight, 48 frames south, sound off | 48 | 181,456 |
| Three companions walking west past Ambrose at the graves | 48 | 209,536 |
| Three companions walking east along the garden path with the ghost in view | 80 | 258,079 |
| Three companions in the workshop, walking north toward Jerome | 48 | 210,940 |
| Three companions in the infirmary with Cuthbert and Wilfrid | 48 | 237,543 |

The scene runs for 1,025 frames (the bell swings throughout) and its worst frame, 291,880 cycles,
is 91.2% of the budget, lower than the worst frames of more than a dozen other workloads, such as
the forging scene (312,320) and the girl's scene in the mirror room (309,585). The fade-out frames that begin each scene are marked transitions of 499,109
cycles at most. The farewell's worst frame is higher with the sound off than with it on (289,043
against 239,113). I did not isolate why: both passes stay under the budget, and the second pass
begins from the world that the first one left.

**A finding in the dialog.** With the sound off, the device run still showed the audio hardware
running during the scene. It was the typing blips: `reveal_letter` (`src/dialog_overlay.cpp`) called
`avm_audio_tone` for every letter whatever the Audio screen said, and a tone starts the audio
hardware, which the Enable toggle had stopped. Every other effect goes through `sfx_play`, which is
silent when the sound is off or the SFX volume is zero; the blip now has the same condition.
The scenario asserts that the audio hardware never runs from the grave to the farewell with the sound
off, and that effects play with it on.

A capture of each scene on the guest shows the ghost rising behind the stone, the bell above it,
Ambrose's words over his portrait, and the honor guard coming in from the east, and the farewell shows
the ghost and the bell leaving. The longest frames elsewhere are as they were (the forging scene at
312,320, the bridge approach at 310,680 and the gate road with three companions at 310,041).

### The two drinks (2026-12-15)

The Fortifying Draught and Clearbell Tea add two supplies, two sample chests (two flags) and two
shop stocks, and let a hero hold current HP and AP above the maximum. `Supplies` grows from four
quantities to six, so the saved record is 347 bytes (from 345); the two flags still fit the flag
set's fiftieth byte (397 of 400 bits). Static RAM is 839 bytes in the shipping guest (from 837), 847
in QA (from 845) and 891 in the probe image (from 889): the two bytes are the supplies'. The complete
stack bound is 256 bytes in every image, with no change to the code to hold it. The suite takes
27.4 s and 28.2 s in two runs (28.3 s before), under 30.

Nothing here runs in a frame of exploration. A drink is used on the Supplies screen, where the work
is a few comparisons, and the chests are ordinary `open_chest` and tile-stage handlers, which the
content test's chunk limit of six accepts in both places.
The worst frames of the device suite are as they were: the forging scene at 312,320 cycles, the
girl's scene in the mirror room at 311,789 (from 309,585, which is the noise of code layout, as at
every stream restart), the bridge approach at 310,680 and the gate road with three companions at
310,041.

The Supplies list now holds six rows. A list of more than four rows draws four, with the journal's
scroll arrows (`draw_menu_scroll`), and a drink is listed only while one is carried, so a player
with no drink draws the four rows that they always did. The device suite's `smoke` case carries both
drinks, scrolls to the last row, drinks a tea and a draught, and refuses a second draught at the
ceiling, with a capture of each page. The first capture showed the target page's "Choose target"
hint overlapping the title of both drinks, whose names are 44 and 63 pixels wide in a 110-pixel
title: the hint is left out for a drink.

### The gatehouse and the coast (2026-12-15)

The Black Knight, The Stolen Hour and The Ghost Ship add Maud, three scenes with their fights and
a bout, a hut and two chests on the headland, three Stonehaven interiors in use, a nine-row debug
start list and thirteen equipment sources. Twenty-five flags (397 to 422 bits, 50 to 53 bytes, with
Maud's 16-bit record among them) and a three-byte bout array widen the guest. Static RAM is 847 bytes
in the shipping guest (from 839) and 855 in QA (from 847): three saved bytes (350, from 347) and five
ordinary ones. The journal probe image is 897 and the battle probe image 917. The complete stack bound
is 254 bytes in the shipping, QA and journal-probe images (the battle probe's is 238), with no change
to the code to hold it. The suite takes 27.7 s and 27.0 s in two runs (28.3 s before), under 30, and the `gatehouse`
scenario takes about 8 s of its own, in parallel with the others.

The device suite's `gatehouse` scenario plays all three quests as the player would meet them. It sets
each scene pending as the conversation or the handler would, follows the knight's scene into the bout
with one fade in, wins it, follows the victory into the scene after it from black, and then does the
same for the bakery, the shaken clock wall (the fight and the restoring scene) and the fog on the
headland (the fight and the farewell). Three companions then walk the gate hall, the headland path
and the hut:

| Workload | Frames | Worst frame |
| --- | ---: | ---: |
| The armor's scene, from the pending flag to the bout | 353 | 222,377 |
| The scene after the bout, from black | 400 | 315,435 |
| Three companions walking west through the gate hall, Maud and Dara in view | 48 | 289,494 |
| The bakery's scene | 550 | 213,717 |
| The shaken wall's scene, to the fight | 284 | 258,568 |
| The restoring scene | 237 | 212,994 |
| The fog's scene, to the fight | 616 | 265,632 |
| The farewell | 507 | 220,118 |
| Three companions walking east along the headland path | 96 | 251,565 |
| Three companions in the hut | 48 | 270,102 |

The scene after the bout is the longest frame of the whole suite now, at 98.6% of the budget (the
forging scene, 312,441, was before it). It is a scene with Maud, the armor and its blue flame over the
gate hall's tiles, and the frame stays under the budget with 4,565 cycles to spare; I did not
look for what it spends. The fade-outs that begin each scene and the battle entries are marked
transitions of 336,723 to 451,551 cycles.

**A finding in the notices.** The first run of the scenario failed on one frame of 343,277 cycles, in
the bakery just after its scene. The scene starts the quest, and the Quest Start notice that waits for
the player draws the quest's objective in the frame that shows it: it wraps the text and draws every
character, and each character costs several reads from flash. The three new quests' objectives were
52, 45 and 41 characters, against 29 for the longest before them, and that frame was 343,277 cycles.
They are 28, 28 and 24 characters now (`Answer the armor's challenge`, `Search the clockmaker's
shop` and `Reach the headland shore`), the frame is under the budget, and the content guide says to
keep an objective label to about 30 characters. The scenario closes the notice with A, which also
checks that it offers to track the quest.

An unmarked change of area showed up the same way while the scenario was being built. A `set_state`
that moved the player from an interior to the open country was a reload of the whole view in one frame
(336,683 to 337,977 cycles) and failed the check; the scenario now leaves each house through its exit
with `leave_house`, which marks the transition as a door does.

A capture of each scene on the guest shows the armor stepping out of its niche beside Maud, Hesper
cut off in the middle of a word (`--EF!`), the imps by the wall of clocks, and the ghost captain and
his crew coming out of the fog on the headland shore, with Alden's words over his portrait. The
longest frames elsewhere
are as they were (the forging scene at 312,441, the girl's scene in the mirror room at 312,181 and the
bridge approach at 310,760).

### Stonehaven's townspeople and The Reader of Marks (2026-12-09)

The six townspeople of Stonehaven are the first residents of a street that move about their sites
outdoors, and the first outdoor looping route was the first version. The device suite walks three
companions along the three places where two of them share the view:

| Scene (three companions walking east) | Frames | Route, 4 to 5 tiles | Wanderer, leash 32 | Wanderer, leash 16 | Standing |
| --- | ---: | ---: | ---: | ---: | ---: |
| Road in from the gate (Joss, Hesper) | 128 | 292,610 | 308,335 | 304,126 | 301,162 |
| Market street (Lowen, Pell) | 192 | 313,845 | 278,713 | 274,260 | 265,659 |
| Bank of the river (Dara, Corin) | 128 | 289,757 | 240,657 | 247,475 | 240,486 |

Worst frames in cycles. The road in from the gate is the heavy part, with or without the people:
its worst frames are collision (up to 133,000 cycles of the frame), where the companions go around
one another on the road. A wanderer costs between 3,000 and 9,000 cycles in the worst frame over a
person standing still, and a leash of one tile did better than two in all but the bank. Wanderers
were kept: a route that goes back and forth never completes, scripted movement is pinned in the pool
until it does (`npc_stage_begin`), and five of the six were still in the pool at the abbey's court,
where the worst frame with three companions rose from 291,051 to 334,345 cycles. With wanderers it
is 288,344. The device suite measures the abbey's court after the three street walks for that
reason.

The quest adds four world flags (216 to 220 bits, 27 to 28 bytes), six NPC identities and one
dialog-stage handler in the interiors, for the notice. The shipped image's static RAM is 812 bytes
(809 before) and the saved bytes are 323 (322). The complete stack bound of the shipped image is 252
bytes, and the QA images' is 256 (254 before), through `story_talk`, Edda's talk and a dialog box;
the first attempts put the greeting and the reward inside the talk, which made it 258 and 260.
Putting the townspeople's talk in the NPC's own content (`Townsperson::talk`) rather than in the
`story_talk` chain keeps the chain's frame as it was.

## Frame budget (2026-11-28)

Every frame is measured the same way: from the clock tick that starts it to its wait for the next,
between QA marks in the pacing functions. Waiting for a press and the enemy's search for its move
lie between frames. The device tests hold each frame to 320,000 cycles. Only one-off transitions
between major game states may exceed it, up to two frames' work, and the run lists them: battle
start (about 350,000 to 391,000 cycles) and the return from a cutscene to exploration (about
363,000 to 381,000).

Earlier checks measured gaps between display transfers, which shift with each frame's drawing time
and with the millisecond clock: figures of 105% to 122% for battle actions were such gaps, and no
frame was late. The new method also covers frames that were never checked, and these overran:

| Frame | Before | Change |
|---|---:|---|
| Dialog closing, cutscene | up to 609,995 | Faster text redraw; the scene and the text take a frame each while the text shows |
| Dialog closing, exploration | up to 333,755 | Faster text redraw |
| Dialog opening | up to 456,448 | The opened panel's background is no longer drawn twice |
| Party page layout | 429,524 | Word wrapping measures each word once, not each line prefix |
| Battle menu closing | up to 398,094 | The battle continues on the next frame |
| Save from the pause menu | 322,557 | The save takes the next frame |
| Boulder-gate exploration | 320,607 | The faced tile is found once for all static objects |

Dialog text is now read a piece of a line at a time and compacted in place, and the pictures are
unchanged. A cutscene's dialog takes two more frames to close. After these changes the longest
frames were exploration at the boulder gate (316,224) and the opening cutscene (296,384).

An attack's rules ran in the same frame as its banner and first drawing. They now have a frame of
their own, so an attack's animation starts one frame later. Worst frames of the sixteen cases of
`battle-classes`, from the frame start to the wait:

| Attack case | Worst animation frame before | After |
|---|---:|---:|
| Split Shot | 306,108 | 164,237 |
| Detonation (Blast) | 274,998 | 165,124 |
| Throughshot | 236,089 | 135,498 |
| Driving Thrust (Reach) | 230,589 | 147,884 |
| Other attacks | 189,787–224,434 | 132,512–171,895 |
| Moves (unchanged) | 177,355–195,585 | 184,286–196,057 |

A typical animation frame takes 88,000 to 138,000 cycles: about 49,000 in audio interrupts, 28,000
drawing the terrain, 18,500 transferring the display, and the rest drawing actors, effects and the
banner. These shares come from a profile that charged the cycles of several instructions to the
first of them. The frame totals are exact.

Opening the attack offer combined three checks of attack legality with drawing the board,
destination markers, and offer. The offer now reuses the successful legality check and evaluates
only the extra requirements for each special. The FX and FX-C `battle-classes` runs recorded
identical cycle counts.

| Attack offer | Before | After |
|---|---:|---:|
| Driving Thrust | 320,664 | 266,995 |
| Detonation | 316,273 | 268,857 |
| Split Shot | 311,448 | 276,378 |

## Boulder-gate collision (2026-11-28)

A scripted random walk around the gate and the village found normal exploration frames over
budget that the device suite never visited: the player pushing into, or sliding along, slanted
terrain near the boulders. Each such frame ran the corner assist, which tested several whole foot
boxes against terrain and against every boulder's pixel mask.

- Static objects are now kinematic and 16x16 solid. Their movement checks nothing, and the push
  checks one destination tile and the other objects. The player meets them in the NPC check, as
  other characters, so terrain collision and the corner assist no longer look at them.
- A step from a clear position tests only the line of eight pixels that it newly covers, and
  reuses it for the corner assist.
- The corner assist checks each side once, at the smallest shift that its line allows, and takes
  the forward pixel after a sidestep without testing it again.
- A region test rules out a player outside the region before it validates the region.

| Frames, in cycles | Before | After |
|---|---:|---:|
| Gate approach from the west, worst | 316,187 | 279,138 |
| Gate approach from the east, worst | 299,208 | 266,167 |
| Past the gate, worst | 269,888 | 269,663 |
| Random walk of 6,394 frames, worst | 414,650 | 273,693 |
| Random walk, frames over 320,000 | 35 | 0 |
| The walk's slow steps replayed from the same pixels, worst | 398,190 | 279,871 |
| Slope walks of the device suite, worst | over 372,000 | 302,025 |

Static RAM stays at 702 bytes, the stack bound goes from 237 to 235 bytes, and `.text` shrinks
from 129,217 to 127,761 bytes. The random walk and the replay are one-off measurements; the
suite's `gate_slope_*` walks keep watch on the slopes.

On every terrain-clear pixel position reachable on foot, in all four directions, the new terrain
movement leaves the player where the old one did.

## Laser vault (2026-11-29)

The laser vault draws its beam on the [overlay](chunk_world.md#overlay). A first one-room version
with two mirrors walked the beam cell by cell in every tile pass, about 42,000 cycles a frame, and
showed turned mirrors by editing tiles, which made the next frame reload the tile window and test
the player's foot again, about 16,000 more. The shipped four-mirror room is larger and its beam
longer, and costs less:

- The beam of all 16 arrangements is worked out at compile time (2,048 bytes of flash). One chunk
  of the room copies the rows in view from it once a frame, about 9,000 cycles.
- Turned mirrors and the lit receptor are overlay frames, so the room edits no tiles until the gate
  opens. Mirrors at rest are left to the map's tiles.
- A layer that holds nothing is already empty, so areas without an overlay pay one test in the
  tile pass and one in the renderer.

| Standing still, average frame in cycles | One room, two mirrors | Four mirrors |
|---|---:|---:|
| Mirrors at rest | 197,797 | 179,009 |
| Solved, the whole beam | 238,228 | 217,238 |

The two rooms and views differ, and these are one-off measurements. The device suite's
`laser_vault_*` walks keep watch on the solved room: their worst frame is 287,314 cycles on both
interpreters, while the player slides around a brazier.

The fifth area lengthened the switch in `area_tileset`, which `tile_collision` reads, and the
compiler stopped inlining `quadrant_line` into `player_step_edge`; it is now always inlined. The
boulder-gate slope walk's worst frame went from 302,025 to 305,403 cycles. Static RAM stays at
702 bytes and the stack bound at 235; `.text` grows from 127,904 to 131,337 bytes and `.rodata`
from 315,103 to 327,683.

## Many areas (2026-11-29)

Exploration frames grew with the number of areas. Copies of the lights-out cave room, each with
one handler and no NPCs, showed the worst boulder-gate frame at 317,639 cycles with 20 areas and
346,322 with 30; 50 areas exceeded the 256-byte stack bound. The quest arrow's search for a room's
way out tested every room each frame and grew its stack frame, each area added its own dispatch
code and a 3.6 kB chunk list, switches over areas stopped inlining, and the dispatch checked every
map site for every chunk at compile time.

- The rooms form one table grouped by area, and only the player's area's rooms are searched, once he is
  out of the room that the workspace keeps.
- Dispatch has one chunk table per stage and one record per area. Chunk lists are shared by
  areas of one width, and each area's map sites are listed on their own. Calls through the
  tables, however large, need AVM's stack analysis to take a constant function table as a whole.
- The tile window holds its area's tileset, and quest markers in the player's area are bounded by
  `game.dimensions` rather than by `world_area`.

| Worst boulder-gate frame, cycles | Before | After |
|---|---:|---:|
| 5 areas | 305,403 | 299,500 |
| 30 areas | 346,322 | not measured |
| 50 areas | does not link | 299,246 |
| 200 areas | not measured | 299,158 |

| Per added area, bytes of flash | Before | After |
|---|---:|---:|
| `.text` | 1,053 | 299 |
| `.rodata` | 3,796 | 237 |

At 50 areas the guest builds in 10 seconds rather than about 25 (timed before this change with the
room search patched so that it linked), and the 200-area guest in 27.
The stack bound is 236 bytes with the shipped five areas and 238 with 50 or 200. The 50- and
200-area guests ran only the boulder-gate walk; the added areas are one-off measurement copies.

The shipped game keeps 702 bytes of static RAM, `.text` shrinks from 131,337 to 129,165 bytes,
`.rodata` grows from 327,683 to 328,510 and the stack bound from 235 to 236 bytes. The
`laser_vault_*` walks' worst frame falls from 287,314 to 281,512 cycles.

A read from program memory costs about 350 cycles. Looking the tileset up in a table each time was
slower than the switch it replaced, and reading the room range every frame cost about 700 cycles
outdoors, so both answers are kept in RAM.

Remaining limits: area numbers are bytes, the room table holds at most 255 rooms, chunk numbers
are 16 bits, and the compiler expands at most 2,048 items in one fold, so one area's map sites, and
the NPC sites of all areas, stay within that.

## Village services, residents and the inscription shrine (2026-11-29)

A one-off device probe on the QA package walked the new content. It is not part of
`rpg_integration`, since every frame measured here stays under 90% of the budget.

| Walks | Worst frame, cycles |
|---|---:|
| Past the village's new residents | 277,912 |
| The shop: entry, greeting and shop screen | 221,424 |
| The inn: lobby, guest rooms and a night's rest | 268,750 |
| The abandoned house | 205,739 |
| The shrine: lantern, cursed floor, seals, chest and return | 262,073 |

A walk into a resident who yielded took up to 730,008 cycles a frame, nearly all of it in the
detour search (`player_segment` and its terrain checks), so residents hold their ground
(`NPC_BODY_FIXED`). The same walk's worst frame is then 235,894. The search is unchanged.

| Resource | Before | After |
|---|---:|---:|
| Static RAM, bytes | 702 | 703 |
| Stack bound, bytes | 236 | 239 |
| `.text`, bytes | 129,165 | 145,021 |
| `.rodata`, bytes | 328,510 | 326,893 |

The added static byte is `shop_requested`, which full LTO removed while nothing set it. Of the new
code, the shrine's chunk handlers take about 6.5 kB, since each marked cell has its own, the
village interiors' handlers 4.4 kB, and the shop screen, now reachable, 2.5 kB. `.rodata` shrinks
because the house tileset now exports 126 tiles rather than 210.

## Crystal cave and environmental defeat (2026-11-29)

The crystal cave's waves and charge motes are pictures of its grotto compiled into program memory
and copied onto the [overlay](chunk_world.md#overlay), as the laser vault's beam is. The same
pictures tell which tiles a wave strikes, so judging the player costs a few program-memory reads.

A one-off device probe on the QA packages, not part of `rpg_integration`, walked the whole cave out
and back on routes that the native test's search found, and stood on safe ground through a cycle in
each chamber. Every frame is far under the budget, so the suite watches none of them; its `battle`
scenario runs an obstacle's defeat through Game Over.

| Frames, in cycles (both interpreters alike) | Worst |
|---|---:|
| The route to the vault and back through the obstacles, 4,443 frames | 274,749 |
| Standing in the spike gallery | 237,612 |
| Standing in the shockwave grotto | 236,013 |
| Standing on the chasm's stones | 222,409 |
| Walking the shortcut from the vault and out | 213,400 |
| The defeat's blink, 95 frames | 197,671 |

Exploration elsewhere pays about 650 to 900 more cycles a frame on average, and up to 1,100 on the
worst frame of a workload, measured against an unchanged build of the previous revision. The
boulder-gate slope's worst frame goes from 299,705 to 300,409 cycles, and the opening cutscene's is
unchanged. Part is one test of the defeat flag in each update and frame. A test of the player's
hidden state in the actor renderer had cost about 450 cycles a frame, so the defeat sequence
draws the unseen player below the view instead. An update's rare defeat branch is out of line:
inline, it grew `update_visible_world`'s stack frame by 6 bytes and cost about 1,500 cycles a
frame.

The [obstacle clock](../src/logic/obstacle_clock.h) costs by its rate. At 256, the crystal cave's,
it compiles for AVM to the plain subtraction, and the cave's frames and code size are the same as
with a clock of its own. A power of two costs at most an addition or a shift more. Any other rate
adds `ldi16`, `mul16` and `lsr16i` to each read, about 143 cycles by
`bench/reference/cycles_instruction.txt`, and roughly 150 to each test of a mark.

| Resource (`rpg`) | Before | After |
|---|---:|---:|
| Static RAM, bytes | 703 | 704 |
| Stack bound, bytes | 240 | 240 |
| `.text`, bytes | 145,025 | 151,120 |
| `.rodata`, bytes | 327,086 | 340,012 |

The added byte of static RAM is the saved flag set's, which the cave's two flags widen to ten
bytes. The defeat flag is one byte of the exploration share of the runtime workspace. Of the added
read-only data, the overlay's nine new frames take 2,304 bytes in four phases, the six sound
effects 1,816, the grotto's wave, mote and reach tables 1,800, the eleven new cave tiles 1,408 and
the cave's map 1,215. The rest is mostly the new area's dispatch tables.

## South road and the first companion (2026-11-30)

Measured on the device QA guest with a scratch scenario that places the traveler, with every
creature of the story present where it applies, and walks or stands for 24 to 120 frames. Every
frame of those workloads stayed within 320,000 cycles. The outdoor map is 64x64 tiles, with the
countryside in its lower half.

| Workload | Worst frame |
|---|---:|
| Southern clearing with the bat, the rat and the mark | 253,500 |
| Garrick's walk to the ruin, followed | 252,911 |
| Walking between the bridge and the countryside | 249,921 |
| Watchtower clearing | 229,043 |
| Bram and Garrick beside the bridge, standing | 223,106 |
| Garrick walking out of the tower and home, and standing after Bram's walk | 186,074 to 221,525 |
| Other countryside walks (road, fork, pond, southern road, ruin) | 147,121 to 211,989 |
| Watchtower room and Garrick's home | 178,289 to 185,646 |

| Resource (`rpg`) | Before | After |
|---|---:|---:|
| Static RAM, bytes | 712 | 708 |
| Stack bound, bytes | 240 | 251 |
| `.text`, bytes | 152,315 | 164,705 |
| `.rodata`, bytes | 340,078 | 352,249 |

The saved prefix grew by the flag set's four bytes (ten flags and the companion record); ordinary
data shrank. The stack's deepest path now runs through Garrick's conversation at home. Two changes
kept it there: `party_recruit` fills the new member's slot in an out-of-line helper, so the join
announcement draws from a shallow frame, and enemy sites build their locations from parts, which
keeps map positions out of memory.

The world map overview doubled to 2,048 bytes with the map's height.

## Quarry and southern lowlands (2026-11-30)

The outdoor map grew to 64x96 tiles. Measured on the device QA guest with a scratch scenario that
places the traveler on 400 reachable tiles from row 58 down, then walks 64 frames from each in
random directions: 25,200 frames, none over 320,000 cycles, with a worst frame of 225,919 and
averages of about 163,000. Scrolling the taller Map screen from top to bottom took at most 60,902
cycles a frame.

| Resource (`rpg`) | Before | After |
|---|---:|---:|
| Static RAM, bytes | 708 | 708 |
| Stack bound, bytes | 252 | 252 |
| `.text`, bytes | 165,172 | 165,169 |
| `.rodata`, bytes | 352,249 | 357,241 |

The added read-only data is mostly the map's second 2,048 bytes, the world map overview's growth
from 2,048 to 3,072 bytes, the chunk tables for the new rows and the five tile frames by which each
world sprite sheet grew. The 31 new tiles fill the free cells below atlas row `E`.

## Terrain and ambient drawing (2026-11-30)

The existing tileset test keeps framebuffer tracking out of the fully painted overworld's terrain
draw. The AVM disassembly branches past the helper that reads the flag. Column-aligned views
submit eight terrain columns, skipping the ninth column that lies entirely off-screen. Ambient
effects reuse a single view origin and select their sprite sheet only when drawing an effect.
Tilesets without wind frames bypass gust calculations, and the gust draw reuses the view's
offset from the gust front.

Against `1cf715d`, 790 matched exploration frames in `gate`, `transitions`, and `smoke` had
identical OLED pixels. The gate replay saved an average of 4,239 render and display cycles on
380 matched frames. The 13 house frames saved 4,867 cycles each on average. The worst east slope
frame fell from 306,643 to 301,993 cycles, and the worst west laser vault frame fell from 285,024
to 279,544 cycles. The standard-start guest used 92 fewer bytes of code and kept its complete
249-byte stack bound. Moving the framebuffer flag into the 270-byte runtime workspace brought
total static RAM from 709 to 708 bytes.

A trial that selected the phase sheet from a program-memory pointer table reduced code size but
was slightly slower on the overworld replays.

## Step-edge collision (2026-11-30)

An eight-pixel leading edge can span two quadrants. The row and column paths reuse one collision
mask when both quadrants are in the same tile and read the neighboring tile only when the edge
crosses a tile boundary. An empty tile in the near half can answer immediately.

| Gate-slope replay | Average frame cycles before | Average frame cycles after | Worst frame cycles before | Worst frame cycles after |
|---|---:|---:|---:|---:|
| East | 295,955 | 295,033 | 301,993 | 301,079 |
| South | 222,160 | 221,861 | 225,682 | 225,440 |
| North | 280,943 | 278,642 | 286,576 | 283,528 |

Compared with `268cf5b` on both interpreters, 516 matched gate-replay frames per interpreter had
identical OLED pixels. The shipping guest gained 160 bytes of code with standard startup and kept
its 708 bytes of static RAM and complete 249-byte stack bound.

## Direct sidestep selection (2026-11-30)

The first and last blocked pixels give the smallest possible shift in each direction. A
512-byte program-memory table stores those shifts in the order in which the corner assist tries
them, including the north or west tie preference. A single blocked pixel at either end gives
the one-pixel sidestep directly, without a table read.

| Gate-slope replay | Average frame cycles before | Average frame cycles after | Worst frame cycles before | Worst frame cycles after |
|---|---:|---:|---:|---:|
| East | 295,033 | 292,735 | 301,079 | 300,727 |
| South | 221,861 | 221,861 | 225,440 | 225,440 |
| North | 278,642 | 278,059 | 283,528 | 283,462 |

Compared with `abd394c`, both interpreters gave the same timings and identical OLED pixels on
516 matched gate-replay frames each. The standard-start guest used 104 fewer bytes of code, for
a net increase of 408 bytes of program space including the table. Static RAM is 708 bytes and
the complete stack bound is 249 bytes.

## One pixel per exploration frame (2026-11-30)

A sidestep spends the frame's movement pixel. The next frame tries the held direction again.
This removes the immediate forward NPC check and position update after a successful sidestep.

| Gate-slope replay | Average frame cycles before | Average frame cycles after | Worst frame cycles before | Worst frame cycles after |
|---|---:|---:|---:|---:|
| East | 292,735 | 289,910 | 300,727 | 290,700 |
| South | 221,861 | 221,717 | 225,440 | 225,321 |
| North | 278,059 | 267,705 | 283,462 | 274,101 |

Both interpreters give the same timings. Each replay uses the same starting position and input;
the player takes a different path once the former simultaneous sidestep and forward step splits
across frames. On the east slope's first such frame, the movement and collision phase uses
11,270 fewer cycles from the same starting position. The standard-start guest uses 139 fewer
code bytes, with 708 bytes of static RAM and a complete 248-byte stack bound.

## Deferred movement in battle search (2026-11-30)

A bounded reply tries its strongest attack before generating moves. If the attack cuts off
the node, the search skips movement generation. If the search continues, it appends the legal
moves, then orders the remaining actions as before.

| AVM battle probe, 17 decisions | `d5223d9` | Deferred movement |
|---|---:|---:|
| Mean decision time | 796.0 ms | 764.9 ms |
| Slowest decision (three per side) | 1,927.3 ms | 1,889.1 ms |
| Shipping static RAM | 708 bytes | 708 bytes |
| Complete stack bound, standard start | 245 bytes | 247 bytes |
| Complete stack bound, Guardian Veteran | 253 bytes | 255 bytes |

The probe's actions, search scores, node and leaf counts, completed depths, and progress
matched at both versions. The same values matched on 78,070 enemy decisions in 6,000 paired
native battles. The shipping guest gained 559 bytes of code.

Two search experiments stayed in the benchmark harness. A five-action shortlist from depth two,
with Pass retained, won 641 of 6,000 paired native fights against 617 for full-width search.
It took 1,318 ms per decision against 800 ms in the AVM probe. A shortlist ranked at depth one
kept the full depth-two winner and Pass. At 65% of the node budget it averaged 556 ms and won
600 fights. Full-width search at that budget averaged 623 ms and won 601. At 77% and 80% of the
budget the shortlist averaged 859 and 888 ms and still won fewer fights than the original search.

Searching the normal attack alongside the automatically selected special at the root won 1,002
of 6,000 fights with AP-equipped enemies, compared with 995 for the existing search. The AP
probe averaged 1,136 ms against 1,144 ms. Adding a score for unspent enemy AP returned the win
count to 995 and increased the probe mean to 1,159 ms.

## Enemy strength at half the node budget (2026-11-30)

The baseline uses the deferred-movement search with 240 nodes before scaling for unit count.
The new policy scores each side's strongest available attack with bonuses for estimated damage,
lethality, formations, and clear ranged shots outside ordinary return range. It adds a step to
the attack gap for a screened firing lane. The budget stays at 240 for most small fights, with
264 for duels and 156 for two enemies facing one party member.

| Workload | 240-node baseline | New policy |
|---|---:|---:|
| Enemy wins, original generated set (6,000) | 617 | 651 |
| Enemy wins, authored encounter lineups (3,200) | 745 | 754 |
| Enemy wins, generated holdout with two party policies (6,000) | 1,058 | 1,113 |
| Enemy wins, second generated holdout (6,000) | 601 | 684 |
| Mean AVM decision, original 17 positions | 298.7 ms | 299.4 ms |
| Mean AVM decision, 48 generated and authored positions | 358.0 ms | 363.2 ms |

Each strength comparison used the same battle seeds for both policies. The generated sets
include all movement and attack classes on both sides. The authored set uses eight campaign
encounter definitions with randomized deployments, all 50 party class pairs, and some injured
or equipped parties. The original set, the second generated holdout, and the authored set use
the party's 2,400-node search, with special attacks applied when available. The mixed-policy
holdout alternates that search and greedy party play.

In isolation, damage-weighted best-threat scoring won 615 original and 753 authored fights.
Firing-lane scoring won 630 and 756. Cutting the node budget to 120 when two enemies faced one
party member won 663 and 726, which showed the tradeoff between the generated and authored
lineups. Using 156 for that matchup and 264 for duels won 649 and 747 with the baseline evaluator.
Larger duel bonuses raised the 48-position timing above the 10% limit with the combined evaluator.

The new policy gained 34 wins in the original suite. In that suite, it gained 34 wins across
the uneven fights and lost four among fights starting with three or four units a side. The
two generated holdouts gained eight wins combined among fights starting that large. Across
the four suites, the new policy caused 277 additional party knockouts.

## Class progression and party balance (2026-12-01)

The native class study ran 343,716 battles per version with the live enemy AI.
It covered all 50 movement and attack pairs at levels 1–10 across 4,400 legal
perk allocations, including banked points. It replayed starter and signature
unlocks at the same level, with additional equipment and AP comparisons. Each
case used the same field, deployment seed, enemies, and HP adjustments for every
build in its group. Synthetic groups used a fixed HP calibration from separate
pilot seeds. Campaign encounters used their normal enemy presets.

Party tests covered all 50 builds with Garrick at levels 3, 5, and 8, every
ordered duo at those levels, and triple and quadruple rosters covering
every unordered pair. Fresh seeds and a larger 640-node party budget tested
solo milestones, fixed encounters across all ten levels, and shortlisted
parties. The shortlist included mid-table rosters and every class. Two party
policies played each case. Four-way swaps measured interactions under fixed
slot ranks and both policies.

| Fresh synthetic solo sample | Before | After |
|---|---:|---:|
| Arc win rate at level 3 | 46.6% | 49.4% |
| Arc win rate at level 5 | 11.3% | 15.9% |
| Arc win rate at level 8 | 24.1% | 32.2% |
| Arc win rate at level 10 | 25.9% | 40.3% |
| Arc direct attacks per battle at level 10 | 0.14 | 0.62 |
| Level 10 duel win rate with Leap rank 3 or 4 and another attack class | 47.2% | 41.7% |

With fully spent ranks in the fresh solo sample, the equal-level average
across the five milestones ranged from 42.9% to 62.1% for movement classes
and from 38.3% to 61.7% for attack classes. Arc gains strength with perk
investment and remains sensitive to positioning. Step's defensive perks have
more opportunity with allies. Shoot and Blast improve their relative position
in the four-member sample. Party swap effects can vary by policy. For example,
the level 8 Glide/Blast and Charge/Impact swap returned a -25.0 percentage-point
interaction under the live score weights and +20.8 under the HP/AP weights,
with 24 paired battles per policy.

Build `rpg_balance_sim` in RelWithDebInfo. From the RPG root, direct the output
inside the AVM build directory. The report keeps individual class pairs, level
profiles, matchup rates, paired perk and ability differences, and duo interactions.

```sh
python tools/study_class_balance.py --build ../../build/avm_rpg_native \
    --output ../../build/class-balance/current --phase solo --trace-perks
python tools/report_class_balance.py ../../build/class-balance/current/solo.csv.gz \
    ../../build/class-balance/current/solo
```

Use `--phase parties --replicas 2` for the full party sweep. To reproduce the
deeper milestone run, use `--phase confirm --seed 720000 --nodes 640 --depth 5
--replicas 4`. The `anchors` and `shortlist` phases used seed 830000 and six
replicates. Supply the party sweep's `build-rates.csv` with `--shortlist-from`
to replay its finalists. Reuse the reference `calibration.csv` with
`--calibration` when comparing two versions and pass the reference raw results
to the report tool with `--reference`.

### Ability survey

The initial ability survey ran 50,400 battles per ruleset across all 50 class
pairs at levels 3, 5, 8, and 10. It covered solo, duo, and trio play. A separate
67,200-battle replay per ruleset used fresh seeds and added four-member parties.
Each case compared a complete build against the same member with one ability
disabled, keeping the other ability, teammates, initial formation, and the
enemy AI. Reports count battles with a legal target at full AP, battles where
the ability was affordable, chosen uses, and paired changes in wins. The party
policies sometimes spend AP on an equivalent winning move. This can register a
selection of Combined Arms in a solo fight where it adds no damage.

In the fresh synthetic battles, Wall Slam use rose from 2.4% to 11.1%,
Whirlwind from 6.1% to 19.5%, and Implosion from 7.3% to 24.0%. Removing
Crushing Bash after tuning cost 6.0 percentage points of wins, down from 10.4
before tuning. Pincer Strike dropped from 8.8 to 4.9 and Spring Blow from 8.6
to 3.8. Combined Arms remained situational, with 15.2% use in the mixed duo and
trio sample. The fresh synthetic class rates ranged from 56.6% to 67.2%. The
deeper equal-level solo benchmark ranged from 38.9% to 59.3% across attack
classes. Authored battles used stock enemy HP and had higher party win rates,
especially with larger rosters.

To repeat the survey, reuse the reference HP calibration from the class study.
The command below reproduces the fresh replay.

```sh
python tools/study_abilities.py --binary ../../build/avm_rpg_native/rpg_balance_sim \
    --output ../../build/ability-balance/current \
    --calibration ../../build/class-balance/baseline/calibration.csv \
    --seed 1040017 --sizes 1 2 3 4
```

## Sunken hall (2026-12-06)

A one-off tour on the QA packages, not part of `rpg_integration`, walked every chamber and passage
of the sunken hall, each puzzle unsolved and then solved.

| Worst frame, in cycles | Alone | 1 companion | 3 companions |
|---|---:|---:|---:|
| Entrance and block chamber | 245,131 | 279,624 | 307,539 |
| Spiders' chamber, cleared | 208,165 | 246,561 | 280,685 |
| Web passage and light chamber | 286,772 | 300,603 | 311,306 |
| Cell's hall and opened cell | 277,638 | 310,195 | 336,475 |
| Way back | 216,280 | 257,664 | 292,410 |

Alone and with one companion every frame is within the budget. The cell's hall is over it with two
companions (3 frames of the tour, up to 324,419) and three (22), all with Jory in view: 4 of the 22
beside the cell before it opens, 4 as Jory is freed, and 14 after a refusal. A second probe sets the
plates, turns Jory down, fetches the chest, and walks to the east end of the hall: no frame over
with up to three companions. The approach to the living spiders with three companions peaks at
296,558.

Before the two changes below, two companions had 18 frames over and three had 48, up to 351,651.
Both leave the game state, companions, and screen identical on every frame of runs of the hall and
of the village market.

- The nine plates were nine handlers, each writing a tile. `set_tiles` writes the lit ones in one
  pass with one note of the edit, about 11,000 cycles less on the slowest frames.
- `note_tile_edit` walked the NPC pool on every write to drop their known-clear feet. It now only
  raises `terrain_dirty`, which `npc_update` already acts on and a step now asks, about 3,000 less.

Tried and dropped: one-byte depths for the actors' draw order gained nothing, and noting the
companions' foot tiles once for each planning turn cost more than it saved.

**Standing the chambers apart is what did it.** With one cell of wall between them, the same probe
had a frame over alone (321,934), 26 with one companion, and 61 with three, up to 394,866. Toward
the east end of the cell's hall the light chamber showed past its wall, adding 34,000 profiler cycles
for its beam, sliding pieces, and overlay, and the terrain window came to touch nine chunks instead
of four. A chunk's handlers all run when any row or column of it is in the window: their code added
23,000 and calling them 19,000, about 1,500 for each call. The chambers now stand 4 to 8 cells
apart, placed on the chunk grid so that no block of three by three chunks holds more than six with
handlers, and no chamber shows another. Only the spiders' chamber still loads the block chamber's
handlers, which are idle once solved.

Elsewhere in the cell's hall, what is left over the budget comes of Jory as a live NPC, about 20,000
cycles standing and 35,000 to 60,000 more walking, and of companions, which are excluded there only
from the plates so that Jory can follow from wherever he joins. A companion who joins on excluded
floor cannot walk off it. Jory stays put after a refusal, since walking him home cost frames too.

### Outdoors

Exploration does no work for the quest outside the places where it happens: the two scenes that
start themselves are map handlers in chunks that already had dialog handlers, and Jory's door and
sign are in a chunk that already had a door and a sign. Against the build before the dungeon, the
market and hunter walks have the same number of frames over the budget with every party size, and
cost about 300 cycles a frame more alone. The village square, walked with twelve random seeds, has no
more frames over than before. The way into the hall adds about 4,000 cycles while its chunk is in
the window.

Nessa costs what any villager does. Each was compared with the same screen without them, over 1,200
frames:

| Added by one character | Mean, alone | Worst frame, alone | Mean, 3 companions | Worst frame, 3 companions |
|---|---:|---:|---:|---:|
| Nessa | 17,948 | 24,391 | 19,223 | 30,371 |
| Tilda | 17,426 | 27,296 | 17,121 | 28,557 |
| Rook | 26,119 | 9,681 | 26,686 | 37,020 |
| Willa | 24,006 | 28,775 | 26,282 | 39,592 |

Nessa pauses and walks for as long as the villagers do. Walking twice as long as that, Nessa had 17
of 4,500 frames over on twelve seeded walks past the barn with three companions, against 6 now, and
none with fewer under either timing. A step costs the same, but fewer land on frames that are
already near the budget.

That cost still tips frames over where a walking party has little room left:

| Stretch | 1 companion | 2 companions | 3 companions |
|---|---:|---:|---:|
| Up from the bridge to Nessa's call | 0 | 1 (324,975) | 1 (330,722) |
| Nessa walking back to the barn, watched | 0 | 1 (328,393) | 3 (339,877) |
| Following Nessa into the village | 0 | 5 (333,174) | 10 (351,766) |
| Past the barn where Nessa paces, one walk | 0 | 0 | 1 (321,121) |

Each cell counts frames over, with the worst in parentheses. On the way up from the bridge, the one
frame is the one that casts Nessa. In the two stretches that follow, the companions' walking takes
52,000 to 66,000 cycles of each slow frame and the new quest's arrow 15,000. With Nessa taken out
after the call, two companions have no frame over there and three have one.

The light chamber's pictures are stored as shared rows (`overlay_copy_rows`):

| Storage of the 192 pictures | Bytes | Drawing, mean cycles a frame |
|---|---:|---:|
| Whole | 24,192 | 11,398 |
| Shared rows | 1,694 | 13,470 |

Reading the numbers of the visible rows in one call saved 1,600 of the first version's cycles. All
768 screens of a sweep over every arrangement from four places are identical between the two.

Other things that keep the chambers within the budget:

- The plates take one gameplay handler for each chunk's part of the board, and one tile handler,
  not one for each plate.
- The tile handlers ask `overlay_in_view` before `overlay_first_in`.
- Solved blocks are mechanism cells, and the block handlers do nothing from then on.
- The exploration loop asks the story whether to hold the player only after an inline flag test.
- `plan_window` finds a chunk list by a 16-bit byte offset, which spares a wide multiply of over a
  thousand cycles for each stage.

| Resource (`rpg`) | Before | After |
|---|---:|---:|
| Saved bytes | 317 | 319 |
| Static RAM, bytes | 801 | 806 |
| Stack bound, bytes | 251 | 251 |
| `.text`, bytes | 215,029 | 228,005 |
| `.rodata`, bytes | 404,047 | 417,922 |

Two bytes of static RAM are the saved flag set's. Three are the companions' sprite rows, which need
six bits now that the actor sheet has 34 rows.

## Exploration frame optimization (2026-12-06)

Window dispatch calls one compiled group per stage. Gusts redraw affected tiles directly from
compact variants in the selected terrain sheet, and ambient flights use lookup tables for the
same integer offsets. Companion planning splits formation goals and steps across odd ticks
using the existing exploration workspace. Wandering residents stagger their steps by identity.

The following reconstructed device replays measure from each frame's start to its wait. Each
entry gives the worst cycle count followed by the number of frames over 320,000. The square
sweep uses twelve walks, and the sweep past Jory's house continues along the street with no
quest tracked.

| Replay | One companion | Two companions | Three companions |
| --- | ---: | ---: | ---: |
| Village market | 290,359 / 0 | 293,831 / 0 | 298,382 / 0 |
| Road spider | 254,827 / 0 | 270,165 / 0 | 267,485 / 0 |
| Pond spiders | 245,808 / 0 | 249,311 / 0 | 255,578 / 0 |
| Westward road wolf | 280,759 / 0 | 291,843 / 0 | 297,441 / 0 |
| Village square | 297,122 / 0 | 308,805 / 0 | 329,227 / 2 |
| Watching Nessa from the bridge, including the call | 281,268 / 0 | 282,337 / 0 | 301,052 / 0 |
| Following Nessa into the village, including the call | 305,081 / 0 | 311,542 / 0 | 319,227 / 0 |
| Past the barn | 272,843 / 0 | 281,195 / 0 | 282,133 / 0 |
| Sunken hall cell chamber | 285,803 / 0 | 296,497 / 0 | 325,950 / 3 |
| Street past Jory's house | 300,289 / 0 | 312,951 / 0 | 324,937 / 1 |

On the pre-optimization build, the reconstructed three-companion replays peaked at 359,148
cycles following Nessa, 357,585 in the cell chamber, 362,985 in the square with 27 overruns,
and 341,576 past Jory's house with four overruns. The cell chamber's three remaining overruns
come after declining Jory. The FX-C replay reached the same cell chamber peak. The strict boulder
gate replay peaked at 279,385 cycles on the slanted ground.

The integration suite covers Nessa's call and northbound walk, then the cell through Jory's offer.
The longer eastbound follow and post-offer cell walks were measured in separate replays. The suite
passed in 11.6 seconds with 12 marked transition overruns, up to 477,810 cycles.
The 4,419-frame Crystal Cave replay peaked at 298,194 cycles on both interpreters.

| Guest | Pre-optimization static RAM | Static RAM with extra buffers | Current static RAM |
| --- | ---: | ---: | ---: |
| Shipping | 806 B | 942 B | 805 B |
| QA | 814 B | 950 B | 813 B |
| 200-quest Journal | 862 B | 1,023 B | 861 B |

### The One That Got Away (2026-12-21)

The ford quest was reframed as a trail: a scene at Hamlin's side, the float by the bridge, Piers's
account and the pull that starts the same fight. Two flags fit in the flag set's last byte, so the
saved record stays 359 bytes. The shipping guest uses 856 bytes of static RAM, QA 864 and the probe
image 906, all with a complete 256-byte stack bound. The boat no longer turns, so its sprite holds
one pose, and `draw_ford_props` draws it with the float and the rod. The device suite's `lowland`
scenario plays all three scenes; none has a frame over budget, and the suite passes in 24.5 s.

| Workload | Frames | Worst frame |
| --- | ---: | ---: |
| The bite, beside Hamlin | 693 | 231,207 |
| Piers's account, beside the bench | 482 | 278,831 |
| The river with the float, the rod and the boat | 15 | 229,701 |
| The pull, from the pending flag to the fight | 421 | 228,675 |
| After the fight, one step south and 48 frames west | 48 | 247,278 |

The extra terrain, wind, and companion passability buffers were removed. The shipping guest uses
319 saved bytes and has a complete 251-byte stack bound.

### Ambient flight table layouts

One-quadrant tables reproduced all 7,424 wander offsets and 10,496 orbit pairs exactly. The inline
decoder exceeded the stack limit, so the timed build decoded orbit offsets out of line. It added
one overrun each on the eastbound Nessa walk, in the cell chamber after Jory's offer, in the village
square, and on the street past Jory's house.

| Layout | Shipping `.rodata` | Nessa follow peak | Overruns across the replay set |
| --- | ---: | ---: | ---: |
| Original two-byte orbit pairs | 446,755 B | 319,227 cycles | 6 |
| Single quadrant with reconstructed offsets | 422,336 B | 320,436 cycles | 10 |
| Packed orbit pairs with all radius rows | 436,259 B | 319,232 cycles | 6 |

The packed table keeps radii 0 through 40, including the eight rows whose offsets round to zero.
The linked table reproduced every original orbit pair. Packing saves 10,496 bytes of read-only
data and adds 47 bytes of code. Shipping static RAM is 805 bytes with a complete 251-byte stack
bound.

## Map screen tiles (2026-12-22)

The Map screen drew the overview as four 128x128 panels and then each uncharted 8x8 chunk as its
own dithered sprite, with a sprite for each dashed border, up to about 50 draws a frame over terrain
that the fog then hid. It now draws one 16x16 tile for each visible chunk, the map's or a fog tile,
with one tile map call a row. Frame work on the device QA guest, in cycles of 320,000:

| Explored | Still, before | Still, after | Scrolling worst, before | Scrolling worst, after |
|---|---:|---:|---:|---:|
| Every chunk | 141,771 | 108,975 | 160,100 | 139,982 |
| An irregular area | 281,896 | 151,647 | 316,492 | 185,968 |
| No chunk but the player's | 307,053 | 148,944 | 358,222 | 187,541 |

Static RAM and the stack bound are unchanged. The fog tiles and their table add about 1.5 KB of
read-only data. With every chunk explored, the captured screens match the panel renderer's pixel
for pixel.

## The Vanishing Act (2026-12-22)

The device suite's `vanishing` and `finale` scenarios play the quest's six scenes and the hand-offs to
the field's and the green's fights, and walk each kind of trade board with three companions along. Each
frame has 320,000 cycles.

| Workload | Frames | Average | Worst frame |
| --- | ---: | ---: | ---: |
| The weaver's house, from the door | 955 | 74,242 | 216,584 |
| The islets, walking east | 32 | 257,117 | 286,529 |
| The cellar, walking north | 32 | 266,620 | 293,787 |
| The hall's first board, walking north | 32 | 269,550 | 300,213 |
| The hall's second board, walking north | 32 | 266,106 | 297,401 |
| Agnes is found | 941 | 83,365 | 297,997 |
| The green | 1,036 | | 291,903 |
| The end | 768 | | 240,768 |

`trade_board::show` draws a board in every frame that has it in view. It read the layout from flash a
byte at a time and worked out each scarecrow's cell again for each plate. It now copies the 15 bytes
that it needs in one read and works out each cell once, which took the hall's worst frames from
317,107 and 317,641 cycles to those above.

The old act's scene ends with a frame of 317,866 cycles that prepares the cellar again behind the
black screen. It is a marked transition, which may take two frames' work.

`defeated_respawnable`, which `practice_tick` calls, is out of line. Inlined into the exploration loop, it added
six bytes to the stack of every battle, which passed the 256-byte limit. The shipping guest uses 866
bytes of static RAM and has a complete 255-byte stack bound.

## The Unbeatable Sir Bertram (2026-12-23)

The device suite's `unbeatable` and `beast` scenarios play the quest's six scenes, all three falls
among them, and walk and march on the four boards with three companions along. Each frame has 320,000
cycles.

| Workload | Frames | Average | Worst frame |
| --- | ---: | ---: | ---: |
| His story at the inn | 1,434 | 107,018 | 273,636 |
| The Tarn's board, a march through steam | 240 | 67,800 | 289,842 |
| The Tarn's board, walking north | 32 | 285,735 | 306,177 |
| The Tor's board, walking north | 32 | 285,856 | 299,972 |
| The Tor's board, a march against the wind | 83 | 246,973 | 270,502 |
| The Crag's board, walking east | 32 | 287,679 | 297,500 |
| The Strand's board, a march | 85 | 266,071 | 280,130 |
| The Strand's board, walking west | 32 | 286,602 | 297,114 |
| The falls at the Tarn, the Tor, and the Crag | 5,218 | | 244,590 |
| Following the thread west from the inn | 32 | 198,130 | 210,183 |
| Linnet on the shore | 869 | 87,970 | 229,287 |
| The den, before its fight | 1,205 | 122,856 | 282,265 |
| The plaque | 602 | 135,797 | 265,138 |
| The true version | 1,714 | 122,677 | 279,514 |

`march_board::show` draws the jets again in every frame that has a board in view. Its first version
asked, for each cell of each jet, whether a gate, a web, a person, or the traveler's foot was there, and
read the board from flash many times over. The Tarn's frames took up to 380,894 cycles, 210,171 of them
in the chunk stage. It now copies the board once, clears whatever stops a jet out of the floor's bits,
and writes the jets' tiles straight into the cache, for a chunk stage of about 115,000 cycles.

The frame that enters a house prepared the whole destination and also drew the first step of its fade-in.
With three companions, Stonehaven's inn reached 323,713 cycles once Sir Bertram and Linnet sat in it.
`update_visible_world` now waits a frame between the two, as `reveal_exploration` does, so every
passage stays black for one frame more.

A scene's helpers ask `at_site` for each cell and keep none across a wait. Kept positions had
taken the scene of the falls to a 270-byte stack bound. The shipping guest uses 868 bytes of static RAM
and has a complete 255-byte stack bound.

`rpg_integration` starts its probes first and its scenarios by measured time, the longest first. With
the two new scenarios it takes 27.1 seconds. The guest probe `m15_probe` had become its longest job, at 30
seconds, because it repeated the collision geometry of a tileset for every area that draws with it. It
now checks each tileset's geometry once, and still hashes every area's masks.

## The Backward Burglar (2026-12-23)

The device suite's `burglar` and `stores` scenarios play the quest's eight scenes, and walk and work its
five locks with three companions along. Each frame has 320,000 cycles.

| Workload | Frames | Average | Worst frame |
| --- | ---: | ---: | ---: |
| The visit | 2,154 | 107,902 | 282,609 |
| The west street, walking west to the barrels | 32 | 223,706 | 242,736 |
| The watch | 1,299 | 128,214 | 264,669 |
| Dinner time | 826 | 129,926 | 301,761 |
| The invitation to tea | 555 | 117,373 | 251,121 |
| The flood winter | 1,730 | 151,884 | 281,162 |
| Osbert counts out 50 G | 732 | 120,425 | 263,784 |
| Osbert is caught | 1,014 | 140,898 | 235,354 |
| The rounds | 2,323 | 133,542 | 262,969 |
| The mill's lock, walking south | 24 | 277,243 | 292,051 |
| The lake's lock, the raft adrift | 70 | 263,049 | 273,731 |
| The quarry's lock, the cart rolling | 85 | 266,397 | 293,535 |
| The vault's first lock, Bess walking | 130 | 272,514 | 294,394 |
| The vault's second lock, Bess walking | 130 | 279,963 | 301,625 |
| The vault's second lock, walking east | 32 | 296,238 | 305,718 |

`lock_board::read_setting` copies a lock out of flash once in each stage, and pins, plates, and the
mover are then worked out in RAM.

**The soundscape's tick.** The Moon Hunt's camp with a full party had 317 cycles to spare, and a change
of code layout took one frame to 320,239. `ambient_sound_now` cost 19,898 cycles in that frame and next
to nothing in most others: once in 256 ticks it looks at up to three tiles around the traveler for one
that sounds. It now tests a tile against the map's edges with one 8-bit comparison on each axis, asks for
its second random number only once a tile has a voice, and scales a random byte into the reach of a probe
without a division. The camp's worst frame is 316,540 cycles.

**The arrow indoors.** The arrow looked for the traveler's room among all the rooms of the area on every
frame. With Stonehaven's rooms that took 80,691 cycles, and a frame in the granary with the quest tracked
and a full party reached 334,055. The quest workspace now keeps the room that he is in and its way out,
which is one byte more than the range of rooms that it kept before, and searches only once he is out of it.

The rooms of Stonehaven's interiors lie on one map, and whatever lies in view is drawn. A room needs a
screen's distance from the next, or it shows beside it.

The shipping guest uses 871 bytes of static RAM and has a complete 255-byte stack bound. Two scenes and
the lock's `interact` had passed 256 bytes, and each now does its work in functions of its own.
`rpg_integration` takes 28.3 seconds. `load_world` in `tools/generate_assets.py` keeps each tileset it has
read, which took the `tiled_pipeline` test from 14.3 to 6.3 seconds with thirty-four areas.

## Compile time of the chunk dispatch (2026-12-23)

A full rebuild compiles `src/chunk_dispatch.cpp` eleven times: eight for the host and three for the
guest. One compile, alone on the machine:

| Compiler | Before | After |
| --- | ---: | ---: |
| GCC 13 (host) | about 48 s, 3.7 GB | 19 s, 1.1 GB |
| avm-clang (guest) | 32 s, 2.3 GB | 10 s, 0.7 GB |

* A constexpr loop works out which occupied chunks each window reaches, and templates are formed only
  for windows that hold something. A recursive template for every window had made 147,000 instantiations.
* Types made for each chunk are named by a short type, not by the list of a map's thousand sites.
* `indexed_type` finds one site of a list as a base class. GCC 13 works out `std::tuple_element` by
  peeling the list again for each place.
* The window table is stored as one value. Written as a list of initializers that each read an entry of
  the result, it took GCC 17 seconds.

The function tables are the same: a compile-time comparison of the old and new tables matched all 4,520
windows in all four stages.
