## Game logic and documentation authority

**Read [docs/game_logic.md](docs/game_logic.md) before modifying gameplay logic or authored content.**
Use it as the canonical specification for concrete game behavior, state, rewards, and
dependencies. Code is the executable implementation. Reconcile disagreements between it
and the canon in the same change.

- Update the affected canon entries whenever you add or change a quest, NPC, item, perk,
  special ability, encounter, environmental mechanism, or persistent flag.
- Keep identifiers explicit and consistent. Reuse existing NPCs, flags, item IDs, locations,
  and mechanisms. Record new flags and identity contracts before or alongside implementation.
- Derive quest progression from saved facts and avoid duplicating derived state.
- Review save compatibility when persistent layouts, identity ranges, or saved semantics change.
- Distinguish implemented content from future proposals. Verify the final behavior and keep
  the canon synchronized with exact predicates, numerical effects, and rewards.

| Document | Responsibility |
| --- | --- |
| [Game logic](docs/game_logic.md) | Authoritative gameplay logic, content inventories, saved state, mechanics, quests, dependencies, and rewards |
| [World bible](docs/world_bible.md) | Setting, geography, history, personalities, relationships, and open mysteries |
| [Content authoring](docs/content_authoring.md) | Design principles, density, dialog writing and script format, exploration, quest quality, and review checklist |
| [Quest framework](docs/quests.md) | Technical registry, events, Journal integration, and implementation interfaces |
| [Game design](docs/game_design.md) | High-level vision, goals, scope, and design pillars |
| [Map authoring](assets/maps/AUTHORING.md) and related guides | Technical Tiled map and tileset authoring rules |
| [Ideas](docs/ideas_for_items_perks_abilities.md) | Noncanonical brainstorming. Entries imply neither approval nor implementation |

## Development

