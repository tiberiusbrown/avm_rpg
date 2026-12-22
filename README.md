# Venlor

C++20 exploration on the 128x64 Arduboy AVM display, with 16x16 terrain and
alpha-masked characters. Use the D-pad to move, A to interact, and B to open the pause menu.
A hostile creature that comes within a tile starts a battle.

A new game opens with a [cutscene](docs/game_logic.md#21-opening): the camera drifts through a
ritual chamber to Malrec, who summons skeletons, asks for a dragon, and gets a giant rat.
The summoning goes on until A, once the blinking button appears. Then Alden wakes from a
nap in a forest clearing west of the village. Boulders have rolled into the
only way out, so the first task is to push them aside and walk home. There Eliza is waiting with a
problem: a giant rat in her bedroom, in the house across the village. Dealing with it leads to Bram,
the watchman on the village's only bridge: creatures have gathered by the old mine, and once they
are driven off Bram opens the bridge to the [south road](docs/game_logic.md#79-the-south-road-and-the-watchtower)
and asks the traveler to find Garrick, a watchman who never came back from the old watchtower.
After clearing the tower and meeting Garrick, search just east of the tower sign for his spear.
Garrick leads Alden to a ruin where a slime bursts from a burned mark. After the fight and
the report to Bram, Garrick can join the party. Brenna can join after Alden reports that the southern
mine is clear. A boulder in the cliffs at
the north edge of the first clearing hides an optional [cave](docs/game_logic.md#73-lights-out-cave)
with a floor puzzle and a chest, and a mine door in the southern clearing leads to an optional
[vault](docs/game_logic.md#74-laser-vault) where turning mirrors lead a beam of light. In the
village, a dresser in an abandoned house hides a way down into
[a shrine](docs/game_logic.md#75-the-abandoned-house-and-the-forgotten-inscription) whose lantern
shows hidden markings. A cave mouth in the northern cliffs behind Eliza's house opens into an
optional [crystal cave](docs/game_logic.md#76-crystal-cave) that tests timing: fields of spikes,
crystals that send out shockwaves and a chasm of stones that come and go, to a vault with a chest
and a shortcut back. The village [barn](docs/game_logic.md#712-barn-and-cellar) has a
pushable crate over a ladder to a cellar with moving saw blades. Being struck by these hazards
[ends the game](docs/game_logic.md#77-environmental-defeat). The shop sells supplies, the inn lets
a room to rest in for 10 gold, and the villagers have a few words for a passer-by. The
[world bible](docs/world_bible.md) describes the village, its residents and the story so far, and
the [game logic canon](docs/game_logic.md) details the shipped quests.

Teleports, including entering and leaving buildings, use the same 320 ms dither fade through
black as battles. The destination's camera, tile cache and actors are prepared while the screen
is black. The shared fade adds no static RAM.

The pause menu slides in from the left, easing halfway to its target each frame while the
world fades to 50% black. Up/down selects **Resume**, **Save**, **Party**, **Supplies**, **Journal**,
**Map**, **Jukebox**, **Audio**, **Load**, or **New Game**. A activates the selection, and B resumes with the
reverse animation. The compact black panel has a white border and black outer edge.
The story unlocks **Journal**, **Party** and **Supplies**, the last with a potion from Eliza once the
giant rat is gone. A new game has no supplies.
Map appears only outdoors, where it scrolls over the whole overworld. Load appears in
exploration and battle when a valid save exists, including immediately after saving. Save appears
outdoors, in friendly interiors, and between battles in the ritual chamber. After saving, a **Game saved** panel stays open until A
or B closes it and resumes play. New Game opens a centered confirmation panel. A fresh A
press after 240 ms starts the game from the opening cutscene, keeping your existing save
available through Load. B cancels immediately.
Seven rows fit in the pause panel. When more entries are visible,
the list follows the inverted selection bar and arrow sprites show entries above or below.
Up/down still wraps between the first and last available actions.

Party opens an eased sliding panel on the overview of the first member. Left and
right switch members and wrap at either end. Up and down choose **Specials**, **Perks** or **Equipment**; A
opens the highlighted category, and B climbs back one level. B on the overview closes the panel and returns
directly to gameplay, and A never closes it. Party pages change without replaying the slide, and the world
is not drawn while the panel covers the screen.
- The overview shows level, current/maximum HP and AP and XP on one line, then the movement and
  attack types, above the category list. For parties with more than one member, chevrons flank the
  member counter.
- **Dismiss** appears for every member but Alden. The companion returns their equipment and goes
  home. They rejoin at the same level with their movement and attack perks, full HP and AP, and
  zero XP toward the next level. Ask Garrick at his home or Brenna at the miners' dwelling to rejoin.
- **Specials** lists the 2 AP starter from level 3 and the 3 AP signature from level 5. A opens
  the selected special's cost, range, and effect. Up and down scroll the description.
- **Perks** shows two ordered tracks, one for the member's movement class and one for their attack
  class. Press A on a track to list its four ranks, each marked Earned, Ready or Locked. Press A on a
  rank to read it. The next rank shows **Learn** when the member has a choice to spend: press A to
  open the confirmation, then A to learn it permanently or B to cancel. Focusing on one track unlocks
  its rank 4 perk at level 8. Extra choices stay pending. Item effects are on the Equipment page.
  A `!` beside Party in the pause menu and a star beside the member's name mark pending choices.
  Victory shows the names and new levels of members who leveled up, with `Perk available!`
  when the reward earned a choice. Quest experience uses the same level-up notice after dialog closes.
- **Equipment** shows the selected member’s weapon, armor and relic, with the effect of the
  highlighted slot's item on the fourth line. Use left and right to switch members. Press A on a slot to see compatible owned items, who wears them, and the **Unequip**
  action. Press A on an item to inspect it, then A again to equip or transfer it. B returns to
  the picker at the same item. Replacing or removing equipment keeps it available to the party.
  Unconscious members can inspect gear and must recover before changing or transferring it.
  Equipment changes preserve current HP and AP, clamping either value if its maximum falls.

Equipment ownership uses the item flag range. Member slots store zero for empty
or one plus the item ID. See the [equipment catalog](docs/game_logic.md#41-equipment-item-catalog)
for effects and acquisition.

The panel's navigation lives only while it is open, so closing and reopening Party starts at the overview
of the first member. Learning a perk leaves current HP and AP as they were.

The [progression rules](docs/game_logic.md#5-character-classes-progression-and-perks)
list the available perks and specials. Alden travels alone, and chooses movement and attack
classes before the first fight. The world stays frozen while the menu is open and music
continues.

Journal opens a full-width list of quests that have started, with their state and tracking. A opens a quest, where its summary wraps and its goal is shown, and A there tracks or untracks it. Only one quest is tracked at a time, and its marker appears on the map. See [docs/quest_programming.md](docs/quest_programming.md).

**Supplies** opens a full-width panel with the same slide, fade, row highlight, footer buttons
and wrapped descriptions as Party and Journal. Up/down selects a carried stack. An empty inventory
shows "No Supplies!".
A inspects it, then opens a target list or Elixir confirmation. The target list shows every member
and skips ineligible members as you move the highlight. A uses the item and returns to the list.
B goes back one page and closes the list to resume exploration.

Map opens a scrollable monochrome exterior overview at two pixels per tile. Whole
buildings have hollow silhouettes and simple roof outlines. Cliffs use a solid one-pixel
line and fences use single-pixel dots. A one-pixel shore surrounds water with a 25% dither
fill. Trees use a fine 50% checkerboard.
Cloud covers uncharted terrain, with a puffed white edge wherever it meets explored
ground. The map checks four diagonal points eight tiles from the player's
feet on each axis. Each point inside the map reveals its 16×16-tile chunk. Saving keeps
those discoveries. The tracked quest's marker can appear over the fog.
A opens a small popup to place your own marker at the cursor, or to move or delete one; B
cancels it. Your marker takes the tracked quest's place, on the map and on the exploration
arrow, and leaves that quest active. Tracking a quest again removes your marker.
The view centers on the player as far as the map borders allow. The cursor starts at the
player, and a separate blinking square marks the player after the cursor moves away.
The crosshair gently expands and contracts, with an opaque
black outline around its arms and an open center. D-pad taps adjust its position precisely;
holding accelerates over sixteen frames independently to one pixel per frame on each axis,
so diagonal movement is faster. Scrolling starts within twelve pixels of a screen edge.
B returns directly to gameplay. After the pause panel slides out, a 240 ms dither
through black reveals the map. Exiting uses a 320 ms dither through black to restore
the fully visible world. The map cursor and player marker appear when the entry
reveal finishes. Gameplay stays frozen throughout each transition and music continues.
A is reserved for future marker and travel actions.
Save writes the existing single save slot and immediately sets the save flag, without readback. Selecting Load eases the panel out
while fading the world completely to black, restores the saved world while hidden, then
fades it completely back in before play resumes.

Selecting **Audio** eases the pause panel out to the left, then immediately eases the
Audio panel in from the right. The world remains frozen at 50% fade throughout the
handoff. Up/down moves the selection bar between **Music** and **SFX**.
Arrow sprites show which directions the selected slider can move. Left/right adjusts it,
with repeat while held. Volume sliders run from Off to 200% in 31 positions, with a default of 100%.
B eases Audio out and returns directly to gameplay.

Audio settings take effect immediately and are stored alongside progress when **Save** is
selected. Startup initializes defaults (both stream gains 128, shown as 100%), then loads valid
saved settings. Starting or continuing from the title and later Load actions preserve the current settings;
only the Audio menu changes them during play.

**Jukebox**, outside battle, plays any song of the soundtrack. Its panel slides in like the
Audio panel and lists the songs by title, five at a time, with arrow sprites for the rest. It
opens with the selection bar on the song that is playing, which a note icon marks. Up/down moves
the bar and wraps. A plays the selected song, or stops it when it is already playing. While
sound is off, the title row says so and A turns sound on with the selected song. The title row
also reports a music volume of zero. The selected song loops while the panel is open. B
returns to gameplay and to the music of the player's surroundings, which carries on with the
playing song if it is one of its own.

The build automatically discovers every `assets/music/*.avms` score and adds it
to the soundtrack and the jukebox. It uses `avm_music.py` through `tools/compile_music.py` to emit
C++ constexpr assets and generates the song IDs and playback list. Add or remove
a score and build normally; no CMake or C++ song-list edits are needed. To have a place or the
battles play a song too, add it to `ZONE_SONGS` or `BATTLE_SONGS` in
[`src/music_zones.h`](src/music_zones.h).
Track titles come from each score's `title` setting, with the filename as a fallback.
The FamiTracker reference files remain in `assets/music/imported/`.

| Song | Character | Key / meter | BPM | Loop |
|---|---|---|---:|---:|
| Morning in the Meadow | Original pastoral theme: breathy pulse flute, rocking harp, slow saw roots, no drums; quotes the Venlor theme in two halves | G major / 4/4 | 76 | 75.789 s |
| Glade and Hearth | Original woodland-village theme, soft and calm: a gentle pulse flute, lute and rolled chords, saw bass, two bird calls (`peaceful2.avms`) | G major / 6/8 | 84 | 68.572 s |
| Peaceful Village | Original NES-inspired town theme over a stepwise descending bass (`peaceful3.avms`) | D major / 4/4 | 96 | 60.000 s |
| Iron and Ember | Original battle theme: a running hook, a singing middle over flowing arpeggios, and a climbing charge (`battle.avms`) | E minor / 4/4 | 160 | 18.000 s |
| Blades at Dusk | Original battle theme: a syncopated 3+3+2 riff over a galloping bass, a soaring middle and a climbing turnaround (`battle2.avms`) | A minor / 4/4 | 168 | 17.143 s |
| Vespers | Abbey music: a tolling bell, plainsong over a drone, a three-part hymn, and an Amen; quotes the Venlor theme in two halves (`abbey.avms`) | D major and Dorian / 4/4 | 66 | 80.000 s |
| Banners of Stonehaven | Stately walled-town theme: a horn tune over lute arpeggios and a walking bass, a bustling market section, and a soft tabor; ends on the Venlor theme's answer (`stonehaven.avms`) | F Mixolydian / 4/4 | 108 | 57.778 s |
| Call of Venlor | Epic main title: a galloping march in which the singing Venlor theme returns between new tunes | D major / 4/4 | 160 | 63.000 s |
| Stone and Shadow | Dark, foreboding cave march: swelling drone, tolling bell, distant drums and a slow minor tune with a glimmer in the middle (`cave.avms`) | E minor / 4/4 | 68 | 91.765 s |
| Where the Light Ends | Opening cutscene, Venlor keep and ritual chamber (`creepy.avms`) | D Phrygian / 4/4 | 56 | 85.714 s |

[`peaceful.avms`](assets/music/peaceful.avms) is *Morning in the Meadow*, one of the songs of the wilds: 24 bars at 76 BPM in G major, in one quiet style. A breathy flute sings its own eight-bar tune
over G Em C D | G Em C D, with a rocking harp (one chord a bar, in eighth notes) and slow saw roots, and no
drums. The [Venlor theme](docs/venlor_theme.md) is only quoted, in G, and its two halves are far apart. The question
(`D4 | G4 A4 | D5 C5 A4`) opens the second section over G D and is left unanswered by the song's own music,
and the answer (`C5 D5 G5 A5 | G5 D5 G4`) is held back until bars 21-22, where it is the song's final cadence
over C G; its last G swells, vibrates and rings into the coda. The rest is the song's own music: the tune,
a rising contrast over Em Am D | Am D | Em D, and the tune's first half again. Held flute notes swell with a
12 cent vibrato. The score uses 16 ms automation, channels 0/1/2, and leaves noise free; channels 0 and 2
carry the song if an effect borrows channel 1. The score needs no manual detuning: the
compiler tunes every note five cents flat and corrects each by at most six cents more (see
[`docs/audio.md`](../../docs/audio.md#note-tuning)). The lead and the harp never rest for a full beat,
because the synthesis interrupt costs more per frame with each sounding voice and the
pause animation's frame-timing check tolerates only small steps in that load. The generated catalog exposes it as
`MUSIC_PEACEFUL` with the title **Morning in the Meadow**.

[`title.avms`](assets/music/title.avms) is *Call of Venlor*, the main title: 42 bars at 160 BPM (63 seconds) in D major,
in one epic style from start to finish: a bright pulse horn, offbeat chord stabs, a galloping saw bass
and a drum kit. It plays the [Venlor theme](docs/venlor_theme.md), a four-bar, thirteen-note lyrical melody
meant to return throughout the soundtrack, three times, each time the same over D A G D, between three
pieces of new music. After a heartbeat of toms and a swelling roll the theme enters on a crash, its long notes
swelling with 16 to 22 cent vibrato, and is followed by a rising fanfare riff. A flowing second tune in
eighth notes follows, then a bridge of long falling and rising arpeggios that climbs to a held E6 under a
growing roll. The theme returns, then the riff, then the theme a last time, whose final D rings into a
fading heartbeat that leads back to the start. The noise voice plays kicks, snares, three toms, crashes and
snare rolls made with `noise_retrigger`. The theme takes 12 of the 42 bars. The score compiles to about 23 KB
and sends at most five events in any 20 ms frame. With the song playing, the animated title still holds
its 50 Hz pace (600 frames in 12 seconds, longest interval 332,136 cycles). The generated catalog exposes it as
`MUSIC_TITLE` with the title **Call of Venlor**.

[`abbey.avms`](assets/music/abbey.avms) is *Vespers*, the abbey's song: 22 bars at 66 BPM, with no
drums. The church bell tolls D, A, E, D while a drone on D swells. A single voice then sings a
Dorian plainsong over an open fifth, and a second voice joins it a fifth below in parallel organum.
The brothers' hymn follows in three parts, in D major. It opens with the question of the
[Venlor theme](docs/venlor_theme.md), has a suspension at its half close, and ends with the theme's
answer and a plagal "Amen" on a held D, from which the loop returns to the bell. Channels 0 and 2
carry the song if an effect borrows channel 1.

[`stonehaven.avms`](assets/music/stonehaven.avms) is *Banners of Stonehaven*, the walled market
town's song: 26 bars at 108 BPM in F Mixolydian. A horn calls at the gates, then plays the town's
stately tune over lute arpeggios and a walking bass. A quicker pipe tune over a bouncing bass is the
market, the town's tune returns, and the second half of the
[Venlor theme](docs/venlor_theme.md) closes the loop. The tabor is sparse, because Stonehaven's
streets leave each frame little time to spare. Channels 0 and 2 carry the song if an effect borrows
channel 1 or 3.

[`cave.avms`](assets/music/cave.avms) is *Stone and Shadow*, the song of the village caves and
dungeons: 26 bars at 68 BPM (91.8 seconds) in E minor. It is dark and foreboding but a real song,
with a singable tune, honest chords and a steady bass, and none of the spoiled consonances of the creepy track. After a two-bar intro (a drone on E swells,
a distant bell tolls E and B, and one drum answers) the tune enters on a 50% pulse "horn": two four-bar phrases
over Em C | Am B and Em C | D Em. The first climbs to F# and leaves D# hanging over the dominant; the second
answers it and walks down to a low E. A quiet turning chord outlines each bar on channel 1, the bass tolls roots
and fifths, and a deep drum marks beats one and three. The middle section is a glimmer in the cavern over
C G | Am Em | C G | B B: the lead climbs to B5 in a ringing voice, a plucked arpeggio drips beneath it, the
drums and bass begin to march, and the last two bars lean on the dominant under a growing roll. The tune then
returns in a brighter horn over a marching bass in quarter notes, and its last E fades into the drone that
opens the loop. Lead and bass carry the song if an effect borrows channel 1 or 3. The score compiles to about
25 KB, sends at most four events in any 20 ms frame, and renders as loudly as the title song without clipping.
It does not quote the Venlor theme. The generated catalog exposes it as `MUSIC_CAVE` with the title
**Stone and Shadow**.

[`creepy.avms`](assets/music/creepy.avms) is *Where the Light Ends*, the cave's earlier song.
It plays in the [opening cutscene](docs/game_logic.md#21-opening) and returns in Venlor's keep
and ritual chamber. Its 20 bars at 56 BPM combine a breathing drone, drips a semitone or a
tritone off the drone, a limping music box, a heartbeat and a scream.

Sound effects cover battles, menus, mechanisms, doors and the places themselves. Each
`assets/sfx/*.avms` score is a one-shot effect, and the build compiles them all with
`tools/compile_sfx.py` into `generated/sfx_ids.h` and `generated/sfx_data.h`; add a score and it
becomes `SFX_<FILE>`, played with `sfx_play` from `src/sfx.h`. Only one effect plays at a time, and it
borrows the music's harmony voice, its noise voice, or both, while the melody and bass continue.
Noise carries the impacts. Nothing plays while the SFX option is zero, because a muted effect would
still take the music's voices.

`sfx_play(effect, then)` can chain two effects: `then` starts as soon as `effect` ends, unless
something else starts first. A lever's click is followed by the grind of the gate it opens that way.
The platform starts the second from `input_wait_frame`, which every loop that shows frames waits in,
so the chain needs one byte of static RAM and works in menus, dialog and fades alike.
`sfx_ambient` plays an effect only when none is playing or waiting, so the sounds of the
surroundings never cut off a sound that answers the player.

| Effect | Heard when |
|---|---|
| `battle_start`, `victory`, `defeat` | A battle opens, and its result appears |
| `quest_start`, `quest_complete` | A Quest Start or Quest Complete panel appears |
| `level_up` | A level-up notice appears, after a quest panel or a battle result |
| `cursor_move`, `cursor_edge` | The cursor moves a cell, or is pushed against the board's edge |
| `select`, `cancel`, `error` | A hero is selected, the selection is cancelled, or A changes nothing. Menus use `select` for A and `cancel` for B |
| `step`, `leap` | Each footfall of a walking unit, and a rogue's jump and landing |
| `strike`, `thrust`, `bite`, `smash` | A fighter's or rogue's, spearman's, wolf's, or brute's attack lands |
| `bow`, `arrow_hit` | An archer shoots and the arrow flies, then lands |
| `clash`, `price` | A move engages adjacent enemies, or costs only its blood price |
| `fall` | A unit is defeated, after the blow that defeated it |
| `enemy_turn` | The enemy's turn starts |
| `menu_tick_a` to `menu_tick_e` | The cursor moves through a menu, one of the five picked at random |
| `lever_on`, `lever_off` | A lever is thrown on, and back off |
| `plate_down`, `plate_up` | A pressure plate sinks under the player, or rises again when stepped on once more |
| `door_unlock`, `orb_light`, `chest_open` | A barred door is forced, the orb wakes, a chest opens |
| `boulder_roll` | A pushed boulder rolls one tile and settles, for as long as the slide lasts |
| `grind_open`, `grind_close` | A gate, archway or block of stone slides open or shut |
| `spike_rattle`, `spike_thrust` | Near a spike field of the crystal cave, its tips rattle out, and it strikes |
| `crystal_charge`, `crystal_pulse` | Near a pulse crystal, it charges, and its wave bursts out |
| `stone_crack` | A stepping stone starts to crack beneath the player |
| `perish` | A map obstacle strikes the player down, as they blink away before Game Over |
| `scrape_open`, `scrape_close` | Spikes sink into the floor, or thrust up out of it |
| `bridge_extend`, `bridge_retract` | A bridge runs out over a chasm, or folds away |
| `door_open`, `door_close` | The player enters a house, and leaves it |
| `bird_chirp`, `bird_coo`, `bird_trill`, `bird_tweet` | Outdoors, a bird sings from the trees |
| `bee_buzz`, `water_plip`, `water_splash`, `wind` | A bee works the flowers, a drop or a fish stirs the water, and a gust of wind reaches the player |
| `creak`, `fire_crackle` | A house floor creaks, and a hearth, stove, campfire or torch crackles |
| `drip_a`, `drip_b`, `bat_squeak`, `crystal_chime`, `steam_hiss`, `rumble` | In the cave, drops fall, bats wheel, crystals ring, a vent starts to blow and stone settles |
| `wisp_moan`, `chain_rattle` | In the dungeon, a wisp moans and a chain stirs in the dark |
| `arcane_swirl`, `arcane_cascade`, `arcane_spark`, `arcane_surge` | In the opening cutscene, magic gathers, rains down, bursts and breaks loose |
| `summon_flash`, `summon_blink`, `summon_smoke`, `summon_bolt`, `summon_vortex` | A cutscene actor arrives in a burst of light, a flicker, a cloud, a lightning strike or a vortex |

The pause menu ticks as it opens and with every move through its list, with one of five small
sounds chosen at random, so a list never sounds mechanical. A plays `select` and B plays `cancel`.
The Audio screen ticks as a slider moves, at the new SFX level, and a slider at its end bumps once
per press. Every menu picks its tick from the millisecond clock at the press, which keeps no
state and leaves the game's random numbers alone.

**Mechanisms** have a kind (`MECHANISM_LEVER`, `MECHANISM_PLATE`, `MECHANISM_DOOR`, `MECHANISM_ORB`,
`MECHANISM_CHEST`, and `MECHANISM_GATE`, `MECHANISM_BLOCKS`, `MECHANISM_SPIKES`, `MECHANISM_BRIDGE` and
`MECHANISM_RUNE` for the cells that only follow a flag). The kind in a table row of
`src/logic/mechanisms.h` says how the player works the cell, whether a second operation undoes the
first, and what each change sounds like. Every operation goes through one function, which sets or
clears the flag and plays the cell's own sound and then the sound of what its flag moves, so the cave's
lever clicks and its gate grinds, and the dungeon's plate sinks and the east gate grinds. A flag that a
load or a test sets changes the cells without a sound, because only the player's operation is heard.

**Environment sounds** come from `src/soundscape.h`, which finds them the way `src/ambient.h` finds
animation: from the game tick, the area and a tile, with no state, nothing in the save, and nothing
heard while the tick is frozen. Each 256-tick epoch (5.12 seconds) holds at most one sound, and it
is there about two times in three. It looks at up to three tiles within five columns and three rows
of the player, and the ambient class of the first tile that has a voice decides what is heard: a bird
from the trees, perches and grass, a bee over flowers, a fish or a drop at the water, a creak on a house
floor, the crackle of a stove or a torch, a drip, a bat or a ringing crystal in the cave, and a moan,
a rattling chain or settling stone in the crypt. Outdoors a gust of wind is heard on the tick when
its line reaches the player, as the grass bends there, and a cave vent hisses on the tick that it
starts to blow, which warns that it is about to bar the way. Standing still, the player hears about
eight sounds a minute outdoors (a third of them wind), five in the cave, three in the dungeon and
two in a house. Ambient effects are quieter than the ones that answer the player.

The pre-title is silent while you choose whether to enable audio with B. If enabled, Call of Venlor
starts when the animated title appears. Starting or continuing a game fades it into the
music of the player's surroundings. Music continues through dialog and menus.

Out of doors and in most interiors, Morning in the Meadow and Glade and Hearth take turns: one
plays through once, and the other follows it. The village and its buildings play Peaceful Village.
The abbey, its grounds and its rooms, plays Vespers, and Stonehaven, within its walls, plays Banners of
Stonehaven. Caves,
dungeons, and cellars play Stone and Shadow, and Venlor's keep and the ritual chamber play Where
the Light Ends. A playing song that belongs to the new surroundings carries on, so a door or the
edge of the village restarts nothing. Returning from a battle, a cave, or a scene with its own
music starts a different peaceful song from the last. Each battle chooses Iron and Ember or Blades
at Dusk at random and loops it to the end. The surroundings' music returns when A dismisses the
result screen.

Every 8x4-tile chunk of every map belongs to one music zone. An area has one zone (`area_zone` in
[`src/music_zones.h`](src/music_zones.h)), except where its map paints others on a `Music` tile
layer, in any shape; [`assets/maps/AUTHORING.md`](assets/maps/AUTHORING.md#music-zones) says how.
Exploration looks up the player's chunk on one tick in eight, so crossing a zone's edge changes
the music at once. The look-up is one table read, however many zones and places there are.

`music_play(MUSIC_TRACK)` queues a different song with `avm_audio_play_fade`.
The runtime starts it immediately when no song is active.
The interpreter lowers music attenuation by one every 4 ms, then restores the
gain captured by the initial fade request and starts the queued song. Further
requests replace only the queued song, preserving gain and fade progress. At the default
music gain of 128 the fade lasts 512 ms; the 200% slider setting uses gain 255 and fades
for 1.02 seconds. Other gains fade at the same slope.
Input, display animation and gameplay continue during the fade. Requesting the
current song leaves it playing. The current-song getter avoids extra static RAM
for selection tracking. Master gain and sound effects are unaffected.

A song asked for by name loops. `music_play_area()` instead plays the songs of the player's zone:
one song loops, and several take turns, as `music_update()`, which every waiting loop calls, starts
the next when one ends. `music_follow()` moves to another zone when the player walks into it. Zones
keep two bytes of state and a flash table of one byte per chunk.

Playback uses the 16 kHz synthesis setting (15625 Hz, without smoothing).

CMake invokes the SDK's
`avm_music.py` compiler for each editable AVMS file, without rewriting
the scores. `tools/generate_music_catalog.py` emits `generated/music_ids.h` and
`generated/music_tracks.h`, used by `src/music_catalog.h` and `src/music.h`.
`MUSIC_MASTER_VOLUME` in `src/platform_avm.cpp` is the shared gain, 255 (796.875%), the native maximum.
Individual music and SFX gains default to 128, approximately half their former native
values. Sliders map 0–200% to native 0–255: 100% is 128 and 200% is 255. Stored slider
percentages are unchanged by this expanded range.
Physical Arduboy piezo listening and balance checks remain necessary.

## Environment animation

The world is never still. Water ripples and glitters, flowers sway, chimneys smoke, torches,
campfires and the lights in the houses flicker, a flag waves, and gusts of wind roll through
the grass. Butterflies, bees, rabbits, falling leaves, jumping fish, perching birds, moths and
drifting dust appear on the tiles that suit them, and flocks of birds cross the sky.
Underground, torches and braziers throw sparks, pools ripple, crystals glint, water drips from
the roof, bats wheel through the caves and pale wisps drift over the dungeon's flagstones.

All of it is a pure function of the game tick and a world position (`src/ambient.h`), so it
adds no static RAM, nothing to the save, and stays frozen with the world behind menus and
dialog. Animated tiles cost nothing per tile: each of the four phases has its own sprite
sheet. The tile and map rules are in `assets/maps/AUTHORING.md`. The same tiles decide what the
player hears: see the environment sounds under the music section above.

The outdoor map is 128x128 tiles. Its northwest holds the starting clearing, the boulder gate, a
southern clearing with the mine door of the laser vault, and the village with its river and bridge,
walled by cliffs, water and woods. Across the bridge the road runs south to the Stone Guardian's
landslide, with a single branch west to the watchtower. The ruin stands at the eastern edge,
past the pond. Defeating the guardian opens the road to the abandoned quarry and the southern
lowlands. The south road crosses a stream and ends at an abbey in the southwest, where monks
live among a church, houses, and gardens, and every building can be entered. The eastern
branch reaches a four-towered fortress where two bridges cross the river from the village.
The river continues south past the settlement. The settlement's north road crosses it upstream
into open meadow. Farther northeast, a timber bridge crosses a narrow channel to the west gate of a fortress
on an island in the sea. The village houses stand at uneven
distances along winding streets with signs by their doors. Alden's home, Eliza's home, Garrick's
home, the Shop, the Inn and an abandoned house share the village interiors map: face a door and
press A to enter, and walk out through the exit at the bottom of the room to leave. The lights-out
cave, the crystal cave, the laser vault, the shrine and the watchtower's room each have a floor of
their own, all but the first on a map of their own.

**Static objects**, such as the boulders, are kinematic NPCs drawn from their own image sheet.
The player collides with their 16x16 square, and puzzle logic moves them tile by tile. See
[static objects](docs/essential_npcs.md#static-objects).

Edda gives you paper for four rubbings. Use A to examine the meadow rings, trace the
groove at the oak, divert water at the quarry cart, and push the ruin slab north.
Stand on each exposed mark to copy it. You can save your work outdoors. Entering
a building resets unfinished preparations. Completed copies stay with you.

Finishing Rubbings starts **The Fallen Brother** and points you to Oswin outside the abbey church.
Explore Malrec's cellar, recover his notebook, and recruit Brother Matthias at the pews.
[Debug starts](docs/content_authoring.md#debug-starts) cover each step.

Showing Anselm the notebook starts **Beneath Stonehaven**. Follow the marker to Edda
at the Stonehaven Archive and ask for the map. Voss
has a score to settle with Iven if you bring him to the tollkeeper's office.

Reading the map starts **The Fifth Seal** and adds **A Shorter Road** to the Journal.
Track the latter for the optional bridge works. Follow the road north from Stonehaven,
then follow the bend west. The old route home remains open. From the village side,
take the east fork below Bram and ring the work bell. Tamsin can join once the deck is sound.

Revealing the stair starts **The Hollow Mountain**. Head down beside Sella, set the points,
and release the loaded cart. Drain the flooded track and follow the crystal's pulse across
the river. The far bank opens the shortcut back to the stair. In the seal chamber, dodge
the slimes, which attack on contact, and press A facing each of the three lit crystals. Leaving resets the crystals.
Defeat King Slime and warn Bram at the village bridge
to begin **The Last Crossing**. Clear the lane and find Rook behind the barn crates.
Ask Bram about defenses, find help, or stand with him immediately. You can rest or save between them.
Speak to Edda on the north bank to start **Malrec's Madness**. Follow the north fork
at (79,33) to Venlor and press A at the keep door. Turn the statues to face the throne,
clear the rats and the cells, and climb the stairs. Face the center of the circle and
press A before each fight. Bring a party and supplies. You can save in this chamber.
After the dragon, break the circle, decide where Malrec goes, and visit Eliza in Alden's
house. The world stays open after the ending.

**This development build requires save version 50.** Dismissed companions' records keep
their level and perk ranks.
The live, pointer-free `Game` struct is passed directly to AVM's buffer-based save service, including 55 defeated-enemy
bits, the shared two-byte respawn countdown and the 64 transient bits of the current visit to an
interior. Validation checks the countdown,
unused flag bits, equipment ownership, slot categories, unique wearers and adjusted HP/AP. Supply quantities are validated against the limit of 15.
Each member stores both perk ranks in a single byte, with three bits
per rank and two reserved zero bits. Unspent choices are derived as half the level rounded down
minus the two ranks. Save validation checks the implemented rank limit and the number of choices
earned. Startup loads and validates that state to initialize the global
`save_exists` flag, then prepares a new game for the title screen. Press A on the developer credit
screen to reveal the animated title. A or B on the title continues the saved game when the flag is set
and starts a new game otherwise. A new game preserves the flag; continuing and Load restore the
saved world, including each active NPC and pushed boulder where it was. The tile cache and the
animation tick are rebuilt when a save is loaded. Resource and stack
reports are verified by the full-LTO guest link.

- `assets/maps/outdoor.tmx`: overworld terrain and native handler anchors. `watchtower.tmx` is
  the watchtower's room.
- `assets/tilesets/world.tsx`: row-major tile IDs, symbols and solidity.
- `assets/images/tiles16.png`: opaque 256x256 atlas; IDs 0x00–0xFE are usable.
- `assets/images/tiles16_phase1.png` to `_phase3.png`, `tiles16_wind.png` and the matching
  `tiles16_house_phase*.png`: the animation frames of the tiles. `assets/images/ambient16.png`:
  the ambient creatures. See [Environment animation](#environment-animation).
- `assets/maps/village_interiors.tmx`: the inside of every house, entered through the house doors.
  `abbey_interiors.tmx` holds the insides of the abbey's buildings, `stonehaven_interiors.tmx` the
  insides of Stonehaven's, and `stonehaven_fortress.tmx` the Keep at its center.
- `assets/maps/village_caves.tmx`: the lights-out cave, entered through a passage.
  `crystal_cave.tmx` is the crystal cave, and `laser_vault.tmx` and `inscription_shrine.tmx` are
  the dungeons near the village, one map to each, and `sunken_hall.tmx` is the hall under the fallen
  stones south of the river. Only trivial interiors, such as the village houses, share a map.
- `assets/images/overlay16.png` and `overlay16_phase*.png`: the frames of the
  [overlay](docs/chunk_world.md#overlay), such as the laser vault's beam, the shrine's hidden
  markings and the crystal cave's shockwaves.
- `assets/tilesets/house.tsx`, `cave.tsx` and `dungeon.tsx`, with `tiles16_house.png`,
  `tiles16_cave.png` and `tiles16_dungeon.png`: the interior tilesets. Each map uses one
  tileset, and the game draws each area with its own. Battlefields use all of them. See
  `assets/maps/AUTHORING_INTERIOR.md`, `AUTHORING_CAVE.md` and `AUTHORING_DUNGEON.md`.
- `assets/images/npc_static.png` and `assets/tilesets/npc_static.tsx`: the static object images
  and their names.
- `assets/images/actors16.png`: 41 rows of people and creatures with 12 frames per row
  and binary alpha. See `assets/images/actors16_descriptions.md` for row assignments.
- `assets/images/bosses32.png` supplies six masked 32×32 frames for `BOSS_SPRITES`.
  The dragon faces west and east with raised wings, followed by two northbound giant
  strides and the dragon's two folded-wing poses. `assets/images/breath16.png`
  supplies two flame frames for `BREATH_SPRITES`.
- `assets/images/cursor22.png`, `battle_targets16.png` and `battle_arrows16.png`: the battle
  cursor, the destination markers, and the archer's arrow, one 16x16 frame per direction in
  north/east/south/west order.
- `assets/images/battle_effects8.png` contains attack contact marks, focus rings, and Blast's orb
  and shrapnel sprites.
- `assets/images/battle_damage16.png` holds centered 16×16 damage bursts in a 10×10 grid.
  The row gives the tens digit and the column gives the ones digit, both starting at zero.
  The game exports damage values 1–99 and displays the 99 burst for larger losses.
- `src/logic/`: the handlers that the maps name, split by environment, and authored NPC
  definitions, separate from generic mechanics. `handlers.h` only includes the others.
  `mechanisms.h` holds what the environments share: flag-driven cells (levers, plates, doors,
  chests), each with a mechanism kind that decides how it is worked and how it sounds, messages
  that only show words, and passages between areas. `obstacle_clock.h` keeps the rhythm of timed
  obstacles. `area_village.h` has the villagers, the boulders, the enemy catalog, the signs and
  the houses, and `village_services.*` the shop, the inn and the villagers' words. Each dungeon and
  the crystal cave has an area header and sources of its own.
  `south_road.h` has Garrick and the creatures south of the river, and `area_abbey.h` the monks of
  the abbey. `story.cpp` calls into each
  quest's story, and each `cutscene_*.cpp` stages a cutscene.
- `assets/dialog/*.md`: the spoken words, and the texts that an author may reword (Journal titles,
  summaries and objectives, signs and chest messages), one script per quest or scene.
  `tools/compile_dialog.py` turns each heading into a C++ function in `generated/dialog.h`. See
  [writing dialog](docs/content_authoring.md#writing-dialog). `tests/test_dialog.py` covers the
  format.
- `src/battle.h` and `src/battle.cpp`: the portable battle rules, encounter and unit types,
  and the legal-action enumeration shared by the UI and AI. `src/battlefields.cpp` defines the
  battlefield layouts and deployment areas.
  `src/battle_ai.*` holds the enemy's budgeted negamax search, its static evaluation, and the greedy
  choice it falls back on. `src/battle_screen.cpp` is the AVM screen behind `battle_show()`.
  `tests/test_battle.cpp` covers the rules and checks the search against an unpruned reference
  in `tests/battle_reference.h`. `tests/battle_bench.cpp` reports search costs on the host, and
  `tests/story_stub.*` records story calls and sound requests on the host.
- `src/quest.h`, `src/quest_dispatch.h`, `src/quest_runtime.cpp` and `src/quests/`: the quest interface,
  compile-time event dispatch and the quests, with a header for each quest's Journal definition and a
  source file for its triggers, conversations and rewards. `src/journal.h` and the Journal screen show
  them.
  `docs/quest_programming.md` describes the architecture. `tests/test_story.cpp` plays the story,
  `tests/test_quest_catalog.cpp` and `tests/test_quest_validation.py` cover the framework, and
  `tests/test_content.py` checks the maps, including that the boulder puzzle cannot trap the player.
- `src/cutscene.h`, `src/cutscene.cpp` and `src/cutscene_stage.h`: the shared cutscene player (camera
  pans, actors, magic effects, dialog, waits, fades and the A button). Scripts live in
  `src/logic/`, and `assets/maps/ritual.tmx` is the opening's scene. `tests/test_cutscene.cpp`
  covers the scene logic. [Game logic](docs/game_logic.md#24-cutscenes) says how to add one.
- `tests/fixtures/`: a synthetic cast, maps, enemies and patrol, which the engine tests use so that
  they do not depend on the game's content.
- `assets/music/*.avms`: all editable soundtrack scores.
  CMake uses `tools/compile_music.py` and the SDK's `avm_music.py` to rebuild
  each `generated/*_music.h` constexpr header and automatically updates the song list.
- `assets/sfx/*.avms`: the sound effects of battles, menus, mechanisms, doors and the environment,
  one score per effect. `src/soundscape.h` and `src/soundscape.cpp` choose the environment sounds.
- `assets/music/imported/`: FamiTracker reference files, retained for provenance.
- `generated/`: deterministic program-memory assets and compile-time map-handler catalogs.
- `rpg.arduboy`: Arduboy FX package, refreshed by the default build. The
  build embeds `assets/images/screenshot.png` in the FX and FX-C packages.
- `rpg.fxc.arduboy`: Arduboy FX-C package, built from the same game with FX-C
  interpreter firmware (flash chip select on HWB/PE2), also refreshed by default.
- `rpg.debug.arduboy`: ignored Arduboy FX package built by the `rpg` target. Its title uses the
  debug start selected in `src/logic/debug_start.h`.
- `build/artifacts/rpg_qa.arduboy` and `rpg_qa.fxc.arduboy`: the same game with
  device-QA frame markers. Device tests and QA scripts read these; the root packages
  carry no markers.

## Overworld encounters

The giant rat in Eliza's bedroom holds still until Alden has chosen how to fight, then chases him.
A giant bat and a giant rat gather by the old mine, and a skeleton and a bat circle the watchtower.
These quest enemies stay defeated. Ordinary creatures roam the countryside, quarry and lowlands,
with more encounters off the roads. Some pursue the traveler for a short distance. Encounters
south of the Stone Guardian usually bring larger groups. Victory pays normal battle rewards and
removes the defeated creatures before exploration reappears. If Alden fell during a won battle,
he comes round with 1 HP.

A victory over a respawnable enemy starts or restarts a shared five-minute exploration
countdown. Menus, dialog, battle, and cutscenes pause it. When it expires, one of **Malrec's
practice sessions** plays: he tries for a dragon, gets something else, and the leftover magic
spills into the burned marks around the countryside, bringing defeated creatures back. Press B
twice to skip it. Permanent enemies stay defeated, and the others reappear out of view. Both
the countdown and defeat flags are saved. Malrec's fall ends the sessions. See the authoring examples in the
[NPC architecture guide](docs/essential_npcs.md#enemy-encounters).

Defeat, whether in battle or by a map obstacle, shows **Game Over**, then
return to the title after acknowledgment.
Press A again to load your last valid save or start a new game. The game saves only when you
choose Save. A duel with a companion-to-be (Voss, in Stonehaven) is the exception: Alden fights it
alone for no experience or gold, and a loss restores his health and returns to the world instead.

## Battle

Battles use an 8×4 battlefield distinct from the overworld. An encounter randomly chooses one
board from its selection, then randomly deploys each side in its own rectangle. Living units
start on distinct, unobstructed cells, with room for four per side on every board. There are six
boards each for the world, cave, dungeon, and house tilesets. Layouts include a cave rockfall,
a narrow stone passage, and furnished rooms. See the
[battlefield authoring guide](docs/essential_npcs.md#battlefield-selection).

- Entering and leaving battle fades through black with a fixed 4x4 ordered dither. Each half
  takes eight frames at 50 Hz (160 ms), with the world and battle state paused. The cursor appears
  after the board is revealed. Leaving begins only when A dismisses the victory or defeat screen.
  Erase-mask sprites stay in flash; fading out reuses the framebuffer, and fading in redraws the
  incoming scene without a second framebuffer or additional static RAM.
- D-pad moves the cursor one cell per press. It is a 22x22 plus-mask sprite with black borders
  around a dashed outline. The dashes are two white pixels with two black pixels between them, and
  they turn clockwise around the outline. The cursor glides to each cell it moves to.
  A selects a hero, then A confirms a destination: an empty cell its movement reaches, or an enemy
  its attack reaches. Every legal destination on the board is marked, with a pulsing diamond for a
  move and corner brackets for an attack. A on another hero switches the selection to that hero, and
  A on the selected hero or B cancels a selection. The selected hero has a two-pixel white border.
  While the wearer of an unused Trickster's Hat is selected, every unit that they can swap with has
  the same brackets, and A on such an ally offers the swap instead.
  An invalid confirmation does nothing, and it does not use up the turn. After a hero acts, the
  cursor returns to that hero, so it can be selected again without moving the cursor.
  When the hero can use a special on the enemy, A opens a small titleless offer. It lists Attack
  first, followed by each eligible special and its AP cost. UP and DOWN choose, A confirms, and B
  closes the offer with the hero still selected. A hero below level 3 or below 2 AP attacks immediately.
  See the [special ability catalog](docs/game_logic.md#54-special-abilities) for costs and effects.
- Hovering the cursor over a living actor shows its movement class, attack class and HP/MHP in a small panel on
  the opposite side of the screen. The panel disappears over empty cells.
- Party members store uint8 current HP and AP and independent movement/attack class IDs in saved RAM.
  Their maximum HP and AP are computed for each member rather than stored.
  Enemy records hold placement, HP, ID, and AP. Most enemies use the same movement and
  attacks as the party. The dragon occupies four cells on its own open ritual board.
  It flies one cell per turn and marks a row before breathing fire. Move out of the
  marked row or take the risk of staying to attack. Every encounter deploys the
  living members of the current saved party against its authored enemy roster. The
  [combat rules and enemy catalog](docs/game_logic.md#6-combat-encounters-and-malrecs-practice-sessions) specify the details.
- Blocking battlefield tiles stop ground movement, ranged attacks, and forced displacement.
  Leap and Vault jump over terrain and units to an open landing. Glide follows a clear diagonal
  path. The [class catalog](docs/game_logic.md#52-battle-movement-classes) lists each geometry.
- During a player turn, B opens the shared pause menu when no unit is selected; otherwise it
  cancels the selected unit. The battle menu contains **Resume**, **Audio**, **Pass**,
  **Load** when a save exists, and **New Game**. Pass uses the same confirmation controls as New Game.
  Load and confirmed New Game leave the battle without applying a result.
  Resume or B returns to the same battle, and Audio uses the same sliders and transition as
  exploration, with the frozen board behind it. Confirmed Pass voluntarily consumes the party's
  turn. The AI considers Pass for either side at every search depth, alongside moves and attacks.
- One move, attack, or pass takes the side's turn. A move deals engagement damage around the
  landing cell before paying its 1 HP move cost. Footwork waives the cost for a Step that engages.
  A unit can move at 1 HP and keeps that HP if engagement wins the battle. Both teams lose 1 HP per living unit when they pass. Arc can strike a diagonal
  target. Drain heals the attacker, Recoil can move the attacker, Flank rewards allied support,
  and Blast can damage several enemies in one action.
- Leap and Vault arc over the crossed tiles. Glide slides diagonally, and Recoil shows the strike
  followed by the retreat. Hits show each affected unit's actual HP loss, while Drain shows a
  separate healing indicator on the attacker. Blast flashes each damaged enemy. The next turn
  begins after the reaction animation.
- Each side moves in turn. The enemy deepens a negamax search with alpha-beta pruning one activation at
  a time, up to four, within a base budget of 240 positions (fewer with more than four living units), and
  uses the deepest completed search. It assumes the heroes reply with their best action. It scores a
  position by the damage it deals and the heroes it removes, which count for more than its own losses,
  plus terms for the attacks each side can make and for how far each enemy still is from an attack
  position. The enemy applies a penalty to the nonterminal score of a move that deals no damage
  and increases the mover's gap to attack range. When every line leads to a party victory within
  the search depth against the party's best reply, the enemy chooses the line that leaves the party
  with the fewest total HP. Moves that damage or defeat enemies are searched alongside attacks.
  The search runs synchronously. The
  [AVM timings](docs/performance.md#combat-class-measurements) include four units
  a side. While it runs, a small box at the
  center of the screen shows three dots that fill in about five times a second; each update redraws
  only that box and pushes the display without clearing it.
- At the result overlay, final ally HP is copied back into the saved party, including move/pass
  costs and defeated members at zero HP. MHP, classes and membership are preserved.
  A press of A confirms VICTORY or DEFEAT. Battles
  grant no victory HP recovery. Entering with no living party members immediately results in defeat.
  A victory also restores 1 AP to every saved member, including one that fell, up to its maximum. A
  defeat restores none. During a battle, AP changes only when a special is used, which spends it at
  once from the saved member.

The bottom-right atlas cell (0xFF) is reserved for the impassable outside-map
sentinel. Black cells retain their indices. Characters use direction order
north/east/south/west, rest on frame 1, and walk through 1,2,1,3.
Map tiles are stored in contiguous rows without padding. Handler chunks cover
8x4 tiles; a 9x5 cache supports smooth scrolling and uses 108 fewer
RAM bytes than the previous 17x9 cache.

The installed SDK must include `bin/avm/interp.fxc.hex`, tilemap drawing in
`avm/tilemap.h` and both interpreters, independent music/SFX attenuation, and the
`avm_audio_get_music` / volume getters. Update an older SDK with the AVM
checkout's `avm_sdk_install` CMake target before building.

For map and story changes, follow the [content authoring guide](docs/content_authoring.md).
The advisory review can run with `python tools/review_content_density.py`.

To try a puzzle area or a point in a quest without playing up to it, set `DEBUG_START` in
[`src/logic/debug_start.h`](src/logic/debug_start.h), build, and press A at the title. Set it back
to `DEBUG_START_NONE` afterwards. See
[debug starts](docs/content_authoring.md#debug-starts).

From this repository root:

```powershell
./tools/build.ps1 -SdkRoot ../../build/avm-sdk-install
cmake --build build --config RelWithDebInfo --target rpg_integration
cmake --build build --config RelWithDebInfo --target rpg_audio_timing
python tools/collect_evidence.py --sdk ../../build/avm-sdk-install --build build --write-docs
```

The guest builds share one chunk dispatch object for the game maps and one for the fixture maps.
When the generator supports compiler dependency files, guest objects rebuild on changes to the
headers they include.

`rpg_integration` is the one integration target. It must finish within 30 seconds, and takes about
13 seconds on a 20-core machine and 15 on four cores. Its jobs run side by side: the guest rules
probes, an input check through `avm-lldb`, and these device scenarios on the QA packages. Every
scenario but `boot` starts past the opening cutscene.

| Scenario | Covers |
| --- | --- |
| `boot` | The pre-title and title with their audio, every frame of the opening, and into exploration |
| `smoke` (both interpreters) | Input, supplies, a level, a perk, equipment, save, restart and an invalid save |
| `gate` | The longest exploration frames: the boulder gate walked, pushed open and approached again |
| `transitions` | House fades, pause open, close and load, and the Journal |
| `battle` | Victory and its fade, the battle menu and passes, Game Over, Load and New Game, the duel with Voss lost and won, the flashing mine mark, and the ruin slime appearing before battle |
| `scenes` | Rubbings, forging, the abbey, the map, and the east bridge |
| `breach` | Interrupting the spell, King Slime, the giant, the village return, and breaking Malrec’s circle |
| `battle-classes` | Battle entry and every movement and attack animation |
| `proof` | The M0 proof guest |

Every frame, from its clock tick to its wait, is held to the 320,000-cycle budget, except marked
one-off transitions between major game states. The run ends by listing every workload whose longest
frame reaches 80% of the budget and the allowed transition frames, and keeps its logs and captures
in a fresh `build/verification-*` directory. Compilation is additional. The native CTest suites own
game rules.

With full-device QA and FFmpeg available, record the battle animation and sound review after the build.

```sh
python3 tools/record_battles.py --build build --output build/battle-review
```

The review records normal game input on deterministic boards and exports chaptered MP4 reels with
an index. The recordings isolate the in-game sound effects by muting the music.

Audio uses Timer1 for output and synthesis at the selected 7,812.5 or 15,625 Hz,
with the separate 1 kHz Timer0 clock. The optional full-device build also provides
`rpg_audio_timing`. It measures
Timer1 entry lateness, PWM write intervals, synthesis cadence, ISR execution
time, and foreground interrupt-disabled spans in the packaged game. The full
run covers a complete song plus dialog, menus, saving, walking, and collision;
it also checks FXC. CSV and JSON
distributions are written to `build/audio-timing`; matplotlib adds PNG/SVG plots.
Audio timing is a manual measurement tool and is excluded from CTest. See
[the timing investigation](docs/audio_timing.md) for measured results and definitions.

See [Tiled/asset pipeline](docs/tiled_pipeline.md), [world architecture](docs/chunk_world.md),
[NPC mechanics](docs/essential_npcs.md), [the Venlor theme](docs/venlor_theme.md), the game's recurring musical theme, and [current measurements](docs/tiles16_measurements.md).
The M0 proof is an independent historical API diagnostic and retains its tiny test art.

NPC identities use declarative C++20 `NpcPolicy<ID> : AtOneOf<...>` location policies driven
by saved quest state. Eight reusable actor slots serve any number of authored identities.
The four chunk stages are gameplay, tiles, NPC discovery, and dialog, with active motion
after discovery. C++ builds ROM dispatch tables from generated map catalogs and policy sites;
normal exploration visits at most nine cached chunks per stage and never scans all identities.
See [NPC authoring and lifecycle](docs/essential_npcs.md) and [chunk dispatch](docs/chunk_world.md).
