# Venlor content authoring

Use this guide when adding maps, NPCs, quests, encounters, or environmental detail.
Read the [world bible](world_bible.md) for established setting facts and the
[game design](game_design.md) for the larger project goals.

Use [game logic](game_logic.md) for authoritative mechanics, dependencies, and rewards.

## Author for an 8×4 viewport

The Arduboy shows about eight terrain tiles across and four down, with smooth
scrolling. Walk the common routes at game zoom. In dense places, give players
something recognizable to see or reach roughly every screenful. A gap of more
than eight horizontal or four vertical tiles deserves a reason. Buildings,
fences, signs, people, changes in terrain, paths, and small secrets can all
anchor a view. Scenery can do that job on its own.

Favor compact, connected spaces with distinct intersections and occasional
breathing room. Judge density along navigable routes, including from a doorway
and on the return trip. Avoid evenly spaced ornaments. Meadows, forests, lakes
and approaches can be spacious when they establish geography or mood. Give
them an outline, recognizable landmarks, and enough variation to orient by.
Treat all these distances as heuristics.

A map should not look generated. Cliffs, rivers and shores step in
and out, houses sit at their own depths, and fences stand only where nothing
else closes the way. Spend space on ground the player can walk: a thick mass of
water and cliff that nobody can enter is wasted. Barriers change between clean
cliff lines, water and irregular stands of trees, never a long mixture of trees and
rocks. Decide how areas connect before drawing them, and give each its own way from where the story sends the
player, unless the story chains them.

## Settlements

Give each settlement a reason to exist, a visual identity, and a central
landmark. Group useful services near a place people would actually gather.
Arrange houses according to terrain, trades, and streets, never in rows. Connect courtyards,
work yards, gardens, and districts with more than one route where space allows.
Keep thresholds and busy routes clear even when residents are walking.

Place signs where travelers make decisions. Show work through objects and
landscape, such as tools beside a workshop or a path worn down to the water.
Give residents relationships, concerns, and local knowledge. Include something
worth finding by wandering. Let important events change what people say or
where they are, or show their effects in the terrain.

## NPCs and dialog

Give important named residents a voice, an occupation or place in the community,
and an opinion of someone nearby. Let some residents simply talk about their
work, rumors, or local history. Give each a reliable place to look for them,
bounded movement, or an intelligible reason to move. Test approaches with
the shared eight-slot actor pool full or near capacity.

Residents hold their ground (`NPC_BODY_FIXED`). For a character that steps aside, a player who
pushes it makes the engine search for a way around it one pixel at a time, which takes more than a
frame on rough ground. Since a resident never yields, keep its site, leash and route clear of every
way through, and a guest inside their own room; the content test checks both.

Use a choice when distinct topics let the player explore at their own pace, and
require an answer only when the story genuinely needs one. A short exchange is
enough for many characters. Check the actual screen and handle closing a speech
page, canceling a choice, revisiting a topic, and returning after a relevant
event. Keep menu state transient.

### Writing dialog

Spoken words live in dialog scripts, `assets/dialog/<script>.md`, one for each
quest or scene. A script holds only words and choices, and the plain texts that an
author may want to reword: Journal titles, summaries and objectives, signs and chest
messages. The quest logic that decides when to speak, and what follows an answer, is C++.

```markdown
# Eliza's Giant Rat

> A note. The build ignores lines that start with ">".

# summary_start
Eliza has been looking for me. She needs my help.

## plea
ELIZA?: There's a giant rat inside my home! Will you please get rid of it?

## report
ALDEN: The rat is gone, Eliza.

ELIZA: Oh, thank goodness! I knew you could do it.

## topics
ELIZA?: What would you like to know?
- rat: The giant rat
- village: The village
- leave: Never mind

## about_rat
ELIZA: It has teeth like nails.
```

| In a script | Meaning |
| --- | --- |
| `## name` | A beat. Lower-case letters, digits and underscores |
| `# name` and one line of words | A text, which is not spoken. The name is lower-case, like a beat's |
| `SPEAKER: words` | A box, on one line. The speaker is an NPC identity without `NPC_`, such as `ELIZA` or `HOODED_FIGURE`, or `SYSTEM` for a box without a name |
| Several boxes | Shown in order, under one heading |
| `SPEAKER?:` | A yes or no question |
| `SPEAKER?:` and `- name: Label` lines | A choice between two or more options. B backs out |
| `SPEAKER? (must choose):` | A choice that B cannot leave |
| `>` | A note |
| `# Title` | A title for readers. It has a capital letter or a space, so it is no name |

- Never wrap a script by hand: a box stays on one line however long it is, and the build
  rejects a line without a speaker. Use your editor's soft wrap to read it.
- A question ends its beat. Write the replies as further beats.
- A box of any length pages itself, four lines at a time.
- A or B finishes typing the current page. A fresh press of either advances it once the prompt
  accepts input. Yes/no and multiple-choice answers require a release of both buttons and a
  half-second guard before a fresh press can answer.
- A choice without words, `ELIZA?:` followed by its options, shows the options at once.
  Otherwise the words come first, and the options follow under the same name and portrait.
- Each option takes one row, and a label wider than the menu is cut off, so keep labels
  under about 25 characters. Three show at a time, and the list scrolls.
- Curly quotes, long dashes and ellipses become plain ASCII. The font has no other characters.
- A cutscene shows and does not tell. Walk an actor in, draw a prop, or play an effect for what
  happens, and keep the words to what a person would say. A `SYSTEM` box in a scene is a prompt,
  not narration. Monsters never speak, and a person's every line carries a name and a face.
- A flashback opens with `cutscene_caption`, which shows a few words such as "Nine years ago..." on
  black until the player presses A. Write them as a `# caption_name` text, and keep them to one line
  of about 25 characters, or two.

Each beat becomes the C++ function `dialog::<script>::<name>()`, declared in the generated
`dialog.h`. A statement returns nothing, a yes or no question returns `true` for A, and a
choice returns `dialog::<script>::<NAME>`, with a value for each option and `CANCEL` when the
player may back out:

A quest's start panel waits for the next calm moment, and a battle or a scene that takes the
screen shows it first. So start a quest in the conversation where the traveler says yes, and never
between a scene and the fight that it starts: the panel would come up in the middle of the two. A
traveler who comes to such a fight without the quest is started once the fight and whatever follows
it are over (`moon_hunt_wolves_beaten`, `bell_farewell_played`).

```cpp
if(dialog::giant_rat::plea())
    quest_start(QUEST_GIANT_RAT);

switch(dialog::giant_rat::topics()) {
    case dialog::giant_rat::TOPICS::RAT:
        dialog::giant_rat::about_rat();
        break;
    default:
        break;
}
```

A text becomes the function `dialog::<script>::<name>()`, which returns its words in
program memory. The function is `constexpr`, so a constant table such as a sign's
`AreaMessages` can name it, and the Journal reads the quest texts the same way:

```cpp
static auto title() { return dialog::giant_rat::title(); }
static auto summary() {
    return game.get_flag(FLAG_RAT_DEFEATED) ? dialog::giant_rat::summary_defeated()
                                            : dialog::giant_rat::summary_start();
}
```