- Use C++20 for game code and native C++ tests.
- Spell it "dialog", in identifiers, file names, comments and documents.
- Write spoken words in the `assets/dialog/<script>.md` scripts, which hold only words and choices.
  The owner edits them by hand: keep each box on one line and never hard-wrap these files.
  Keep quest logic in C++, in `src/quests/<quest>.cpp`. See
  [writing dialog](docs/content_authoring.md#writing-dialog).
- Use snake_case for functions and variables, CamelCase for struct types, and ALL_CAPS for constants, macros, enum types, and enum values.
- Indent with four spaces; do not use tabs.
- Put spaces around binary and ternary operators and after commas.
- Do not put a space before opening parentheses after function names or control words: `if(condition)`, `update(game)`.
- Separate for-loop fields with spaces: `for(int i = 0; i < n; ++i)`.
- Put each statement on its own line; avoid multiple semicolon-delimited statements per line.
- Separate function definitions, include groups, and global-declaration groups with a blank line.
- Separate semantically distinct sections within a function with a blank line.
- Follow `.clang-format` for C++ formatting.
- Use `PROGMEM` and `F()` for program data and text; provide their non-AVM definitions for native tests.
- Call `avm_*` methods directly; avoid platform wrappers such as `text()` in `render.cpp`.
- Use the C++ AVM overloads instead of `_P` variants.
- Declare generated assets `constexpr`.
- Use procedural screen functions with local input/display loops; call and return instead of global mode dispatch.
- Access the single global `game` directly for gameplay; do not pass `Game&` through engine or screen APIs. Customize generated `Handler<POS, HandlerStage>` through ordinary `handler_impl` overloads accepting `Gameplay<POS>`, `Tiles<POS>` or `Dialog<POS>` tags. Generated generic functions provide empty defaults. Complete all `STAGE_GAMEPLAY` work, reload the cache, complete all `STAGE_TILES` work, complete `STAGE_NPCS`, update active actors, then run `STAGE_DIALOG`. Blocking interactions belong in Dialog; its terrain flag changes take effect on the next tile pass unless explicitly refreshed. Newly authored handler names must export/compile without handwritten definitions. Do not reintroduce context objects or a frozen world snapshot. `teleported` and consumed frame input are transient globals.
- Runtime tile reads use `cached_tile`; wrong-area and out-of-window reads return `TILE_OUTSIDE`. Do not add offscreen projection or direct PROGMEM tile lookup APIs. Saves validate structure/bounds before loading, then repair blocked positions using the loaded cache.
- Keep guest full LTO enabled and verify the single global `Game`, the absence of game-reference helper arguments and elimination of map tile-position storage.
- Preserve deterministic rules, fixed capacities, and AVM memory/stack budgets.
- Build and test in RelWithDebInfo; keep the playable `rpg.arduboy` updated in the repository root.
- Test gameplay behavior and meaningful invariants, not frozen framebuffer contents or exact visual/animation sequences. Routine art, layout, and animation edits should not require test updates; keep display captures for human review.
- Keep tests fast. The integration suite (`rpg_integration`) must finish within 30 seconds, excluding the build. Never let coverage grow until a suite runs longer: optimize it, or prune or shorten lower-value cases to make room. See [test runtime](#test-runtime).
- Do not hardcode map positions in game code. Name the position as a point object in the map's Logic group and use the generated `positions::` constant. Derive nearby positions as offsets from a marker.
- Before editing maps or tiles, read `assets/maps/AUTHORING.md`.

- Define each essential NPC with `NpcPolicy<ID> : AtOneOf<...>` and `NpcContent<ID>` in its area header; use `When<POS, predicate>` for saved quest conditions. Keep possible sites and conditions together, without a second location registry or per-identity coordinates. Add positions in Tiled. Identity, portrait row and active slot are independent.
- Preserve the eight-slot compact actor prefix, bounded candidate priority (higher priority then lower ID), guarded offscreen activation/retirement and pinned essential NPCs with unfinished target/route movement. Reacquire actor pointers after NPC-stage compaction. Run the full NPC stage every frame and throughout destination scene preparation.
- Python emits map catalogs and area dimensions; C++20 owns chunk specialization and dense PROGMEM function tables. Keep 24-bit code pointers, full LTO and complete stack bounds. A save holds the NPC pool: loading validates it and resumes those actors, and location policies cast others through ordinary admission.

## Test runtime

- The integration suite (`rpg_integration`, `tests/guest_integration.py`) runs within 30 seconds,
  with margin: it takes about 17 seconds on 20 cores. It prints a warning when it runs longer. A
  change that adds a case keeps the total within the limit.
- Spend the time near the frame budget. Keep watch on environments whose longest frames come close
  to 320,000 cycles, such as the boulder gate, fades and menus, battle actions and the opening.
  Areas far below the budget need no continuing device coverage: do not add exhaustive walks,
  playthroughs or per-feature device scenarios for them.
- Cover game rules with the native CTest suites, which are cheap. Use the device suite for what
  only an emulated device shows: frame times, both interpreters, saves on the chip, and guest code
  generation.
- Optimize before cutting: run independent cases side by side, start past the opening cutscene
  (`start_new_game` does), place the player instead of walking there, and measure only the frames
  that matter.
- A scenario written to check one change can stay in `rpg_device_tests` to be run by hand or by
  the on-demand `rpg_integration_full` measurement run, outside the suite.

## UI panel style

- Use Journal, Party, and Supplies as the visual reference for menus and popups. Reuse the shared panel drawing helpers in `src/render.cpp`.
- Draw panel titles in `AVM_FONT_PIXELOIDSANSBOLD` with a horizontal divider below. Use `AVM_FONT_BR5D` for rows and prompts. Keep the battle special-attack popup titleless.
- Highlight the selected row with a filled, seven-pixel-high white bar and draw the row text in black inside it. Keep one clear black pixel between the bar and any adjacent horizontal divider or panel border when the first or last row is selected. Adjust the row positions or panel height to provide that gap.
- Use the shared arrow sprites for scrolling or directional adjustments. Show them where movement in that direction is available.
- Use the shared A and B button sprites with adjacent action labels in prompts and footers, including battle confirmations.

## World content

Before authoring maps, NPCs, quests, encounters, or environmental content,
read [the content authoring guide](docs/content_authoring.md) and
[the world bible](docs/world_bible.md). Keep established setting facts current
with the shipped content and use the linked map guides for technical rules.
