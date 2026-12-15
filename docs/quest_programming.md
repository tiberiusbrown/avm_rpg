# Quests

Quests are compile-time definitions in their own headers. Each quest owns its status, text,
objective, map marker and event handlers. The engine reaches them only through `src/quest.h`, so
adding a quest does not change the Journal, the map or the dialog code.

`src/quest_runtime.cpp` compiles the registry. See [game logic](game_logic.md) for
the canonical quest specifications and reward contracts.

## Files

| File | Role |
| --- | --- |
| `src/quest_ids.h` | `QUEST_ID` and `QUEST_ID_LIMIT`, the stable identities. |
| `src/quest.h` | Public API, `QUEST_STATUS`, event subscriptions and the `Quest<ID>` contract. |
| `src/quest_dispatch.h` | Compile-time validation, subscription traits and the per-ID operation tables. |
| `src/quest_registry.h` | The shipping catalog: includes each quest header. |
| `src/quests/<quest>.h` | The quest's definition: status, Journal text and map marker. It declares the quest's story functions. |
| `src/quests/quest_markers.h` | Shared helpers: a marker that follows an actor, and the flag-order check. |
| `src/quests/<quest>.cpp` | The quest's story: triggers, conversations and rewards, in plain C++. |
| `assets/dialog/<quest>.md` | The words, which the build turns into `dialog::<quest>` functions. See [writing dialog](content_authoring.md#writing-dialog). |
| `src/quest_runtime.cpp` | Generated dispatch, pending evaluation, selection and the public API. |
| `src/journal.h` | Journal layout constants, the view struct and the summary word wrap. |
| `src/logic/story.cpp`, `src/logic/area_village.h` | The calls into each quest's story, in order, and the NPC and object content that reaches them. |
| `src/screens.cpp`, `src/render.cpp` | The Journal screen and the tracked-quest map marker. |

## Identity and registration

`QUEST_ID` is an explicit `uint8_t` enum. `QUEST_NONE` is never a quest. `QUEST_ID_LIMIT` is one
past the largest ID, and it can be overridden with `RPG_QUEST_ID_LIMIT` for a test catalog.

Each quest specializes `Quest<ID>` in its own header:

```cpp
template <> struct Quest<QUEST_GO_HOME> { /* members below */ };
```

To register a quest, add its ID to `quest_ids.h`, add its header to `quest_registry.h`, and
define the specialization. The contiguous range `1` to `QUEST_ID_LIMIT - 1` must be fully defined.

## Quest members

| Member | Required | Signature | Purpose |
| --- | --- | --- | --- |
| `status` | yes | `static QUEST_STATUS status()` | Derived from game state each time it is asked. |
| `title` | yes | `static char const PROGMEM* title()` | The Journal name. |
| `summary` | yes | `static char const PROGMEM* summary()` | Progress text. It may depend on the status. |
| `objective` | no | `static char const PROGMEM* objective()` | The current goal, or `nullptr` for none. |
| `marker` | no | `static bool marker(uint8_t area, TilePos& out)` | The objective's map position in an area. |
| `start` | no | `static void start()` | Records the start fact. Without it, `quest_start` refuses. |
| `consistent` | no | `static bool consistent()` | Rejects impossible saved states. |
| `evaluate` | with `FlagChanged` | `static void evaluate()` | Progress when a watched flag changes. It must change nothing when its facts have not changed. |
| `on` | with `NpcTalked` | `static void on(NpcTalked<ID>)` | Handles one processed conversation. |

Optional members are checked for their exact signature when they are declared. A member with the
wrong signature is a compile error, not an ignored member. Quests declare subscriptions with
`using Watches = Watch<...>;`, and a quest without one receives no events.

The `title`, `summary` and `objective` words are not written in the quest header. They are `# name` texts
in the quest's dialog script, which the members only choose between from saved facts:
`return dialog::go_home::summary_boulders();`. See
[writing dialog](content_authoring.md#writing-dialog).

Status, text and marker queries must not change game state. `start`, `evaluate`, event handlers, and explicit content interactions may set flags.

## Derived status and persistence

Status derives from saved facts. Go Home, for example, reads whether the traveler has set out
and whether they have reached home.

Add a fact only for something that happened. Detect where the player is with a named region
(`game.player_is_in_region`), not with a saved record of their movement, and leave the state of a
movable object in its actor, which the save already holds.

`Game::selected_quest` stores the tracked quest or `QUEST_NONE`. The save
checks the tracked ID and calls each quest’s `consistent()` to reject impossible
combinations. `save_restore()` clears a selection that names an inactive quest.
The save version and persistent-state contracts live in [game logic](game_logic.md).

Computed statuses, summaries, markers, the Journal cursor, pending evaluations and quest notices are not saved.

### Transient state

Pending evaluation bits, the waiting panels and the pending level-up notice are the
`QuestWorkspace` in the exploration share of the runtime workspace
(`src/runtime_workspace.h`), so they take no RAM of their own. Their size grows by one byte
per eight quests, for the pending bits. A battle or a cutscene borrows the workspace:

- `battle_show` presents the waiting panels before it takes the workspace over, and so does
  exploration before a cutscene that comes due during play.
- When the battle or `cutscene_play` is done with it, `quest_resume_after_battle()` empties the queue and the
  level-up notice, and marks every quest that watches a flag as due again. A change that was
  still waiting is therefore not lost, and an `evaluate` may run with nothing new to see.
- Code that runs after `battle_show` returns, such as a victory hook, may update quests as usual.
  Nothing may call into the quest runtime while the battle runs.

## Events

There are two kinds of subscription, and they are delivered differently.

**`FlagChanged<FLAG>`** is a state change. `Game::set_flag`, `clear_flag` and `toggle_flag` notify
quests only when they change a valid flag. A notification sets a pending bit for each quest that
watches the flag, using a PROGMEM table indexed by flag, so an unwatched flag does no quest work.
The quest is evaluated later, at the settle described below.

**`NpcTalked<ID>`** is a discrete occurrence. The conversation handler calls
`quest_emit(NpcTalked<ID>{})` after the dialog and the NPC's own movement have run. Each
occurrence is delivered once, immediately, to the quests that name that NPC. Delivery is a
per-NPC sequence of direct calls, generated at compile time, so it never scans the catalog.

Handlers check prerequisites before they mutate saved state. A single successful transition guards any one-time reward.

## Settling

`update_visible_world` calls `quest_settle()` after the dialog and every world stage, and before
the frame ends. It never runs inside a stage, so it cannot reenter the world update.

Each settle takes up to four passes. In each pass it snapshots and clears the pending bits, then
evaluates the snapshotted quests in ID order. Only active quests are evaluated. A notification
raised during a pass waits for the next pass, so a cascade of up to four steps completes in one
frame, and a deeper cascade continues in the next frame. Pending bits that remain at the end of a
settle are kept, so a notification is never dropped. Settling finishes by clearing a tracked
quest that is no longer active.

`quest_reset()` clears the transient state, and it runs on a new game and on a loaded save.
Loading replays nothing, because flags are restored without notifications and discrete events
are not saved.

## Selection

Tracking is separate from status and from the Journal's highlight.

- Only an active quest can be tracked. `quest_select` refuses any other quest.
- At most one quest is tracked. Selecting another replaces it.
- `quest_start` queues a Quest Start panel that names the quest and shows its starting objective. A (Track) selects it if it is still active. B (Close) keeps the current selection.
- Completion or any other end of activity clears tracking for that quest.
- Tracking changes no quest state.

## Journal

`journal_screen()` opens from the pause menu like Party and Audio. It lists the tracked quest
first, then the other active quests, completed quests, and failed quests. Each group is ordered
by decreasing quest ID. On opening, the Journal caches the two status bits for each quest in
two bitsets, with one status query per quest. It spreads that work across frames for large
catalogs. The scroll window caches its four quest IDs and skips empty bytes in each status group.
Tracking changes reuse the cached statuses. The world stays paused while the Journal is open.

- Up and Down move the highlight. A opens the highlighted quest. B closes the Journal.
- In the detail view, A tracks or untracks an active quest, and Up and Down scroll the summary.
  B returns to the list with the same quest highlighted at its current position. A completed or
  failed quest answers A with the cursor-edge sound.

The list highlights the selected quest and right-aligns its status. The detail view shows the
current goal beneath the quest title. Its footer shows the tracking action when available, the
centered quest status, and Back, in that order. Chevron icons appear when more entries or summary
lines are available.

The summary is wrapped once, when the quest opens. The wrap records line offsets into the summary
in program memory, and it keeps at most `JOURNAL_SUMMARY_LINES` lines. Nothing is copied, so the
Journal has no text buffer. Measurement and drawing use small chunks on the stack.
The native tests check the wrap with a fixed-width stand-in font, which
confirms that lines fit their width and that no text is lost. The device suite opens the Journal
with a listed quest, opens its detail view, captures it for review, and checks that the view
leaves the game state unchanged. A 200-quest guest also checks the frame budget while opening,
scrolling, opening details, tracking, and untracking with dense and sparse lists.

## Map markers

While the world map is open, the tracked quest's marker is drawn if the quest is active, it has a
marker in the displayed area, and that position lies on the display. `quest_map_marker` checks the
tracked quest only. A marker is refused if its area is not the requested one, or if its position
is outside that area, whatever the quest computed.

The marker is a black-edged white diamond that blinks opposite the player's marker. It needs no
asset. Its position uses the same tile-to-map mapping as the player.

`quest_fixed_marker<POS>()` copies coordinates as compile-time values. A quest
can answer with a different position for each area, and may follow an actor: Eliza's Giant Rat
points at the rat or at Eliza while indoors.

The exploration arrow uses the tracked quest's marker. It points toward the
current room's exit (a house's exit, a cave's ladder or way out, or a dungeon's exit, from the
link tables that pair each room with its way out) when the marker is in another room or
outdoors. Its eight bearings use `assets/images/quest_arrows9.png`.
A visible target has a bobbing down arrow above its tile. For an offscreen target,
the player's bearing intersects an inset screen rectangle to place the arrow.
The inset animates the bob. Sprite selection still uses the eight bearings
and does not affect where the arrow lands. It is hidden when there is no tracking target.

`src/quest_runtime.cpp` gathers the link tables into one program-memory table grouped by area
and searches only the rooms of the player's area, whose range the runtime workspace keeps, so
areas and rooms elsewhere cost no frame time. A new kind of link table joins the `Rooms` list
there.

## Compile-time and runtime checks

The compiler enforces:

- every ID from `1` to `QUEST_ID_LIMIT - 1` has a definition,
- the status, title and summary members exist with their exact signatures,
- optional members that are declared have their exact signatures,
- `Watches` is a `Watch<...>` of `FlagChanged` and `NpcTalked` events,
- no subscription is duplicated,
- a flag subscription names a valid flag, and a conversation subscription names a valid NPC,
- every subscribed event has its handler.

`tests/test_quest_validation.py` compiles a negative case for each of these.

Runtime tests cover the rest: `tests/test_story.cpp` plays the shipped quests, and
`tests/test_quest_catalog.cpp` checks selection and tracking rules, marker filtering, the
Journal listing, bounded settling, flag and conversation selectivity, cascades and the behavior
of 200 quests.

The compiler does not check quest semantics. A quest that sets its completion flag from the wrong
place is caught only by a behavioral test.

## Adding a quest

1. Add `QUEST_NEW_NAME` to `quest_ids.h`. Give it the next free value.
2. Record the content and saved-state contracts in [game logic](game_logic.md), then add any flags to `flags.h`. Review save compatibility.
3. Create `src/quests/new_name.h` with `template <> struct Quest<QUEST_NEW_NAME> { ... };`.
4. Include the header from `quest_registry.h`.
5. Write its words in `assets/dialog/new_name.md`.
6. Create `src/quests/new_name.cpp` with the quest's story functions, declared in its header, and
   add the file to `RULES` and to the files that `FIXTURE_RULES` leaves out in `CMakeLists.txt`.
   Call the functions from `src/logic/story.cpp`. See [story functions](#story-functions).
7. Add tests in `tests/test_story.cpp`, and run `ctest` for `story` and `quest_validation`.
8. For a conversation that starts a quest, call `quest_start` unless a previous quest's completion
   already activates it (see [rewards and notifications](#rewards-and-notifications)). For a quest
   reacting to a conversation, subscribe with `NpcTalked` and emit the event from its handler.

Keep a quest's progress in game flags, so that it is saved and restored with the rest of the game.
A quest that reacts to a flag change should subscribe with `FlagChanged`, not poll each frame.

## Story functions

A quest's story is plain C++ in its source file. `story.cpp` calls into the quests:

- **Each frame.** `story_update` calls the quests' update functions in story order. One that
  moved the story on, such as `go_home_update`, returns true, and the later quests wait for the
  next frame, so that a quest panel appears first. Quests whose moments cannot fall in the same
  frame, because each waits on the one before, need no such result.
- **Conversations.** An NPC's `talk()` calls `story_talk(id)`, which asks the quests in priority
  order. A function such as `giant_rat_talk(id)` returns whether the quest had something to say.
  When an NPC serves several quests, chain these calls and put any small talk last.
- **Other interactions.** Content reaches a quest through a function that `story.cpp` forwards,
  as the boulders do through `story_push_boulder`.

Branch on saved facts, say the lines by calling their beats, and record what happened with
flags:

```cpp
if(dialog::giant_rat::plea()) {
    dialog::giant_rat::thanks();
    quest_start(QUEST_GIANT_RAT);
} else {
    dialog::giant_rat::refusal();
}
```

## Rewards and notifications

Content can call `quest_award_reward(quest, experience, gold)` after a confirmed
completion. The runtime credits gold up to the wallet cap, queues a Quest Complete
panel that names the quest and shows party XP and credited gold, and records
level-ups from awarding party XP. Exploration presents quest panels in transition
order after dialog closes, followed by any level-up notice. A conversation in which a character
hands over the reward calls `story_show_rewards()` right after the award, which closes the dialog
and shows the waiting panels before the next line. Put the lines that follow in a beat of their own.

When a report ends one quest and starts the next, derive both statuses from the report flag.
Call `quest_announce_start(next)` once between `quest_award_reward` and `story_show_rewards`.
It queues the active successor's start panel after the reward, where the player can choose to
track it. Give the successor a first objective that leads to the next conversation. Anselm's
notebook report starts Beneath Stonehaven, and Edda advances it by unlocking the vault.

Three panels (`QUEST_NOTICE_CAPACITY`) can wait at once. A start or completion beyond that is
not announced; the quest still changes and its reward still applies, and level-ups are always
announced. Panels only inform, so content must not rely on one being seen: its Track choice is
lost with a dropped start panel. The quest name sits
under each panel's title in the BR5D font, so keep titles within one panel row; a
longer one is clipped. The panels play `quest_start` and `quest_complete`, and a
level-up notice plays `level_up`. Earned perk choices remain available in Party.

## Limitations

- Summaries and objectives are fixed PROGMEM strings, chosen by status. Formatted or streamed
  summaries are not implemented. The interface can add them without changing the registry.
- Static, declared map markers are not implemented. A marker is computed by the quest.
- `FlagChanged` is exercised only by the 200-quest test catalog. The shipping catalog has no flag
  subscriptions, so no shipping evaluation runs.
- `QUEST_FAILED` is part of the derived model and the Journal, but no quest produces it yet.
- The event types cover flag changes and NPC conversations. The synthetic catalog exercises both.
  Shipping interactions directly record their authoritative facts.