- A text takes exactly one line of words, never wrapped by hand, and has no speaker. A
  `\n` in it breaks the line, as on a signpost: `West: Watchtower.\nNorth: Village.`
- Name a quest's texts `title`, `summary_<state>` and `objective_<state>`, and put them at
  the top of the quest's script. The code picks a text from the saved facts, so the
  wording changes freely while the conditions stay in C++.
- Signs and plaques are in `signs.md`, and chest messages are in `chests.md`. A chest
  message names its reward, so reword it only along with the reward in the area header.
  The words of a find, such as a rack, a pot or a hollow log, are in `finds.md`: one text
  for taking the item and one for looking again (`_found` and `_empty`).
- Engine feedback such as "The chest is empty." or "You cannot carry all the gold.", menus
  and labels, and NPC names stay in C++, because they belong to the engine or to an
  identity and not to one scene.

Rewording a line, or adding a box to a beat or a text to a script, needs only a rebuild of
the `rpg` target. The build also picks up a new or removed script. Removing or renaming a
beat or text that the code calls fails the build, and the content test rejects one that
nothing uses. A test of the story checks which beats it speaks, not their words.

#### Dialog style

Write in plain, conversational English for an approachable fantasy RPG. Let most people talk
about their work, the place they live, and what they need. Aim for roughly 65% ordinary
conversation and information, 25% serious, mysterious, dramatic, or emotional dialog, and
10% humor. Use that balance as a guide across the game. Malrec can be much funnier than most
people because his grand plans and frequent setbacks suit his personality.

Read each exchange aloud in your head. Use complete sentences that flow naturally, with
conjunctions and contractions where the speaker would use them. The engine wraps and pages
longer sentences. Save fragments and pauses for urgency, surprise, strong emotion, or comic
timing. Use familiar words such as “cellar” and “book of herbs.” Keep established names and
useful fantasy words such as “ward,” “rune,” and “abbey.”

Let a character's concerns, experience, and relationships shape their voice. A miner can
talk about the seam, or a monk can tell a visitor when supper starts. Use jokes that follow
from the situation or the people involved, and let an ordinary conversation end without
a punchline. Give danger, injury, and loss room to matter. Keep aphorisms, elaborate
metaphors, and cryptic remarks rare in everyday speech. Ancient inscriptions and spells
can use a more formal or mysterious voice while still giving the player a fair clue.

| Edit | Before | After |
| --- | --- | --- |
| Let the sentence flow | “The vault's open. Through the arch. Between the lamps.” | “I've opened the vault. Go through the arch behind me and look for the door between the lamps.” |
| Ground the line in daily life | “A garden never asks you to hurry, only to come back.” | “The beans and leeks have done well this year. I just hope the rabbits leave us some cabbage.” |
| Use familiar words | “Ask in the scriptorium who reads that hand.” | “Ask at the library who can read that writing.” |
| Give danger its weight | “One stone giant. One perfectly good bridge. Shall we try to keep the bridge?” | “If that thing gets across the bridge, I don't know how we'll stop it from reaching the village.” |

Read the entire quest or cutscene in play order, including refusals, reminders, early
discoveries, and return visits. Give each speaker only what they can know at that point.
Keep discoveries easy to follow and let the characters react to them. Carry useful directions
forward into reminders, and trim exposition the player just heard or saw. Check details against
the [world bible](world_bible.md), [game logic](game_logic.md), and the map or implementation.
Keep established names, clues, directions, prices, rewards, choice meanings, and action cues.

Use system boxes, tutorials, or other interface text for button presses and numerical rules.
Keep spoken advice grounded in what someone in the world could observe. Write Journal summaries
in Alden's first-person voice. Give him enough information to pick up after a break, including what
he learned, what to do next, and where to go when he knows. Keep objective labels short and
actionable, no longer than about 30 characters: the Quest Start panel wraps and draws the label in
the frame that shows it, and a 41-character label pushed that frame past the 320,000-cycle budget.

Describe what the player can see on signs, plaques, containers, and other objects. Keep clues
specific enough to use, without explaining connections the player can work out. Check directions,
choice labels, and long boxes on the game display, including the page breaks and the moment
each cutscene line appears.

## Quests

Vary play across investigation, exploration, conversation, decisions, combat,
mechanisms, repairs, hidden routes, and reconciliation. Use retrieval or
delivery when the story warrants the trip. Give a quest a premise, a discovery
or complication, a resolution, and a consequence someone can observe. A
clue or physical change can start a quest without an offer. Some discoveries
need no Journal entry or marker.

Connect quests to places and people. Let an outcome change a conversation,
open a route, or explain something useful elsewhere. Keep independent quests
playable in any order. Derive status and objectives from saved facts using
the [native quest registry](quest_programming.md). Use Journal summaries to help a player
resume after a break. Mark useful destinations and leave room for deduction.
Make rewards single-use and test repeated interactions and reloads.

## Story triggers and puzzles

Start a moment from where the player is: test a named region, and record only
the fact that the moment happened. Do not add saved fields that track how far the
player has walked or where an object has been moved. A movable object keeps its
state in its actor, and the save holds it. A change that must outlive the actor,
such as a boulder that stays off the entrance it covered, is a world flag that
the object's location policy reads.

The state of one visit to an interior, such as the plates of an unsolved puzzle,
goes in `game.transient_bits`: teleports clear it and saves keep it. Give the
solved state a world flag, so it stays solved.

A line about something plays only where the player can see that thing while the
words are on screen. The dialog panel leaves the top 33 pixel rows, centered on
the player, and a speaker's portrait and name cover much of the left half, so a
remark about an object belongs within a tile or two of it, with the object ahead. A
trigger that must come before an interaction lies across every route to it.
Prove both in the content test, and look at the device capture with the panel up.

A puzzle never traps the player: not after any order of moves, from either side,
or across saving, loading and walking away. Keep its objects in one 8x4 chunk so
that they reset together, and only when unloaded out of sight.

