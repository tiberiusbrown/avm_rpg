## Documentation

**Read [docs/game_logic.md](docs/game_logic.md) before modifying gameplay logic or authored content.**
It is the canonical specification of game behavior, state, rewards and dependencies; code is its
implementation. Reconcile disagreements between them in the same change.

- Update the affected entries whenever you add or change a quest, NPC, item, perk, special ability,
  encounter, environmental mechanism or persistent flag, with exact predicates, numbers and rewards.
- Keep identifiers explicit and consistent, and reuse existing NPCs, flags, item IDs, locations and
  mechanisms. Record new flags and identity contracts before or alongside implementation.
- Derive quest progression from saved facts without duplicating derived state.
- Review save compatibility when persistent layouts, identity ranges or saved semantics change.
- Distinguish implemented content from proposals, and verify the final behavior.

Other documents: [world bible](docs/world_bible.md) (setting, history, characters, open mysteries),
[content authoring](docs/content_authoring.md) (design, density, dialog scripts, exploration, quest
quality, review), [quest programming](docs/quest_programming.md) (registry, events, Journal,
interfaces), [game design](docs/game_design.md) (vision, goals, scope, pillars),
[map authoring](assets/maps/AUTHORING.md) and its related guides (Tiled maps and tilesets), and
[ideas](docs/ideas_for_items_perks_abilities.md) (noncanonical; nothing there is approved or
implemented).

## Content

- Before authoring maps, NPCs, quests, encounters or environments, read the content authoring guide
  and the world bible, and keep established setting facts current.
- Before editing maps or tiles, read `assets/maps/AUTHORING.md`.
- Spoken words go in `assets/dialog/<script>.md`, which holds only words and choices. The owner edits
  these by hand: one line per box, never hard-wrapped. Quest logic stays in C++, in
  `src/quests/<quest>.cpp`. See [writing dialog](docs/content_authoring.md#writing-dialog) for script
  syntax and [dialog style](docs/content_authoring.md#dialog-style) for editing spoken and player-facing text.
- Any other text that an author may want to reword without touching code also goes in a script, as a
  `# name` text: quest titles, summaries and objectives, signs, plaques and chest messages. Code
  calls `dialog::<script>::<name>()`. Engine feedback, menus, names and other interface strings stay
  in C++.
- Name map positions as point objects in the Logic group and use the generated `positions::`
  constants, deriving nearby positions as offsets. Never hardcode coordinates.
- Give each non-trivial area its own Tiled map, area header and logic source. Only trivial
  interiors, such as the village houses, share a map.
- Every puzzle interior area has a debug start in `src/logic/debug_start.h` and `debug_start.cpp`,
  which begins a new game just inside its entrance; add one with each new area. The
  `DEBUG_START` setting applies only to the ignored `rpg.debug.arduboy` package. See
  [debug starts](docs/content_authoring.md#debug-starts).
- Keep tilesets compact: put new tiles in free slots beside the ones in use, because every atlas row
  up to the highest used tile is exported.

## Code style

- C++20 for game code and native tests.
- Follow `.clang-format`: four spaces, no tabs, no space before parentheses (`if(condition)`), one
  statement per line. Separate definitions, include groups, global groups and distinct sections
  within a function with blank lines.
- snake_case functions and variables, CamelCase structs, ALL_CAPS constants, macros, enum types and
  enum values.
- Spell it "dialog" everywhere: identifiers, file names, comments and documents.
- Always use the Oxford comma, in game text, comments and documents.
- Use `PROGMEM` and `F()` for program data and text, with non-AVM definitions for native tests.
- Call `avm_*` directly, without wrappers such as `text()` in `render.cpp`; use the C++ AVM
  overloads, not `_P` variants; declare generated assets `constexpr`.

## Engine

- Access the single global `game` directly. Do not pass `Game&` through engine or screen APIs,
  reintroduce context objects or freeze a world snapshot. `teleported` and consumed frame input are
  transient globals.
- Screens are procedural functions with local input/display loops: call and return, with no global
  mode dispatch.
- Customize generated `Handler<POS, HandlerStage>` through ordinary `handler_impl` overloads taking
  `Gameplay<POS>`, `Tiles<POS>` or `Dialog<POS>` tags. Generic functions default to empty, and new
  handler names must export and compile without handwritten definitions.
- Frame order: all `STAGE_GAMEPLAY`, cache reload, all `STAGE_TILES`, `STAGE_NPCS`, active actor
  updates, `STAGE_DIALOG`. Blocking interactions belong in Dialog; its terrain flag changes reach
  the next tile pass unless explicitly refreshed.
- Read runtime tiles with `cached_tile`, which returns `TILE_OUTSIDE` for another area or outside
  the window. Add no offscreen projection or direct PROGMEM tile lookup.
- Python emits map catalogs and area dimensions; C++20 owns chunk specialization and dense PROGMEM
  function tables.
- Saves are validated for structure and bounds before loading, then blocked positions are repaired
  from the loaded cache. A save holds the NPC pool: loading resumes those actors, and location
  policies cast others through ordinary admission.

## NPCs

- Define each essential NPC in its area header with `NpcPolicy<ID> : AtOneOf<...>` and
  `NpcContent<ID>`, using `When<POS, predicate>` for saved quest conditions. Keep sites and
  conditions together, with no second location registry or per-identity coordinates. Identity,
  portrait row and active slot are independent.
- Preserve the eight-slot compact actor prefix, bounded candidate priority (higher priority, then
  lower ID), guarded offscreen activation and retirement, and pinning of essential NPCs with
  unfinished target or route movement.
- Reacquire actor pointers after NPC-stage compaction. Run the full NPC stage every frame and
  throughout destination scene preparation.

## Build

- Build and test in RelWithDebInfo, and keep the playable `rpg.arduboy` in the repository root
  updated.
- Set an explicit CMake build job limit of four or fewer (`--parallel 4` at most). Higher
  parallelism can exhaust memory under WSL.
- Preserve deterministic rules, fixed capacities, AVM memory and stack budgets, 24-bit code pointers
  and complete stack bounds.
- Keep guest full LTO, and verify the single global `Game`, no game-reference helper arguments and no
  stored map tile positions.

## Tests

- Test behavior and meaningful invariants, not frozen framebuffers or exact animation sequences.
  Routine art, layout and animation edits should not require test updates; keep display captures for
  review.
- Excluding builds, `rpg_integration` (`tests/guest_integration.py`, the only integration target)
  runs within 30 seconds (about 13 now), and the `tiled_pipeline` CTest within 10 (about 5 now).
  Never let coverage exceed these limits: optimize, or prune lower-value cases.
- Put game rules in the native CTest suites. Use the device suite for what only emulation shows
  (frame times, both interpreters, saves on the chip, guest code generation), mostly where frames
  approach 320,000 cycles. Areas far below that budget need no device coverage.
- Device tests hold every frame, from its clock tick to its wait (QA marks in the pacing
  functions), to 320,000 cycles. Only one-off transitions between major game states may exceed it,
  marked with `rpg_qa_frame_transition()`; trim or spread any other work. Never judge a budget by
  gaps between displayed frames, which shift with each frame's drawing time.
- Optimize before cutting: run cases in parallel, start past the opening (`start_new_game`), place
  the player instead of walking, and measure only frames that matter. In `tiled_pipeline`, test a
  rejected sheet through its reader and share one export of the checked-in art.
- Ardens runs over ten times faster than realtime, so profile the harness when a scenario is slow.
  Keep `Device::step` minimal; peripherals sync only when control returns to the test
  (`Device::sync`).
- Delete `rpg_device_tests` scenarios that neither the suite nor a tool runs (`normal`, `fxc`,
  `sounds` and `battle-recordings` serve tools).

## UI panel style

- Model menus and popups on Journal, Party and Supplies, using the panel helpers in `src/render.cpp`.
- Titles use `AVM_FONT_PIXELOIDSANSBOLD` over a horizontal divider; rows and prompts use
  `AVM_FONT_BR5D`. The battle special-attack popup has no title.
- Mark the selected row with a filled seven-pixel-high white bar and black text. Keep one clear black
  pixel between the bar and an adjacent divider or border on the first and last rows, adjusting row
  positions or panel height.
- Use the shared arrow sprites for scrolling and directional adjustment, wherever that movement is
  available.
- Prompts and footers, including battle confirmations, use the shared A and B button sprites with
  adjacent action labels.