When solving a puzzle depends on seeing its pieces or clues, use the
[`Companion Exclusions` layer](../assets/maps/AUTHORING.md#objects) to keep companions to the sides.

### Pushable objects

A pushable object, such as a boulder, is a [static NPC](essential_npcs.md#static-objects).
It is an actor only so that its movement can be animated: it ignores collision,
and the logic that moves it decides from tiles whether the move is legal. Author
every environmental puzzle with pushable objects to these constraints:

- **Whole tiles.** An object rests on a tile. Its sites and the ends of every
  move are whole tiles, and puzzle logic reasons about the tiles that objects
  hold, never about pixels.
- **Nothing else in the way.** A push consults only the terrain of the
  destination tile and the other pushable objects. Keep every character and
  enemy away from the object's 8x4 chunk: no site, wandering range or route may
  reach it. The story test rejects a character or enemy site there.
- **Passable destinations.** A push is refused by a destination with any terrain
  collision, even a partial shape, outside the push region or the object's chunk,
  or held by another object. Enclose the region so that every allowed move is one
  the puzzle intends.
- **Clear of the player.** A push moves an object away from the player, who
  therefore never stands in its destination. Any other scripted move, and every
  entrance or teleport destination, must keep objects off the player: one that
  overlaps the player does not hold them, but looks wrong.
- **Room to line up.** The player collides with the object's full 16x16 square,
  and the corner assist does not slide around it. Leave the cell that a push is
  made from open, so the player can stand square to the object.

### Wilderness encounters

Creatures of the open map (`src/logic/wilderness.h`, §6.3 of the game logic) are authored as
point objects in the outdoor map's Logic group, named after the spawn, and as polylines in the
Routes layer for patrols. Pick a kind for the way the traveler should meet it: a **guard** in a
pass, which cannot be passed without contact; a **wanderer** or **hunter** beside a road or open
ground, which can be avoided with care; a **patrol** along a road; or a **keen** or **fast hunter**
near a chest. Keep every site on open, collision-free ground at least three tiles from any
handler, door or other spawn, and prove each guarded way with the content test's pixel-level ground
model, never a tile search, because a partial tile is still standable. Raise the danger toward
Venlor with bigger groups and harder opponents, keep a lone traveler's mandatory fights winnable,
and simulate any new group with `tools/simulate_balance.py` before keeping it. Each spawn costs
one saved defeat bit. Every creature in view costs a full party 15,000 to 25,000 cycles a frame
whether it moves or stands, so keep at most three groups within the 11-by-7 tile view of any
walkable point (four in light terrain, fewer beside the river), and prove it with a device walk
with three companions. The strongest groups are Venlor's, of four creatures including the Venlor kin
(Dire Manticore, Dread Gargoyle, Sentinel, Wraith, and Seer, §6.2 of the game logic); no group elsewhere has more than
three, and none elsewhere has a kin.

## Caves and dungeons

Establish why the place exists and what sets it apart. Vary geography,
branches, hazards, mechanisms, enemies, and traces of previous occupants to
fit that premise. A quiet or short cave can be as distinctive as a dangerous
one. Put rewards where a person might have left them. Use sightlines and
nearby clues to show the relationship between a mechanism and its effect.
Players should be able to reason through it from observation. Walk every
relevant configuration, including dead ends, reverse entry, changing a
lever twice, returning through a hazard, and loading a save after leaving.
Preserve a way out.

For an interior that occupies a whole area, declare `handler_impl::AREA_EXIT<AREA>` with its inside
exit marker, and include that header in `src/quest_runtime.cpp`, which builds the table of ways out for
the arrow. Use a room region for quest guidance when multiple interiors share an area. An indoor area with
neither fails the build, which prints its number (`generated/area_ids.h`).

A quest marker inside a building or a cave needs one at its door outdoors as well:
`quest_fixed_marker<SomeDoor>(area, out) || quest_fixed_marker<PlaceInside>(area, out)`. Without the
door, neither the map nor the arrow shows anything until the player walks in. `tests/test_story.cpp`
checks every quest at every debug start.

Let the traveler walk on while a mechanism works, if half or more of what changes is in view. Hold him
and move the camera (`hold_player`, `camera_watch`) only to show a change that is out of view.

A puzzle dungeon allows [no saving](game_logic.md#16-pause-menu-unlocks):
leave its area out of `area_allows_saving` (`src/save_areas.h`), which allows saving
outdoors, in friendly interiors and between battles in the ritual chamber. Where the way to the far end is
long or dangerous, open a way back from there, such as a passage that a plate or
lever unlocks, so that nothing has to be crossed twice, and keep one way in and
out.

Put a plate and the gate that it works on one screen, eight tiles by four, so that the player sees what
the plate does. Every mechanism in a room must matter to its answer. Search the board again with the
mechanism taken out: if the fewest moves stay the same, it only misleads.

Do not cut an entrance into a cliff beside a ramp, a ladder, or a gap that the player is meant to find.

### Sliding-block boards

Name the board, each block's initial west or north end, the reset, and any targets in the
area's Logic layer. Give `SlidingBlocks` immutable definitions with each block's axis, length,
inclusive range for its first tile, and three consecutive terrain and static sprite frames.
Allocate a non-overlapping run of `game.transient_bits` and check `sliding_blocks_valid`
at compile time. Every possible footprint must be on authored floor within the map. Use
ordinary tile substitutions for stationary pieces and leave their underlying terrain in the map.

Pressing A in line with a carved end pushes it away from the player. Pressing A from the side
moves the stone toward the selected end. Queue end interactions during Dialog. Call `tick`
once per simulated frame in Gameplay, including when the active block is beyond the cache.
Pass a region of guaranteed walkable, portal-free floor to `interact` for pushes whose far end
can reach beyond the cache. The mechanism checks the other blocks' positions there.
Call `show_sliding_blocks` once after each cache reload in Tiles. The tile pass restores the
board, while the moving block holds its collision and the newly
entered cell with manually managed static NPCs. Handle completion after `tick` reports a
committed slide. Keep gate flags, rewards, reset behavior and solved arrangements in the area.
The runic cave resets with a same-area passage to a clear landing, which also clears any live
animation.

Keep a walkable perimeter and place the reset and exit outside the range of every block.
Search reachable arrangements with both kinds of activation stance, excluding the entering
cell, and verify that the player can still walk to the perimeter after each move. Replay a
solution through the engine. [Runic cave logic](game_logic.md#711-runic-cave)

### Obstacles that kill

An obstacle that can end the game, such as the crystal cave's spikes, waves and stepping stones,
uses the shared [environmental defeat](game_logic.md#77-environmental-defeat) (`src/hazard.h`)
and these rules:

- **Keep time with the shared obstacle clock** (`src/logic/obstacle_clock.h`), whose header says
  how to use it. It reads `game.ticks` and keeps no state, so every attempt meets the same rhythm,
  and a cycle of any rate runs on without a skip when the counter wraps. Give obstacles with
  different periods their own rates, and start their sounds with `obstacle_clock_reaches()`.
- **Judge in the gameplay stage** and call `player_defeat()`. It runs before the tile reload and
  the overlap repair. Show the obstacle in the tile pass from the same rules, so what strikes is
  what is on screen. Ground that comes and goes is a real tile substitution, never an overlay,
  so collision follows it.
- **Warn before striking**, on screen and in sound: a tell on the thing itself, and one on the
  ground it will strike when the thing may be off screen.
- **Allow no saving** in its area. Every attempt then starts from a save made outside, and no
  obstacle has to be eased for a load.
- **Give safe ground between obstacles**, and windows long enough to react: a second or more in
  which setting out gets across without stopping.
- **Prove it natively.** Search the positions and ticks to show that every course can be crossed
  both ways from any tick, that none can be walked around, and replay the routes through the
  engine, as `tests/test_crystal_cave.cpp` does.
- **Mark ground companions should avoid.** Draw unnamed, tile-aligned rectangles on the
  `Companion Exclusions` object layer. Cover the whole area a hazard can strike and leave
  approach tiles outside the rectangles.

### Debug starts

A debug start begins a new game at a puzzle, quest step, encounter or timed event. Set `DEBUG_START` in
[`src/logic/debug_start.h`](../src/logic/debug_start.h), build the `rpg` target, and press A at the
title in `rpg.debug.arduboy`. The standard FX and FX-C packages always use the normal title flow.
Set `DEBUG_START` to `DEBUG_START_NONE` to use that flow in the debug package too.

A debug start takes the place of the saved game, whatever save there is, and every press of A at
the title starts it afresh. The story is told as far as the start needs and the menus unlocked, and
what comes after is untouched. Saving during one overwrites the save slot.

**Quest starts** (each name begins `DEBUG_START_`), in story order, each with everything before it:

| Start | Where and when | Next step |
| --- | --- | --- |
| `RAT_GREETING` | In Alden's home, Go Home done | Eliza calls out the moment the first frame runs |
| `RAT_PLEA` | Facing Eliza, who has greeted the traveler | Talk to Eliza |
| `RAT_BEDROOM` | In the hall west of Eliza's bedroom, the plea heard | Step in: the rat scene plays, then the class choice |
| `RAT_CLASSES` | In the bedroom, the rat seen | Choose classes; the Party hint follows and the rat chases |
| `RAT_REPORT` | Facing Eliza, the rat beaten | Talk to Eliza: reward and potion |
| `TROUBLE_OFFER` | Facing Bram on the bridge, after Eliza's Giant Rat | Talk to Bram |
| `TROUBLE_CLEARING` | In the southern clearing | Fight the bat and the rat, then find the mark |
| `TROUBLE_REPORT` | Facing Bram, with the mark seen | Report; The Missing Watchman starts |
| `WATCHMAN_BRIDGE` | On the opened bridge | Cross to the countryside |
| `WATCHMAN_TOWER` | At the watchtower's door | Meet Garrick and clear the tower in either order, then search east of the sign |
| `WATCHMAN_ESCORT` | At the tower, as Garrick sets out | Follow Garrick to the ruin and fight the slime |
| `WATCHMAN_REPORT` | Facing Bram beside the bridge, with the ruin seen | Report |
| `GARRICK_HOME` | Inside Garrick's home, both quests complete | Ask Garrick to join |

The Giant Rat starts hold level 1 and only what the quest has given by then: its reward and potion
come from the report itself. The traveler of the others has the experience and potion earned by that point and the gold of its quests and chest
(level 2 through the first three starts, level 3 through `WATCHMAN_REPORT`, then level 4), with the Step and Strike classes,
every perk still to choose and full HP and AP. From `WATCHMAN_BRIDGE` on, the lights-out cave has
been solved and the traveler wears its Leather Jerkin.

**Stone guardian starts** begin a step short of the rocks on the south road, with every quest
done, the menus open and the party rested. The win rates are those of a careful player, from
`tools/simulate_balance.py`; each party's perks are already spent.

| Start | Party | Careful player wins |
|---|---|---:|
| `GUARDIAN_UNPREPARED` | Alden 3, Step / Strike, nothing equipped | 0% |
| `GUARDIAN_ARMED` | Alden 3, Leap / Rend, Leather Jerkin | 39% |
| `GUARDIAN_EVEN` | Alden 4, Charge / Strike, Hunter's Blade and Leather Jerkin | 52% |
| `GUARDIAN_VETERAN` | Alden 4, Charge / Reach, Hunter's Blade, Leather Jerkin and Moon Shard | 95% |
| `GUARDIAN_COMPANION` | Alden 3, Glide / Arc, nothing equipped, with Garrick at level 1 | 89% |

**The veteran party.** Every start past the stone guardian (the southern mine, the abbey, the
Chains Below, the moon road, Isolde, the ford, the orchard, the bell, Cold Iron, the Reader of
Marks and Rubbings, The Fallen Brother, Beneath Stonehaven and the quarry starts of the fifth
seal) brings the party of `VETERAN_PARTY` in [`src/logic/debug_start.cpp`](../src/logic/debug_start.cpp), built so
that a player who is only testing the story wins its fights with ease. Alden is level 5 with Charge
and Reach (movement rank 0, attack rank 2), the Hunter's Blade, Leather Jerkin and Moon Shard, and
Garrick is along at level 5 (attack rank 2) with the Cleaver Axe, Guardian Crest and Balanced
Hourglass. These were the items that no quest handed out; The Black Knight, The Stolen Hour and the
rest of step 12 now do (Maud, Corin and Hesper), so a start holds them early, and a test of those
gifts takes them back first (`forget_garrick_things` in `tests/test_story.cpp`). From `tools/simulate_balance.py`
(Charge and Reach, 30,000 positions, 20 games) this pair wins every time against the honor guard,
the golem, the veteran, a stone giant, Malrec, the king slime, and three manticores, and 15
times in 20 against two stone giants. Alden alone wins the honor guard 8 times in 20. A quest
that hires a companion still has two places for them. The hollow mountain's starts put Tamsin and
Matthias in Garrick's place. The stone guardian's starts above keep their
own parties, because those are the calibration of a real player's preparation; so do the starts
before the guardian, whose party is the one the story has earned by then. The story test's
`debug_start_alone` sends Garrick away from a start, so that the tests of the later quests, which
are written for a traveler who travels alone, keep their baseline, and `veteran_party_starts`
checks the party itself.

**Other starts before a fight** were checked with the same simulator (20 games, 30,000 positions, the
class pair that the start gives) and win every one, so they keep their parties. Before the guardian,
Step and Strike: the clearing's bat and rat (level 2), the tower's skeleton and bat (level 3, Leather
Jerkin), the ruin's slime (alone or with Garrick), the sunken hall's two spiders (level 3 or 4 in the
Jerkin) and the giant rat at level 1. From the hollow mountain on, Charge and Reach with Alden at
level 5 and Tamsin and Matthias at level 1: the King Slime, the crossing's wave and its stone giant
with the bat, the banquet rats, the loose monsters, both summonings, Malrec and the dragon. Alden alone
at level 5 beats the dragon every time, and Voss's duel (Alden alone) every time. The starts named
`ALONE` have no Brenna, Jory or Voss at the bridge, but Garrick is along. Without him, Alden alone
wins the stone giant and the bat 5 times in 20, so a test that wants a traveler alone sends him away.
The stone guardian's starts are not changed: they are a ladder of preparation, from a fight that cannot
be won to one that is, and that is their use. `tools/simulate_balance.py --party` names Alden, Garrick,
Isolde, Tessa, Cuthbert, Maud, Eliza, Brenna, Tamsin, Matthias and Voss. To study the drinks or a chain
of fights, `rpg_balance_sim` takes `--member alden:level=5:drink=draught+tea` (a member who starts at
the ceiling above the maximum), `--then stone_giant+giant_bat` (a second fight with the party as the
first left it, with the game's recovery and experience) and `--between potion+draught:0` (supplies
used before each later fight, each with an optional member index); the results are in
`docs/suggestions.md` §9.

**Midway starts** (each name begins `DEBUG_START_MIDWAY_`) put the traveler at places around the
map for walking the world, with the main story half told: A Shorter Road is done, the bridge is built,
the stone guardian has fallen, the Fifth Seal is the tracked quest, and the hollow mountain, the last
crossing and Venlor are all ahead. Every one has the same full party, from `MIDWAY_PARTY` in
[`src/logic/debug_start.cpp`](../src/logic/debug_start.cpp): four at level 10 with their perks spent
(movement rank 2, attack rank 3), 500 G, and ten Potions, five Elixirs, three Revives, five Ethers,
and two each of the Draught and the Tea. All twelve pieces are different and are the best of their
slot for the way each member fights:

| Member | Classes | Weapon | Armor | Relic |
|---|---|---|---|---|
| Alden | Charge / Reach | Vanguard Lance | Traveler's Boots | Balanced Hourglass |
| Garrick | Charge / Reach | Cleaver Axe | Iron Mail | Vital Pendant |
| Matthias | Step / Blast | Sparring Mace | Moonweave Robe | Pack Totem |
| Tamsin | Vault / Arc | Duelist's Rapier | Guardian Crest | Dawn Pendant |

Garrick is placed without a join panel, and Matthias and Tamsin are placed with the party as in the
hollow mountain's starts. The traveler has the pieces that quests and chests still hold, so those places show
their empty text. The wilderness's creatures (§6.3 of the game logic) are out, and the starts are
at least seven tiles from every one of them, on ground that is open for three tiles around, so that the
first seconds are quiet.

| Start | Where | Near |
|---|---|---|
| `VILLAGE` | Below Alden's door | The village, with the cave road and the north meadow near |
| `NORTH_MEADOW` | `MidwayNorthMeadow` | The meadow north of the village, wild beasts about |
| `WEST_MEADOW` | `MidwayWestMeadow` | The open ground by the watchtower road |
| `TOWER` | Below the watchtower's door | The west's creatures |
| `QUARRY` | Below the hoist | The far terrace's chest and its hunter |
| `ABBEY` | The abbey's court | The lowland beasts |
| `STONEHAVEN` | Below the sign on the road into Stonehaven | The south road and the east road |
| `SOUTH_ROAD` | `MidwaySouthRoad` | Wolves and goblins on the road west of Stonehaven |
| `RIDGE` | `MidwayRidge` | The hills in the middle of the map |
| `LAKE` | `MidwayLake` | The lake's south shore and the chest that a hunter guards |
| `PLATEAU` | `MidwayPlateau` | The meadow southwest of the plateau, a walk below the ramp that a guard holds up to its chest |
| `VENLOR_ROAD` | `MidwayVenlorRoad` | The meadow north of the road to Venlor, west of its patrol and toll bridge |
| `KEEP_LAWN` | `MidwayKeepLawn` | The keep's lawn, with its patrol, gargoyle, and manticores |
| `HEADLAND` | `MidwayHeadland` | The headland road under the lookout and its chest |
| `ARMORY` | Below Alden's door | The village, with every piece of equipment owned and unworn, for the Party panel |

**Item trial starts** try three late pieces (§4.1 of the game logic): the prizes of The Vanishing Act,
The Unbeatable Sir Bertram, and The Backward Burglar. Each has the midway party with one piece on Alden,
and a battle with a band of four on the
river's south bank (`ITEM_TRIAL_SPAWN`: a dread gargoyle, a gargoyle, a manticore and a skeleton)
begins as soon as the world appears.

| Start | Alden wears | To try it |
|---|---|---|
| `DEBUG_START_HEROS_COAT` | Hero's Coat, at 2 HP | Accept the formation and let Alden take a hit, or move him twice |
| `DEBUG_START_SHOWMANS_HAT` | Showman's Hat | Select Alden and confirm on any friend or foe |
| `DEBUG_START_BURGLARS_CLOAK` | Burglar's Cloak | In formation, select Alden and place him anywhere |

The nine `Midway` positions are point objects of the outdoor map's Logic group, snapped to open ground.
`midway_starts` in `tests/test_story.cpp` checks each start's place, the party, the gear and that no
fight begins in 150 frames.

**The Lost Explorer starts** (each name begins `DEBUG_START_`), in story order:

| Start | Where and when | Next step |
| --- | --- | --- |
| `EXPLORER_OFFER` | In the village, just south of Nessa, who paces outside the barn | Talk to Nessa |
| `EXPLORER_RETURN` | South of the bridge into the village, back from the ruin with Bram's report made | Walk north; Nessa calls out and asks |
| `EXPLORER_ENTRANCE` | Two tiles south of the way down to the sunken hall, with the quest taken | Walk north into the hall |
| `SUNKEN_HALL` | Just inside the sunken hall, with the quest taken | Solve the block chamber |

`EXPLORER_RETURN` has the traveler of `GARRICK_HOME`. The other three have the traveler of
`WATCHMAN_BRIDGE`, the earliest who can reach the hall.

**`DEBUG_START_PRACTICE`** starts northeast of the camp with the bridge open and the camp rats
already defeated. Wait five seconds in exploration for Malrec's practice session, then head toward
the camp to find the rats again.

**`DEBUG_START_RUNIC_CAVE`** starts just inside the burial chamber with its original block
arrangement and the treasure gate closed.

**`DEBUG_START_CRYSTAL_CAVE_PARTY`** starts one tile south of the cave entrance, facing north with
Garrick, Eliza, and Brenna in the party. The cave begins with its chest unopened and its shortcut
closed.

**`DEBUG_START_SOUTHERN_MINE`** starts just inside the southern mine, in the skeleton's gallery, with
both gates shut and no creature defeated. Every quest is done and the stone guardian has fallen. The
mine's three fights come one after another with no place to save or rest, so the party is the
veteran party above, with five Potions, two Elixirs, a Revive and two Ethers for healing between
the fights.

**`DEBUG_START_ABBEY`** starts in the abbey's court, east of the fountain and facing west, with every
quest done and the stone guardian fallen. The party is the veteran party, without the mine start's
extra supplies.

**The Cold Iron, Reader of Marks and Rubbings starts** (each name begins `DEBUG_START_`) have the
traveler of `ABBEY`, and begin a few steps before each scene that the three quests added
(`docs/game_logic.md` §2.4), with everything before it:

| Start | Where and when | Next step |
| --- | --- | --- |
| `COLD_IRON_OFFER` | In the smithy, west of Ulf and facing him, the quest not yet asked | Talk to Ulf |
| `COLD_IRON_FORGE` | The same place, with the quest taken and the ore in hand | Talk to Ulf: the forging scene follows, and a second word brings the fang |
| `STONEHAVEN_GATE` | Just south of the sign where the road enters Stonehaven, sent by Bram and nothing learned | Ask the townspeople, or read the notice in the Town Hall: no marker shows |
| `READER_ODILE` | South of the village inn's door, with a neighbor's word that Odile may know | Go in and talk to Odile; the marker leads to her |
| `RUBBINGS_OFFER` | In the Archive, facing Edda from the south, with the lead to her | Talk to Edda: the greeting ends The Reader of Marks, and the offer follows |
| `RUBBINGS_EAST` | Three tiles north of the meadow's mark, with the paper | Face into a ring and press A to examine it |
| `RUBBINGS_OAK` | Three tiles south of the oak's mark, with the east mark copied | Trace the old cut at the trunk and stand on the mark |
| `RUBBINGS_QUARRY` | Four tiles east of the quarry's mark, with two marks copied | Turn the brake wheel on the cart northwest of the mark and return |
| `RUBBINGS_RUINS` | Four tiles east of the ruin's mark, with three marks copied | Push the covered quarter north from the southeast quarter |
| `RUBBINGS_ANSELM` | In the scriptorium, facing Anselm, Edda having read all four copies | Talk to Anselm: the reward and the copies scene follow |

Each mark's start is on the side that the mark's guards are not on, but the oak's spiders, the quarry's
ghost and the meadow's ghost and skeleton chase a traveler who goes near, and a fight comes before a
scene. The story test walks from each of the four mark starts onto its mark.

**The Chains Below starts** (`docs/game_logic.md` §2.19) begin at the quarry with the veteran party,
five potions, two elixirs and a revive, because the quarry has nowhere to rest. Prefix each name
with `DEBUG_START_`.

| Start | Where and when | Next step |
| --- | --- | --- |
| `CHAINS_OFFER` | East of Hale at the miners' dwelling, facing him, the quest not yet asked | Talk to Hale |
| `CHAINS_HOIST` | South of the hoist, facing it, with the quest taken and selected | Press A and say yes: the cage goes down, and the fight follows |
| `CHAINS_REPORT` | The same place as the offer, with the goblins beaten | Talk to Hale: the reward and the apron follow |

Winning the fight from `CHAINS_HOIST` plays the reunion scene at once.

**The Hungry Mirror, The Moon Hunt and Isolde starts** (`docs/game_logic.md` §2.20, §2.21). Prefix each name
with `DEBUG_START_`.

| Start | Where and when | Next step |
| --- | --- | --- |
| `MIRROR_ROOM` | Just inside the room of mirrors, at the arch in its south wall, with Petra's request taken and selected | Solve the room (`docs/game_logic.md` §7.19), then walk out through the arch: the girl's scene follows in the house |
| `MOON_ROAD` | On the south road, two tiles north of the first pennant, with the bridge open and the veteran party and three potions | Walk south: Dunn calls for help as the wolves come into view. Talk to him and say yes for the fight |
| `ISOLDE_OFFER` | In the inn, facing Isolde, with the wagon and Garrick home, the knife and shawl given, and the veteran party | Talk to her: the offer. Yes brings her at level 3, refusal leaves her where she is |
| `ISOLDE_FULL` | The same place, with Eliza and Brenna along so that all four places are taken | Talk to her: she gives the way to her room and keeps the offer. Dismiss Brenna and ask again |

The mirror room has no saving, so its start is how it is played. A start in the room is also how to
check a change to its map: the content test and the story test prove the rules, and the start shows
the room as drawn. The moon start's party wins the fight more often than the traveler who finds
the wagon at level 3 or 4 (§6.3).

**The One That Got Away, The Briar Queen and The Bell of the Dead starts** (`docs/game_logic.md` §2.22, §2.23, §2.24) use the veteran
party with the bridge open and three potions. Prefix each name with `DEBUG_START_`.

| Start | Where and when | Next step |
| --- | --- | --- |
| `FORD_OFFER` | On the village bank, east of Hamlin, facing Hamlin, the quest not yet asked | Talk: the ask. Yes plays the bite and starts the quest; refusal leaves it and the ask repeats |
| `FORD_ROCK` | On the causeway's rock, facing the jammed rod, the trail followed and the quest selected | Press A on the rod and say yes: the pull plays and the fight follows. Then take the rod to Hamlin |
| `FORD_REPORT` | The same place as the offer, the fight won and the quest selected | Talk to Hamlin: the reward and the Ferry Bead follow |
| `BRIAR_OFFER` | Outside the orchard's gate, east of Tessa, facing her, the quest not yet asked | Talk to her: the ask. Yes starts the scene and the fight |
| `BRIAR_REPORT` | The same place, the queen beaten and the quest selected | Talk to Tessa: the thanks, the rosette, her coat for 48 G, and her offer to travel |
| `BELL_OFFER` | In the abbey infirmary, south of Cuthbert, facing him, the quest not yet asked | Talk to him: the ask. Yes takes the quest and sends the traveler to the grave |
| `BELL_GRAVE` | In the graveyard, south of the oldest grave, facing it, the quest not yet asked | Press A on the grave: the knock. Yes starts the scene, the fight and the farewell |
| `BELL_REPORT` | The same place as the offer, the honor guard beaten and the quest selected | Talk to Cuthbert: the thanks, the pay, Wilfrid's arrival, and his offer to travel |

Winning the ford's or the orchard's fight from its start plays the scene first. The float and Piers's account are played from the offer start: walk east past the bridge. Tessa's offer can be
refused and stands, waits while the party is full, and brings her back as she left when she is
dismissed and asked again, and Cuthbert's offer does the same. `tests/test_story.cpp`
(`serpent_of_the_ford`, `briar_queen`, `bell_of_the_dead`, `bell_afterwards`) plays all of it, and a
party of `tessa:level=1` or `cuthbert:level=1` in `tools/simulate_balance.py --party` includes them in
a balance run. The Bell of the Dead's device scenario (`graveyard`) plays the scene, the fight and
the farewell twice, with the sound on and with it off.

**The Black Knight, The Stolen Hour and The Ghost Ship starts** (`docs/game_logic.md` §2.25, §2.26,
§2.27) are built on the crossing's start with the giant down, so each has everything that the story
needs for the quest, with the veteran party (Alden and Garrick), three Potions and the bridge open.
Prefix each name with `DEBUG_START_`.

| Start | Where and when | Next step |
| --- | --- | --- |
| `KNIGHT_OFFER` | In the gate hall, west of Maud, facing her, the quest not yet asked | Talk to her: the ask. Yes takes the quest |
| `KNIGHT_STAND` | Before the armor's stand, facing it, the quest taken | Press A and say yes: the scene plays and the bout follows. A loss costs nothing |
| `KNIGHT_REPORT` | The same place as the offer, the armor beaten and the quest selected | Talk to Maud: the thanks, the crest, and her offer to travel. The sword, the lance, the boot and the yard's mace are the finds of the hall |
| `HOUR_BAKERY` | In the bakery, south of Hesper at her oven, the quest not yet asked | Talk to her, then check Corin's workbench for the key |
| `HOUR_CLOCKS` | Before the clockmaker's wall of clocks with the key | Press A on the wall: the backward clock lets the hour out, and shaking it fights the imp's cousin |
| `HOUR_REPORT` | On the east bank, south of Corin, with the hour restored | Talk to Corin: the thanks and the pendant. Hesper's cleaver is for sale in the bakery |
| `SHIP_OFFER` | On the street, south of Pell, the quest not yet asked | Accept the errand and read the signals on the stove in the galley hut |
| `SHIP_SHORE` | Facing the mooring stump with the signals learned | Knock twice for the post to call the crew and start the fight |
| `SHIP_REPORT` | The same place as the offer, the crew beaten and the quest selected | Talk to Pell: the thanks and the pay. The compass and the hut's stove are the finds |

**The Vanishing Act starts** (`docs/game_logic.md` §2.29) are built the same way, each with everything
that the quest has told before it. Prefix each name with `DEBUG_START_`.

| Start | Where and when | Next step |
| --- | --- | --- |
| `ROSE_DOOR` | At the weaver's door, with nobody asked | Press A: Alden breaks it in, and the scene in the house gives the silk rose |
| `ROSE_FIELD` | West of the western field, with the silk rose | Walk east: the scene, and then two wolves |
| `OLD_FOLD` | Just inside the cellar of the old fold | Solve the board and read the poster: the old act plays |
| `ROSE_RIVER` | West of the river's islets | Solve the board and read the note on the far islet |
| `ROSE_BRIDGE` | South of the scarecrow by the abbey bridge | Read its note, and fight the guard for the brass rose |
| `HALL_OF_CABINETS` | Just inside the Hall of Cabinets | Solve the first board and fight the creature beyond it |
| `ROSE_HALL_TWO` | Where the creature stood, with the portcullis up | Solve the second board: Agnes is behind the door |
| `ROSE_GREEN` | North of the old fair green | Walk onto it: the scene, the fight with Pettifer, and the end |

**The Unbeatable Sir Bertram starts** (`docs/game_logic.md` §2.30) are built the same way. The three
sites can be done in any order, and each start has the ones above it done. Prefix each name with
`DEBUG_START_BERTRAM_`.

| Start | Where and when | Next step |
| --- | --- | --- |
| `INN` | In Stonehaven's inn, facing Sir Bertram, with nobody asked | Press A: his story, the news, and the start of the quest |
| `TARN` | Just inside the cave of the Tarn | Solve the board and fight the slimes: the first flashback plays |
| `TOR` | Just inside the cave of the Tor | The same, with a plate and a gate, and a brute |
| `CRAG` | Just inside the cave of the Crag | The same, with webs, and giant spiders |
| `ROOM` | In the inn, below his room, with all of his gear found | Go up into the room and look in the basket |
| `SHORE` | North of the shore where the thread ends | Walk south: Linnet's scene |
| `STRAND` | Just inside the cave on the Strand | Solve the board with both of them |
| `BEAST` | Below the Beast's den, with the board open | Walk north: the scene, the fight, and the plaque |
| `TRUTH` | In the inn, facing Sir Bertram, with the Beast beaten | Press A: the true version, and the coat |

**The Backward Burglar starts** (`docs/game_logic.md` §2.31) are built the same way, each with the ones
above it done. Prefix each name with `DEBUG_START_BURGLAR_`.

| Start | Where and when | Next step |
| --- | --- | --- |
| `BOOT` | In Voss's rooms, with nobody asked about the burglar | Talk to Voss: the boot, the night, and the key on the floor |
| `MILL` | Just inside the cellar under the mill | Walk the lock, and fight what nests beyond it |
| `LAKE` | Just inside the store at the lake | The same, with a raft |
| `WATCH` | In the west street, before the barrels | Walk up to them: the watch |
| `CART` | On the west road, before the handcart | Walk up to it: the scene, the fight, and the invitation |
| `KITCHEN` | In Bess's kitchen, facing her | Press A: the quarry's key |
| `QUARRY` | Just inside the quarry store | Walk the lock with the ore cart, fight, and read the ledger |
| `GRANARY` | In the granary, with the ledger read | Talk to Bess, and move the third sack |
| `LOCK` | Under the granary, before the first lock | Ring for Bess, and walk through |
| `LOCK_TWO` | Between the two locks | The same, with Bess and a cart |
| `OSBERT` | Past both locks | Walk into the last room: the scene, the ambush, and his arrest |
| `ROUNDS` | In the square, facing Bess, with Osbert caught | Press A: the rounds, and the cloak |

Maud's offer can be refused and stands, waits while the party is full, and brings her back as she
left when she is dismissed and asked again. `tests/test_story.cpp` (`black_knight`, `stolen_hour`,
`ghost_ship`, `all_pieces`) plays all of it, and `maud:level=1` in `tools/simulate_balance.py --party`
includes her in a balance run.

**The Wizard's Familiar starts** use the veteran party after the pie. Prefix each name with
`DEBUG_START_`. The standard packages ignore this setting.

| Name | Place | What to do |
|---|---|---|
| `FAMILIAR_ABBEY` | At the abbey, facing Malrec, with Gilbert's custody | Talk to him: the rat sneezes and bolts |
| `FAMILIAR_KEEP` | At the bars of the keep's cell | The same, through the bars |
| `FAMILIAR_NEST` | In Eliza's hall, the rat loose and the quest taken | Walk into the bedroom for the rat's summons and the fight |
| `FAMILIAR_HOME` | Beside Eliza, the rats beaten | Ask Eliza to keep the rat, or carry it to Malrec |

`tests/test_story.cpp` (`wizards_familiar`, `homecoming`) plays both custody places, both homes for
the rat, a bridge built and not built, and a lone traveler who took no side quest.

**The Fallen Brother starts** use the veteran party with Rubbings and The Reader of Marks
complete. Prefix each name with `DEBUG_START_`. The standard packages ignore this setting.

| Start | Next action |
|---|---|
| `FALLEN_OSWIN` | The Fallen Brother is tracked. Talk to Oswin at the church door. |
| `FALLEN_MATTHIAS` | Ask Matthias between the pews about the footsteps. |
| `FALLEN_SEARCH` | Press A facing the scratches beside the last bed. |
| `FALLEN_STAIR` | Walk north onto the uncovered stair. |
| `MALREC_CELLAR` | Explore from the entrance with both creatures alive. |
| `FALLEN_MIRRORS` | Turn the first mirror. Both creatures are gone. |
| `FALLEN_DESK` | Read the notebook at the unlocked desk. |
| `FALLEN_RECRUIT` | Accept or decline Matthias's offer in church. |
| `FALLEN_FULL` | Talk to Matthias with Garrick, Eliza, and Brenna along. Dismiss a companion and ask again. |
| `FALLEN_ANSELM` | Give Anselm the notebook in the scriptorium. |
| `FALLEN_EDDA` | Beneath Stonehaven is tracked after the reward. Ask Edda for the map. |

**Beneath Stonehaven starts** follow The Fallen Brother. Use the prefix `DEBUG_START_BENEATH_`.
The party is the veteran party, with Voss added at `BOOTS`. From `ARMORY` onward, Alden has four extra Potions.

| Start | Next action |
|---|---|
| `EDDA` | Follow the tracked objective to ask Edda for the map and unlock the vault. |
| `VAULT_DOOR` | Press A at the door between the lamps. |
| `VAULT` | Explore from just inside the Archive vault. |
| `RECEIPT` | Search the case against the back wall. |
| `IVEN` | Give Iven the receipt in the tollkeeper's office. |
| `BOOTS` | Do the same with Voss along for the argument. |
| `ARMORY` | Press A behind the counter to unlock the undercroft. |
| `UNDERCROFT` | Start just inside and read the instructions by the south gate. |
| `SOUTH` | Push the first stone north with A when the gate rises. |
| `SPIKES` | Cross both traps from safe ground below the first. |
| `NORTH` | Wedge the faster second gate. |
| `STORES` | Enter the storeroom with both groups alive. |
| `CASE` | Take the map after both victories. |
| `REPORT` | Give Edda the map and watch or skip the summoning at Venlor. |

**The Fifth Seal and A Shorter Road** begin at the end of `DEBUG_START_BENEATH_REPORT`.
Use the prefix `DEBUG_START_` for these additional starts. All are outdoors.

| Start | Next action |
|---|---|
| `ROAD_SIGN` | Read the sign before the north road bends west. |
| `ROAD_EAST`, `ROAD_WEST` | Talk to Tamsin or ring the bell from the village bank. |
| `ROAD_BEETLES`, `ROAD_EARLY` | Fight at the stack or accept after clearing it. |
| `ROAD_LOGS`, `ROAD_RESET` | Push the north log or reset one finished runner. |
| `ROAD_BOAT`, `ROAD_POST` | Take the line across or loop it around the stone. |
| `ROAD_HAUL`, `ROAD_LAST` | Make all three pulls or just the last one. |
| `ROAD_JOIN`, `ROAD_FULL` | Talk to Tamsin after the crossing, alone or with three companions. |
| `ROAD_SHOP` | Find her outside the boatwright's. |
| `FIFTH_WILLA`, `FIFTH_SELLA` | Hear the village news or meet Sella by the lake. |
| `FIFTH_TORCH`, `FIFTH_DIRECT` | Try the right torch after meeting Sella or arrive by the old road without doing either task. |

**The Hollow Mountain** starts as the torch reveals the stair. Use the torch starts above
for that handoff. The debug package starts just inside the mine with Tamsin and Matthias. Each name below also takes the `DEBUG_START_` prefix.

| Start | Next action |
|---|---|
| `HOLLOW_MOUNTAIN` | Head up from the entrance to the points. |
| `HOLLOW_CART` | Release the loaded cart. |
| `HOLLOW_DRAIN` | Pull the drain lever. |
| `HOLLOW_RIVER` | Cross west on the crystal pulse. |
| `HOLLOW_TUNNEL` | Enter the chamber or try the open shortcut south. |
| `SEAL_CHAMBER` | Meet Malrec, evade the slimes, and darken two distinct crystals with A. |
| `HOLLOW_ESCAPE` | Watch the pack escape, then run south. |
| `HOLLOW_BRAM` | Warn Bram and begin The Last Crossing. |

**The Last Crossing** has debug starts with and without help for each bridge battle. Use the solo starts to
see what happens when nobody from Stonehaven arrives in time.

| Debug start | Situation |
| --- | --- |
| `CROSSING_LANE` | Face the bat outside the barn. |
| `CROSSING_HIDING` | Talk to Rook before clearing the lane. |
| `CROSSING_ROOK` | Rescue Rook after clearing the lane. |
| `CROSSING_INN` | Visit Rook at Corwin's infirmary. |
| `CROSSING_ALONE` | Meet Bram without optional help. |
| `CROSSING_GIANT_ALONE` | Face the giant and bat without reinforcements. |
| `CROSSING_WATCH` | Hear Bram describe all the optional help and receive Ulf’s parcel after the first wave. |
| `CROSSING_GIANT` | Pell arrives in time to cover the east road. |
| `CROSSING_EDDA` | Hear Edda's plan on the north bank. |

**Malrec's Madness** starts at the end of `CROSSING_EDDA`.
Each name below takes the `DEBUG_START_` prefix.

| Debug start | Situation |
| --- | --- |
| `VENLOR_DOOR` | Unlock the keep from the court. |
| `VENLOR` | Turn the statues inside the entrance. |
| `VENLOR_BANQUET` | Fight the rats and explore the treasury and library. |
| `VENLOR_CELLS` | Face the escaped monsters. |
| `VENLOR_STAIRS` | Walk north into the ritual chamber. |
| `RITUAL`, `RITUAL_SECOND` | Start either wave at the circle. |
| `MALREC`, `DRAGON` | Face Malrec or see his final spell. |
| `DRAGON_SOLO` | Face the dragon with Alden alone. |
| `DRAGON_ENRAGED` | Enter the fight at half dragon HP and see Malrec's reaction. |
| `DRAGON_BREATH` | Start with a row already marked and one turn to evade. |
| `CIRCLE` | Break the circle and decide Malrec's fate. |
| `MALREC_ABBEY`, `MALREC_CELL` | Visit Malrec at either destination. |
| `PIE` | Speak to Eliza at home. |

**`DEBUG_START_BARN`** starts inside the village storehouse with the crate over the hatch.
**`DEBUG_START_BARN_CELLAR`** starts at the bottom of the ladder with the saws running and the
shortcut closed.

**Every puzzle interior area has a debug start.** With each new area:

1. Add a value to `DEBUG_START_POINT`, before the quest starts, and declare a
   `debug_start_<area>()`.
2. Define it in `debug_start.cpp`: call `start_after_story()`, set any flag that the way into or out
   of the area depends on, and `arrive<>()` at the outside end of its passage. Add its case to
   `debug_start()`.
3. Cover it in the story test's `debug_starts()`: the player arrives, and can walk out.

**A new quest start** takes its place in story order in `DEBUG_START_POINT`: add the facts and
rewards of its step to `start_in_quests()`, place the traveler by a map position in `debug_start()`,
and cover it in the story test's `quest_debug_starts()`. A quest that lies past the stone guardian
(Stonehaven, the lowland marks, the abbey) starts from `start_past_the_guardian()` instead, and
takes a place before `DEBUG_START_TROUBLE_OFFER`, because every value from there on is read as a
point in the earlier quests or the guardian's parties. A quest that adds a scene gets a start
shortly before it, and the story test follows the start to the scene.

## Lore and rewards

Reveal Venlor in small pieces through work, turns of phrase, inscriptions,
ruins, and objects. Let clues gain significance when players encounter other
evidence. Defeated enemies return when Malrec practices, until he falls.
Residents need not know why, and can have differing accounts of what comes back. Preserve
room for later stories about old magic and the world's changing behavior.

Reward curiosity with supplies, equipment, gold, experience, shortcuts,
information, relationships, or visible improvements. Prefer effects that
change a choice over another numerical increase. Scale rewards to the
challenge and explain their presence through the setting.

## Play and presentation

Teach mechanics through early choices and clear landmarks. Signal danger
before contact, keep early battles manageable (the first need not be impossible
to lose, only easy), and put recovery and saving
within reach. A defeat, in battle or by an obstacle, returns the player to the
title screen. Use existing art, animation, audio, services, and mechanisms
before adding new systems. Keep return walks short and let players decide what
to pursue next.

Read the [outdoor guide](../assets/maps/AUTHORING.md) and the relevant
[interior](../assets/maps/AUTHORING_INTERIOR.md),
[cave](../assets/maps/AUTHORING_CAVE.md), or
[dungeon](../assets/maps/AUTHORING_DUNGEON.md) guides. The
[Tiled pipeline](tiled_pipeline.md) explains Logic markers, generated
positions, handlers, and asset generation. Use the named positions in the
owning area's code.

## Acceptance checklist

- [ ] Review generated previews and walk a few actual 8×4 views in both directions.
- [ ] In the preview, look for straight natural edges, houses in a row, solid dead space,
      redundant fences and areas that connect the wrong way.
- [ ] For each remark about something in the world, check that it shows while the words do.
- [ ] Run `python tools/review_content_density.py` and inspect sparse stretches in context.
- [ ] Check navigation, doors, portal arrivals, NPC approaches, and actor retirement.
- [ ] Try alternate orders, cancellation, repeat interactions, save/load, and post-quest reactions.
- [ ] Try puzzle branches and returns, including saving on either side of a mechanism.
- [ ] For obstacles that kill, check the traversal windows, the warnings, saves and retries.
- [ ] Check warnings, recovery, readable dialog, and one-time rewards.
- [ ] Give a new puzzle area its [debug start](#debug-starts).
- [ ] Update the world bible and run asset, native, and guest validation.
