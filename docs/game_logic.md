# Venlor — Game Logic Canon

**Save format:** `SAVE_VERSION = 50`

**Implemented quests:** Go Home, Eliza's Giant Rat, Trouble Close to Home, The Missing Watchman, The Reader of Marks, Clear the Mine, The Chains Below, The Lost Explorer, Cold Iron, Rubbings, The Fallen Brother, Beneath Stonehaven, The Fifth Seal, A Shorter Road, The Hollow Mountain, The Last Crossing, and Malrec's Madness.

## 0. Purpose and authority

This document is the canonical specification for Venlor’s concrete game rules,
content, persistent state, and dependencies. It contains no dialog prose.

- **Update this file in the same change as any modification** to a quest, NPC, item, perk, special, encounter, reward, progression formula, permanent world interaction, or persistent state contract. Add entries before coding new content where practical.
- **Do not duplicate or fork these definitions** in new design notes. Other documents may discuss worldbuilding (`docs/world_bible.md`), presentation and density (`docs/content_authoring.md`), mechanics architecture (`docs/quest_programming.md`), and map authoring (`assets/maps/AUTHORING*.md`); this file owns the logical inventories, prerequisites, effects, dependencies, and rewards.
- **Stable identities:** preserve already-shipped IDs, and audit save compatibility whenever the layout, enum values, NPC identities, enemy catalog order, or map coordinates change. Do not derive identity from source-file order except where the current enemy catalog explicitly does so.
- **Content style:** use identifiers, symbolic positions, gameplay conditions, effects and outcomes. Keep dialog text, narrative descriptions, tile-art instructions and speculative story ideas out of this document.

### Entry conventions

- `F` / `!F` means a world flag is set / clear; `A && B` means both conditions are true.
- **Start** is the first event that makes a quest active. **Completion condition** is the actual status predicate, which may also be satisfied through free exploration before accepting a quest.
- **Reward** means an actual state change (gold, XP, items, access). A chest in the same area is **not** a quest completion reward unless quest code gates or grants it.
- **Position** means a symbolic `positions::Name` generated from Tiled's Logic layer; do not duplicate hardcoded coordinates in logic.

## 1. World, state and identity registry

### 1.1 Areas

| Area | ID | Tileset | Implemented use |
|---|---:|---|---|
| `AREA_OUTDOOR` | 1 | World | The starting clearing with the boulder gate to its east and the cave niche to its north, the southern clearing with the mine door of the laser vault, the village with its river bridge and, south of the river, the countryside with the watchtower, a ruin, a pond, an old camp, a chest (§7.9) and the fallen stones over the way into the sunken hall (§7.14), then the abandoned quarry, southern lowlands, southeastern settlement and northeastern fortress (§7.10; 128x128). The miners' dwelling and the entrance of the southern mine (§7.13) lie in the lowlands. The abbey (§7.15) lies in their southwest |
| `AREA_VILLAGE_INTERIORS` | 2 | House | Alden's home, Eliza's home, the Shop, the Inn, the abandoned house, Garrick's home, the miners' dwelling (with Hale's locker), and Jory's home (137x11) |
| `AREA_RITUAL` | 3 | Dungeon | The opening and the final encounter share this 30x14 chamber, reached from Venlor after the cells are clear |
| `AREA_VILLAGE_CAVES` | 4 | Cave | The caves near the village, one cave to a room: the lights-out cave (10x9) |
| `AREA_LASER_VAULT` | 5 | Dungeon | The laser vault (19x11) |
| `AREA_INSCRIPTION_SHRINE` | 6 | Dungeon | The Forgotten Inscription (21x14) |
| `AREA_CRYSTAL_CAVE` | 7 | Cave | The crystal cave: three obstacle chambers, a vault and a shortcut (45x27) |
| `AREA_WATCHTOWER` | 8 | House | The watchtower's one room, with Garrick's cot and locker (10x9) |
| `AREA_RUNIC_CAVE` | 9 | Cave | The runic burial chamber and its treasure vault (§7.11, 14x15) |
| `AREA_BARN` | 10 | House | The village storehouse (§7.12, 22x13) |
| `AREA_BARN_CELLAR` | 11 | Dungeon | The storehouse cellar and its saw galleries (§7.12, 27x19) |
| `AREA_SOUTHERN_MINE` | 12 | Cave | The southern mine: four chambers, two gates and two chests (§7.13, 46x26) |
| `AREA_SUNKEN_HALL` | 13 | Dungeon | The sunken hall: three puzzles, a spiders' chamber, and a cell (§7.14, 41x29) |
| `AREA_ABBEY_INTERIORS` | 14 | House | The insides of the abbey's seven buildings (§7.15, 115x12) |
| `AREA_STONEHAVEN_INTERIORS` | 15 | House | The insides of seventeen of Stonehaven's buildings, the inn and the carriers' hall among them (§7.16, 240x16) |
| `AREA_STONEHAVEN_FORTRESS` | 16 | House | The Keep at the center of Stonehaven (§7.16, 30x13) |
| `AREA_MALREC_CELLAR` | 17 | Dungeon | The laboratory under the abbey dormitory (§2.12, 14x15) |
| `AREA_ARCHIVE_VAULT` | 18 | House | The case behind the stacks (§2.13, 9x6) |
| `AREA_UNDERCROFT` | 19 | Dungeon | Gates, spikes, and the Keep's storeroom (§2.13, 11x26) |
| `AREA_HOLLOW_MOUNTAIN` | 20 | Cave | Old workings beneath Sella's stair (§2.16, 24x20) |
| `AREA_SEAL_CHAMBER` | 21 | Dungeon | The fifth seal (§2.16, 11x10) |
| `AREA_VENLOR` | 22 | Dungeon | Venlor keep, 15x31. Enter from the island court (§2.18) |
| `AREA_MIRROR_ROOM` | 23 | Dungeon | The room of mirrors behind the glass of the abandoned house (§2.20, §7.19, 16x12) |
| `AREA_HALL_OF_CABINETS` | 24 | Dungeon | Pettifer's rehearsal hall, in the rocks at the river's last bend (§2.29, §7.21, 33x24) |
| `AREA_OLD_FOLD` | 25 | Dungeon | The wool cellar under the old sheepfold northwest of Stonehaven (§2.29, §7.21, 11x19) |
| `AREA_TARN_CAVE` | 26 | Cave | The cave under the reeds of the Tarn (§2.30, §7.22, 15x22) |
| `AREA_TOR_CAVE` | 27 | Cave | The wind cave in the Tor (§2.30, §7.22, 14x20) |
| `AREA_CRAG_CAVE` | 28 | Cave | The web cave in the Crag (§2.30, §7.22, 15x20) |
| `AREA_STRAND_CAVE` | 29 | Cave | The cave on the Strand, with the Beast's den at the back of it (§2.30, §7.22, 17x22) |
| `AREA_MILL_CELLAR` | 30 | Dungeon | Osbert's store under the lost mill, west of Stonehaven (§2.31, §7.23, 11x19) |
| `AREA_LAKE_STORE` | 31 | Dungeon | His store in the lake's bank (§2.31, §7.23, 11x17) |
| `AREA_QUARRY_STORE` | 32 | Dungeon | His store in the cliff of the old quarry (§2.31, §7.23, 11x16) |
| `AREA_GRANARY_VAULT` | 33 | Dungeon | His last store, under the granary in Stonehaven (§2.31, §7.23, 20x28) |

Each dungeon, the crystal cave, and the runic cave have their own area, map, area header, and passage
table. A dedicated interior declares `handler_impl::AREA_EXIT<AREA>` for quest guidance across its
whole area, in a header that `src/quest_runtime.cpp` includes. The build fails for an indoor area that has
no way out there. The lights-out cave in `AREA_VILLAGE_CAVES` and the houses in
`AREA_VILLAGE_INTERIORS`, `AREA_ABBEY_INTERIORS` and `AREA_STONEHAVEN_INTERIORS` use regional links
in `CAVE_LINKS` and `HOUSE_LINKS`. The Keep's `AREA_STONEHAVEN_FORTRESS` is one interior with one
exit, so its link names no region and its `AREA_EXIT` is `KeepExit`.
The southern mine's battles use the cave boards, and the sunken hall's use the dungeon boards
(§6.3).

In exploration, a movement frame gives the player one orthogonal pixel. If terrain blocks the
forward step and the corner assist finds a way around, the player spends that pixel on a sidestep.
Holding the direction makes the next frame try forward again. The player keeps facing the held
direction through the sidestep.

Up to three party companions appear in exploration. They aim for Alden's rear shoulders and a
third spot farther behind, adjusting to reachable ground around walls and through corridors.
Companions match Alden's one pixel per frame. They search the current terrain cache for detours
around terrain and exclusions. Formation and idle spots favor space around other companions and
residents. When choosing between steps, companions favor tiles that other companions have left
open. Formation goals and the next step are planned on separate simulation frames. Companions
can pass through other characters' sprites.
When Alden stands still, one companion at a time may walk a tile to an open spot, with roughly
2.5 seconds between attempts. A companion left outside the cache can catch up from the screen edge
toward their old position. Their old and new positions must both be offscreen, with a route from
the new position to Alden through cached walkable tiles. Companions have no
collision body of their own, and Alden alone triggers plates, passages, and encounters. Their
positions are transient. They regroup at Alden after a passage, a load, or a victorious encounter.
Combat deployment uses the party roster and the encounter's Formation screen.

House doors and exits are paired by `handler_impl::HOUSE_LINKS` in
`src/logic/area_village.h`: `Alden`, `Eliza`, `Shop`, `Inn`, `AbandonedHouse`, `Garrick`,
`Barn`, `Jory`, `Watchtower`, `MinerDwelling`, Stonehaven's `StonehavenInn` and `CarriersHall` among its fifteen, and the abbey's `Church`, `Refectory`, `Dormitory`,
`Scriptorium`, `GuestHouse`, `Workshop`, and `Infirmary` (`<Name>Door` ↔ `<Name>Exit`). Houses sharing a map use
`<Name>RoomsRegion` as the floor. The barn and watchtower each use their area exit. Facing a door
and pressing A enters; walking onto the exit leaves, in front of the door. `GarrickDoor` opens only
after `FLAG_WATCHMAN_REPORTED`; before that A answers that no one is home. `CarriersHallDoor` opens only
after `FLAG_MOON_REPORTED`; before that A shows the notice `carriers_hall_closed` (§2.21). `GatehouseDoor` and `BakerDoor` open only
after `FLAG_GIANT_DEFEATED` (`stonehaven_doors_open()`), and `ClockmakerDoor` only after `FLAG_HOUR_STARTED`; before that A shows their
notices (`gatehouse_closed`, `baker_closed`, `clockmaker_closed`, §2.25, §2.26). `JoryDoor` opens at any
time, onto an empty room until Jory is home (§2.8). The watchtower's door is
outdoors, south of the river, and its room in `AREA_WATCHTOWER`. The miners' dwelling's door is in the lowlands, and its one room holds Brenna. `ElizaRoomsRegion` includes the bedroom,
`ElizaBedroomRegion`, which a hallway joins to the living room. Eliza's home is the northeast
house, across the village from Alden's, so her quest leads through it.

### 1.2 NPC identities and roles

NPC identities persist independently of the eight-slot live NPC/enemy pool. `NPC_NONE = 0`
means no identity.

| `NPC_ID` | Value | Body | Position policy and role |
|---|---:|---|---|
| `NPC_ELIZA` | 1 | Character, wandering | `ElizaAtAlden` (inside Alden's home) until `FLAG_RAT_REPORTED`, then `ElizaGarden` until the circle breaks, then back to Alden’s home. Gives Eliza's Giant Rat |
| `NPC_BRAM` | 2 | Fixed character | `BramPost`, the middle of the bridge, until `FLAG_TROUBLE_REPORTED`; then `BramBesideBridge`, on the south bank. Only retakes the post in the defense scenes, keeping the road open for preparations. Bram walks there along `BramStepsAside`. Never yields to the player, so at the post the only way out of the village is closed. Turns to a speaker. Gives Trouble Close to Home and The Missing Watchman (§2.5, §2.6) |
| `NPC_ALDEN` | 3 | None | The player character and first party member; a named speaker with a portrait, never placed on the map |
| `NPC_BOULDER_A`–`NPC_BOULDER_D` | 4–7 | Static object | `BoulderA`–`BoulderD` in the boulder gate. Unnamed; pushed with A |
| `NPC_HOODED_FIGURE` | 8 | Fixed character, row 31 | Malrec stands at `SealChamberMalrec` while `HOLLOW_SHORTCUT && !VENLOR_KEY`, then at `RitualCircle` while `FLAG_CELLS_CLEAR && !FLAG_DRAGON_BEATEN`. After the circle breaks, `MalrecAbbey` if sent to the abbey, otherwise `MalrecCell` beneath Stonehaven |
| `NPC_LIGHTS_OUT_CAVE_BOULDER` | 9 | Static object | `LightsOutCaveEntrance` until `FLAG_LIGHTS_OUT_CAVE_OPENED`, then `LightsOutCaveBoulderAside`. Unnamed; pushed with A (§7.3) |
| `NPC_MAREN` | 10 | Fixed character | `ShopkeeperPost`, behind the shop counter. Keeps the shop (§4.4) |
| `NPC_CORWIN` | 11 | Fixed character | `InnkeeperPost`, behind the inn counter. Keeps the inn (§4.4) |
| `NPC_ISOLDE` | 12 | Fixed character, standing, sprite row 12 | `InnGuestStanding`, the inn's first guest room. She asks for the Moon Hunt (§2.21) and may join once the wagon and Garrick are home. She returns to her room after dismissal, and her bed stays taken whether she is there or in the party |
| `NPC_FENN` | 13 | Fixed character, wandering 16x16 pixels | `InnGuestWandering`, a guest room |
| `NPC_ODILE` | 14 | Fixed character, route `InnGuestPace` | `InnGuestPacing`, a guest room |
| `NPC_TILDA` | 15 | Fixed character, wandering 16x8 pixels | `TildaSquare` |
| `NPC_ROOK` | 16 | Fixed character, wandering 24x8 pixels | `RookCorner`, then `RookCrates` during the alarm and `RookInn` from rescue until the giant falls |
| `NPC_WILLA` | 17 | Fixed character, wandering 16x16 pixels | `WillaPath` |
| `NPC_HAMLIN` | 18 | Fixed character, standing | `HamlinBank` |
| `NPC_PETRA` | 19 | Fixed character, standing | `PetraLane` |
| `NPC_ABANDONED_HOUSE_DRESSER` | 20 | Static object | `AbandonedHouseTrapdoor`, then `AbandonedHouseDresserAside` once aside (§7.5). Unnamed; pushed with A |
| `NPC_GARRICK` | 21 | Fixed character, sprite row 5, step period 2 | The first companion. Absent until `FLAG_WATCHMAN_STARTED`; then the first of these whose condition holds: `GarrickHomeSite` (`WATCHMAN_REPORTED`), `GarrickBesideBridge` (`RUINS_SEEN`), `GarrickRuins` (`GARRICK_AT_RUINS`), `GarrickOutsideTower` (`GARRICK_LEADING`), `GarrickShelter` (`WATCHMAN_STARTED`). Walks between them where he can be seen (§2.6). Recruitment replaces the resident with a follower at the same position. Dismissal restores the residence policy |
| `NPC_BRENNA` | 22 | Fixed character, standing, sprite row 9 | `BrennaPost`, at the table of the miners' dwelling. She gives Clear the Mine and can join after the report. She returns to her post after dismissal (§2.7) |
| `NPC_TOBIN` | 23 | Fixed character, wandering, sprite row 3 | `MinerTobinPost`, outside the miners' dwelling. Tells of the mine and sends the traveler to Brenna (§3) |
| `NPC_HALE` | 24 | Fixed character, wandering, sprite row 6 | `MinerHalePost`, outside the miners' dwelling. As Tobin, and gives The Chains Below (§2.19) |
| `NPC_NESSA` | 25 | Fixed character, wandering, leash 0 across and one tile up and down, sprite row 32, step period 2 | `NessaByRoad` while `FLAG_WATCHMAN_REPORTED && !FLAG_EXPLORER_STARTED`, standing and facing west; otherwise `NessaPost`, pacing outside the barn. Gives The Lost Explorer (§2.8) |
| `NPC_JORY` | 26 | Fixed character, standing, sprite row 33, step period 2 | The explorer and third companion. `JoryCell`, in the sunken hall, until `FLAG_EXPLORER_THANKED`; then `JoryHomeSite`, in his own house. Recruitment and dismissal as Garrick's (§2.8) |
| `NPC_OSWIN` | 27 | Fixed character, standing, sprite row 36 | `OswinChurchDoor`. Abbot of the abbey (§7.15) |
| `NPC_PERRIN` | 28 | Fixed character, standing and facing west, sprite row 34 | `PerrinCourt`, beside the fountain |
| `NPC_HOLLIS` | 29 | Fixed character, wandering 32 pixels across, sprite row 35 | `HollisGarden` |
| `NPC_WENDEL` | 30 | Fixed character, wandering 16x16 pixels, sprite row 37 | `WendelHives` |
| `NPC_COLM` | 31 | Fixed character, standing, sprite row 34 | `ColmKitchen` |
| `NPC_AMBROSE` | 32 | Fixed character, standing and facing north, sprite row 36 | `AmbroseGraves` |
| `NPC_LINUS` | 33 | Fixed character, wandering 16 pixels across, sprite row 35 | `LinusWestWalk` while bit 11 of `game.ticks` is clear, `LinusEastWalk` while it is set (2048 frames each). Walks between them where he can be seen, then wanders again |
| `NPC_BENET` | 34 | Fixed character, wandering 24x8 pixels, sprite row 37 | `BenetHomes` |
| `NPC_SIMEON` | 35 | Fixed character, standing and facing north, sprite row 36 | `SimeonAltar`, in the church before the altar |
| `NPC_MATTHIAS` | 36 | Fixed character, standing and facing north, sprite row 37 | `MatthiasPews`, between the pews unless recruited (§2.12) |
| `NPC_ODO` | 37 | Fixed character, standing and facing north, sprite row 34 | `OdoBellRope`, under the rope in the church's tower |
| `NPC_GILBERT` | 38 | Fixed character, standing and facing west, sprite row 37 | `GilbertTable`, in the refectory |
| `NPC_HUGH` | 39 | Fixed character, wandering 16 pixels across, sprite row 34 | `HughKitchen`, in the refectory's kitchen |
| `NPC_FABIAN` | 40 | Fixed character, wandering 16 pixels across, sprite row 35 | `FabianDormitory` |
| `NPC_ANSELM` | 41 | Fixed character, standing and facing north, sprite row 36 | `AnselmDesk`, in the scriptorium |
| `NPC_BEDE` | 42 | Fixed character, wandering 16 pixels across, sprite row 35 | `BedeShelves`, in the scriptorium |
| `NPC_CUTHBERT` | 43 | Fixed character, standing and facing north, sprite row 42, portrait [18, 1] | `CuthbertInfirmary`, always: a dismissed companion returns to it. Asks the traveler to the oldest grave, thanks them, and may join the party (§2.24, §5.1) |
| `NPC_ULF` | 44 | Fixed character, keeper behind the smithy's counter, sprite row 6 | `UlfForge`, in the Stonehaven smithy. Gives Cold Iron (§2.9) |
| `NPC_VOSS` | 45 | Fixed character, standing and facing south, sprite row 4 | `VossQuarters`, in the veteran's rooms of Stonehaven. Duels the traveler, then may join (§6.5) |
| `NPC_EDDA` | 46 | Fixed character, standing and facing south, sprite row 15 | `EddaTable`, beside the writing desk of the Stonehaven Archive, except at `EddaBridge` between the giant’s defeat and the end of §2.17. Ends The Reader of Marks (§2.11) and gives Rubbings (§2.10) |
| `NPC_JOSS` | 47 | Fixed character, wandering 16 pixels up and down, sprite row 7 | `JossRoad`, on the road in from the gate of Stonehaven. Names Edda (§2.11) |
| `NPC_HESPER` | 48 | Fixed character, standing, sprite row 12 | `HesperStreet`, east along the same road, until `FLAG_GIANT_DEFEATED`, and `HesperBakery`, at her oven, from then on. Names Edda before the giant falls; after it, begins The Stolen Hour and sells the Cleaver Axe (§2.26) |
| `NPC_LOWEN` | 49 | Fixed character, wandering 16 pixels across, sprite row 3 | `LowenStreet`, in the market street. Names Edda |
| `NPC_PELL` | 50 | Fixed character, wandering 16 pixels across, sprite row 1 | `PellStreet`, in the market street. Names Odile before the seal map and discusses the bridge afterward. Once the giant has fallen, gives The Ghost Ship (§2.27) |
| `NPC_DARA` | 51 | Fixed character, wandering 16 pixels up and down, sprite row 13 | `DaraBank`, on the west bank of the river, until `FLAG_KNIGHT_REPORTED`, and `DaraGate`, in the gate hall of the gatehouse, from then on. Names Edda (§2.11); at the gate she says `dara_gate` instead (§2.25) |
| `NPC_CORIN` | 52 | Fixed character, wandering 16 pixels up and down, sprite row 10 | `CorinBank`, on the east bank of the river. Names Edda before the giant falls, then gives advice about the clocks and thanks the traveler for the hour (§2.26) |
| `NPC_IVEN` | 53 | Fixed character, standing, sprite row 2, portrait [2, 3] | `IvenOffice` in the tollkeeper's office. Keeps the key (§2.13) |
| `NPC_TAMSIN` | 54 | Fixed, sprite row 12, portrait [6, 1] | Work yard, west bank, then boatwright's (§2.15) |
| `NPC_SELLA` | 55 | Fixed, sprite row 14, portrait [14, 2] | Lake path, then old mine (§2.14) |
| `NPC_MARIT` | 56 | Fixed, standing, sprite row 9, portrait [9, 1] | Hale's sister. A named speaker in the two scenes of §2.19, never placed on a map: her policy is `NO_LOCATION`, as the player's is |
| `NPC_NIM` | 57 | Fixed character, standing, sprite row 1, portrait [1, 3] | `NimBench`, in the corner of the Stonehaven cooperage between the bed head and the stove. A few words (§3) |
| `NPC_ALYS` | 58 | Fixed character, keeper behind the apothecary's counter, sprite row 8, portrait [8, 2] | `AlysPost`, in the row behind the counter of the Stonehaven apothecary. Sells Potion and Revive (§4.4) |
| `NPC_ORRIN` | 59 | Fixed character, standing, sprite row 7, portrait [7, 3] | `OrrinDesk`, in the nook between the bed and the writing desk of the Stonehaven study. A few words (§3) |
| `NPC_MIRRA` | 60 | Fixed character, standing and facing west, sprite row 10, portrait [10, 0] | `MirrorRoomGirl` while the mirror room is unsolved: the pale girl on the far wall (§2.20). She also speaks in the scene that ends the quest |
| `NPC_DUNN` | 61 | Fixed character, keeper standing and facing south, sprite row 1, portrait [1, 0] | `MoonTrader`, in front of the trader's wagon, while `moon_wagon_standing()`; then `CarriersHallCounter` in the carriers' hall once `FLAG_MOON_REPORTED`. Asks for help with the wolves, gives the Moon Hunt's thanks, and keeps the hall (§2.21) |
| `NPC_PIERS` | 62 | Fixed character, sprite row 2, portrait [2, 0] | `FordBench`, on the north bank. Saw the rod pass, and the scene that shows where it stuck follows (§2.22) |
| `NPC_TESSA` | 63 | Fixed character, sprite row 41, portrait [18, 0] | `TessaPost`, outside the orchard's gate, always: a dismissed companion returns to it. Asks the traveler into the orchard, thanks them, sells Thornmail and may join the party (§2.23, §5.1) |
| `NPC_JEROME` | 64 | Fixed character, keeper standing and facing south, sprite row 35, portrait [17, 3] | `JeromeWorkshop`, behind the table of the abbey workshop. Sells Ether (§4.4) |
| `NPC_WILFRID` | 65 | Fixed character, standing and facing south, sprite row 34, portrait [17, 1] | `WilfridCabinet`, in the infirmary beside the cabinet, once `FLAG_BELL_REPORTED` is set; nowhere before. Hands over the Mercy Blade (§2.24) |
| `NPC_MAUD` | 66 | Fixed character, standing and facing west, sprite row 43, portrait [18, 2] | `MaudPost`, in the gate hall of the gatehouse, always: a dismissed companion returns to it. Shows the traveler the split shield, thanks them, gives the Guardian Crest and may join the party (§2.25, §5.1) |
| `NPC_GRETA` | 67 | Fixed character, keeper behind the counter of Stonehaven's inn, sprite row 14, portrait [14, 1] | `GretaPost`, in the front hall of the inn. Lets a room for the night (§4.4) |
| `NPC_MOON_WOLF_NORTH` | 68 | Fixed character, unnamed and silent, prowling, sprite row 17 | `MoonWolfNorth`, beside Dunn's wagon, while the wagon stands and `FLAG_MOON_CLEAR` is clear. Walking into it starts the fight (§2.21) |
| `NPC_MOON_WOLF_SOUTH` | 69 | Fixed character, unnamed and silent, prowling, sprite row 17 | `MoonWolfSouth`, one tile south of the other wolf, on the same terms (§2.21) |
| `NPC_AGNES` | 70 | Fixed character, portrait, sprite row 15 | `AgnesAtLoom` (232, 4) in the weaver's house after `FLAG_ROSE_REPORTED`. Before that she appears only in the scenes of §2.29 |
| `NPC_PETTIFER` | 71 | Fixed character, portrait. Sprite row 2 in the cell, and row 46, with his hat, in scenes and in battle | `PettiferCell` (9, 22) under the Keep after `FLAG_ROSE_REPORTED`. Before that he appears only in the scenes of §2.29 |
| `NPC_BERTRAM` | 72 | Fixed character, portrait, sprite row 48 in his coat and 49 out of it | `BertramTable` (216, 12) in Stonehaven's inn before `FLAG_BERTRAM_HIRED` and after `FLAG_BERTRAM_STRAND_CLEAR`. On the boards of §7.22 he is a manual static body |
| `NPC_LINNET` | 73 | Fixed character, portrait, sprite row 50, and 51 under her gray hood | `LinnetTable` (218, 12) in Stonehaven's inn after `FLAG_BERTRAM_STRAND_CLEAR`. On the Strand's board she is a manual static body |
| `NPC_BESS` | 74 | Fixed character, portrait, sprite row 52, and 55 by night | One step ahead of the traveler (§2.31): `BessStump` (54, 95) by the mill, `BessLake` (67, 78), `BessStreet` (84, 105), `BessCart` (70, 88), `BessKitchen`, `BessGranary`, and `OsbertSquare` for the rounds. After `FLAG_BURGLAR_REPORTED` she keeps the granary. Absent before the quest starts, and while she works the vault's locks as a manual static body (§7.23) |
| `NPC_OSBERT` | 75 | Fixed character, portrait, sprite row 53, and 54 in his cloak | The treasurer. `OsbertSquare` (101, 107) until `FLAG_BURGLAR_LEDGER`, and `OsbertCell` (8, 21) under the Keep, beside Pettifer's cell, after `FLAG_BURGLAR_REPORTED` |

`NPC_ID_LIMIT = 76`. Enemy identities start at 76, and the last of them is 220. Identities 224–255 are reserved for manually
managed static objects in the live pool.

The keepers, guests and villagers are **fixed characters**: they never yield to the player. A
villager's site and leash leave every way open, and a guest never leaves their room.

**Static objects** are NPCs drawn from `assets/images/npc_static.png` with the plus-mask format.
They are kinematic: an object ignores collision and moves only where its logic sends it. The
player and characters collide with its whole 16x16 square, the player as with a character that
never yields, and the corner assist does not slide around it. An object never turns. It stays in
the 8x4 chunk of its site, keeps its place while the terrain cache reaches that chunk or it is on
screen, and otherwise unloads with every other object of the chunk; it is later cast at its
policy site again. Puzzles that push objects follow the
[pushable-object constraints](content_authoring.md#pushable-objects).

Manually managed static objects share the same sprite and collision rules. Area logic creates,
positions and retires them directly, including on screen and across chunk boundaries. They
occupy the same eight slots, have no policy site or dialog, and are discarded at scene reset.
A load rejects a pool containing one. A barn crate uses one slot during its slide. The cellar's
saws use up to seven slots until the player leaves.

**Casting.** On scene entry every eligible actor may be cast, including on screen. After entry a
frame casts at most one actor, only off screen.

### 1.3 Quest IDs

| `QUEST_ID` | Value | Definition | Completion predicate |
|---|---:|---|---|
| `QUEST_NONE` | 0 | Sentinel | — |
| `QUEST_GO_HOME` | 1 | `src/quests/go_home.h` | `FLAG_HOME_REACHED` |
| `QUEST_GIANT_RAT` | 2 | `src/quests/giant_rat.h` | `FLAG_RAT_REPORTED` |
| `QUEST_TROUBLE_CLOSE_TO_HOME` | 3 | `src/quests/trouble_close_to_home.h` | `FLAG_TROUBLE_REPORTED` |
| `QUEST_MISSING_WATCHMAN` | 4 | `src/quests/missing_watchman.h` | `FLAG_WATCHMAN_REPORTED` |
| `QUEST_CLEAR_THE_MINE` | 5 | `src/quests/clear_the_mine.h` | `FLAG_MINE_QUEST_REPORTED` |
| `QUEST_LOST_EXPLORER` | 6 | `src/quests/lost_explorer.h` | `FLAG_EXPLORER_REPORTED` |
| `QUEST_COLD_IRON` | 7 | `src/quests/cold_iron.h` | `FLAG_COLD_IRON_REPORTED` |
| `QUEST_RUBBINGS` | 8 | `src/quests/rubbings.h` | `FLAG_RUBBINGS_REPORTED` |
| `QUEST_READER_OF_MARKS` | 9 | `src/quests/reader_of_marks.h` | `FLAG_READER_REPORTED` |
| `QUEST_FALLEN_BROTHER` | 10 | `src/quests/fallen_brother.h` | `FLAG_FALLEN_REPORTED` |
| `QUEST_BENEATH_STONEHAVEN` | 11 | `src/quests/beneath_stonehaven.h` | `FLAG_SEAL_MAP_READ` |
| `QUEST_FIFTH_SEAL` | 12 | `src/quests/fifth_seal.h` | `FLAG_MINE_STAIR` |
| `QUEST_SHORTER_ROAD` | 13 | `src/quests/shorter_road.h` | `FLAG_BRIDGE_BUILT` |
| `QUEST_HOLLOW_MOUNTAIN` | 14 | `src/quests/hollow_mountain.h` | `FLAG_BRAM_WARNED` |
| `QUEST_LAST_CROSSING` | 15 | `src/quests/last_crossing.h` | `FLAG_EDDA_PLAN` |
| `QUEST_MADNESS` | 16 | `src/quests/madness.h` | `FLAG_PIE` |
| `QUEST_CHAINS_BELOW` | 17 | `src/quests/chains_below.h` | `FLAG_CHAINS_REPORTED` |
| `QUEST_HUNGRY_MIRROR` | 18 | `src/quests/hungry_mirror.h` | `FLAG_MIRROR_REPORTED` |
| `QUEST_MOON_HUNT` | 19 | `src/quests/moon_hunt.h` | `FLAG_MOON_REPORTED` |
| `QUEST_SERPENT_FORD` | 20 | `src/quests/serpent_ford.h` | `FLAG_FORD_REPORTED` |
| `QUEST_BRIAR_QUEEN` | 21 | `src/quests/briar_queen.h` | `FLAG_BRIAR_REPORTED` |
| `QUEST_BELL_DEAD` | 22 | `src/quests/bell_of_the_dead.h` | `FLAG_BELL_REPORTED` |
| `QUEST_BLACK_KNIGHT` | 23 | `src/quests/black_knight.h` | `FLAG_KNIGHT_REPORTED` |
| `QUEST_STOLEN_HOUR` | 24 | `src/quests/stolen_hour.h` | `FLAG_HOUR_REPORTED` |
| `QUEST_GHOST_SHIP` | 25 | `src/quests/ghost_ship.h` | `FLAG_SHIP_REPORTED` |
| `QUEST_FAMILIAR` | 26 | `src/quests/wizards_familiar.h` | `FLAG_FAMILIAR_REPORTED` |
| `QUEST_VANISHING_ACT` | 27 | `src/quests/vanishing_act.h` | `FLAG_ROSE_REPORTED` |
| `QUEST_UNBEATABLE` | 28 | `src/quests/unbeatable.h` | `FLAG_BERTRAM_REPORTED` |
| `QUEST_BACKWARD_BURGLAR` | 29 | `src/quests/backward_burglar.h` | `FLAG_BURGLAR_REPORTED` |

`QUEST_ID_LIMIT = 30`. The Journal lists the tracked quest first, then the other active quests,
then completed quests. Each group is ordered by decreasing quest ID.

### 1.4 Persistent flag ledger

The world flag indices are for save format 50.

| Bit | Flag | Set by | Read by / invariant |
|---:|---|---|---|
| 0 | `FLAG_RESERVED` | Never | Sentinel |
| 1 | `FLAG_INTRO_SHOWN` | The first simulated frame of a new game | The waking line is spoken once; the opening cutscene is due while clear |
| 2 | `FLAG_HOME_STARTED` | Leaving `NapAreaRegion` | Go Home active until `FLAG_HOME_REACHED` |
| 3 | `FLAG_BOULDERS_NOTICED` | Entering `BoulderSightRegion` while Go Home is active and unfinished and the clearing has not been left | Go Home objective; requires `HOME_STARTED` |
| 4 | `FLAG_LEFT_CLEARING` | Entering `PathEastRegion` | Go Home objective and marker; requires `HOME_STARTED` |
| 5 | `FLAG_HOME_REACHED` | Standing inside `AldenRoomsRegion` | Completes Go Home; opens Eliza's story; requires `HOME_STARTED` |
| 6 | `FLAG_ELIZA_GREETED` | Eliza's greeting inside Alden's home, or talking to her first (`quest_start`) | Eliza's Giant Rat active; requires `HOME_REACHED` |
| 7 | `FLAG_RAT_ACCEPTED` | Eliza's plea | Casts the rat; requires `ELIZA_GREETED` |
| 8 | `FLAG_RAT_SIGHTED` | Finish or skip `CUTSCENE_RAT_RAMPAGE` | Opens the class choice; requires `RAT_ACCEPTED` |
| 9 | `FLAG_CLASSES_CHOSEN` | Confirming the class choice | Requires `RAT_SIGHTED` |
| 10 | `FLAG_RAT_REPORTED` | Telling Eliza after the rat's defeat | Completes the quest; moves Eliza; requires `RAT_DEFEATED` |
| 11 | `FLAG_MENU_JOURNAL` | The Journal hint, one frame after Go Home starts | Unlocks Journal; requires `HOME_STARTED` |
| 12 | `FLAG_MENU_PARTY` | The Party hint after the class choice | Unlocks Party; the rat then chases; requires `CLASSES_CHOSEN` |
| 13 | `FLAG_MENU_SUPPLIES` | Eliza's potion, once she has heard that the rat is gone (§2.3) | Unlocks Supplies; requires `RAT_REPORTED` |
| 14–77 | `FLAG_ITEM_FIRST + ITEM_ID` | Equipment acquisition | One ownership bit for each of the 64 items below `ITEM_LATE_FIRST`. It is also the claim bit of the item's chest, find or locker (§7.18) |
| 78–93 | `FLAG_ENEMY_FIRST` + 0–15 | Victory against an authored map enemy | Defeat slots for spawn indices 0–15. `FLAG_RAT_DEFEATED` = 78; requires `RAT_ACCEPTED` |
| 94 | `FLAG_LIGHTS_OUT_CAVE_OPENED` | Pushing the boulder off the cave's entrance | Shows the hole and opens its passage; moves the boulder's site |
| 95 | `FLAG_LIGHTS_OUT_CAVE_SOLVED` | All nine plates of the lights-out board down at once | Opens the gate and locks the board |
| 96 | `FLAG_LIGHTS_OUT_CAVE_LOOTED` | Opening the chest behind the gate | The chest stays open and empty |
| 97 | `FLAG_LASER_VAULT_SOLVED` | The turn that leads the beam into the receptor | Opens the vault gate, locks the mirrors and holds the solving arrangement (§7.4) |
| 98 | `FLAG_LASER_VAULT_LOOTED` | Opening the vault's chest | The chest stays open and empty |
| 99 | `FLAG_INN_ROOM_RESERVED` | Paying Corwin for a room; cleared by sleeping in the free room's bed | The bed rests the party (§4.4) |
| 100 | `FLAG_INSCRIPTION_SHRINE_SOLVED` | Lighting the shrine's fourth seal in order | Opens both gates and holds the lantern, the wall, the seals and the dresser aside (§7.5) |
| 101 | `FLAG_INSCRIPTION_SHRINE_LOOTED` | Opening the shrine's chest | The chest stays open and empty |
| 102 | `FLAG_CRYSTAL_CAVE_SHORTCUT` | Stepping on the crystal cave's plate beside its vault | The plate stays down and the shortcut's gate open (§7.6) |
| 103 | `FLAG_CRYSTAL_CAVE_LOOTED` | Opening the crystal cave's chest | The chest stays open and empty |
| 104 | `FLAG_TROUBLE_STARTED` | Reporting the rat to Bram (`quest_start`) | Trouble Close to Home active; casts the clearing's creatures and shows its mark; requires `RAT_REPORTED` |
| 105 | `FLAG_MINE_MARKING_SEEN` | Playing or skipping the mine mark scene after the creatures fall | Requires the clearing's defeat flags |
| 106 | `FLAG_TROUBLE_REPORTED` | Telling Bram of the mark | Completes the quest; moves Bram aside; opens the countryside's creatures; requires `MINE_MARKING_SEEN` |
| 107 | `FLAG_WATCHMAN_STARTED` | Bram's request in the same conversation (`quest_start`) | The Missing Watchman active; casts Garrick and the tower's creatures; requires `TROUBLE_REPORTED` |
| 108 | `FLAG_GARRICK_FOUND` | First conversation with Garrick in the watchtower | Requires `WATCHMAN_STARTED` |
| 109 | `FLAG_GARRICK_LEADING` | Garrick, after the spear handover | Garrick walks to the ruin; requires `GARRICK_FOUND` and the tower's defeat flags |
| 110 | `FLAG_GARRICK_AT_RUINS` | Garrick's route `GarrickToRuins` completes | Requires `GARRICK_LEADING` |
| 111 | `FLAG_RUINS_SEEN` | Victory over the slime at the ruin | Garrick moves beside the bridge; requires `GARRICK_AT_RUINS` |
| 112 | `FLAG_WATCHMAN_REPORTED` | Bram's conversation after the ruin | Completes the quest; Garrick goes home and may join; requires `RUINS_SEEN` |
| 113 | `FLAG_SOUTH_ROAD_CHEST_LOOTED` | Opening the countryside's chest | The chest stays open and empty; requires `TROUBLE_REPORTED` |
| 114–129 | `FLAG_GARRICK_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Garrick's level, perk ranks and experience while out of the party (§5.1) |
| 130–145 | `FLAG_BRENNA_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Brenna's level, perk ranks and experience while out of the party (§5.1) |
| 146–161 | `FLAG_ENEMY_EXTRA_FIRST` + 0–15 | Victory against an authored map enemy | Defeat slots for spawn indices 16–31, cleared by Malrec's practice sessions for repeatable encounters |
| 162 | `FLAG_RUNIC_CAVE_SOLVED` | The royal sarcophagus finishes a slide over both destination runes | Locks the blocks and opens the treasure gate permanently |
| 163 | `FLAG_RUNIC_CAVE_LOOTED` | Opening the runic cave chest | The chest stays open and empty |
| 164 | `FLAG_BARN_HATCH_REVEALED` | The barn crate completes its slide | The crate stays aside and the way down stays open |
| 165 | `FLAG_BARN_CELLAR_SHORTCUT` | Stepping on the cellar's plate | The plate stays down and the shortcut gate stays retracted |
| 166 | `FLAG_MINE_QUEST_STARTED` | Accepting Brenna's request (`quest_start`) | Clear the Mine active until `FLAG_MINE_QUEST_REPORTED` |
| 167 | `FLAG_MINE_QUEST_REPORTED` | Telling Brenna that the mine is clear | Completes the quest; requires `MINE_QUEST_STARTED` |
| 168 | `FLAG_MINE_GOBLIN_CHEST_LOOTED` | Opening the chest in the goblins' nook | The chest stays open and empty; opens only once the goblins' defeat flag is set |
| 169 | `FLAG_MINE_LIGHTS_OUT_SOLVED` | All sixteen plates of the mine's lights-out board down at once | Opens the side gate and locks the board (§7.13) |
| 170 | `FLAG_MINE_LIGHTS_OUT_LOOTED` | Opening the chest behind the side gate | The chest stays open and empty |
| 171 | `FLAG_MINE_SHORTCUT` | Stepping on the plate of the rats' chamber | The plate stays down and the shortcut gate stays open |
| 172–179 | `FLAG_ENEMY_LATE_FIRST` + 0–7 | Victory against an authored map enemy | Defeat slots for spawn indices 32–39, after the mine's flags. The rats' group is spawn 32 (bit 172), the sunken hall's spiders are spawns 33 and 34 (bits 173 and 174), the duel with Voss is spawn 35 (bit 175), which is the record that Voss was beaten (§6.5), the meadow mark is spawn 36 (bit 176), the ruin slime is spawn 37 (bit 177), and the cellar slime and eye are spawns 38 and 39 (bits 178 and 179) |
| 180 | `FLAG_EXPLORER_STARTED` | Nessa hands over Jory's spare key, with their request or after the note | The Lost Explorer active; the key unlocks `SunkenKeyGate`; moves Nessa back to the barn |
| 181 | `FLAG_SUNKEN_BLOCKS_SOLVED` | The push that sets the third block on a seal | Opens the block chamber's gate and holds the blocks on their seals; requires `EXPLORER_STARTED` |
| 182 | `FLAG_SUNKEN_LIGHT_SOLVED` | The turn or push that lights both crystals | Opens the light chamber's gate and holds the mirrors and shutters; requires `SUNKEN_BLOCKS_SOLVED` |
| 183 | `FLAG_EXPLORER_FREED` | The step that makes the plates' pattern | Opens the cell and both gates of the way back, and locks the plates; requires `SUNKEN_LIGHT_SOLVED` |
| 184 | `FLAG_EXPLORER_THANKED` | Jory's thanks outside the cell | Moves Jory home; Jory may join; requires `EXPLORER_FREED` |
| 185 | `FLAG_EXPLORER_REPORTED` | Telling Nessa that Jory is safe | Completes the quest; requires `EXPLORER_THANKED` |
| 186 | `FLAG_SUNKEN_CHEST_LOOTED` | Opening the chest in the cell | The chest stays open and empty; requires `EXPLORER_FREED` |
| 187–202 | `FLAG_JORY_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Jory's level, perk ranks and experience while out of the party (§5.1) |
| 203 | `FLAG_COLD_IRON_STARTED` | Accepting Ulf's request (`quest_start`) | Cold Iron active until `FLAG_COLD_IRON_REPORTED`; lets Tobin hand over the ore |
| 204 | `FLAG_COLD_IRON_ORE` | Tobin hands over the cold iron ore | The ore is in hand; requires `COLD_IRON_STARTED` |
| 205 | `FLAG_COLD_IRON_REPORTED` | Ulf forges the Iron Fang from the ore | Completes the quest; requires `COLD_IRON_ORE` |
| 206 | `FLAG_VOSS_MET` | The first conversation with Voss | Later conversations skip his introduction |
| 207–222 | `FLAG_VOSS_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Voss's level, perk ranks and experience while out of the party (§5.1) |
| 223 | `FLAG_RUBBINGS_STARTED` | Accepting Edda's paper (`quest_start`) | Rubbings active until `FLAG_RUBBINGS_REPORTED`; the marks take copies; the creatures of the meadow mark appear |
| 224 | `FLAG_RUBBED_EAST` | The rubbing scene at the mark in the meadow north of Stonehaven ends | The mark is copied; requires `RUBBINGS_STARTED` |
| 225 | `FLAG_RUBBED_OAK` | The rubbing scene at the mark by the great oak ends | As above |
| 226 | `FLAG_RUBBED_QUARRY` | The rubbing scene at the mark on the quarry's terrace ends | As above |
| 227 | `FLAG_RUBBED_RUINS` | The rubbing scene at the mark among the ruin's stones ends | As above |
| 228 | `FLAG_RUBBINGS_SHOWN` | Edda reads the four copies against her register | Requires all four copies |
| 229 | `FLAG_RUBBINGS_REPORTED` | Brother Anselm reads them | Requires `RUBBINGS_SHOWN`. Completes Rubbings and starts The Fallen Brother |
| 230 | `FLAG_CUTSCENE_PENDING` | A scene request from exploration, dialog, or a victory hook (§2.4) | The exploration loop plays the scene of the traveler's area, and `story_cutscene_played` clears it (§2.4) |
| 231 | `FLAG_COLD_IRON_FORGED` | The forging scene ends or is skipped | The fang waits in Ulf's hand; requires `COLD_IRON_ORE`; `COLD_IRON_REPORTED` requires it |
| 232 | `FLAG_READER_STARTED` | Bram's request after the Watchman's report (`quest_start`) | The Reader of Marks active until `FLAG_READER_REPORTED`; the townspeople of Stonehaven name someone |
| 233 | `FLAG_READER_ODILE` | Pell names Odile, while asking | The marker leads to the inn; requires `READER_STARTED` |
| 234 | `FLAG_READER_EDDA` | A townsperson, Odile or the notice names Edda, while asking | The marker leads to the Archive and replaces Odile's; requires `READER_STARTED` |
| 235 | `FLAG_READER_REPORTED` | The first conversation with Edda | Completes the quest; requires `READER_STARTED` |
| 236 | `FLAG_FALLEN_OSWIN` | Oswin names the stolen book | Requires `RUBBINGS_REPORTED` |
| 237 | `FLAG_FALLEN_CLUE` | Matthias recalls the footsteps | Requires `FALLEN_OSWIN` |
| 238 | `FLAG_FALLEN_STAIR` | Examine the scratches | Requires `FALLEN_CLUE` |
| 239 | `FLAG_FALLEN_LIT` | Light the desk lock | Requires `FALLEN_STAIR` |
| 240 | `FLAG_FALLEN_NOTEBOOK` | Read the notebook | Requires `FALLEN_LIT`. Enables Matthias's recruitment and dismissal record |
| 241 | `FLAG_FALLEN_REPORTED` | Anselm identifies Venlor | Requires `FALLEN_NOTEBOOK`. Completes The Fallen Brother and starts Beneath Stonehaven |
| 242–257 | `FLAG_MATTHIAS_RECORD_FIRST` + 0–15 | Dismiss Matthias | Level, perk ranks and experience (§5.1). Recruiting him clears the record |
| 258 | `FLAG_ARCHIVE_OPEN` | Ask Edda for the map | Requires `FALLEN_REPORTED`. Opens the vault |
| 259 | `FLAG_ARCHIVE_RECEIPT` | Search the vault case | Requires `ARCHIVE_OPEN`. Iven accepts the receipt |
| 260 | `FLAG_UNDERCROFT_KEY` | Give Iven the receipt | Requires `ARCHIVE_RECEIPT`. Opens the armory door |
| 261 | `FLAG_SOUTH_GATE_WEDGED` | Finish the first slide | Requires `UNDERCROFT_KEY` |
| 262 | `FLAG_NORTH_GATE_WEDGED` | Finish the second slide | Requires `SOUTH_GATE_WEDGED`. Both encounters become available |
| 263 | `FLAG_SEAL_MAP` | Open the storeroom case | Requires both victories. Retracts the spikes |
| 264 | `FLAG_SEAL_MAP_READ` | Show Edda the map | Completes Beneath Stonehaven, activates both §2.14 and §2.15, and selects The Fifth Seal. Requires `SEAL_MAP` |
| 265–272 | `FLAG_ENEMY_KEEP_FIRST` + 0–7 | Defeat slots for spawns 40–47 | Bits 265 and 266 require `NORTH_GATE_WEDGED`. Bit 267 requires `SEAL_MAP_READ`. Bits 268 and 269 are the old mine groups. Bit 270 is `FLAG_VENLOR_KEY`, the King Slime victory, and requires `HOLLOW_SHORTCUT`. Bit 271 is `FLAG_LANE_CLEAR` and requires `BRAM_WARNED`. Bit 272 is `FLAG_WAVE_HELD` and requires `ROOK_SAFE` |
| 273 | `FLAG_SELLA_MET` | Talk to Sella or go straight to the torch | Requires `SEAL_MAP_READ`. Moves Sella to the mine |
| 274 | `FLAG_MINE_STAIR` | Lift the right torch | Requires `SELLA_MET`. Reveals the stair |
| 275 | `FLAG_BRIDGE_ACCEPTED` | Accept at either bank | Requires `SEAL_MAP_READ` |
| 276–279 | `FLAG_NORTH_RUNNER`, `FLAG_SOUTH_RUNNER` | Two bits each, 0–2 pushes | Nonzero requires acceptance and bit 267 |
| 280 | `FLAG_HAULING_LINE` | Take the line in the punt | Requires both runners at 2. Locks the lever |
| 281 | `FLAG_LINE_LOOPED` | Use the post | Requires the line |
| 282–283 | `FLAG_DECK_LENGTH` | Windlass, 0–3 sections | Nonzero requires the loop |
| 284 | `FLAG_BRIDGE_BUILT` | Speak to Tamsin after crossing | Requires length 3. Enables recruitment |
| 285–300 | `FLAG_TAMSIN_RECORD_FIRST` + 0–15 | Dismiss Tamsin | Requires the completed bridge. Recruitment clears her record |
| 301 | `FLAG_PUNT_RETURN` | Row east from the bell | Requires acceptance. Clears when Tamsin rows back or the job ends |
| 302 | `FLAG_MINE_POINTS` | Set the points east | Requires `MINE_STAIR` |
| 303 | `FLAG_TIMBER_BROKEN` | Cart hits the barricade | Requires `MINE_POINTS` |
| 304 | `FLAG_MINE_DRAINED` | Open the sluice | Requires `TIMBER_BROKEN` |
| 305 | `FLAG_HOLLOW_SHORTCUT` | Reach the west bank | Requires `MINE_DRAINED` |
| 306 | `FLAG_BRAM_WARNED` | Warn Bram | Requires `VENLOR_KEY`. Completes §2.16 and starts §2.17 |
| 307 | `FLAG_GIANT_DEFEATED` | Defeat spawn 48 | Requires `WAVE_HELD` |
| 308 | `FLAG_ROOK_SAFE` | Rescue Rook | Requires `LANE_CLEAR` |
| 309 | `FLAG_EDDA_PLAN` | Speak to Edda on the bank | Requires `GIANT_DEFEATED`. Starts §2.18 |
| 310–315 | `FLAG_WEST_IDOL`, `FLAG_EAST_IDOL`, `FLAG_SOUTH_IDOL` | Two bits each for clockwise turns from south | Any turns require `VENLOR_OPEN`. Solved at 3, 1, 2 respectively |
| 316 | `FLAG_ROYAL_CHEST` | Open the treasury chest | Requires the solved statues |
| 317 | `FLAG_BANQUET_CLEAR` | Defeat spawn 49 | Requires the solved statues |
| 318 | `FLAG_CELLS_CLEAR` | Defeat spawn 50 | Requires `BANQUET_CLEAR` |
| 319–322 | `FLAG_FIRST_SUMMONS`, `FLAG_SECOND_SUMMONS`, `FLAG_MALREC_BEATEN`, `FLAG_DRAGON_BEATEN` | Defeat spawns 51–54 | Each requires the preceding victory starting with `CELLS_CLEAR` |
| 323 | `FLAG_CIRCLE_BROKEN` | Break the circle | Requires `DRAGON_BEATEN`. Starts the walk home |
| 324 | `FLAG_ABBEY_CUSTODY` | Send Malrec to the abbey | Requires `CIRCLE_BROKEN`. Clear after the choice means Stonehaven |
| 325 | `FLAG_PIE` | Talk to Eliza at home | Requires `CIRCLE_BROKEN`. Completes §2.18 |
| 326 | `FLAG_VENLOR_OPEN` | Unlock Venlor's keep | Requires `EDDA_PLAN` |
| 327 | `FLAG_CAMP_TRACKS` | Inspect the camp remains, either set of prints, or the stump without Garrick in the party | Pending account at home (§7.9). Clears when Garrick tells it |
| 328 | `FLAG_CHAINS_STARTED` | Say yes to Hale's request (`quest_start`) | Starts §2.19. Lets the hoist take the traveler down |
| 329 | `FLAG_CHAINS_CLEAR` | Defeat spawn 55, the goblins below the lift: this is its defeat bit | Requires `CHAINS_STARTED`. Asks for `CUTSCENE_CHAINS_REUNION` |
| 330 | `FLAG_CHAINS_REPORTED` | Hale gives the traveler the apron | Requires `CHAINS_CLEAR`. Completes §2.19 |
| 331 | `FLAG_MIRROR_STARTED` | Say yes to Petra's request (`quest_start`) | Starts §2.20. Lets the glass of the abandoned house carry the traveler in |
| 332 | `FLAG_MIRROR_SOLVED` | Light both crystals of the mirror room | Requires `MIRROR_STARTED`. Holds the room in its solving arrangement for good, and asks for `CUTSCENE_MIRROR` |
| 333 | `FLAG_MIRROR_REPORTED` | Petra gives the traveler the robe | Requires `MIRROR_SOLVED`. Completes §2.20 |
| 334 | `FLAG_MOON_STARTED` | Say yes to Isolde, or help Dunn and beat the wolves without having asked her | Starts §2.21 |
| 335 | `FLAG_MOON_CLEAR` | Defeat spawn 56, the wolves at the wagon: this is its defeat bit | Requires `MOON_STARTED` |
| 336 | `FLAG_MOON_REPORTED` | Dunn thanks the traveler | Requires `MOON_CLEAR`. Completes §2.21, opens the carriers' hall, and takes the wagon off the road |
| 337–352 | `FLAG_ISOLDE_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Isolde's level, perk ranks and experience while out of the party (§5.1). She may join once `MOON_REPORTED` and `WATCHMAN_REPORTED` are both set |
| 353 | `FLAG_FORD_STARTED` | The scene of the bite has played (`quest_start`) | Starts §2.22. Sets the float and the rod on the river until `FORD_CLEAR` |
| 354 | `FLAG_FORD_CLEAR` | Defeat spawn 57, the snake and slime that the rod brings up: this is its defeat bit | Requires `FORD_STARTED`. Takes the float and the rod off the river, and lets Hamlin pay (§2.22) |
| 355 | `FLAG_FORD_REPORTED` | Hamlin pays the traveler | Requires `FORD_CLEAR`. Completes §2.22 and lets the bench's find be taken |
| 356 | `FLAG_BRIAR_STARTED` | Say yes to Lowen or to Tessa (`quest_start`) | Starts §2.23 |
| 357 | `FLAG_BRIAR_CLEAR` | Defeat spawn 58, the spider and mushrooms of the orchard: this is its defeat bit | Requires `BRIAR_STARTED`. Lets the hollow's find be taken, lets Lowen give the fang, and lets `party_recruit` take Tessa |
| 358 | `FLAG_BRIAR_REPORTED` | Tessa thanks the traveler | Requires `BRIAR_CLEAR`. Completes §2.23 |
| 359–374 | `FLAG_TESSA_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Tessa's level, perk ranks and experience while out of the party (§5.1). She may join once `BRIAR_CLEAR` is set, and offers once `BRIAR_REPORTED` is |
| 375 | `FLAG_BELL_STARTED` | Say yes to Cuthbert, or see the farewell through after knocking unasked | Starts §2.24 |
| 376 | `FLAG_BELL_CLEAR` | Defeat spawn 59, the knight's honor guard: this is its defeat bit | Requires `BELL_STARTED`. Lets the grave give up its token, quiets Ambrose and Odo, plays the farewell instead of the scene, and lets `party_recruit` take Cuthbert |
| 377 | `FLAG_BELL_REPORTED` | Cuthbert thanks the traveler | Requires `BELL_CLEAR`. Completes §2.24, places Wilfrid in the infirmary, and lets Alys offer the pendant |
| 378 | `FLAG_GARDEN_CLEAR` | Defeat spawn 60, the ghost and slime of the old garden path: this is its defeat bit | Not part of the quest. Gives the Siphon Tooth once (§7.15) |
| 379–394 | `FLAG_CUTHBERT_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Cuthbert's level, perk ranks and experience while out of the party (§5.1). He may join once `BELL_CLEAR` is set, and offers once `BELL_REPORTED` is |
| 395 | `FLAG_DRAUGHT_SAMPLE_TAKEN` | Open the crew's chest south of the quarry's work shed (`QuarryShedChest`) | The chest is empty from then on. Not tied to a quest (§7.18) |
| 396 | `FLAG_TEA_SAMPLE_TAKEN` | Open the chest in the abandoned house (`AbandonedHouseChest`) | The chest is empty from then on. Not tied to a quest (§7.18) |
| 397 | `FLAG_KNIGHT_STARTED` | Say yes to Maud (`quest_start`) | Starts §2.25. Lets the armor's stand ask its question |
| 398 | `FLAG_KNIGHT_CLEAR` | Win the bout against spawn 61, the armor: this is its defeat bit | Requires `KNIGHT_STARTED`. Plays the scene after the bout, leaves the armor's sword on its stand, opens the armory's finds and lets `party_recruit` take Maud |
| 399 | `FLAG_KNIGHT_REPORTED` | Maud thanks the traveler | Requires `KNIGHT_CLEAR`. Completes §2.25, puts Dara at the gate, opens the yard's rack and the draught at Alys's counter |
| 400–415 | `FLAG_MAUD_RECORD_FIRST` + 0–15 | `party_dismiss`; cleared by `party_recruit` | Maud's level, perk ranks and experience while out of the party (§5.1). She may join once `KNIGHT_CLEAR` is set, and offers once `KNIGHT_REPORTED` is |
| 416 | `FLAG_HOUR_STARTED` | The scene in the bakery has played (`quest_start`) | Starts §2.26. Opens the clockmaker's door and makes the clock key available |
| 417 | `FLAG_HOUR_CLEAR` | The wall of clocks lets the hour out by the backward clock, or the imps' fight (spawn 62) is won: this is its defeat bit | Requires `HOUR_STARTED`. Lights the bakery's oven, frees Hesper and lets her sell the cleaver, lets the glass on Corin's bench be taken and lets him pay |
| 418 | `FLAG_HOUR_REPORTED` | Corin thanks the traveler | Requires `HOUR_CLEAR`. Completes §2.26 |
| 419 | `FLAG_SHIP_STARTED` | Say yes to Pell (`quest_start`) | Starts §2.27. Makes the signals on the galley stove readable |
| 420 | `FLAG_SHIP_CLEAR` | Win the fight against spawn 63, the ghost captain and his crew: this is its defeat bit | Requires `SHIP_STARTED`. Plays the handover and farewell, supplies the letters for Pell, and unlocks the compass and stove finds |
| 421 | `FLAG_SHIP_REPORTED` | Pell takes the letters | Requires `SHIP_CLEAR`. Completes §2.27 |
| 422 | `FLAG_HOUR_KEY` | Inspect `CorinBench` during §2.26 before `HOUR_CLEAR` | Requires `HOUR_STARTED`. Enables the choices at `ClockWallRegion` |
| 423 | `FLAG_SHIP_SIGNAL` | Inspect `HutStove` during §2.27 before `SHIP_CLEAR` | Requires `SHIP_STARTED`. Enables the knocks at `ShipCompass` |

| 424 | `FLAG_FAMILIAR_STARTED` | Malrec's rat sneezes and bolts from his place of custody (`CUTSCENE_FAMILIAR_ESCAPE` played or skipped) | Requires `FLAG_PIE`. Starts §2.28; the squeaks sound in Eliza's hall and the bedroom scene is asked for |
| 425 | `FLAG_FAMILIAR_CLEAR` | Win the fight against spawn 64, the rat in its crown and the two that it called: this is its defeat bit | Requires `FAMILIAR_STARTED`. Plays the scene after the fight and lets Eliza or Malrec take the rat |
| 426 | `FLAG_FAMILIAR_ELIZA` | Say yes when Eliza asks to keep the rat | Requires `FAMILIAR_REPORTED`. Selects Eliza's and Malrec's later lines |
| 427 | `FLAG_FAMILIAR_REPORTED` | Eliza keeps the rat, or Malrec has it back | Requires `FAMILIAR_CLEAR`. Completes §2.28 |
| 494 | `FLAG_FORD_FLOAT` | Examine `FordFloat` during §2.22 | Requires `FORD_STARTED`. Sends the marker on to Piers and changes Hamlin's waiting line |
| 495 | `FLAG_FORD_LOCATED` | The scene of Piers's account has played | Requires `FORD_STARTED`. Sends the marker on to the rod |
| 496 | `FLAG_STONEHAVEN_ROOM_RESERVED` | Paying Greta for a room; cleared by sleeping in that room's bed | The bed rests the party (§4.4) |
| 497–499 | `FLAG_ITEM_LATE_FIRST + ITEM_ID - ITEM_LATE_FIRST` | Equipment acquisition. The Vanishing Act gives the hat (§2.29), The Unbeatable Sir Bertram gives the coat (§2.30), and The Backward Burglar gives the cloak (§2.31) | Ownership bits of the Hero's Coat, Showman's Hat and Burglar's Cloak |
| 500 | `FLAG_EXPLORER_NOTE` | Reading Jory's note before the quest has started | The Lost Explorer is active and sends the traveler to Nessa (§2.8) |
| 501 | `FLAG_EXPLORER_GATE` | Unlocking `SunkenKeyGate` with the spare key | The gate stays open. Requires `EXPLORER_STARTED` |
| 502 | `FLAG_ROSE_STARTED` | Any rumor, notice, stool, or scarecrow of §2.29, or the weaver's door | Requires nothing. Starts §2.29 |
| 503 | `FLAG_ROSE_HOUSE` | `CUTSCENE_ROSE_HOUSE` played or skipped. This is possession of the **silk rose** | Requires `ROSE_STARTED`. Opens the weaver's house and the old fold's hatch, and puts every practice hat and scarecrow to work |
| 504 | `FLAG_ROSE_FIELD_CLEAR` | Win the fight against spawn 132, the two wolves in the western field: this is its defeat bit | Requires `ROSE_HOUSE`. Needed for the bridge guard |
| 505 | `FLAG_ROSE_FOLD` | `CUTSCENE_ROSE_ACT` played or skipped, from the poster in the cellar | Requires `ROSE_HOUSE`. Needed for the bridge guard |
| 506 | `FLAG_ROSE_RIVER` | Read `RiverNote` on the far islet | Requires `ROSE_HOUSE`. Needed for the bridge guard |
| 507 | `FLAG_ROSE_BRIDGE_CLEAR` | Win the fight against spawn 133, the guard by the abbey bridge: this is its defeat bit, and possession of the **brass rose** | Requires `ROSE_FIELD_CLEAR`, `ROSE_FOLD`, and `ROSE_RIVER`. Opens the Hall of Cabinets |
| 508 | `FLAG_ROSE_HALL_ONE` | Stand on `HallPlateOne` | Requires `ROSE_BRIDGE_CLEAR`. Opens the hall's first door and that board's gates for good |
| 509 | `FLAG_ROSE_HALL_CLEAR` | Win the fight against spawn 134, the creature among the props: this is its defeat bit | Requires `ROSE_HALL_ONE`. Raises the portcullis to the second board |
| 510 | `FLAG_ROSE_HALL_TWO` | Stand on `HallPlateTwo` | Requires `ROSE_HALL_CLEAR`. Opens the door to Agnes's room and that board's gates for good |
| 511 | `FLAG_ROSE_AGNES` | `CUTSCENE_ROSE_AGNES` played or skipped | Requires `ROSE_HALL_TWO`. Gathers the town on the fair green, and opens the hall's way out |
| 512 | `FLAG_ROSE_FINALE_CLEAR` | Win the fight against spawn 135, Pettifer and his creatures: this is its defeat bit | Requires `ROSE_AGNES`. Plays the scene after the fight |
| 513 | `FLAG_ROSE_REPORTED` | `CUTSCENE_ROSE_AFTER` played or skipped | Requires `ROSE_FINALE_CLEAR`. Gives the Showman's Hat, puts Agnes at her loom and Pettifer in the cell, and completes §2.29 |
| 514 | `FLAG_BERTRAM_STARTED` | Any rumor, ballad, or plaque of §2.30, or his scene at the inn | Requires nothing. Starts §2.30 |
| 515 | `FLAG_BERTRAM_HIRED` | `CUTSCENE_BERTRAM_TALE` played or skipped | Requires `BERTRAM_STARTED`. Puts Sir Bertram on the boards of the three sites, and takes him from the inn |
| 516 | `FLAG_BERTRAM_TARN_OPEN` | Stand on the goal cell of the Tarn's board | Requires `BERTRAM_HIRED`. Opens that board for good, and shows its creatures |
| 517 | `FLAG_BERTRAM_TARN_CLEAR` | Win the fight against spawn 136, three slimes: this is its defeat bit, and possession of the **helmet** | Requires `BERTRAM_TARN_OPEN` |
| 518 | `FLAG_BERTRAM_TOR_OPEN` | Stand on the goal cell of the Tor's board | Requires `BERTRAM_HIRED`. As for the Tarn |
| 519 | `FLAG_BERTRAM_TOR_CLEAR` | Win the fight against spawn 137, a brute and a giant bat: this is its defeat bit, and possession of the **shield** | Requires `BERTRAM_TOR_OPEN` |
| 520 | `FLAG_BERTRAM_CRAG_OPEN` | Stand on the goal cell of the Crag's board | Requires `BERTRAM_HIRED`. As for the Tarn |
| 521 | `FLAG_BERTRAM_CRAG_CLEAR` | Win the fight against spawn 138, two giant spiders and a giant bat: this is its defeat bit, and possession of the **sword** | Requires `BERTRAM_CRAG_OPEN` |
| 522 | `FLAG_BERTRAM_THREAD` | A facing `BertramBasket` once all three pieces are found | Requires the three `_CLEAR` flags of the sites. Lays the red thread outdoors, and brings Linnet to the shore |
| 523 | `FLAG_BERTRAM_LINNET` | `CUTSCENE_BERTRAM_LUNCH` played or skipped | Requires `BERTRAM_THREAD`. Takes the thread away, and puts Sir Bertram and Linnet on the Strand's board |
| 524 | `FLAG_BERTRAM_STRAND_OPEN` | Stand on the goal cell of the Strand's board | Requires `BERTRAM_LINNET`. Opens that board for good, and arms the den's scene |
| 525 | `FLAG_BERTRAM_STRAND_CLEAR` | Win the fight against spawn 139, the Beast and a wolf: this is its defeat bit | Requires `BERTRAM_STRAND_OPEN`. Plays the scene after the fight, and puts both of them at their table in the inn |
| 526 | `FLAG_BERTRAM_REPORTED` | `CUTSCENE_BERTRAM_TRUTH` played or skipped | Requires `BERTRAM_STRAND_CLEAR`. Gives the Hero's Coat, corrects the plaques and the ballad, and completes §2.30 |
| 527 | `FLAG_BURGLAR_STARTED` | Any of the ways to hear of the burglar, or facing one of the three shut doors outside town (§2.31) | Requires nothing. Starts §2.31 |
| 528 | `FLAG_BURGLAR_HEARD` | Osbert, Greta, Pell, Lowen, or the notice in the Town Hall; or the scene of the visit | Requires `BURGLAR_STARTED`. Sends the marker from Osbert to Voss |
| 529 | `FLAG_BURGLAR_VISIT` | `CUTSCENE_BURGLAR_VISIT` played or skipped | Requires `BURGLAR_HEARD`. Shows the brass key on Voss's floor |
| 530 | `FLAG_BURGLAR_KEY` | Step on the key, or face it | Requires `BURGLAR_VISIT`. Opens the doors of the mill and the lake |
| 531 | `FLAG_BURGLAR_MILL_OPEN` | Stand on the goal cell of the mill's lock | Requires `BURGLAR_KEY`. Opens that lock and its door for good, and shows its creatures |
| 532 | `FLAG_BURGLAR_MILL_CLEAR` | Win the fight against spawn 140: this is its defeat bit | Requires `BURGLAR_MILL_OPEN`. The quest does not need it |
| 533 | `FLAG_BURGLAR_LAKE_OPEN` | As for the mill | Requires `BURGLAR_KEY` |
| 534 | `FLAG_BURGLAR_LAKE_CLEAR` | Win the fight against spawn 141: this is its defeat bit | Requires `BURGLAR_LAKE_OPEN`. The quest does not need it |
| 535 | `FLAG_BURGLAR_PLAN` | Talk to Iven after both tallies | Requires `BURGLAR_MILL_OPEN` and `BURGLAR_LAKE_OPEN`. Iven and Voss sit behind the barrels |
| 536 | `FLAG_BURGLAR_WATCHED` | `CUTSCENE_BURGLAR_WATCH` played or skipped | Requires `BURGLAR_PLAN`. Puts Bess and her handcart on the west road |
| 537 | `FLAG_BURGLAR_ROAD_CLEAR` | Win the fight against spawn 142: this is its defeat bit | Requires `BURGLAR_WATCHED`. Opens Bess's house |
| 538 | `FLAG_BURGLAR_KITCHEN` | Talk to Bess in her kitchen | Requires `BURGLAR_ROAD_CLEAR`. Opens the quarry's door |
| 539 | `FLAG_BURGLAR_QUARRY_OPEN` | As for the mill | Requires `BURGLAR_KITCHEN` |
| 540 | `FLAG_BURGLAR_QUARRY_CLEAR` | Win the fight against spawn 143: this is its defeat bit | Requires `BURGLAR_QUARRY_OPEN`. The quest does not need it |
| 541 | `FLAG_BURGLAR_LEDGER` | `CUTSCENE_BURGLAR_FLOOD` played or skipped | Requires `BURGLAR_QUARRY_OPEN`. Osbert leaves the square, and his granary opens |
| 542 | `FLAG_BURGLAR_SACK` | Face the third sack in the granary | Requires `BURGLAR_LEDGER`. Shows the trapdoor for good |
| 543 | `FLAG_BURGLAR_GRANARY_FIRST` | Stand on the goal cell of the vault's first lock | Requires `BURGLAR_SACK` |
| 544 | `FLAG_BURGLAR_GRANARY_OPEN` | Stand on the goal cell of its second | Requires `BURGLAR_GRANARY_FIRST`. Arms the scene of the last room |
| 545 | `FLAG_BURGLAR_OSBERT_CLEAR` | Win the fight against spawn 144: this is its defeat bit | Requires `BURGLAR_GRANARY_OPEN`. Bess waits in the square |
| 546 | `FLAG_BURGLAR_REPORTED` | `CUTSCENE_BURGLAR_ROUNDS` played or skipped | Requires `BURGLAR_OSBERT_CLEAR`. Gives the Burglar's Cloak, changes the notice, and completes §2.31 |
| 547 | `FLAG_BURGLAR_BELL` | Lowen has told of his bell | Requires `BURGLAR_HEARD`. Puts the bell and its waterweed in the journal |
| 548 | `FLAG_BURGLAR_TALLY` | Read `MillTally` after `BURGLAR_MILL_OPEN` | Requires `BURGLAR_MILL_OPEN`. The mill is done with: the marker and Bess go on to the lake |
| 549 | `FLAG_BURGLAR_LAKE_TALLY` | Read `LakeTally` after `BURGLAR_LAKE_OPEN` | Requires `BURGLAR_LAKE_OPEN`. The lake is done with. With `BURGLAR_TALLY`, the marker goes on to Iven (`burglar_stores_found`, which `BURGLAR_PLAN` also satisfies) |

`FLAG_ITEM_FIRST = 14`, `FLAG_ENEMY_FIRST = 78`, `FLAG_ENEMY_EXTRA_FIRST = 146`,
`FLAG_ENEMY_LATE_FIRST = 172`, `FLAG_WILD_FIRST = 428`, `FLAG_ITEM_LATE_FIRST = 497`, and
`FLAG_COUNT = 550`. The flag set occupies 69 bytes.
Bits 428 to 493 are the defeat bits of the 66 wilderness spawns (65 to 130, §6.3). They widen the set to a sixty-second byte (359 saved bytes), and the version stays 50: a save of the old size is rejected. Bits 494 and 495, after the run, are the clues of §2.22. They use the last two bits of that byte, so the size and the version stay, and an earlier save loads with neither clue found. The room at Stonehaven's inn takes bit 496, and the ownership bits of the three pieces after the first 64 follow at 497–499. They add a sixty-third byte (360 saved bytes); the version stays 50, and a save of the old size is rejected. `NPC_GRETA` moves every enemy identity up by one and adds no saved byte. Bits 500 and 501, the
note and the gate of the sunken hall, use spare bits of the sixty-third byte: the size and the
version stay, and an earlier save loads with both clear. The twelve flags of §2.29, 502 to 513, fill
that byte and add two more, and `NPC_AGNES` and `NPC_PETTIFER` move every enemy identity up by two.
The thirteen flags of §2.30, 514 to 526, add one more byte, and `NPC_BERTRAM` and `NPC_LINNET` move
every enemy identity up by two again. The twenty flags of §2.31, 527 to 546, add three bytes, and
`NPC_BESS` and `NPC_OSBERT` move every enemy identity up by two once more. The version stays 50: a save
of the old size is rejected. Bits 547 and 548, the two clues to the lake, use spare bits of the last
byte.
Earlier saves at this size resume active investigations at the bench or stove. A `CLEAR` or
`REPORTED` save keeps its progress even when the corresponding clue bit is absent. Earlier
builds reject saves with either bit set.
`FlagSet::read_bits` and `write_bits` (runs of up to 16 flags, such as the companion records) work on
whole bytes: a call costs the same at any width, where a call of `get_flag` for each bit cost about
1,400 guest cycles a bit and put the load of a save past the transition budget. Bits past the end of
the set stay clear and read as zero, and `tests/test_flags.cpp` holds both to a bit-by-bit reference.
Bit 327 was required to be zero in earlier version 50 saves. Those load with no account pending.
An earlier build will reject a save while this bit is set.
The mine's skeleton, goblins, and rats are spawns 30, 31, and 32 (bits 160, 161, and 172).
Defeat bits 79–80 are the clearing's group, 81–82 the watchtower's, and 87 the Stone Guardian's (§6.3).

### 1.5 Saved fields and transient state

- **Saved `Game`:** save version, player actor and position, RNG seed, gold (`uint16_t`, maximum
  65,535), world tick counter, world flags, practice timer, current area, level field,
  party (identities, classes, current HP/AP, member level, XP, perk ranks and equipment
  references), supplies, area dimensions, previous player tile, interaction readiness, NPC pool,
  audio settings, `selected_quest`, `transient_bits` and `explored`. The previous player tile
  is rebuilt on load from the player's position.
- **Outdoor discovery:** `explored` stores one bit per outdoor explore chunk in row-major
  order from the northwest corner. `RPG_EXPLORE_CHUNK_WIDTH` and `RPG_EXPLORE_CHUNK_HEIGHT`
  both default to 16 tiles, so the 128×128 outdoor map uses 64 bits. The chunk dimensions
  must evenly divide the map. A new game clears the grid. Outdoor placement and movement
  check four points around the center of the player's feet, offset by half a chunk's width
  and half its height in each diagonal direction. All four points are checked together.
  Each point inside the map reveals its chunk. Interior visits and panning the Map leave
  the grid alone. A save keeps all discoveries.
- **Transient bits:** `transient_bits` is a `FlagSet` of 64 bits (`RPG_TRANSIENT_BITS`) for the
  state of one visit to an area, with bit, run and byte access. Every teleport and new game
  clears it; a teleport does so only after the outgoing world has faded to black. A save keeps it,
  so a load resumes a visit to a friendly interior; a puzzle dungeon allows no saving (§1.6). Battles, menus, dialog and cutscenes leave it alone. The logic of
  the current area assigns the bits. The inn uses bit 0 for Fenn, and outdoors uses bit 0 for
  Hale (§3) and bits 1–2 for the Moon Hunt (§2.21).
  Other uses include the lights-out cave bits 0–8
  (§7.3), the laser vault bits 0–3 (§7.4), the shrine bits 0–4 and the abandoned house bit 8
  (§7.5), the runic cave bits 0–41 (§7.11), the barn and cellar their visit bytes (§7.12), the
  southern mine's board bits 0–15 (§7.13), the sunken hall bits 0–52 and 55–63 (§7.14), and the
  marching boards bytes 0–7 (§7.22).
  A fact that must outlast the visit takes a world flag.
  Version 50 retains 527 world flags in 66 bytes and a 363-byte guest save. Visit bit 16
  records the scrape inside Eliza's house or the trail observation outdoors. Outdoor bits 17–19 hold the moved stone, tracing, and diversion. Bits 20–23
  suppress automatic hints in east, oak, quarry, and ruin order. The chamber owns bytes 0–2
  (§2.16), independently of the mine cart. Existing copies, escorts in progress, and giant
  victories need no migration. A pending scene resolves before the player can save.
- **Rebuilt/transient:** tile cache, overlay, camera and workspaces, dialog and
  menu navigation, pending quest evaluations and notices, battle state, cutscene scenes,
  pending contacts and whether the latest update ended in an obstacle's defeat (§7.7).
  Loading validates IDs, party data, flags, positions, quest invariants and the NPC pool, then
  rebuilds the view.
- **NPC pool:** a load keeps every actor as saved: identity, position, behavior, movement
  progress and pursuit. Boulders therefore stay where they were pushed, a sliding one finishes
  its slide, and a chase resumes. A load casts and activates nothing by itself; ordinary
  casting and unloading continue from the saved pool. Whether an actor has a fixed site or a
  static or immovable body comes from the current content. A save is rejected when its pool
  holds an unknown, repeated or party identity, a gap between actors, pursuit without an enemy,
  or an impossible facing, behavior or position.
- **Quest tracking:** the player may track one active quest. The Quest Start panel names the
  quest and its objective. A (Track) selects it, and B (Close) keeps the current selection.
  The Journal can also change the selection. Completion clears tracking for the quest that ends.
  The player's own map marker (§1.6) takes the tracked quest's place: placing it stops tracking and
  leaves the quest active, and tracking any quest, from either panel, removes it. The map never
  carries both.
- **Exploration guidance:** the map's marker (the tracked quest's objective or the player's own),
  or the local exit toward it (a house's exit, a cave's ladder or a dungeon's exit), has a bobbing
  down arrow above its tile while visible; off screen the arrow slides along the screen edge and
  points in one of eight directions.
- **Save compatibility.** AVM matches records by the saved byte count. The game accepts the
  current development format, 50. Earlier saves are rejected. Venlor adds two flag bytes (333 saved bytes). The Chains Below adds a third: three flags, the defeat slot of spawn 55 and `NPC_MARIT`, which moves every enemy identity up by one (334 saved bytes). The version stays 50, because the format is still in development: the changed byte count rejects a save from before. The cooper, the apothecary and the scholar of Stonehaven (`NPC_NIM`, `NPC_ALYS`, `NPC_ORRIN`) move every enemy identity up by three more and add no saved byte: they are fixed characters with no record, flag or defeat slot, so the record stays 334 bytes and the version stays 50. The Hungry Mirror and the Moon Hunt add six flags, which widen the flag set to a fortieth byte, the defeat slot of spawn 56 and two more fixed characters (`NPC_MIRRA`, `NPC_DUNN`), which move every enemy identity up by two (335 saved bytes). The version stays 50 again. Isolde's record and the experience that every record now keeps widen each of the seven companion records from 12 to 16 bits: the flag set grows from 313 to 353 bits, a fortieth to a forty-fifth byte (340 saved bytes), and every flag after Garrick's record moves up by four for each record before it. The version stays 50 a third time. The Serpent of the Ford and The Briar Queen add six flags and Tessa's 16-bit record, which widen the flag set from 353 to 375 bits, a forty-fifth to a forty-seventh byte (342 saved bytes), the defeat slots of spawns 57 and 58, and two more fixed characters (`NPC_PIERS`, `NPC_TESSA`), which move every enemy identity up by two. Isolde's record keeps its place, because the new flags follow it. The version stays 50 a fourth time. The Bell of the Dead adds four flags and Cuthbert's 16-bit record, which widen the flag set from 375 to 395 bits, a forty-seventh to a fiftieth byte (345 saved bytes), the defeat slots of spawns 59 and 60, and two more fixed characters (`NPC_JEROME`, `NPC_WILFRID`), which move every enemy identity up by two. Tessa's record keeps its place, because the new flags follow it. The version stays 50 a fifth time. The two drinks add two flags, which fit the fiftieth byte (397 of 400 bits), and two bytes to `Supplies`, which grows from four quantities to six (347 saved bytes). Cuthbert's record keeps its place, because the flags follow it. The version stays 50 a sixth time. The Black Knight, The Stolen Hour and The Ghost Ship add nine flags and Maud's 16-bit record, which widen the flag set from 397 to 422 bits, a fiftieth to a fifty-third byte (350 saved bytes), the defeat slots of spawns 61, 62 and 63 (which are three of the nine flags: each quest's `CLEAR`), and one more fixed character (`NPC_MAUD`), which moves every enemy identity up by one. Cuthbert's record and the drink samples keep their places, because the new flags follow them. The version stays 50 a seventh time. The two wolves at the trader's wagon (`NPC_MOON_WOLF_NORTH`, `NPC_MOON_WOLF_SOUTH`) move every enemy identity up by two and add no saved byte.
  In format 49 the defense used two reserved
  defeat slots and three spare bits. In format 48, the five mine flags grew the
  record to 331 bytes. The three mine encounters used reserved defeat slots. In format 47,
  Tamsin and Sella moved enemy IDs
  up by two. Bridge construction, the mine stair, and Tamsin's record added three bytes (330 saved bytes).
  In format 46, Iven moved enemy identities up by
  one. Format 46 adds the Archive vault and undercroft, seven quest flags, and eight more defeat
  slots. The earlier defeat slots retain their indices. Format 45 adds the cellar map,
  two enemy spawns, six quest flags, and Matthias's 12-bit record. Format 44 adds the six townspeople of Stonehaven (`NPC_JOSS`–`NPC_CORIN`),
  which move every enemy identity up by six, `QUEST_READER_OF_MARKS` and four world flags, which
  widen the flag set to 28 bytes. Format 43 adds `NPC_ULF`, `NPC_VOSS` and `NPC_EDDA`, which move
  every enemy identity up by three, `QUEST_COLD_IRON` and `QUEST_RUBBINGS`, twelve world flags and
  Voss's 12-bit record, which widen the flag set to 27 bytes, and two appended enemy spawns (the duel
  with Voss and the meadow mark's creatures). Format 42 adds `AREA_ABBEY_INTERIORS` and the nine brothers
  indoors (`NPC_SIMEON`–`NPC_CUTHBERT`), which move every enemy identity up by nine. Format 41 adds
  the eight brothers of the abbey
  (`NPC_OSWIN`–`NPC_BENET`), which move every enemy identity up by eight, and rebuilds the southwest
  of the outdoor map. Format 40 adds `NPC_NESSA` and `NPC_JORY`, which move every
  enemy identity up by two, `QUEST_LOST_EXPLORER`, seven world flags and Jory's 12-bit record,
  which widen the flag set to 24 bytes. It adds `AREA_SUNKEN_HALL`, widens the village interiors,
  adds Jory's house to the outdoor map and appends two enemy spawns. Format 39 groups all equipment ownership bits into one range
  and shifts the flags that follow it. Format 38 adds 30 midgame ownership flags and grows the
  world flag set by four bytes. Garrick and Brenna each use 12 bits for their dismissal records.
  Format 35 adds `NPC_BRENNA`, `NPC_TOBIN` and `NPC_HALE`, which move every
  enemy identity up by three, `QUEST_CLEAR_THE_MINE`, six world flags and eight late defeat bits,
  which widen the flag set to eighteen bytes. It adds `AREA_SOUTHERN_MINE`, widens the village
  interiors, rebuilds the mine's entrance in the outdoor map and appends three enemy spawns.
  Format 34 appends the discovery grid to the live save record.
  Changing the explore chunk dimensions or the outdoor map can change the saved bit layout
  and requires a save compatibility review. The runic cave, barn and cellar in format 33
  used the remaining four bits in the existing sixteen-byte flag set.
  Version 32 adds sixteen defeat bits after Garrick's record, preserving
  earlier bit indices and NPC identities. It also moves the ruin and changes Garrick's outdoor
  routes. Earlier saves are rejected. Version 31 adds
  `NPC_GARRICK`, which moves every enemy identity up by
  one, ten world flags and Garrick's 24-bit record, which widen the flag set to fourteen bytes;
  it doubles the outdoor map's height, adds `AREA_WATCHTOWER`, widens the village interiors and
  appends eight enemy spawns. The quarry and southern lowlands extend the outdoor map to 96 rows
  and keep version 31: the layout of the save is unchanged, every earlier coordinate and actor stays
  valid, loading takes the area's size from the map, and a player standing where a cell along the old
  south edge became more solid is moved clear. Version 30 adds the crystal cave's two world flags, which widen the
  flag set to ten bytes, and a load now resumes the saved tick counter. Version 29 added the NPC identities 10–20, which moves every enemy
  identity up by eleven, and three world flags; it splits the dungeons' shared area into
  `AREA_LASER_VAULT` (5) and `AREA_INSCRIPTION_SHRINE` (6), widens the village interiors and moves
  the shop counter and the inn. Version 28 added `NPC_LIGHTS_OUT_CAVE_BOULDER`, three world flags,
  `transient_bits` and `AREA_VILLAGE_CAVES`, and moved Eliza's home. Version 27 added
  `NPC_HOODED_FIGURE`, version 26 began to resume the saved NPC pool, and version 25 replaced the
  earlier world, NPC, quest and flag layouts. Earlier saves are rejected. Because saved actors keep
  their positions, bump the version when a map or NPC change would leave them wrong. The high bit
  of the saved SFX level marks audio as disabled. Saved Music and SFX levels above 15 are capped at
  15 on startup. The player's map marker adds two bytes (`Game::custom_marker`, 362 saved bytes), and
  the version stays 50: the changed byte count rejects a save from before.

### 1.6 Pause menu unlocks

| Item | Available |
|---|---|
| Resume, Audio, New Game | Whenever the pause menu is open |
| Pass | During battle |
| Save | Outside battle, in `AREA_OUTDOOR`, `AREA_VILLAGE_INTERIORS`, `AREA_ABBEY_INTERIORS`, `AREA_STONEHAVEN_INTERIORS`, `AREA_STONEHAVEN_FORTRESS`, `AREA_WATCHTOWER`, `AREA_RITUAL`, and `AREA_BARN` while the crate is stationary |
| Map | Outdoors, outside battle |
| Jukebox | Outside battle |
| Load | When a valid save exists, including during battle |
| Journal | Outside battle, after `FLAG_MENU_JOURNAL` |
| Party | Outside battle, after `FLAG_MENU_PARTY` |
| Supplies | Outside battle, after `FLAG_MENU_SUPPLIES` |

**Jukebox.** Lists every song by title and plays or stops the selected one while the world is
frozen. While sound is off, A turns it on with the selected song, which changes the audio option
as the Audio panel does. The selected song loops while the panel is open. Closing the panel
restores the music of the player's surroundings, which carries on with the playing song if it is
one of its own. It changes no other state.

**Music.** Every 8x4-tile chunk of every map belongs to a music zone, and the songs of the
player's zone are heard.

| Zone | Where | Songs |
|---|---|---|
| Wilds | Everywhere not listed below | Morning in the Meadow and Glade and Hearth |
| Village | The village's ground on the outdoor map, its houses, and the barn | Peaceful Village |
| Abbey | The abbey's grounds on the outdoor map and its rooms | Vespers |
| Stonehaven | The town within its walls on the outdoor map, its rooms, the Keep, and the Archive vault | Banners of Stonehaven |
| Cave | Caves, dungeons, and cellars | Stone and Shadow |
| Dread | Venlor's keep and the ritual chamber | Where the Light Ends |

A zone's only song loops. Where there are several, one plays through once, then another, chosen
at random, follows it. A playing song that belongs to the player's new zone carries on; otherwise
the music fades to one of the new zone's songs, other than the last one a zone chose. Walking
changes the zone only during exploration. Each battle chooses one of the two battle songs at random
and loops it to the end. The choices use the time, not the gameplay RNG, and nothing about them is
saved.

**Save.** After writing the save, the menu shows **Game saved**. A fresh press of A or B
closes the panel and returns directly to exploration.

**New Game.** The last row, immediately after Load when a save exists. A opens a confirmation panel.
A fresh press after 12 frames (240 ms) confirms,
and B cancels immediately. Confirmation discards current progress and starts with the opening
cutscene. The existing save stays available through Load. In battle, either Load or New Game
leaves the encounter without applying a battle result.

**Outdoor Map.** The overview uses two pixels per tile. A cloud of sparse stipple covers
uncharted terrain. Where it meets explored chunks its edge puffs out in round bumps, outlined
in white with black ground between it and the map; it lies wholly inside the uncharted chunk, so
explored chunks show whole. The player's position and the map's marker are drawn above the
map and fog, the marker over the cursor too. On opening, the map centers on the player on both axes as far as the map
borders allow, and the cursor starts at the player. B closes the map.

**The player's marker.** A opens a popup on the half of the display that the cursor leaves clear.
Without a marker of the player's own it offers **Place marker** and **Cancel**; with one, **Move
marker**, **Delete marker**, and **Cancel**. UP and DOWN choose, A confirms, and B is the same as
Cancel. The cursor rests while the popup is open. Placing or moving puts the marker on the cursor's
tile, explored or not, drawn as a quest's marker is. It takes the tracked quest's place (§1.5) and
is saved. Deleting it leaves no quest tracked. Reaching it does not remove it.

**Where the game can be saved.** Outdoors, in friendly interiors, and in the ritual chamber between battles (`area_allows_saving`,
`src/save_areas.h`). Every other area, and so every puzzle dungeon (the village caves, the laser
vault, the inscription shrine, the crystal cave, the runic cave, the barn cellar, the southern mine and the sunken hall), has no Save row in its menu: an attempt at one
starts from a save made outside it. Load stays available there when a save exists. A new area
allows no saving until `area_allows_saving` lists it.

## 2. Implemented quests and story

The story runs after each simulated frame's NPC dialog: `src/logic/story.cpp` calls each quest's
update in order, Go Home first, and conversations reach the quests through `story_talk`. Each
quest's logic is in `src/quests/<quest>.cpp`, and its words are in `assets/dialog/<quest>.md`.
Each step derives from saved facts.

### 2.1 Opening

A new game opens with `CUTSCENE_OPENING` (see [Cutscenes](#24-cutscenes)), which is due while
`!FLAG_INTRO_SHOWN`. It plays in `AREA_RITUAL` to the song `MUSIC_CREEPY`, in this order:

| Step | Scene |
|---|---|
| 1 | The camera fades in at `RitualPanStart` and pans to `RitualReveal`; the first line of `NPC_HOODED_FIGURE`, who stands at `RitualCircle` |
| 2 | The camera pans by `RitualAltar` to `RitualCircle`; the second line |
| 3 | Orbiting comets, cascading sparks, bursts and one white flash around the figure; the third line |
| 4 | Four skeletons (actor row 23) arrive in bursts of light and walk out of the circle. Malrec asks for a dragon. A rat (row 16) appears east of him, waits through his reaction, then runs east |
| 5 | Without end: creatures of actor rows 16–30 arrive on random routes in random magical ways and walk out of view, every kind once before any repeats in the shuffle, counting the scripted skeletons and rat, at most four at a time, while the magic goes on |
| 6 | 400 frames into step 5 the blinking A button appears. A press of A fades the scene to black |
| 7 | Outdoors at the gate, A rolls south one tile to `BoulderA` beside B, C, and D. These are staged props. Skipping at any point still leaves the gate puzzle intact |

Either button finishes typing the current page and advances it when the dialog prompt is ready.
A presses before the cutscene's A button appears do nothing. The
exploration scene then fades in. On its first simulated frame Alden, facing south at
`PlayerStart`, speaks once (`FLAG_INTRO_SHOWN`).

### 2.2 `QUEST_GO_HOME` — Go Home

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Outdoors and outside `NapAreaRegion` | One line, then `quest_start`; the Quest Start panel |
| Journal hint | The frame after the start | Set `FLAG_MENU_JOURNAL` and explain the pause menu |
| Gate noticed | In `BoulderSightRegion` (the gate mouth, where a boulder shows beside the dialog), gate not yet left | Set `FLAG_BOULDERS_NOTICED`; two lines, one explaining A |
| Clearing left | In `PathEastRegion` | Set `FLAG_LEFT_CLEARING` |
| Completion | In `AldenRoomsRegion` | Set `FLAG_HOME_REACHED`; reward |

- **Objectives:** "Leave the clearing", then "Push the boulders aside" once noticed, then
  "Go to your home" once left.
- **Markers:** `ClearingExit` until the clearing is left, then `AldenDoor`.
- **Reward:** 3 XP per party member, once.

### 2.3 `QUEST_GIANT_RAT` — Eliza's Giant Rat

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | In `AldenRoomsRegion` with Eliza present, or talking to her, after `HOME_REACHED` | Eliza's greeting, then `quest_start`, which set `FLAG_ELIZA_GREETED`. There is no choice: the quest is part of the main story |
| Plea | Talk to Eliza before `RAT_ACCEPTED` | Four lines; set `FLAG_RAT_ACCEPTED` |
| Waiting | Talk to Eliza while accepted and the rat lives | One line |
| Sighting | In `ElizaBedroomRegion` within three tiles (48 pixels, both axes summed) of the rat | Request `CUTSCENE_RAT_RAMPAGE`. Its completion sets `FLAG_RAT_SIGHTED` before class selection |
| Class choice | `RAT_SIGHTED && !CLASSES_CHOSEN && !RAT_DEFEATED` | Fade to the class panel; confirming sets Alden's movement and attack classes and `CLASSES_CHOSEN` |
| Party hint | After the choice | Set `FLAG_MENU_PARTY`; the rat starts its pursuit |
| Battle | Contact with the rat | §6.3 |
| Report | Talk to Eliza after `RAT_DEFEATED` | `giant_rat::report`; set `FLAG_RAT_REPORTED`; reward, whose panels show at once; `giant_rat::advice` sends Alden to Bram; Eliza belongs at `ElizaGarden` |
| Potion | `RAT_REPORTED && !MENU_SUPPLIES` | Add **1** Potion; set `FLAG_MENU_SUPPLIES`; Supplies hint (`giant_rat::supplies_hint`) |
| After completion | Talk to Eliza | Two lines (`giant_rat::grateful`); no state changes |

- **Objectives:** "Talk to Eliza", then "Go to Eliza's home" after the plea, then "Go back to
  Eliza" after the rat falls.
- **Markers:** outdoors `AldenDoor` while Eliza is the next step and `ElizaDoor` while the rat is;
  indoors Eliza (from `ElizaAtAlden`) or the rat (from `RatNest`), following the actor while it is
  present.
- **Reward:** 5 XP per party member and 10 G, once, and Eliza's Potion.
- **Potion:** it comes in the frame of the report, so the Supplies hint follows her words and
  precedes the Quest Complete panel. A save that has the report without `MENU_SUPPLIES` gets the
  potion and the hint in its first simulated frame.
- **Invariants:** each flag of the chain requires the one before it,
  `RAT_REPORTED => RAT_DEFEATED => RAT_ACCEPTED => ELIZA_GREETED`, and
  `MENU_SUPPLIES => RAT_REPORTED`.

- **Debug starts:** `DEBUG_START_RAT_GREETING`, `_PLEA`, `_BEDROOM`, `_CLASSES` and `_REPORT`
  (`docs/content_authoring.md#debug-starts`). Each is level 1 with the first classes and holds only
  the facts before its step; `_BEDROOM` starts west of the doorway, and the rat is cast as the
  traveler comes within view.

While accepted and undefeated, A at `ElizaTable` inspects the broken plate.
Crossing `RatHall` before the sighting plays two scrapes once per visit. In the rampage scene
the rat tears through the dresser and the plant, and charges the doorway before it returns to
`RatNest`. The wreckage it makes (a spilled drawer, a smashed pot and soil) is laid by the
`rat_wreck` handler on `RatWreck` from `FLAG_RAT_SIGHTED` until `FLAG_RAT_REPORTED`, so the room
looks the same after the scene as in it. The live rat stays at `RatNest` until the Party hint.

**Class choice.** The panel lists all five movement classes, then all ten attack classes, each
with a description page, then a confirmation. B steps back one page and refuses on the first.
The choice is permanent. Level, HP, AP and perks are unchanged.

### 2.4 Cutscenes

`story_cutscene_due()` names the cutscene that must play, from saved facts. It is asked while the
screen is black after the title or a load, after each exploration frame, and after each conversation
or other press of A; one that comes due during play waits for the next frame, shows any waiting quest panels, fades the world
out, plays, and fades the world back in. The wait keeps the frame that found the scene and the fade out apart: together they come close to the frame budget. A cutscene's own scene never changes the saved game: the
player's area, position and tick counter are as before, and it draws its own random numbers. A
cutscene records nothing by itself, so each one's due predicate must become false by a story fact.

The opening is due from `FLAG_INTRO_SHOWN` alone, and Malrec's practice comes from a countdown that
the exploration loop keeps (§6.4). Every other scene is asked for: the handler or
conversation that wants one sets `FLAG_CUTSCENE_PENDING`, because none of them may start a scene
itself. The area, the sight of the mine mark, and Garrick's presence at the ruin distinguish the scenes. When the scene has played,
or has been skipped, `cutscene_play` calls `story_cutscene_played`, which clears the flag and sets
the scene's own fact once the world and its quests are whole again. A skipped scene therefore leaves
the story where it would have taken it. The flag is never saved while it stands: the scene follows
the frame or conversation that set it, before another press can open the menu.

**Screens follow one another from black.** The world fades out once, when a scene or a battle takes
the screen, and fades in once, when none is left. A scene always ends on black, so a battle that it
starts begins from that black, and a scene that follows a battle begins from the black that the
battle leaves: the world does not fade in between and fade out again. `fade_world_out` does nothing
for a world that is already hidden. `reveal_exploration` (after a scene), `finish_victory` (after a
battle) and the arrival after a teleport leave the world hidden while a scene is asked for
(`FLAG_CUTSCENE_PENDING`) or a battle is waiting, and `play_due_scenes` in `src/screens.cpp` runs
the scenes and battles that are due one after another. The exploration loop reveals a world that
nothing took, and quest panels and level-up notices reveal it before they show. A victory hook that
asks for a scene must ask in `victory`, which runs before the reveal; `after_victory` runs once the
world is back, and is for what the traveler says over it. The Chains Below's reunion asks in
`victory`. A scene that a handler asks for on the frame after an arrival, such as the seal introduction, still
follows a revealed world.

During cutscene animation, B reveals the B button and **Skip** in the bottom-left corner for three
seconds. Release B and press it again during that window to cut to black and resume with the normal
exploration transition. After three seconds, B shows the prompt again. Dialog handles A and B
itself, and the prompt stays hidden during dialog while its timer runs.

**A flashback opens with a caption.** Before a scene shows something from the past, `cutscene_caption`
(`src/cutscene.h`) says when it was: white words in the middle of a black screen, wrapped into even
lines, each centered. Once they have faded in, the A button blinks in the bottom right corner, and the scene
waits for a fresh press of A. B offers Skip as in any other part of the scene, and skips all of it. The
words are the `caption_` texts of the dialog scripts:

| Flashback | Caption | Where it comes |
|---|---|---|
| `CUTSCENE_ROSE_ACT` | "Stonehaven Fair, thirty years ago..." | At the start |
| `CUTSCENE_BERTRAM_FALL` | "The last time Sir Bertram was here..." | After his own version, before the fight as it was |
| `CUTSCENE_BURGLAR_VISIT` | "The night before..." | At the start |
| `CUTSCENE_BURGLAR_FLOOD` | "The flood winter, nine years ago..." | At the start |

| Cutscene | Due while | Asked by | Script |
|---|---|---|---|
| `CUTSCENE_OPENING` | `!FLAG_INTRO_SHOWN` | The new game | `src/logic/cutscene_opening.cpp` |
| `CUTSCENE_MINE_MARK` | Pending in `MineMarkingSightRegion` | Trouble Close to Home (§2.5) | `src/logic/cutscene_mark.cpp` |
| `CUTSCENE_RUIN_SLIME` | Pending outdoors with Garrick present, `GARRICK_AT_RUINS` and no `RUINS_SEEN` | The Missing Watchman (§2.6) | `src/logic/cutscene_mark.cpp` |
| `CUTSCENE_RAT_RAMPAGE` | Pending in Eliza's bedroom with the rat accepted, alive, and unsighted | Within 48 pixels of the rat, Manhattan distance | `src/logic/cutscene_opening.cpp` |
| `CUTSCENE_RUBBING` | Pending on an eligible real outdoor footprint after higher-priority scenes | Confirm the meadow ring or stand on a prepared mark (§2.10, §7.17) | `src/logic/cutscene_rubbing.cpp` |
| `CUTSCENE_FORGING` | `FLAG_CUTSCENE_PENDING` in Stonehaven's rooms outside the Archive | Ulf, taking the ore to his forge (§2.9) | `src/logic/cutscene_forging.cpp` |
| `CUTSCENE_BRIDGE` | Pending outdoors at `WestLanding` with three sections before `BRIDGE_BUILT` | Tamsin checks the last plank (§2.15) | `src/logic/cutscene_bridge.cpp` |
| `CUTSCENE_SLIME_AGAIN` | `FLAG_CUTSCENE_PENDING` inside `ArchiveRoomsRegion` | Edda identifies the fifth seal (§2.13) | `src/logic/cutscene_slime.cpp` |
| `CUTSCENE_SEAL_ARRIVAL` | Pending without the key or the visit introduction | First simulated chamber update. Play or skip releases control | `src/logic/cutscene_hollow.cpp` |
| `CUTSCENE_KING_SLIME` | Pending after arrival without the key, dark mask 3, 5, or 6 | Darken the second distinct crystal. Playing or skipping starts encounter 45 | `src/logic/cutscene_hollow.cpp` |
| `CUTSCENE_BREAKOUT` | Same chamber with the key and pending flag | Victory over King Slime | `src/logic/cutscene_hollow.cpp` |
| `CUTSCENE_CROSSING` | Within one tile of `BramBesideBridge` after rescuing Rook | Accept Bram’s first prompt | `src/logic/cutscene_crossing.cpp` |
| `CUTSCENE_CROSSING_AFTER` | Pending within one tile of `BramBesideBridge` on each axis, giant defeated and plan absent | Giant victory. Completion admits Edda without moving Alden | `src/logic/cutscene_crossing.cpp` |
| `CUTSCENE_GIANT` | Same bank after the first victory | Accept Bram’s second prompt | `src/logic/cutscene_crossing.cpp` |
| `CUTSCENE_MADNESS` | `AREA_RITUAL` with the pending bit | Use the center of the circle before beating the dragon | `src/logic/cutscene_madness.cpp` |
| `CUTSCENE_COPIES_TAKEN` | `FLAG_CUTSCENE_PENDING` in the abbey's rooms | Brother Anselm, after the reward (§2.10) | `src/logic/cutscene_copies.cpp` |
| `CUTSCENE_CHAINS_DESCENT` | Pending outdoors within one tile of `QuarryHoist`, `FLAG_CHAINS_STARTED` set and `FLAG_CHAINS_CLEAR` clear | Say yes at the hoist (§2.19). Playing or skipping starts encounter 55 | `src/logic/cutscene_chains.cpp` |
| `CUTSCENE_FAMILIAR_ESCAPE` | Pending in the abbey within two tiles of `MalrecAbbey` (custody there), or in the undercroft (custody in the keep), after the pie and before `FAMILIAR_STARTED` | Malrec's visit (§2.28). Playing or skipping starts the quest | `src/logic/cutscene_familiar.cpp` |
| `CUTSCENE_FAMILIAR_NEST` | Pending in Eliza's bedroom, `FAMILIAR_STARTED` set and `FAMILIAR_CLEAR` clear | Stepping into the bedroom (§2.28). Playing or skipping starts encounter 64 | `src/logic/cutscene_familiar.cpp` |
| `CUTSCENE_FAMILIAR_AFTER` | Pending in Eliza's bedroom, `FAMILIAR_CLEAR` set and `FAMILIAR_REPORTED` clear | Victory over the rats (§2.28) | `src/logic/cutscene_familiar.cpp` |
| `CUTSCENE_CHAINS_REUNION` | The same place with `FLAG_CHAINS_CLEAR` set | Victory over the goblins below (§2.19) | `src/logic/cutscene_chains.cpp` |
| `CUTSCENE_PRACTICE` | The practice countdown ends outside `AREA_RITUAL`; no pending flag | A victory over a respawnable enemy, five minutes earlier (§6.4) | `src/logic/cutscene_practice.cpp` |
| `CUTSCENE_ROSE_HOUSE` | Pending in `WeaverRoomsRegion` | Breaking in the weaver's door (§2.29). Playing or skipping gives the silk rose | `src/logic/cutscene_vanishing.cpp` |
| `CUTSCENE_ROSE_FIELD` | Pending in `RoseFieldRegion`, `ROSE_HOUSE` set and `ROSE_FIELD_CLEAR` clear | Walking into the western field. Playing or skipping starts encounter 132 | `src/logic/cutscene_vanishing.cpp` |
| `CUTSCENE_ROSE_ACT` | Pending in `AREA_OLD_FOLD` | Reading `FoldPoster` before `ROSE_FOLD`. The scene is the fair green thirty years ago. Playing or skipping sets `ROSE_FOLD` | `src/logic/cutscene_vanishing.cpp` |
| `CUTSCENE_ROSE_AGNES` | Pending in `AREA_HALL_OF_CABINETS` | Entering `HallAgnesRoomRegion` after `ROSE_HALL_TWO`. Playing or skipping sets `ROSE_AGNES` | `src/logic/cutscene_vanishing.cpp` |
| `CUTSCENE_ROSE_FINALE` | Pending in `FairGreenRegion`, `ROSE_AGNES` set and `ROSE_FINALE_CLEAR` clear | Walking onto the green. Playing or skipping starts encounter 135 | `src/logic/cutscene_vanishing.cpp` |
| `CUTSCENE_ROSE_AFTER` | Pending in `FairGreenRegion`, `ROSE_FINALE_CLEAR` set and `ROSE_REPORTED` clear | Victory over Pettifer, or coming back to the green after it. Playing or skipping gives the reward | `src/logic/cutscene_vanishing.cpp` |
| `CUTSCENE_BERTRAM_TALE` | Pending in `StonehavenInnRoomsRegion`, `BERTRAM_STRAND_CLEAR` clear | Talking to Sir Bertram at the inn (§2.30). Playing or skipping starts the quest and sets `BERTRAM_HIRED` | `src/logic/cutscene_unbeatable.cpp` |
| `CUTSCENE_BERTRAM_FALL` | Pending in `AREA_TARN_CAVE`, `AREA_TOR_CAVE`, or `AREA_CRAG_CAVE` | Victory over the creatures of that cave. The area says which fall it shows, and the number of sites cleared says how much of the gray figure | `src/logic/cutscene_unbeatable.cpp` |
| `CUTSCENE_BERTRAM_LUNCH` | Pending in `StrandShoreRegion`, `BERTRAM_THREAD` set and `BERTRAM_LINNET` clear | Walking onto the shore. Playing or skipping sets `BERTRAM_LINNET` | `src/logic/cutscene_unbeatable.cpp` |
| `CUTSCENE_BERTRAM_VERSE` | Pending in `AREA_STRAND_CAVE`, `BERTRAM_STRAND_CLEAR` clear | Walking into `StrandDenRegion` after `BERTRAM_STRAND_OPEN`. Playing or skipping starts encounter 139 | `src/logic/cutscene_unbeatable.cpp` |
| `CUTSCENE_BERTRAM_STORY` | Pending in `AREA_STRAND_CAVE`, `BERTRAM_STRAND_CLEAR` set | Victory over the Beast | `src/logic/cutscene_unbeatable.cpp` |
| `CUTSCENE_BERTRAM_TRUTH` | Pending in `StonehavenInnRoomsRegion`, `BERTRAM_STRAND_CLEAR` set | Talking to either of them at the inn. Playing or skipping gives the reward | `src/logic/cutscene_unbeatable.cpp` |
| `CUTSCENE_BURGLAR_VISIT` | Pending in `VeteranRoomsRegion` | Voss has shown his boot; or he comes home in the party. Playing or skipping sets `BURGLAR_VISIT` | `src/logic/cutscene_burglar.cpp` |
| `CUTSCENE_BURGLAR_WATCH` | Pending in `StakeoutRegion`, `BURGLAR_OSBERT_CLEAR` clear | Walking up to the barrels after `BURGLAR_PLAN`. Playing or skipping sets `BURGLAR_WATCHED` | `src/logic/cutscene_burglar.cpp` |
| `CUTSCENE_BURGLAR_DINNER` | Pending in `HandcartRoadRegion`, `BURGLAR_ROAD_CLEAR` clear | Walking up to the handcart. Playing or skipping starts encounter 142. A defeat sets nothing, and the scene plays again | `src/logic/cutscene_burglar.cpp` |
| `CUTSCENE_BURGLAR_CART` | Pending in `HandcartRoadRegion`, `BURGLAR_ROAD_CLEAR` set | Victory in encounter 142 | `src/logic/cutscene_burglar.cpp` |
| `CUTSCENE_BURGLAR_FLOOD` | Pending in `AREA_QUARRY_STORE` | Reading the ledger there. Playing or skipping sets `BURGLAR_LEDGER` | `src/logic/cutscene_burglar.cpp` |
| `CUTSCENE_BURGLAR_PAID` | Pending in `AREA_GRANARY_VAULT`, `BURGLAR_OSBERT_CLEAR` clear | Walking into `VaultRoomRegion`. Playing or skipping starts encounter 144 | `src/logic/cutscene_burglar.cpp` |
| `CUTSCENE_BURGLAR_CAUGHT` | Pending in `AREA_GRANARY_VAULT`, `BURGLAR_OSBERT_CLEAR` set | Victory in encounter 144 | `src/logic/cutscene_burglar.cpp` |
| `CUTSCENE_BURGLAR_ROUNDS` | Pending within a tile of `OsbertSquare`, `BURGLAR_OSBERT_CLEAR` set | Talking to Bess in the square. Playing or skipping gives the reward | `src/logic/cutscene_burglar.cpp` |

What each scene records, in `story_cutscene_played`: the rubbing sets the flag of the mark that the
traveler stands on, which `rubbings_site_here` names; the forging sets `FLAG_COLD_IRON_FORGED`; the
copies' scene records nothing, because its quest ended in the conversation; Malrec's practice
brings the respawnable enemies back and leaves `FLAG_CUTSCENE_PENDING` as it was. A scene may lay a
two-by-two decal on the ground (`cutscene_decal`): the world draws overlay frames from its handlers,
which a scene does not run, so the rubbing scene lays the mark's four scorch frames itself.

To add one: give it a `CUTSCENE` value in `src/rpg.h`, a script function in `src/logic/` declared
in `cutscenes.h` and called by `cutscene_play`, and a row here. If it is asked for, name its area in
`story_cutscene_due()`, set `FLAG_CUTSCENE_PENDING` where it is asked for, and give its fact to
`story_cutscene_played`; otherwise give it a clause of its own in `story_cutscene_due()`. Its words go in a dialog script, whose beats the function calls. `src/cutscene.h` documents
what a script can do: set a scene on any area, pan the camera, place, walk and remove actors, play
magic effects, speak, wait, fade and offer the A button.
A scene that moves the traveler calls `cutscene_leave_player` first, so that play goes on from its
last picture. A `Tiles` handler keeps whatever it leaves lying there.
A scene holds 10 actors and 6 effects at once; keep its frames within the 50 Hz budget, which the
device tests check. Name every camera point and actor position as a map marker, or an offset
from one. A cutscene may not start from a handler, a dialog or `story_update`, because its
script would stack on their frames.

### 2.5 `QUEST_TROUBLE_CLOSE_TO_HOME` — Trouble Close to Home

During `TROUBLE_STARTED && !CLEARING_DEFEATED`, `MineTrailSightRegion` gives one observation
per outdoor visit. Face `MineTrail` to repeat it or `MineSpill` to inspect the cart. The rut and
prints stop at victory. The walkable cart disappears at the report. Either approach can start
the group battle without seeing the trail.

Logic: `src/quests/trouble_close_to_home.cpp`; words: `assets/dialog/trouble_close_to_home.md`.
Giver: Bram. Prerequisite: `FLAG_RAT_REPORTED`.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Talk to Bram after `RAT_REPORTED` | Alden tells of the rat and Bram asks them to look; `quest_start`; set `FLAG_TROUBLE_STARTED`. The clearing's creatures and mark appear |
| Reminder | Talk to Bram before `MINE_MARKING_SEEN` | One line |
| Battle | Contact with the giant bat or the giant rat by `MineBat`/`MineRat` | One battle against both (§6.3). Victory sets both defeat flags and removes both actors |
| Discovery | In `MineMarkingSightRegion` (where the mark shows beside the dialog) after the creatures fall | `CUTSCENE_MINE_MARK` flashes over the scorch, then two lines. Completion or skip sets `FLAG_MINE_MARKING_SEEN` |
| Report | Talk to Bram after `MINE_MARKING_SEEN` | The report; set `FLAG_TROUBLE_REPORTED`; reward, whose panels show as soon as Bram hands it over; The Missing Watchman starts (§2.6); after the conversation Bram walks to `BramBesideBridge` |

- **Objectives:** "Search the old mine", "Search the clearing" after the creatures fall, "Report
  to Bram" after the mark.
- **Markers:** the bat (from `MineBat`), then `MineMarking`, then Bram on the bridge.
- **Reward:** 15 XP per party member and 20 G, once, and the open bridge.
- **The mark:** four `SCORCH_*` tiles at `MineMarking` (a 2x2 block), shown from
  `FLAG_TROUBLE_STARTED` on. The southern clearing's other content is unchanged.
- **Invariants:** `TROUBLE_REPORTED => MINE_MARKING_SEEN => ` creatures defeated
  `=> TROUBLE_STARTED => RAT_REPORTED`; the group's two defeat bits are equal.

### 2.6 `QUEST_MISSING_WATCHMAN` — The Missing Watchman

Logic: `src/quests/missing_watchman.cpp`; words: `assets/dialog/missing_watchman.md`. Giver: Bram.
Prerequisite: completion of Trouble Close to Home, in the same conversation.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Bram's report conversation | `quest_start`; set `FLAG_WATCHMAN_STARTED` |
| Countryside | Walk south across the bridge | Rows 32–63 of `AREA_OUTDOOR`, with four avoidable roaming creatures (§6.3) |
| Find Garrick | Talk to Garrick in the watchtower | Set `FLAG_GARRICK_FOUND`. With the tower's creatures alive Garrick asks for help, and for the spear that the skeleton has; reminders follow. With them already beaten, Alden hands over the spear in the same conversation (Set out). The cot rests the party at any time (§7.9) |
| Clear the tower | Contact with the skeleton or the bat by `TowerSkeleton`/`TowerBat` | One battle against both; victory sets both defeat flags and removes both, and Alden takes the spear from the skeleton. May happen before Garrick is found |
| Set out | Talking to Garrick with `WATCHMAN_STARTED && GARRICK_FOUND && TOWER_DEFEATED && !GARRICK_LEADING` | Alden hands over the spear, set `FLAG_GARRICK_LEADING`, and Garrick walks out of the room (`GarrickLeavesTower`) |
| Escort | Garrick is cast at `GarrickOutsideTower` while leading | Walks route `GarrickToRuins`, waiting while out of the terrain window; leaving the area restarts the walk from the tower, a load resumes it. Talking: one line. Arrival sets `FLAG_GARRICK_AT_RUINS` |
| The ruin | In `RuinsSightRegion` with Garrick present after arrival, or talking to him then | `CUTSCENE_RUIN_SLIME` shows a slime appearing. Playing or skipping it starts battle 37 before the menu can open. Victory plays `ruins`, sets `FLAG_RUINS_SEEN`, and sends Garrick back (`GarrickToBridge`) |
| At the bridge | Talk to Garrick before the report | One line |
| Report | Talk to Bram after `RUINS_SEEN` | Set `FLAG_WATCHMAN_REPORTED`; reward, whose panels show as soon as Bram hands it over; two lines from Garrick (`report_leave`), the second about the key to his tower locker (§7.18), who then walks home (`GarrickWalksHome`); then Bram's request that starts The Reader of Marks (§2.11) |
| Recruit | Talk to Garrick at home | Two lines about the monuments, then yes or no. Yes: `party_recruit(NPC_GARRICK)`; no: ask again later. Repeats after a dismissal |
| After | Talk to Bram | One line |

**Walks.** Bram and Garrick walk where a scene changes their places (`story.cpp`, `finish_walks`).
A walker out of sight, whose destination is out of sight too, leaves the scene and is cast at the
destination as usual (`npc_depart`). A walk that ends at a door, out of the watchtower or into
Garrick's home, takes him through it with the door's sound. A fixed character never pushes past the
traveler, so a walk waits while the way is taken. A save keeps a walk in progress. Only the walk to
the ruin waits for the traveler out of sight.

The tower log at `WatchLog` is repeatable at any time. Meeting Garrick and clearing the
tower work in either order. The spear is Alden's from the victory until the handover, which the
saved facts above derive: it has no flag and occupies no inventory slot. Once both are done, the
objective is "Take Garrick his spear".

- **Objectives:** "Find Garrick"; "Drive off the creatures" once found; "Take Garrick his spear"
  once they are beaten; "Follow Garrick"; "Return to Bram".
- **Markers:** outdoors, `WatchtowerDoor`, the skeleton while found and not cleared, Garrick while
  they lead (from `GarrickOutsideTower`, then `GarrickRuins`), and Bram on the way back. The
  watchtower points at Garrick while talking to them is the next step.
- **Reward:** 15 XP per party member and 30 G, once; Garrick as an optional companion; the lead
  that someone in Stonehaven may know of the monuments. Bram gives the route southeast along the
  south road when starting The Reader of Marks (§2.11).
- **Save compatibility:** Spawn 37 uses reserved bit 177. Its defeat requires `RUINS_SEEN`.
  The reverse implication is unnecessary because the scene can precede combat.
- **Invariants:** `WATCHMAN_REPORTED => RUINS_SEEN => GARRICK_AT_RUINS => GARRICK_LEADING =>
  (GARRICK_FOUND` and tower defeated`) => WATCHMAN_STARTED => TROUBLE_REPORTED`; the tower's two
  defeat bits are equal.

### 2.7 `QUEST_CLEAR_THE_MINE` — Clear the Mine

Logic: `src/quests/clear_the_mine.cpp`; words: `assets/dialog/clear_the_mine.md`. Giver: Brenna,
the foreman. No flag prerequisite: the miners' dwelling and the mine's entrance lie in the lowlands,
past the Stone Guardian (§7.10).

| State or transition | Requirements | Action / result |
|---|---|---|
| Offer | Talk to Brenna at `BrennaPost` before the quest starts and the mine is not clear | A yes or no question. No: a refusal, and she asks again later |
| Start | Yes to the offer | Brenna explains; `quest_start`; set `FLAG_MINE_QUEST_STARTED` |
| Mine | Walk through `MineEntrance` | `AREA_SOUTHERN_MINE` (§7.13): the skeleton, the goblins and the rats, none of which respawn |
| Reminder | Talk to Brenna after the start, while a creature remains | One line |
| Report | Talk to Brenna after the start, once `mine_cleared()` | The report; set `FLAG_MINE_QUEST_REPORTED`; reward, whose panels show as soon as Brenna hands it over; then she gives the Lantern Wick |
| Early report | Talk to Brenna before the start, with the mine already clear | A line about the work already done; the quest starts and completes in the same conversation |
| Recruit | Talk to Brenna after the report when there is room in the party | She offers to travel with Alden. A recruits her and B leaves the offer open for later |
| Party full | Talk to Brenna after the report with four party members | She stays at the miners' dwelling and offers to join when a place opens |

`mine_cleared()` holds when the defeat bits of spawns 30, 31 and 32 are set. The miners outside
(Tobin and Hale) have three lines each: before the start, while the quest is active and after it
(`tobin`, `tobin_started`, `tobin_clear`, `hale`, `hale_started`, `hale_clear`). The first sends the
traveler to the foreman.

- **Objectives:** "Clear the southern mine", then "Report to Brenna".
- **Markers:** outdoors, `MineEntrance`, then `MinerDwellingDoor` once the mine is clear. Indoors,
  in the mine, the first creature that remains; in the dwelling, Brenna at `BrennaPost`.
- **Reward:** 20 XP per party member and 40 G, once, and `ITEM_LANTERN_WICK` if it is not owned
  already (a notice, "You received a Lantern Wick!", follows the panels).
- **Invariants:** `MINE_QUEST_REPORTED => MINE_QUEST_STARTED`, and `MINE_QUEST_REPORTED =>
  mine_cleared()`; a load rejects a save that violates either.

### 2.8 `QUEST_LOST_EXPLORER` — The Lost Explorer

Logic: `src/quests/lost_explorer.cpp`; words: `assets/dialog/lost_explorer.md`. Givers: Nessa, or
Jory's note in the hall's antechamber. No flag prerequisite: Nessa can be asked at the barn from the
start of the game. The hall is south of the river, past the bridge that Bram holds until Trouble
Close to Home is complete. Anyone can climb down to the antechamber (§7.14). The gate there is
locked, and Nessa has Jory's spare key. `FLAG_EXPLORER_STARTED` means that the traveler has the key.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start at the barn | Talk to Nessa before `EXPLORER_STARTED` and before `EXPLORER_NOTE` | One line (`barn`) and the request, which ends with Nessa handing over the spare key; `quest_start`; set `FLAG_EXPLORER_STARTED`. There is no choice |
| Jory's note | Face `JoryNote` and press A | The note (`note`), every time. Before the quest has started: set `FLAG_EXPLORER_NOTE` and offer tracking (`quest_announce_start`) |
| Locked gate | Face `SunkenKeyGate` and press A before `EXPLORER_STARTED` | One line (`gate_locked`), which points to the note. No state changes |
| The key, after the note | Talk to Nessa with `EXPLORER_NOTE && !EXPLORER_STARTED` | The two face one another; `key_asked`; set `FLAG_EXPLORER_STARTED` |
| Unlock | Face `SunkenKeyGate` and press A with `EXPLORER_STARTED && !EXPLORER_GATE` | Set `FLAG_EXPLORER_GATE`; the grinding sound; `gate_unlocked`. The gate stays open |
| Waiting by the bridge | `WATCHMAN_REPORTED && !EXPLORER_STARTED` | Nessa belongs at `NessaByRoad`, beside the road at the village end of the bridge |
| The call | The traveler's foot is on `NessaCaller` (45, 26) and Nessa is standing in view. Suppressed from obtaining the Venlor key until Edda explains the plan | The two face one another; Nessa calls (`call`) and at once makes the request as above (`returned`, `request`), or, after the note, hands over the key (`key_asked`). Nobody walks up. Talking to Nessa first gives the same lines without the call |
| Reminder | Talk to Nessa after the start, before `EXPLORER_THANKED` | One line (`waiting`) |
| Behind the bars | Talk to Jory before `EXPLORER_FREED` | Two lines (`bars`). No state changes |
| Freed | The plates make the pattern (§7.14) | Once Jory is in view, he calls out (`freed`) and walks to the column between the cell door and the plates, one row above or below the door: on the traveler's side of it, or the other side if the traveler stands in that column. The traveler is free to move |
| Thanks | Jory has arrived and is in view, or the traveler talks to him after `EXPLORER_FREED` | The two face one another; `thanks`; set `FLAG_EXPLORER_THANKED`; Jory offers to join |
| Join | Yes, with room in the party | `party_recruit(NPC_JORY)`: Jory follows from where he stands |
| Decline or full | No, or four party members | One line (`decline` or `full`). He belongs at `JoryHomeSite` from the thanks on. In the hall he stays where he stands, clear of the door, and leaves the scene once he is out of sight and out of the terrain window |
| Still in the hall | Talk to Jory in the hall after the offer | One line (`leaving`) |
| At home | Talk to Jory outside the hall after the thanks | One line (`home`), then the same offer. It repeats after a dismissal |
| Report | Talk to Nessa after `EXPLORER_THANKED` | `report`; set `FLAG_EXPLORER_REPORTED`; reward, whose panels show as soon as Nessa hands it over; `farewell` |
| After | Talk to Nessa | `farewell`; no state changes |

After the request by the bridge, Nessa walks back to `NessaPost` and takes up pacing again. Whether
Jory is in the party does not change the report. The call and the scene of Jory's release run from
map handlers (`story_nessa_calls`, `story_jory_freed`), so nothing is checked for them elsewhere.

- **Objectives:** "Ask Nessa for the key" while only the note has been read, then "Find Jory", then
  "Speak with Jory" once freed, then "Tell Nessa" once thanked.
- **Markers:** before the key and after the thanks, Nessa (from `NessaByRoad` while she waits
  there, and otherwise `NessaPost`); in the hall the arrow then leads to the exit. Otherwise, outside
  the hall, `SunkenHallEntrance`. In the hall, the first of: `SunkenKeyGate` until it is unlocked,
  `SunkenSealsRegion` until the blocks are solved,
  the west spider until the spiders fall, `SunkenLightSource` until the light is solved,
  `SunkenInscription` until Jory is freed, then Jory.
- **Reward:** 20 XP per party member and 30 G, once; Jory as an optional companion. The chest in the
  cell is separate (§7.14).
- **Invariants:** `EXPLORER_REPORTED => EXPLORER_THANKED => EXPLORER_FREED => SUNKEN_LIGHT_SOLVED
  => SUNKEN_BLOCKS_SOLVED => EXPLORER_STARTED`, `EXPLORER_GATE => EXPLORER_STARTED`, and
  `SUNKEN_CHEST_LOOTED => EXPLORER_FREED`. A load rejects a save that violates any of them.
  `EXPLORER_GATE` is not required by the later facts, so a save from before the gate, inside those
  invariants, still loads: its traveler has the key and unlocks the gate on the next visit.

### 2.9 `QUEST_COLD_IRON` — Cold Iron

Logic: `src/quests/cold_iron.cpp`; words: `assets/dialog/cold_iron.md`. Giver: Ulf, the smith of
Stonehaven, at `UlfForge` behind the smithy's counter. No flag prerequisite: the smithy's door opens at
any time (§7.16). The ore is Tobin's, at `MinerTobinPost` by the old quarry, west of the road beyond
the landslide. Tobin is never a companion, so he is always at his post.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Talk to Ulf before `COLD_IRON_STARTED` | `offer` and a yes/no choice. Yes: `accept`; `quest_start`; set `FLAG_COLD_IRON_STARTED`. No: `decline`, and the offer repeats |
| Waiting | Talk to Ulf after the start, before `COLD_IRON_ORE` | One line (`waiting`) |
| The ore | Talk to Tobin after `COLD_IRON_STARTED`, before `COLD_IRON_ORE` | `from_tobin`; set `FLAG_COLD_IRON_ORE`; the text `ore_received`. Before the start, and after it, Tobin speaks as in §2.7 |
| The forge | Talk to Ulf after `COLD_IRON_ORE`, before `COLD_IRON_FORGED` | `forge`; set `FLAG_CUTSCENE_PENDING`. `CUTSCENE_FORGING` follows (below), and its end sets `FLAG_COLD_IRON_FORGED` |
| The fang | Talk to Ulf after `COLD_IRON_FORGED` | Set `FLAG_COLD_IRON_REPORTED`; `forged`; the reward, whose panels show as soon as Ulf hands it over; `ITEM_IRON_FANG` and its text; `thanks` |
| After | Talk to Ulf after `COLD_IRON_REPORTED` | `farewell`; then, while `ITEM_IRON_MAIL` is not owned, `iron_mail` and a yes/no choice. Yes: with 54 G (`IRON_MAIL_PRICE`), the gold is paid, `SFX_PRICE`, the mail is the traveler's and `iron_mail_sold` follows; with less, `iron_mail_short`. No: nothing more. Once bought, only `farewell` |

**The forging scene** is silent. In the smithy, Ulf steps from his place to the anvil beside the
hearth, hammers five blows with a burst of light and the clash of iron at each, sparks fly from the
second blow on, and a hiss of steam ends it. The traveler stands below the anvil and watches.

- **Objectives:** "Ask Tobin for ore", then "Take the ore to Ulf" once the ore is in hand, then
  "Take the fang from Ulf" once the forging scene has played.
- **Markers:** Tobin at `MinerTobinPost` until the ore is in hand. Then outdoors, the smithy's door
  (`SmithyDoor`), and inside Stonehaven's rooms, Ulf.
- **Reward:** 25 XP per party member and 40 G, once, and `ITEM_IRON_FANG` if it is not owned
  already (a notice, "You received an Iron Fang!", follows the panels). Ulf then sells
  `ITEM_IRON_MAIL`, mail hammered from the cold iron that was left, once, for 54 G.
- **Invariants:** `COLD_IRON_REPORTED => COLD_IRON_FORGED => COLD_IRON_ORE => COLD_IRON_STARTED`.
  A load rejects a save that violates any of them.

### 2.10 `QUEST_RUBBINGS` — Rubbings

Logic: `src/quests/rubbings.cpp`, `src/logic/area_marks.h`; words: `assets/dialog/rubbings.md`. Giver:
Edda, the archivist, at `EddaTable` beside the writing desk of the Stonehaven Archive, except at `EddaBridge` between the giant’s defeat and the end of §2.17. No flag
prerequisite: the Archive's door opens at any time (§7.16). The marks are scenery until the paper is
in hand (§7.17). The quest ends at the abbey, with Brother Anselm at `AnselmDesk` in the scriptorium.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Talk to Edda before `RUBBINGS_STARTED` | The first conversation opens with `greeting` and ends The Reader of Marks (§2.11). Then `offer` and a yes/no choice. Yes: `accept`; `quest_start`; set `FLAG_RUBBINGS_STARTED`. No: `decline`, and the offer repeats without the greeting |
| Waiting | Talk to Edda after the start, before all four are copied | One line (`waiting`) |
| A copy | After the start, solve an uncopied mark (§7.17) | `FLAG_CUTSCENE_PENDING`; `CUTSCENE_RUBBING` follows (below) and sets the site's flag. A copied mark does nothing |
| The reading | Talk to Edda with all four copied, before `RUBBINGS_SHOWN` | `reading`; set `FLAG_RUBBINGS_SHOWN`. She sends the traveler to Anselm |
| After the reading | Talk to Edda after `RUBBINGS_SHOWN` | `farewell`; no state changes |
| Anselm before | Talk to Anselm before `RUBBINGS_SHOWN` | His usual words (`dialog::abbey::anselm`) |
| Anselm reads | Talk to Anselm after `RUBBINGS_SHOWN`, before `RUBBINGS_REPORTED` | `anselm_reads`; set `FLAG_RUBBINGS_REPORTED`; `anselm_asks`; the reward and The Fallen Brother start notice; `anselm_thanks`; set `FLAG_CUTSCENE_PENDING`, and `CUTSCENE_COPIES_TAKEN` follows |
| After | Talk to Anselm after `RUBBINGS_REPORTED` and before `FALLEN_NOTEBOOK` | `anselm_after`; no state changes |

The marks may be copied in any order. Anselm's reward starts The Fallen Brother and offers tracking.
The objective to talk to Father Oswin survives watching or skipping the scene.

**The rubbing scene** uses the same camera and stroke sequence at all four marks. The view
centers on the mark, whose four scorch frames the scene lays itself, and the traveler stands on its
lower left cell. The traveler first remarks on the mark. The quarry uses `rub_quarry_first` for
the first or last sheet and `rub_quarry` for the middle two. Alden then makes six charcoal
strokes, facing east and west in turn.
Each stroke sounds a scrape, and the fourth copy ends with `rubbed_all`. Contact battles
with creatures guarding a mark take place before the scene.

**The copies scene** starts with `copies_taken` at Anselm's desk. Alden follows him out
of the scriptorium, across the court, and up to Oswin at the church. They speak about the
copies before Anselm names Malrec (`copies_arrive`, `copies_read`, `copies_charge`). Both monks
enter the church. The scene returns the traveler to the scriptorium without another reward.

- The Journal gives a local task near each unfinished mark (§7.17) and the four-mark objective
  elsewhere. After the fourth copy it directs Alden to Edda and then to Anselm.
- **Markers:** a nearby unfinished task (§7.17), otherwise the first unfinished task, in the order east, oak, quarry, ruins (nearest to
  Stonehaven first); then Edda; then, once she has read the copies, Anselm at his desk.
- **Reward:** 30 XP per party member and 60 G, once.
- **Invariants:** `RUBBINGS_REPORTED => RUBBINGS_SHOWN => ` all four copies, and each copy `=>
  RUBBINGS_STARTED`. A load rejects a save that violates any of them.
- **Debug starts:** `DEBUG_START_RUBBINGS_OFFER`, `_EAST`, `_OAK`, `_QUARRY`, `_RUINS` and `_ANSELM`
  (`docs/content_authoring.md#debug-starts`). The mark starts are a few steps from the mark, and
  each starts before its local task.

### 2.11 `QUEST_READER_OF_MARKS` — The Reader of Marks

Logic: `src/quests/reader_of_marks.cpp`; words: `assets/dialog/reader_of_marks.md`. Giver: Bram,
in the report conversation of The Missing Watchman (§2.6). It stands between that quest and
Rubbings (§2.10) in the main line, and sends the traveler to Stonehaven to learn who can read the
burned marks. Edda ends it. The quest has no marker for the journey: Bram and Garrick say only that
Stonehaven lies southeast along the south road. The stone guardian is the normal way there (§7.10),
and the way around it (§7.10) is a reward for exploring that the quest never mentions.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Bram's report conversation, after the reward and Garrick's line | `start` (Bram); `quest_start`; set `FLAG_READER_STARTED`. Does nothing if `READER_REPORTED` is already set |
| The notice | Press A facing `TownHallNotice` (the council table of the Town Hall, §7.16), with or without the quest | The text of `notice` shows. While asking, set `FLAG_READER_EDDA` |
| A neighbor | Talk to Pell while asking | Their beat, which names Odile; set `FLAG_READER_ODILE` |
| A neighbor | Talk to Joss, Hesper, Lowen, Dara, or Corin while asking | Their beat, which names Edda; set `FLAG_READER_EDDA` |
| Odile | Talk to Odile in the village inn while asking | `odile`: she names the Archive and its keeper; set `FLAG_READER_EDDA` |
| Edda | The first talk with Edda, whether or not the traveler was sent, before `READER_REPORTED` and `RUBBINGS_STARTED` | `rubbings::greeting`; if the quest never started, `quest_start`; set `FLAG_READER_REPORTED`; the reward, whose panels show as soon as she has greeted the traveler; then Rubbings begins in the same conversation (§2.10) |

"Asking" is `READER_STARTED` set and `READER_REPORTED` clear. Before the request, and after the quest,
the townspeople and the notice only speak, and set nothing. Edda is the better lead, so hearing of
her replaces hearing of Odile, and Odile's flag is never cleared.

**The townspeople.** Six people of Stonehaven wander a short stretch of the streets about their site
(`NpcContent<NPC_JOSS>` and the others in `src/logic/area_stonehaven.h`): Pell names Odile, the scholar
who lodges at the village inn. The other five name Edda. They use
sprite rows and faces the village already has, so each shares a portrait with a villager until a
portrait is drawn. A wanderer, unlike a route that loops, leaves the pool when the traveler moves
away: a looping route pins its actor to the pool wherever the traveler is (§7.16).

- **Objectives:** "Ask around in Stonehaven"; once Odile is the lead, "Ask Odile at the
  village inn"; once Edda is, "Find Edda at the Archive".
- **Markers:** none for the journey. With the Odile lead: outdoors the inn's door (`InnDoor`), and
  Odile in the inn (`InnGuestPacing`). With the Edda lead: outdoors the Archive's door
  (`ArchiveDoor`), and Edda in the Archive (`EddaTable`).
- **Reward:** 15 XP per party member and 25 G, once.
- **Invariants:** `READER_REPORTED`, `READER_ODILE` and `READER_EDDA` each `=> READER_STARTED`. A
  load rejects a save that violates one.
- **Debug starts:** `DEBUG_START_STONEHAVEN_GATE` (sent, nothing learned), `_READER_ODILE` (by the
  village inn, with the Odile lead) and `DEBUG_START_RUBBINGS_OFFER` (in the Archive, with the Edda
  lead; `docs/content_authoring.md#debug-starts`).

### 2.12 `QUEST_FALLEN_BROTHER` — The Fallen Brother

The [dialog](../assets/dialog/fallen_brother.md) and [quest](../src/quests/fallen_brother.cpp)
follow Rubbings. Each flag in §1.4 requires its predecessor. Both reports to Anselm use
the same flag to complete one quest and activate the next. Each calls `quest_announce_start`
once after the reward to offer tracking. Saves between conversations retain the objective.

1. Follow the marker to `OswinChurchDoor`. Talk to Oswin to set `FALLEN_OSWIN`.
   The marker points to `ChurchDoor`, then `MatthiasPews`. Matthias explains the footsteps.
2. Follow `DormitoryDoor` to `DormitoryStair` (52,4). Press A facing the scratches after the clue.
   The stair stays open. Walk onto it to enter at `MalrecCellarSpawn`, facing north. Walking south
   onto `MalrecCellarExit` returns one tile south of the stair.
3. Fight or avoid the two wanderers (§6.3). Read `MalrecCellarNotes` by the arch. The marker in
   the cellar points to `MalrecCellarDesk`. A facing a mirror turns it. As in §7.4, an unsolved
   visit uses transient bits 0–3 and resets on exit. Turn A, B, and C from rest, leaving D alone.
   Light goes east, north, east, south, and west into the receptor. This unique arrangement locks
   permanently. Use A at the desk to read the notebook. No inventory slot is required.
4. From now on, talk to Matthias at the pews to recruit him (§5.1). Declining, a full party,
   and dismissal all leave the offer available. His presence and both fights are optional.
5. The arrow leads out of the cellar and dormitory, through `ScriptoriumDoor`, and to
   `AnselmDesk`. Talk to Anselm for **35 XP per party member and 70 G** once. His report starts
   and offers to track Beneath Stonehaven (§2.13).

See [debug starts](content_authoring.md#debug-starts) for each step and both party sizes.

At any time in the cellar, A at `CellarPondNote`, `CellarCageNote`, and `CellarRoomNote`
reads experiments 4, 27, and 41 respectively. These leave all mirror and quest facts alone.
Gilbert discusses the frogs only during `FALLEN_OSWIN && !FALLEN_REPORTED`.

### 2.13 `QUEST_BENEATH_STONEHAVEN` — Beneath Stonehaven

[Quest logic](../src/quests/beneath_stonehaven.cpp) · [Dialog](../assets/dialog/beneath_stonehaven.md) · [Debug starts](content_authoring.md#debug-starts)

1. After `FALLEN_REPORTED`, follow the marker to `ArchiveDoor`, then `EddaTable`.
   Ask Edda for the map to unlock the vault.
   Press A at `ArchiveVaultDoor` (6,1) behind the stacks. Search `ArchiveVaultCase` for the
   receipt. The case stays open. Edda can explain where to find the quartermaster.
2. At `TollkeeperDoor`, go inside and talk to Iven at `IvenOffice` (70,3).
   With Voss in the party, the boots exchange plays before the key changes hands, once.
3. Enter `KeepDoor`, go east, and press A at `UndercroftDoor` (25,6) behind the counter.
   Each inner door answers "Locked." before its flag. Walking south through either inner exit
   returns one tile south of that door. Both interiors disable saving. The vault plays
   `MUSIC_PEACEFUL` and the undercroft plays `MUSIC_CAVE`.
4. The marker leads to each stone in turn, then to the rat group, the ghost group, and the case.
   Defeat both groups in either order. Press A at `UndercroftCase` to take the water-damaged map.
   Receipt, key, and map need no inventory slots. Both gates stay wedged on return visits.
5. Edda reads the surviving landmarks and Alden recognizes home. After `BRIDGE_BUILT`,
   she gives the open-road reminder on repeats. Return to Edda for **40 XP per party member and 80 G** once. The reward panels precede
   `CUTSCENE_SLIME_AGAIN`. At Venlor, Malrec summons a slime. Watching or skipping returns
   Alden to the Archive with the quest complete. Edda repeats the directions to Tamsin.
   The map points to Sella and unlocks the optional bridge work (§2.14–2.15).

**Undercroft mechanisms.** The [area handlers](../src/logic/area_undercroft.h) use the
shared obstacle clock. A stone fills the approach to each portcullis and lights up while
the bars are raised. Face north and press A
during phases 0–127 of that gate's cycle (rate 384 south, 512 north, zero delay). The
[slide](../src/logic/undercroft.cpp) reserves the destination and moves a manual stone actor
one pixel per tick for 16 ticks. Transient bytes 0 and 1 hold south and north progress.
The bars stay raised throughout. The end of the slide sets the corresponding permanent flag.

The traps at `UndercroftSouthTrap` and `UndercroftNorthTrap` use the crystal cave's
[spike rules](../src/logic/spikes.h) and animation at 1.5 times the speed (rate 384).
They run half a cycle apart, with safe ground between them. All three states are walkable.
Raised spikes (phases 0–95) defeat the traveler on foot overlap. The holes are safe while
resting (96–207) and while the tips rattle (208–255, 32 ticks). The rattle and thrust
sound within five columns and four rows. Both traps stay down after the map is taken.

### 2.14 `QUEST_FIFTH_SEAL` — The Fifth Seal

[Logic](../src/quests/fifth_seal.cpp) · [Dialog](../assets/dialog/fifth_seal.md)

Edda reading the map activates and selects this quest before the Venlor scene. The Journal
points to `SellaLake` (31,25) while unmet outside the clearing. Inside it, the objective
changes to asking Sella at `SellaMine`, even before she appears. Willa, Rook, Eliza after
her report, and Bram give optional clues during `SEAL_MAP_READ && !MINE_STAIR`.
Bram's early assignments and reports take priority. Willa directs Alden to the mine after
`SELLA_MET`. Maren still opens the shop.

1. Talk to Sella to hear about her first watch. She moves to `SellaMine` and the marker points
   to `MineTorch` (7,22), the right-hand torch beside the old mine entrance.
2. Alternatively, go straight to the clearing. Sella is at the mine whenever Alden is in
   `SouthClearingRegion` during this quest. Press A facing the right torch from the mine mouth to hear
   Sella's shorter greeting if needed. The left post, `MineWarningTorch`, gives a repeatable
   hint only. Opening the right bracket gives the blue warning once before the latch.
   Open the stair and earn **45 XP per party member**
   once. The torch becomes `HOLE_LADDER`. The Hollow Mountain starts and its panel offers tracking.
   Walk onto the stair or press A facing it to descend. The mirror vault has its own entrance.

Neither the crossing nor a companion is required. The bridge job stays available afterward.

### 2.15 `QUEST_SHORTER_ROAD` — A Shorter Road

[Logic](../src/quests/shorter_road.cpp) · [Outdoor handlers](../src/logic/bridge.h) · [Dialog](../assets/dialog/shorter_road.md)

Edda reading the map also lists this optional quest. The road and its three deck sections
are painted on the outdoor map. Each missing span and its piles show the original water tiles
with blocking collision. The Map screen covers missing sections with water once the deck's
chunk is explored. The crew, signs, work sites, and beetles appear at `SEAL_MAP_READ`.
Pell explains the council vote from that point on.

1. Pass `RoadEndSign` beside (90,39) and follow the winding road west through the meadow
   to the crossing at (60,34). Talk to Tamsin at `TamsinYard` on
   the east bank or ring `WorkBell` on the village bank. Accept to see the Quest Start panel. The bell
   calls the boat during construction. A volunteer who came from the village can request a
   return trip even with the runners unfinished. The boat uses a fade between the landings.
   No materials or money change hands.
2. Win the battle at `TimberBeetles` (§6.3), before or after accepting. Both conditions
   are required to move the logs. Press A from behind either half of each log, twice per
   runner. Push the north log south from row 31 to 33 and the south log north from 37 to 35.
   The squares at columns 72–73 mark the targets. The lever at (69,33) resets both logs
   until Tamsin hands over the hauling line.
3. With both runners aligned, accept the line from Tamsin. At `WestLanding` (60,34), face
   north and press A to loop it around `LinePost`. Move one tile west and face north.
   Each A at `Windlass` adds one section westward from `EastLanding` (64,34). The deck at
   (63,34), (62,34), and (61,34) and its piles on row 35 persist through saves.
4. The third pull brings Alden to the west landing. Watch or skip Tamsin crossing and Pell
   testing a board. Only the report sets `BRIDGE_BUILT` and enables his timely arrival. Speak to her at `TamsinWest` for **30 XP per party member and 60 G** once.
   Construction equipment disappears.
   Tamsin offers to join (§5.1). If declined, dismissed, or the party is full, find her
   outside the boatwright's at `TamsinShop` (119,110). Both directions remain free.

### 2.16 `QUEST_HOLLOW_MOUNTAIN` — The Hollow Mountain

[Logic](../src/quests/hollow_mountain.cpp) · [Dialog](../assets/dialog/hollow_mountain.md) · [Mine](../src/logic/area_hollow_mountain.h) · [Chamber](../src/logic/area_seal_chamber.h)

`FLAG_MINE_STAIR` starts the quest on either route through §2.14. The bridge is optional.
Both interiors play `MUSIC_CAVE` and disable saving. The cart in motion and the chamber attempt reset on leaving.
The Journal points to the stair outdoors until the key is found.

A at `HollowMeal` or `HollowCount` reads evidence of the last shift. The far-side braces
at `HollowTimber` can be examined before impact. All three wait while the cart moves.

1. The cart faces the crates. Press A at `HollowPoints` to turn the rails east, then at
   `HollowCart` to release it. The cart advances one tile per six simulation frames for six
   tiles. Byte 0 of the visit's transient bits counts 1–36 during the run and is zero at rest.
   Impact opens `HollowTimber` permanently.
2. Press A at `HollowDrain` west of the flooded track to empty the whole pool, uncovering three vertical rail tiles with floor on either side.
   Follow the track north and then west.
3. The crystal charges for the last 48 ticks of a 256-tick cycle. Stones A–E surface at
   offsets 0, 24, 48, 64, and 88. Each holds for 176 ticks including the final 48 ticks of
   cracking, then disappears for 48 ticks and forms for 32. A foot center on a submerged
   stone means defeat. The island between C and D is always safe.
4. Reaching `HollowLanding` raises the gate south to Sella's stair. Walk north through
   `HollowDoor` to meet Malrec. Watch or skip the introduction. Face each of the three lit
   crystals and press A. The first two leave control with Alden. The third interrupts the spell.
   Malrec forces the spell back through the dark crystals, and playing or skipping starts King Slime. Only victory
   grants the key, selects this quest, and cues the breakout. Reentry with the key leaves
   all three crystals dark, the exit open, and Malrec and the projections absent.
5. Follow the markers south through both exits. Sella directs Alden to Bram. Warn Bram at
   `BramBesideBridge` to earn **60 XP per member** once and see the Quest Start panel for The Last Crossing.

Chamber byte 0 holds the dark mask (`SealWest` 1, `SealNorth` 2, `SealEast` 4) and
introduction bit 3. The Journal asks for three crystals, then two, then one. It points to the closest
lit fitting by foot-tile Manhattan distance, breaking ties west, north, east. The wizard
rebuffs questions. Walking out south resets the attempt, including the introduction.

Byte 1 advances once per live simulation tick modulo 256. Seven row-22 projections, the slimes,
sweep lanes about the ring, `SealChamberRing` at (5, 4):

| Lane | Tiles | Phase | Speed |
|---|---|---|---|
| 0 | row 2, columns 4–6 | 36 | 2 |
| 1 | row 4, columns 3–7 | 136 | 1 |
| 2 | row 5, columns 2–8 | 212 | 1 |
| 3 | row 6, columns 2–8 | 136 | 1 |
| 4 | row 7, columns 2–8 | 88 | 1 |
| 5 | column 2, rows 3–7 | 172 | 1 |
| 6 | column 8, rows 2–6 | 96 | 1 |

A lane's phase `p` is the clock times its speed plus its phase, modulo 256. Travel in pixels is the
lane length times min(p, 256 − p) divided by 128, rounded down, so no slime outpaces Alden. Columns
stand on both sides of each crystal, so that each is pressed only from the tile facing the ring, at
the end of its beam. A slime crosses the west stance about 19% of the time, the north one 38%, and
the east one 19%. The row 8 entrance is clear of every lane.

A slime that touches Alden, Alden's foot center inside the slime's central 12×12, starts a fight
with one slime on the dungeon boards (spawn 131 at `SealChamberRing`, actorless), and a touching
slime rejects A. The patrol waits for the fight, and victory sets that lane's bit in byte 2: the
slime stays away until Alden leaves the chamber. The spawn lies past the defeat flags' capacity, so
the fight saves no flag and can be fought again on each visit. It pays as any battle does.
Repeated presses on dark fittings have no effect.

King Slime deploys alone. After an action or pass, a living king at or below 18, 12, or
6 HP splits off one ordinary slime with 5 starting HP per newly crossed threshold, up to three. Each
takes the nearest open cell by Manhattan distance, breaking ties in board order. Defeated
offspring retain their slots. Every remaining slime must fall for victory. Normal encounter
rewards apply, including 3 G per deployed enemy.

### 2.17 `QUEST_LAST_CROSSING` — The Last Crossing

1. Warn Bram to raise the alarm. Eliza takes in families and Corwin provides beds.
   Defeat the group at `BarnLaneBat`. The marker now leads into the barn.
2. Speak to Rook behind the crates. Rook moves to Corwin’s inn. Bram waits on the south bank.
3. Before wave one, Bram offers status, missing leads, commitment, and leave. B exits.
   Status and leads return to the list. Declining confirmation also returns to the list.
   Only confirmation queues the preparations and pledge.
   Decline to finish preparations. The next conversation reflects any new help. Allies
   need not be recruited. Brenna’s crew blocks the goblin if Clear the Mine was reported.
   Jory’s warning removes the slime if The Lost Explorer was reported. The brute and
   snake always reach the bridge. On the first wave’s victory, completing Cold Iron
   (`FLAG_COLD_IRON_REPORTED`) adds two potions and one revive up to inventory limits.
   Winning Voss’s duel restores every party member’s HP and AP at the same point.
4. Save, recover, or finish Tamsin’s bridge before accepting Bram’s second prompt. Pell covers the bat if
   A Shorter Road is complete. Otherwise the bat fights beside the stone giant and
   Pell arrives late. Skipping either scene still starts its battle.
5. Giant victory queues the village return and apology before world reveal. Pell arrives
   late only without `BRIDGE_BUILT`. Watching or skipping restores admission on the north
   bank without granting a reward. Loading a post-giant save never repeats it. Edda waits on the north bank, reachable directly across the bridge.
   Speak to her for **75 XP per member** once. She returns to the
   Archive. Rook has already gone home. Malrec’s Madness starts and its panel offers tracking.

### 2.18 `QUEST_MADNESS` — Malrec’s Madness

Both the keep (`AREA_VENLOR`) and ritual chamber (`AREA_RITUAL`) play `MUSIC_CREEPY`
during exploration, including after returning from battle.

1. Press A facing `VenlorDoor` at (112,16) after hearing Edda’s plan. The key stays
   with Alden. Before the plan, the door points a key holder back to the village.
2. Turn the three statues with A. Each quarter turn that faces the throne locks in.
   The west, east, and south statues must face east, west, and north respectively.
   All three open `HallGate`. The Journal points to each unfinished statue.
3. Defeat the banquet rats to open `CellGate`. The two approaches beside the throne
   candles lead to the open hall. From (2,11), face south for `LifeOfMalrec` or north for
   `VenlorDrawing`. Only a current party member Matthias comments on the drawing. Both
   remain repeatable after the ending without rewards or flags. The treasury pays 1 G once, capped at 65535. The crown stays nailed down.
   Defeating the escaped monsters opens `RitualDoor` at the north end of the cells.
4. Face Malrec at `RitualCircle` and press A for each fight. He stays on the
   marked tile until the dragon falls. Watching or skipping the scene
   starts the next undefeated encounter. The party may save, use supplies, or leave
   between victories. Normal encounter rewards apply. Malrec blinks with Vault and
   summons a 5 HP slime at 14 and 7 HP while alive, using the king’s placement rules.
   Defeat all surviving summons too. The dragon is the final battle. The camera
   follows the dragon’s blast. Malrec slides two tiles backward at two frames
   per pixel, still facing the dragon. Hold the impact for 36 frames, then turn
   the dragon toward Alden, pan back over 42 frames, and hold for 60 before fading.
5. Press A at the center again to break the circle. Choose **Abbey chores** to send
   Malrec to Gilbert or **Stonehaven cell** to lock him in the undercroft. Visit him
   beside Gilbert or talk through the bars at `MalrecBars` from (8,24).
   Ordinary monsters already in the world retain their usual respawn rules.
6. The same quest now tracks Alden’s house, then Eliza inside. The completed east
   bridge gains `SolesBoard`, even if built later. Talking to Eliza gives **100 XP
   per member** once. Exploration and side quests remain available.
7. **The journey home (the pie).** Talking to Eliza the first time (`dialog::madness::pie`) sets
   `FLAG_PIE`, pays the reward, and then reflects the road that the traveler took, in two parts
   (`assets/dialog/homecoming.md`). Eliza's **news** names how Malrec was kept (`abbey_news` or
   `keep_news`, by `FLAG_ABBEY_CUSTODY`) and whether the bridge is `FLAG_BRIDGE_BUILT`
   (`bridge_built_news`) or still open for work (`bridge_open_news`). Then each companion in the party
   has one line, in party order, for the party's whole size (Alden and three companions at most): one
   line for Garrick, Brenna, Jory, Voss, Isolde, Tessa and Maud, and a variant by custody for Matthias
   and Cuthbert and by the bridge for Tamsin. Nothing depends on a side quest: a traveler who skipped
   every one hears the same pie, news and party lines, and every line reads for a lone Alden.
8. **After the pie, the village answers.** The shop's stock and prices do not change
   (§4.4); the inn is free, and the village's talk changes. Tilda, Rook, Willa (by custody), Hamlin (by the bridge) and Petra
   (once the mirror is reported) each say one new line. Bram has `homecoming::bram`. Tamsin, if the
   bridge is not open and has not just been finished, first says `tamsin_dragon`. The inn charges
   nothing: `inn_serve` says `homecoming::inn_offer` and gives the room for free (§4.4). Malrec's
   visit leads to §2.28.

### 2.19 `QUEST_CHAINS_BELOW` — The Chains Below

Logic: `src/quests/chains_below.cpp`, `src/logic/cutscene_chains.cpp`; words:
`assets/dialog/chains_below.md`. Giver: Hale, at `MinerHalePost` outside the miners' dwelling, beyond
the landslide (§7.10), so the quest comes after the stone guardian in practice. No flag
prerequisite. His sister Marit is `NPC_MARIT`, who speaks only in the reunion scene and is never
placed on a map. The quest has no map of its own: both scenes borrow the southern mine (§7.13) as a
backdrop, and the fight below the lift is an actorless encounter on the cave boards (§6.3).

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Talk to Hale before `CHAINS_STARTED` | His usual lines (§2.7), then `offer` and a yes/no choice. Yes: `accept`; `quest_start`; set `FLAG_CHAINS_STARTED`. No: `decline`, and the offer repeats |
| Waiting | Talk to Hale after the start, before `CHAINS_CLEAR` | One line (`waiting`) |
| The hoist, before | Press A facing `QuarryHoist`, the base of the hoist in the quarry, before the start | The text `hoist` |
| The descent | Press A facing `QuarryHoist` after the start, before `CHAINS_CLEAR` | `ride`, a yes/no choice. Yes: set `FLAG_CUTSCENE_PENDING`; `CUTSCENE_CHAINS_DESCENT` follows. No: nothing happens |
| The fight | The descent scene has played or been skipped | `story_cutscene_played` starts spawn 55 by `encounter_contact`. Victory sets `FLAG_CHAINS_CLEAR` (its defeat bit) and, in `chains_victory`, `FLAG_CUTSCENE_PENDING`. A defeat sets nothing: the hoist offers the ride again |
| The reunion | `CHAINS_CLEAR` and pending, within one tile of `QuarryHoist` | `CUTSCENE_CHAINS_REUNION` follows the battle. It clears the pending flag and records nothing |
| The hoist, after | Press A facing `QuarryHoist` after `CHAINS_CLEAR`, before `CHAINS_REPORTED`, or once the belt is taken | The text `hoist_empty` |
| The winch hook | Press A facing `QuarryHoist` after `CHAINS_REPORTED`, while `ITEM_TETHER_BELT` is not owned | Chest sound and `hoist_belt`; the belt is the traveler's (§7.18) |
| Hale's locker | Press A facing `MinerLocker`, the chest in the miners' dwelling | Before `CHAINS_REPORTED`: `miner_locker_shut`. After: `ITEM_WINCH_HOOK` once, with `miner_locker`; later, "The chest is empty." (§7.18) |
| The apron | Talk to Hale after `CHAINS_CLEAR`, before `CHAINS_REPORTED` | Set `FLAG_CHAINS_REPORTED`; `reward`; the reward, whose panels show as soon as he has spoken; `ITEM_RIVETED_APRON` if it is not owned, with its text; `thanks` |
| After | Talk to Hale after `CHAINS_REPORTED` | His usual lines (§2.7); no state changes |
| The draught | Talk to Alys, or face her counter, after `CHAINS_REPORTED` | She adds `alys_draught`, and the shop stocks the Fortifying Draught at 14 G (§4.4) |

**The descent scene.** The scenes show what happens and do not narrate it: nothing is spoken but
people's own words, and the goblins and the brute never speak. At the hoist the traveler tells Hale
that they are ready, steps onto the lift, and faces the shaft while Hale walks the winch bar to and
fro with the chain rattling, and the scene fades. In the mine at `ChainsCage`, the foot of the
shaft, the cage comes down its chain with the traveler in the left half and lands in a burst of
dust. The traveler calls out for Marit, and a chain rattles. Two goblins walk in from the left and
the right and a brute comes down from the dark beside the chain, a step at a time, while the
traveler turns to each. Playing or skipping it starts spawn 55 (a brute and two goblins, cave
boards). The cage and the pile of chain in the reunion are drawn pieces, `CAGE_ROW` and
`CHAIN_PILE_ROW` in `src/cutscene.h`, like the dragon. It is one lift, so it is one size in both
scenes: a floor plate for two, which the traveler leaves half empty on the way down. The creatures
are the brute and goblin rows of the actor sheet (25 and 26), cast only for this scene.

**The reunion scene.** In the mine at `ChainsCell`, four tiles above `ChainsCage` in the same
column, Marit paces beside the chain that she has slipped, with a pile of chain and an open padlock
at her feet, and the traveler walks in from the south. She went down an hour ago and picked the
lock ten minutes ago. The two speak. The camera follows them down
to the same cage, and it carries them up out of the picture. At the hoist, a puff
of dust, and Hale runs in from four tiles west while the two speak. Alden, Hale and Marit use actor
rows 0, 6 and 9.

- **Objectives:** "Ride the quarry lift down", then "Tell Hale that Marit is safe" once the goblins
  are beaten.
- **Markers:** `QuarryHoist` until the goblins are beaten, then Hale at `MinerHalePost`.
- **Reward:** 22 XP per party member and 18 G, once, and `ITEM_RIVETED_APRON` if it is not owned
  already (a notice, "You received a Riveted Apron!", follows the panels). The rescue pays nothing
  more by itself: Hale's belt and hook are the traveler's to find afterwards (§7.18).
- **Invariants:** `CHAINS_REPORTED => CHAINS_CLEAR => CHAINS_STARTED`. A load rejects a save that
  violates either.
- **Debug starts:** `DEBUG_START_CHAINS_OFFER` (facing Hale, who has not asked),
  `DEBUG_START_CHAINS_HOIST` (facing the hoist, the quest taken and selected) and
  `DEBUG_START_CHAINS_REPORT` (facing Hale, with the goblins beaten). All three start the veteran
  party (a level 5 Alden with Charge and Reach, the Hunter's Blade, Leather Jerkin and Moon Shard,
  and a level 5 Garrick in the Cleaver Axe, Guardian Crest and Balanced Hourglass), five potions,
  two elixirs and a revive: the party that wins every fight easily
  (`docs/content_authoring.md#debug-starts`).

### 2.20 `QUEST_HUNGRY_MIRROR` — The Hungry Mirror

Logic: `src/quests/hungry_mirror.cpp`, `src/logic/mirror_room.cpp`, `src/logic/area_mirror_room.h`,
`src/logic/cutscene_mirror.cpp`; words: `assets/dialog/hungry_mirror.md`. Giver: Petra, in the lane at
`PetraLane`, who has spoken of the abandoned house since the opening (§3). No flag prerequisite. The
girl in the glass is `NPC_MIRRA`, who stands in the mirror room and speaks only in the closing scene.
The quest has no fight: the puzzle of §7.19 is its middle.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Talk to Petra before `MIRROR_STARTED` | Her usual lines, then `offer` and a yes/no choice. Yes: `accept`; `quest_start`; set `FLAG_MIRROR_STARTED`. No: `decline`, and the offer repeats |
| Waiting | Talk to Petra after the start, before `MIRROR_SOLVED` | One line (`waiting`) |
| The glass, asleep | Press A facing `AbandonedHouseMirror`, the mirror on the north wall of the abandoned house, before the start | The text `glass` |
| The glass, open | The same, after the start and before `MIRROR_SOLVED` | `ripple`, `SFX_ORB_LIGHT`, and the traveler is carried to the room's arch at `MirrorRoomExit`, facing north (§7.19) |
| The room | Inside `AREA_MIRROR_ROOM`, before `MIRROR_SOLVED` | The puzzle of §7.19. Both crystals burning at once sets `FLAG_MIRROR_SOLVED` |
| The scene | `MIRROR_SOLVED`, before `MIRROR_REPORTED`, and the traveler is in the house's rooms (`AbandonedHouseRoomsRegion`) | `CUTSCENE_MIRROR` follows, once the traveler has walked out through the arch. It records nothing |
| The glass, quiet | Press A facing the mirror after the solve, before `MIRROR_REPORTED` | The text `glass_quiet` |
| The robe | Talk to Petra after `MIRROR_SOLVED`, before `MIRROR_REPORTED` | Set `FLAG_MIRROR_REPORTED`; `reward`; the reward, whose panels show as soon as she has spoken; `ITEM_MOONWEAVE_ROBE` if it is not owned, with its text; `thanks` |
| After | Talk to Petra after `MIRROR_REPORTED` | `thanks` only. The mirror's tile becomes a framed portrait (`HOUSE_TILE_PAINTING_PORTRAIT`), and A on it shows `portrait` |

**The scene.** The traveler walks out of the arch into the house, and the scene is cut to the
mirror at `AbandonedHouseMirror`. Light bursts from the glass and Mirra steps out of it with a
blink, walks down to the traveler, and gives back what is left of the sandwich with her apology
(`sandwich`: the whole speech is hers, and Alden answers once). She walks back to the glass and is
gone before she reaches it, in a second burst, and the traveler turns toward the window. Alden and
Mirra use actor rows 0 and 10. Nothing is drawn for the sandwich: it is in the words.

- **Objectives:** "Inspect the old house mirror", then "Report back to Petra" once the room is solved.
- **Markers:** `AbandonedHouseDoor` outdoors (the quest's marker needs an outdoor place, and the
  house's interior is another area), `AbandonedHouseMirror` in the house, `MirrorRoomGirl` in the
  mirror room, and Petra at `PetraLane` once the room is solved.
- **Reward:** 12 XP per party member and 8 G, once, and `ITEM_MOONWEAVE_ROBE` if it is not owned
  already (a notice, "You received a Moonweave Robe!", follows the panels).
- **The tea.** Once Petra has thanked the traveler, Jerome stocks Clearbell Tea at 12 G in the
  abbey's workshop, as he does once the knight's bell is laid to rest (§2.24, §4.4).
- **Invariants:** `MIRROR_REPORTED => MIRROR_SOLVED => MIRROR_STARTED`. A load rejects a save that
  violates either.
- **Debug start:** `DEBUG_START_MIRROR_ROOM`, just inside the room's arch with the quest taken and
  selected, nothing solved, and the story's opening done. The room has no saving, as every puzzle
  dungeon, so a start of its own is how it is played (`docs/content_authoring.md#debug-starts`).

### 2.21 `QUEST_MOON_HUNT` — The Moon Hunt

Logic: `src/quests/moon_hunt.cpp`, `src/logic/cutscene_moon.cpp`, `src/logic/south_road.h`; words:
`assets/dialog/moon_hunt.md`. Giver: Isolde, at the inn, once the bridge is open
(`FLAG_TROUBLE_REPORTED`), though a traveler who finds the wagon first is started on the quest once
the wolves are beaten. The trader is `NPC_DUNN`. The wolves never speak. The fight is an actorless encounter
(spawn 56, §6.3). Isolde can then join the party (§5.1), but nothing in the quest needs her to.

The trader's camp stands off the south road, east of it, so that the road runs clear past it. The
wagon and the torn pennants are painted into `AREA_OUTDOOR` at `MoonWagon` (36, 43) and along the
road, so that the scene (which runs no handlers) draws them. `moon_wagon_standing()` is
`TROUBLE_REPORTED` and not `MOON_REPORTED`. Outside it, the handlers `moon_road` and
`moon_road_north` redraw those cells as the grass that lies under the wagon and the pennants. Two
pots spilled from the wagon stay where they fell.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Talk to Isolde after `TROUBLE_REPORTED`, before `MOON_STARTED`, owing nothing | Her usual lines, then `ask` and a yes/no choice. Yes: `accept`; `quest_start`; set `FLAG_MOON_STARTED`. No: `decline`, and the ask repeats |
| Start, without Isolde | Say yes to Dunn before `MOON_STARTED` | The quest does not start yet. Once the fight is won, `moon_hunt_wolves_beaten` starts it if it has not been started, and the start panel offers tracking on the quiet road (§1.5). A traveler who walks into a wolf instead is covered below |
| The pennant | Examine `MoonPennant`, the first torn pennant, while the wagon stands and before `MOON_CLEAR` | A system box: fresh paw prints in the mud. The `moon_pennant` dialog handler |
| The shout | Walk into `MoonWagonApproachRegion` while the wagon stands, before `MOON_CLEAR`, once a visit to the outdoor map | Dunn calls for help (`shout`). The `moon_road` dialog handler sets visit bit 1 (`OUTDOOR_BIT_MOON_SHOUT`). Nothing else starts, and the traveler may walk on |
| Waiting | Talk to Isolde after the start, before `MOON_REPORTED` | One line (`waiting`) |
| The scene | `CUTSCENE_MOON_HUNT`, due while `FLAG_CUTSCENE_PENDING` is set in `MoonWagonApproachRegion` | The traveler steps out, the wolves leave the trader, close in, and leap, and the scene fades. `encounter_contact` starts spawn 56 |
| Walking into a wolf | A wolf refuses one of the traveler's steps, while the wagon stands and before `MOON_CLEAR` | The `NPC_EVENT_BUMPED` hook sets visit bit 2 (`OUTDOOR_BIT_MOON_RUN_IN`), and `encounter_contact` starts spawn 56 at once, with no scene and no question |
| The fight | The scene has played or been skipped, or the traveler walked into a wolf | Victory sets `FLAG_MOON_CLEAR` (the defeat bit of spawn 56), and the wolves leave before the world fades back in. A defeat sets nothing |
| Winning after a run-in | Victory with visit bit 2 set | `moon_hunt_wolves_beaten` sets `FLAG_MOON_STARTED` if it is clear, then gives Dunn's thanks and the reward at once. The quest's completion is announced, and its start is not |
| Dunn, before | Talk to Dunn at `MoonTrader` before `MOON_CLEAR` | `pinned`, which ends in a yes/no choice. Yes: `drive`, then `FLAG_CUTSCENE_PENDING`. No: `not_yet`, and he asks again next time |
| Dunn's thanks | Talk to Dunn at `MoonTrader` after `MOON_CLEAR`, before `MOON_REPORTED`; or win the fight after walking into a wolf | Set `FLAG_MOON_REPORTED`; `thanks`; the reward, whose panels show as soon as he has spoken. The wagon leaves the road (§7.9) and his hall opens (§7.16) |
| The knife | Talk to Isolde after `MOON_REPORTED`, while `ITEM_PATHFINDERS_KNIFE` is not owned | `knife`, chest sound, the knife and its text. Afterward, `knife_again` |
| The offer | Talk to Isolde after both `MOON_REPORTED` and `WATCHMAN_REPORTED`, with the knife and shawl already given | `recruit_offer` and a yes/no choice. Yes, with a place free: `recruit_join` and `party_recruit(NPC_ISOLDE)`. No: `recruit_decline`. With all four places taken: `recruit_full`, which tells the traveler to find her in the first room down the hall at the west end of the inn. Either way the offer repeats on the next conversation. With only one of the two reported, she says `knife_again` and cannot be recruited |
| The shawl | Talk to Isolde after `WATCHMAN_REPORTED` (Garrick is home), while `ITEM_PADDED_SHAWL` is not owned, and no knife is due | `shawl`, chest sound, the shawl and its text. One gift to a conversation: the knife is first |
| The ribbon | Talk to Fenn after `MOON_REPORTED`, while `ITEM_SURVIVORS_RIBBON` is not owned | `ribbon`, chest sound, the ribbon and its text. Afterward, `ribbon_again`, or `fenn_travels` while Isolde is in the party. Before, his usual lines (§3) |
| The hall | Talk to Dunn at `CarriersHallCounter` after `MOON_REPORTED` | The first time: `hall`, `totem`, `ITEM_PACK_TOTEM` with the chest sound and its text. Later: `hall_again`. Then, while `ITEM_TRAVELERS_BOOTS` is not owned, `boots` and a yes/no choice. Yes: with 48 G, the gold is paid, `SFX_PRICE`, the boots, `boots_sold`; with less, `boots_short`. No: `boots_declined`. While Isolde is in the party, the first conversation of each visit adds `unmarked_stop` (Isolde, Dunn, Isolde) after the greeting, once, using visit bit 0 (`CARRIERS_BIT_UNMARKED_STOP`) of `AREA_STONEHAVEN_INTERIORS` |

**The camp.** Dunn stands at `MoonTrader` (36, 44) with the wagon behind him, and the two wolves
prowl east of him, from `MoonWolfNorth` (37, 44) and `MoonWolfSouth` (37, 45). Each paces 12 pixels
out and back, resting at each end facing him. They are fixed characters (§1.2): solid wherever they
have got to, silent, and answering no press. The west and south sides of Dunn are open, so a
traveler reaches him from the road without passing a wolf. Winning the fight retires both at once,
although their cells are on the screen (`MoonHooks::victory` calls `npc_leave_scene` while the
screen is still black from the fight). `RoadSlime` stands far enough east that it cannot reach a
traveler who is talking to Dunn.

**The scene.** Alden starts west of Dunn, steps out to the south of him, and the two wolves leave
the trader, come at Alden, and leap. The scene has no words. Alden, Dunn, and the wolves use actor
rows 0, 1, and 17.

- **Objectives:** "Follow the torn pennants", then "Speak with Dunn at his
  wagon" once the wolves are beaten.
- **Markers:** `MoonWagon` until the wolves are beaten, and then Dunn at `MoonTrader`.
- **Reward:** 12 XP per party member and 10 G, once. Dunn's gifts and his boots are in the hall
  (§7.18), and the knife, shawl and ribbon are the inn's.
- **Invariants:** `MOON_REPORTED => MOON_CLEAR => MOON_STARTED`. A load rejects a save that violates
  either.
- **Without Isolde.** Every row above except the offer, `fenn_travels` and `unmarked_stop` is the
  same for a traveler who never asks her along. The knife, the shawl, the ribbon, the totem and
  the boots do not depend on her, the wagon rescue needs no companion, and the hall stays open with
  her away. Her bed is one of the inn's taken beds (`inn_taken_bed`), a handler of the map that
  reads no party state.
- **Debug starts:** `DEBUG_START_MOON_ROAD`, on the road two tiles above the first pennant, with the
  bridge open (`STONE_GUARDIAN_DEFEATED` and `TROUBLE_REPORTED`), three potions and the veteran party:
  walking south brings Dunn's shout, and talking to him starts the fight. `DEBUG_START_ISOLDE_OFFER` stands in the inn
  facing Isolde with the wagon and Garrick home, the knife and the shawl in hand, and Garrick along;
  `DEBUG_START_ISOLDE_FULL` adds Eliza and Brenna so that the party is full
  (`docs/content_authoring.md#debug-starts`).

### 2.22 `QUEST_SERPENT_FORD` — The One That Got Away

Logic: `src/quests/serpent_ford.cpp`, `src/logic/riverbank.h`, `src/logic/cutscene_ford.cpp`; words:
`assets/dialog/serpent_ford.md`. Giver: Hamlin, on the village bank, once the bridge is open
(`FLAG_TROUBLE_REPORTED`). Only Hamlin starts it, so the start panel comes up at Hamlin's side,
after the scene. Something takes Hamlin's line and lucky rod, and the traveler follows the trail:
the float left by the bridge, the ferryman Piers who saw the rod pass, and the causeway's rock,
where it stands jammed. Pulling it free brings up a snake and a slime, which never speak. The fight
is an actorless encounter (spawn 57, §6.3) on the riverbank's board (`BATTLEFIELD_RIVERBANK`).
The internal names (`QUEST_SERPENT_FORD`, `FLAG_FORD_*`) are kept from the quest that this
replaced, so saves keep their meaning.

The ford is upstream, east of the bridge. Three slabs (`TILE_STONE_FLOOR_A`/`B`) reach out from
the south bank at (50, 29), (51, 28), and (52, 28); `FordRock` is (51, 28). The river is three
tiles deep immediately west of the rock and two tiles deep north of it. The bridge is the only
crossing (`tests/test_content.py`). On the north bank two logs at (50, 25) and (51, 25) are the
ferryman's bench, and Piers holds his place beside it at `FordBench` (52, 25) throughout. His boat
is moored one tile south of him.

While `FORD_STARTED` is set and `FORD_CLEAR` is not, the float lies in the water at `FordFloat`
(46, 27), beside the north end of the bridge, and the rod stands at `FordRodSnag` (51, 27), in the
water north of the rock. Both are still sprites from `assets/images/npc_static.png`, and neither is
drawn or can be examined outside those flags. The float is examined from the bank above it, and
the rod only from the rock.

| State or transition | Requirements | Action / result |
|---|---|---|
| Start | Talk to Hamlin after `TROUBLE_REPORTED`, before `FORD_STARTED` | `ask` and a yes/no choice (after the homecoming's line once `FLAG_PIE` is set). Yes: set `FLAG_CUTSCENE_PENDING`. No: `decline`, and the ask repeats. Before the bridge is open: `hamlin` alone, and no ask |
| The bite | `CUTSCENE_FORD_BITE`, due while the flag is set, `FORD_STARTED` is clear and the traveler stands in the 3×3 around `HamlinBank` | Hamlin fishes, the line tugs, and the float races off under the bridge with the rod after it. After the scene, `quest_start` sets `FLAG_FORD_STARTED` and the start panel offers tracking (§1.5). A skipped scene does the same |
| Waiting | Talk to Hamlin after the start, before `FORD_CLEAR` | `waiting`; with the float found, `waiting_float`; with Piers heard, `waiting_located`. Each makes the thing that took the rod bigger |
| The float | Examine `FordFloat` while the trail is open | `float_found`, set `FLAG_FORD_FLOAT` |
| Piers | Talk to Piers while the trail is open and `FORD_LOCATED` is clear, with the float found or not | `asked`, then `FLAG_CUTSCENE_PENDING` |
| The account | `CUTSCENE_FORD_WITNESS`, due while the flag is set, `FORD_STARTED` is set, `FORD_LOCATED` is clear and the traveler stands in the 3×3 around `FordBench` | The camera follows Piers's finger to the rod, which tugs. After the scene, set `FLAG_FORD_LOCATED` |
| Piers, after | Talk to Piers with `FORD_LOCATED`, before `FORD_CLEAR` | `located` |
| The rod | Examine `FordRodSnag` from the rock while the trail is open | `pull`, a yes/no choice. Yes: set `FLAG_CUTSCENE_PENDING`. No: `pull_declined`, and the ask repeats. Piers's account is not required |
| The pull | `CUTSCENE_FORD`, due while the flag is set and the traveler stands in `FordRegion` (50–53, 28–29) before `FORD_CLEAR` | The rod tugs, Piers calls from the bench, the traveler steps back with the rod, and a snake and a slime come up after it and close. `encounter_contact` starts spawn 57 |
| The fight | The scene has played or been skipped | Victory sets `FLAG_FORD_CLEAR` (the defeat bit of spawn 57), and `after_victory` shows `rod_found`. A defeat sets nothing: the rod is still in the river, and the next pull plays the scene again |
| Hamlin's thanks | Talk to Hamlin after `FORD_CLEAR`, before `FORD_REPORTED` | Set `FLAG_FORD_REPORTED`; `report`, in which Hamlin will not believe that it was a snake and a slime; `bead`; the reward panels; `ITEM_FERRY_BEAD` with the chest sound and its text |
| After | Talk to Hamlin or Piers after `FORD_REPORTED` | `thanks`, `bench` |

Piers says `idle` before the quest, `landed` between the fight and Hamlin's thanks.

**The scenes.** Alden, Hamlin, Piers, the snake, and the slime use actor rows 0, 1, 2, 21, and 22.
The rod and the float are the props `ROD_ROW` and `FLOAT_ROW` (the rod bends while its facing is
east), and the boat is `BOAT_ROW`. The bite and the account start the traveler where the player
stood. The creatures splash and slide in with `CUTSCENE_ARRIVE_BLINK`.

- **Objectives:** "Follow the rod upstream", then "Ask Piers what they saw" (with the float found),
  "Pull the rod from the stones" (with Piers heard) and "Take Hamlin the rod".
- **Markers:** `FordFloat`, then Piers at `FordBench`, then `FordRodSnag`, then Hamlin at
  `HamlinBank`.
- **Reward:** 10 XP per party member and 8 G, once, and the Ferry Bead.
- **Items.** The Ferry Bead is Hamlin's. `FordBenchLog` (51, 25) holds `ITEM_REED_ARMOR`, a find
  that is refused (`reed_armor_wait`, and nothing is taken) until `FORD_REPORTED`, and `RiverChest`
  (58, 27), a chest on the north bank east of the ford, holds `ITEM_RIVER_CLOAK` whatever the
  quest's state (§7.18).
- **Invariants:** `FORD_FLOAT`, `FORD_LOCATED` and `FORD_CLEAR` require `FORD_STARTED`, and
  `FORD_REPORTED` requires `FORD_CLEAR`. A load rejects a save that violates one.
- **Debug starts:** `DEBUG_START_FORD_OFFER` (beside Hamlin, who has not asked), `FORD_ROCK` (on
  the causeway's rock facing the rod, the trail followed) and `FORD_REPORT` (beside Hamlin, the
  fight won), all with the bridge open and the veteran party
  (`docs/content_authoring.md#debug-starts`).

### 2.23 `QUEST_BRIAR_QUEEN` — The Briar Queen

Logic: `src/quests/briar_queen.cpp`, `src/logic/orchard.h`, `src/logic/cutscene_briar.cpp`; words:
`assets/dialog/briar_queen.md`. Givers: Lowen, a shepherd of Stonehaven, who has heard of the
orchard (a rumor that sends the traveler there), and Tessa, who keeps its gate. Either may start
the quest. Tessa makes her request when the traveler speaks to her at the gate. The creatures never
speak. The fight is an actorless encounter (spawn 58, §6.3) on the grove's board
(`BATTLEFIELD_GROVE`). Tessa can then join the party (§5.1), but nothing in the quest needs her to.

The orchard is a fenced ring of loose apple trees at (82–89, 56–63) in the east meadow, off the
road below the bridge works. Its gate is a gap in the east fence at (89, 59–60), and Tessa stands
outside it at `TessaPost` (90, 60). The old tree with the spider's web is at (83, 58) and
`OrchardHeart` (85, 60) is the middle. A tool rack at (90, 58) stands beside the gate, a chopping
block (a stump) at (80, 60) outside the fence on its west side, and the gate of the upper meadow
at (73–81, 55) lies a little north of it.

| State or transition | Requirements | Action / result |
|---|---|---|
| Lowen's rumor | Talk to Lowen before `BRIAR_STARTED` | His words about the marks (§2.11, as ever), then `rumor` and a yes/no choice. Yes: `rumor_accept`; `quest_start` sets `FLAG_BRIAR_STARTED` and offers tracking (§1.5). No: `rumor_decline`, and the rumor repeats |
| Waiting | Talk to Lowen after the start, before `BRIAR_CLEAR` | His words about the marks, then `rumor_waiting` |
| Tessa's ask | Talk to Tessa before `BRIAR_CLEAR` | `complaint` (`waiting` if the quest has started) and `ask`, a yes/no choice. Yes: `accept`; `quest_start`, which does nothing to a quest taken from Lowen, and otherwise shows its start panel at Tessa's side, before the scene; and `FLAG_CUTSCENE_PENDING`. No: `decline`, and the ask repeats |
| The scene | `CUTSCENE_BRIAR`, due while `FLAG_CUTSCENE_PENDING` is set and the traveler stands in `OrchardGateRegion` (89–91, 58–61) before `BRIAR_CLEAR` | Alden walks in under the trees. A giant spider drops from the old tree and Tessa shouts (`fall`), and two mushrooms come up in the grass beside it. `encounter_contact` starts spawn 58 |
| The fight | The scene has played or been skipped | Victory sets `FLAG_BRIAR_CLEAR` (the defeat bit of spawn 58). A defeat sets nothing: Tessa asks again |
| Tessa's thanks | Talk to Tessa after `BRIAR_CLEAR`, before `BRIAR_REPORTED` | Set `FLAG_BRIAR_REPORTED`; `mushrooms`, `reward`; the reward, whose panels show as soon as she has spoken; `ITEM_TESSAS_ROSETTE` with the chest sound and its text. Then the coat and the offer below |
| The coat | Talk to Tessa after `BRIAR_REPORTED` (or in the same conversation), while `ITEM_THORNMAIL` is not owned | `armor_offer` and a yes/no choice. Yes, with 48 G (`THORNMAIL_PRICE`): the gold is paid, `SFX_PRICE`, the coat, `armor_sold`; with less, `armor_short`. No: `armor_declined`. The offer repeats until it is bought |
| The offer | After the coat, on every conversation after `BRIAR_REPORTED` | `recruit_offer` and a yes/no choice. Yes, with a place free: `recruit_join` and `party_recruit(NPC_TESSA)`. No: `recruit_decline`. With all four places taken: `recruit_full`, which tells the traveler that she is at her gate. Either way the offer repeats. Later conversations open with `thanks` |
| Lowen's gifts | Talk to Lowen after `BRIAR_CLEAR` | His words about the marks. Then, while `ITEM_WOLF_FANG` is not owned, `fang`, the chest sound, the fang and its text. Then `horn`, which points at the horn by the upper meadow's gate |

Tessa answers A at up to 16 pixels ahead of the player and 10 pixels to either side.

**The scene.** Alden, Tessa, the spider, and the mushrooms use actor rows 0, 41, 19, and 28. The
camera holds with Tessa in frame for `fall`, then pans into the orchard. The creatures drop and
rise with `CUTSCENE_ARRIVE_BLINK` and `CUTSCENE_ARRIVE_SMOKE`, and never speak.

- **Objectives:** "Investigate Tessa's orchard", then "Meet Tessa at the gate".
- **Marker:** Tessa at `TessaPost`.
- **Reward:** 14 XP per party member and 10 G, once, and Tessa's Rosette. Thornmail costs 48 G, and
  the fang is Lowen's.
- **Items.** `OrchardRoots` (84, 58) holds `ITEM_THORN_PIKE`, `OrchardBlock` (80, 60)
  `ITEM_WOODCUT_AXE`, `OrchardRack` (90, 58) `ITEM_HOPPER_VEST` and `MeadowGateHorn` (78, 56)
  `ITEM_RAM_HORN`, each a find that any traveler may take. `OrchardHollow` (83, 58) holds
  `ITEM_THORN_RING`, refused (`thorn_ring_wait`, and nothing is taken) until `BRIAR_CLEAR`
  (§7.18).
- **Invariants:** `BRIAR_REPORTED => BRIAR_CLEAR => BRIAR_STARTED`. A load rejects a save that
  violates either.
- **Without Tessa.** Every row above except the offer is the same for a traveler who never asks
  her along: the rosette, the coat and the fang do not depend on her, and the fight needs no
  companion.
- **Debug starts:** `DEBUG_START_BRIAR_OFFER` (outside the gate, facing Tessa, who has not asked)
  and `BRIAR_REPORT` (the same, the queen beaten), with the bridge open and the veteran
  party (`docs/content_authoring.md#debug-starts`).

### 2.24 `QUEST_BELL_DEAD` — The Bell of the Dead

Logic: `src/quests/bell_of_the_dead.cpp`, `src/logic/graveyard.h`, `src/logic/cutscene_bell.cpp`,
`src/logic/area_abbey.h`; words: `assets/dialog/bell_of_the_dead.md`. Giver: Brother Cuthbert, the
infirmarian, who has not slept for a week because somebody rings the abbey's old bell at midnight. The
oldest grave in the graveyard is a second way in, for a traveler who has not spoken to him. Neither
the knight's ghost nor his honor guard ever speaks. The fight is an actorless encounter (spawn 59,
§6.3) on the world boards. Cuthbert can then join the party (§5.1), but nothing in the quest needs him.

The graveyard lies in the west of the abbey grounds. `OldestGrave` (7, 102) is the stone with a rusted
sword across it, `GraveRegion` (6–8, 101–103) is the ground about it, and the guard's spawn
`BellGuard` (8, 102) is the open ground to its east. Cuthbert stands at `CuthbertInfirmary`
(105, 5 of the abbey interiors).

| State or transition | Requirements | Action / result |
|---|---|---|
| Cuthbert's ask | Talk to Cuthbert before `BELL_STARTED` | `complaint` and `ask`, a yes/no choice. Yes: `accept`, and `quest_start` sets `FLAG_BELL_STARTED` and offers tracking (§1.5). No: `decline`, and the ask repeats |
| Waiting | Talk to Cuthbert after the start, before `BELL_CLEAR` | `waiting` |
| The knock | A facing `OldestGrave` before `BELL_CLEAR`, with the traveler in `GraveRegion` | `knock`, a yes/no choice. Yes: `FLAG_CUTSCENE_PENDING`. No: `knock_decline`, and nothing else happens. The grave asks again |
| The scene | `CUTSCENE_BELL`, due while `FLAG_CUTSCENE_PENDING` is set and the traveler stands in `GraveRegion` before `BELL_CLEAR` | The ground heaves, and a knight's ghost rises with a bell above his head that swings. Brother Ambrose, who keeps the graves, speaks (`rising`, `book`), and the honor guard marches in from the east and closes in (`guard`). `encounter_contact` starts spawn 59 |
| The fight | The scene has played or been skipped | Victory sets `FLAG_BELL_CLEAR` (the defeat bit of spawn 59) and `FLAG_CUTSCENE_PENDING`. A defeat sets nothing: the grave asks again |
| The farewell | `CUTSCENE_BELL_FAREWELL`, due while `FLAG_CUTSCENE_PENDING` is set and the traveler stands in `GraveRegion` after `BELL_CLEAR` | It plays from the black of the battle, with no fade-in of the world between: the bell rings once as the ghost salutes, and the ghost and the bell drift north and are gone. Ambrose speaks (`farewell`) |
| Start at the grave | The farewell has played, before `BELL_STARTED` | `bell_farewell_played` starts the quest and offers tracking (§1.5). From the honor guard's fall until then `BELL_CLEAR` is set and `BELL_STARTED` is not; the fight and the farewell run on from each other, so no save falls between |
| The token | A facing `OldestGrave` after `BELL_CLEAR` | `ITEM_GRAVE_TOKEN`, once, with the chest sound and `grave_token_found`; then `grave_token_empty` |
| Ambrose and Odo | Talk to either after `BELL_CLEAR` | `ambrose_quiet` and `odo_quiet`, in place of their usual words |
| Cuthbert's thanks | Talk to Cuthbert after `BELL_CLEAR`, before `BELL_REPORTED` | Set `FLAG_BELL_REPORTED`; `reward`; the reward, whose panels show as soon as he has spoken; `substitute`; then the offer below |
| The offer | On every conversation after `BELL_REPORTED` | `thanks` on the later ones, then `recruit_offer` and a yes/no choice. Yes, with a place free: `recruit_join` and `party_recruit(NPC_CUTHBERT)`. No: `recruit_decline`. With all four places taken: `recruit_full`, which tells the traveler that he is in the infirmary. Either way the offer repeats |
| Wilfrid | Talk to Wilfrid after `BELL_REPORTED` | `wilfrid`, then, while `ITEM_MERCY_BLADE` is not owned, `wilfrid_cabinet`, the chest sound, the blade and `mercy_blade`; later `wilfrid_after` |

Cuthbert and Wilfrid answer A at up to 24 pixels ahead of the player and 10 pixels to either side.

**The scene.** Alden, Ambrose, the ghost, the bell, two skeletons and a zombie use actor rows 0, 36,
27, the drawn bell (row id 249, `BELL_ROW`), 23 and 24. The bell is a prop that `draw_cast` draws:
its facing selects its state, and it swings while it faces east. The camera is fixed on the grave.
The scene is readable with the sound off: the swing, the ghost's rise and the salute are all
drawn, and no line is needed to start the fight.

- **Objectives:** "Inspect the oldest grave", then "Report to Brother Cuthbert".
- **Marker:** `OldestGrave` before `BELL_CLEAR`, then `InfirmaryDoor` outdoors and Cuthbert at
  `CuthbertInfirmary` indoors.
- **Reward:** 18 XP per party member and 12 G, once, and the Grave Token at the grave. The Mercy Blade
  is Wilfrid's, and Alys's pendant is a purchase (§7.15).
- **The tea.** Once Cuthbert has thanked the traveler, Jerome stocks Clearbell Tea at 12 G in the
  workshop, as he does once Petra has thanked the traveler (§2.20, §4.4).
- **Invariants:** `BELL_REPORTED => BELL_CLEAR => BELL_STARTED`. A load rejects a save that
  violates either.
- **Without Cuthbert.** Every row above except the offer is the same for a traveler who never asks
  him along: the token, the blade and the pendant do not depend on him, and the fight needs no
  companion.
- **Debug starts:** `DEBUG_START_BELL_OFFER` (in the infirmary, facing Cuthbert, who has not
  asked), `BELL_GRAVE` (south of the oldest grave, facing it, the quest not asked) and
  `BELL_REPORT` (in the infirmary, the guard beaten and the quest selected), with the veteran
  party, which wins the honor guard every time (`docs/content_authoring.md#debug-starts`).

### 2.25 `QUEST_BLACK_KNIGHT` — The Black Knight

Logic: `src/quests/black_knight.cpp`, `src/logic/gatehouse.h`, `src/logic/cutscene_knight.cpp`;
words: `assets/dialog/black_knight.md`. Giver: Maud, the newest guard of Stonehaven's gatehouse, who
shows the traveler a shield that a challenger split in two and left for the next volunteer, with a
polite note. The suit of armor in the armory has stood very straight since. The giant's fall opens the
gatehouse (`stonehaven_doors_open()` is `FLAG_GIANT_DEFEATED`; before it the door shows
`gatehouse_closed`, §7.16). The armor never speaks: Maud tells what it does. The fight is a **bout**
(§6.6) on the house boards, an actorless encounter (spawn 61, §6.3), and may be tried as often as
the traveler likes.

The gatehouse is `GatehouseRoomsRegion` (149, 1 of the Stonehaven interiors, 9×8), including the
north wall. Maud stands at `MaudPost` (155, 6). `ArmorStand` (153, 1) shows the suit of armor in
the north wall until `KNIGHT_CLEAR`. `ArmoryRack` (150, 1) is the rack beside it, `ArmoryCrate`
(156, 3) is the crate of lost property, and `GateYardRack` (150, 4) is the practice rack in the yard
of the hall.

| State or transition | Requirements | Action / result |
|---|---|---|
| Maud's ask | Talk to Maud before `KNIGHT_STARTED` | `greeting`, `shield` and `ask`, a yes/no choice. Yes: `accept`, and `quest_start` sets `FLAG_KNIGHT_STARTED` and offers tracking (§1.5). No: `decline`, and the ask repeats |
| Waiting | Talk to Maud after the start, before `KNIGHT_CLEAR` | `waiting` |
| The stand | A facing `ArmorStand` | Before `KNIGHT_STARTED`: `stand_plain`, and nothing else. After it and before `KNIGHT_CLEAR`: `challenge`, a yes/no choice. Yes: `FLAG_CUTSCENE_PENDING`. No: `challenge_no` |
| The scene | `CUTSCENE_KNIGHT`, due while `FLAG_CUTSCENE_PENDING` is set and the traveler stands in the gatehouse before `KNIGHT_CLEAR` | The armor steps out of its stand, turns to the traveler, bows, draws its sword and points it, with Maud to one side (`bow`). It ends as the bout begins (`encounter_contact`, spawn 61) |
| The bout | The scene has played | The whole party against `ENEMY_GOLEM` on a house's board. Victory sets `FLAG_KNIGHT_CLEAR` (the defeat bit of spawn 61) and `FLAG_CUTSCENE_PENDING`. A loss sets nothing: Maud says `lost`, and the stand asks again |
| The scene after | `CUTSCENE_KNIGHT_DOWN`, due while `FLAG_CUTSCENE_PENDING` is set after `KNIGHT_CLEAR` | It plays from the black of the battle: the visor lifts, a wisp of blue fire rises out of the armor and goes out, and the armor is quiet (`victory`) |
| The sword | A facing `ArmorStand` after `KNIGHT_CLEAR` | `ITEM_DUELISTS_RAPIER`, once, with the chest sound and `armor_blade_found`; then `armor_blade_empty` |
| The armory | A facing `ArmoryRack` or `ArmoryCrate` | Before `KNIGHT_CLEAR`: `armory_rack_wait` or `lost_crate_wait`, and nothing is taken. After it: `ITEM_VANGUARD_LANCE` and `ITEM_TURNSHOE` (Iven's left boot, in the crate marked "Lost property") |
| Maud's thanks | Talk to Maud after `KNIGHT_CLEAR`, before `KNIGHT_REPORTED` | Set `FLAG_KNIGHT_REPORTED`; `reward`; grant `ITEM_GUARDIAN_CREST` with the chest sound and the `guardian_crest` system box, including if the debug party already has the crest; show the XP and gold panels; play `relief` and the offer below |
| The yard | A facing `GateYardRack` | Before `KNIGHT_REPORTED`: `yard_rack_wait`. After it: `ITEM_SPARRING_MACE` (the relief has come, and the rack is unchained) |
| The offer | On every conversation after `KNIGHT_REPORTED` | `thanks` on the later ones, then `recruit_offer` and a yes/no choice. Yes, with a place free: `recruit_join` and `party_recruit(NPC_MAUD)`. No: `recruit_decline`. With all four places taken: `recruit_full`, which tells the traveler that she is at the gatehouse. Either way the offer repeats |
| Dara at the gate | `FLAG_KNIGHT_REPORTED` | `NPC_DARA` leaves `DaraBank` for `DaraGate` (156, 7) in the gate hall, wandering 16 pixels up and down, and says `dara_gate` in place of her words about the marks (§2.11). The same flag places her |
| The draught | `FLAG_KNIGHT_REPORTED` | Alys stocks the Fortifying Draught as she does after The Chains Below, and adds `alys_draught_guard` when that quest is not done (§4.4) |

- **Objectives:** "Answer the armor's challenge" (`objective_armory`), then
  "Tell Maud the armor is beaten".
- **Marker:** `GatehouseDoor` outdoors, then `ArmorStand` on the north wall until `KNIGHT_CLEAR`,
  then Maud at `MaudPost`.
- **Reward:** 18 XP per party member and 12 G, once, the Guardian Crest at Maud's thanks, and the
  Duelist's Rapier, the Vanguard Lance, the Turnshoe and the Sparring Mace as finds (§7.18).
- **Invariants:** `KNIGHT_REPORTED => KNIGHT_CLEAR => KNIGHT_STARTED`. A load rejects a save that
  violates either.
- **Without Maud.** Every row above except the offer is the same for a traveler who never asks her
  along: the crest, the finds and the draught do not depend on her, and the bout needs no companion.
- **Balance.** The golem on a house board, fought as a bout (§6.6), is won 20 games in 20 by a lone
  level-5 Alden in the Hunter's Blade, Leather Jerkin and Moon Shard, and by the veteran party
  (`tools/simulate_balance.py`, Charge and Reach, 20 games, house boards). A loss costs nothing.
- **Debug starts:** `DEBUG_START_KNIGHT_OFFER` (in the gatehouse, facing Maud, who has not asked),
  `KNIGHT_STAND` (before the armor's stand, the quest taken) and `KNIGHT_REPORT` (facing Maud, the
  armor beaten), each with everything that comes before it and the veteran party
  (`docs/content_authoring.md#debug-starts`).

### 2.26 `QUEST_STOLEN_HOUR` — The Stolen Hour

Logic: `src/quests/stolen_hour.cpp`, `src/logic/stolen_hour.h`, `src/logic/cutscene_hour.cpp`; words:
`assets/dialog/stolen_hour.md`. Hesper keeps to `HesperStreet` until `FLAG_GIANT_DEFEATED`.
Afterward `BakerDoor` (92, 111) opens and she stands at `HesperBakery` (173, 2).
`ClockmakerDoor` (107, 118) opens with `FLAG_HOUR_STARTED` (§7.16). The bakery occupies
`BakerRoomsRegion` (169, 2, 8×4) in the Stonehaven interiors. `ClockmakerRoomsRegion`
(189, 1, 8×5) includes the shop's floor and north wall. Corin stays at `CorinBank` on the east bank.

| State or transition | Requirements | Action / result |
|---|---|---|
| Oven | A facing `BakeryOven` (172, 2) | `oven_stopped` and `HOUSE_TILE_OVEN_STOPPED` until `HOUR_CLEAR`, then `oven_lit` and `HOUSE_TILE_FIREPLACE_LIT` |
| Start | Talk to Hesper after the giant falls, before `HOUR_STARTED` | Set `FLAG_CUTSCENE_PENDING` for `CUTSCENE_HOUR` (`frozen_entry`, `imp_runs`). Playing or skipping calls `hour_scene_played`, which starts the quest and offers tracking (§1.5). Repeated talks give `hesper_frozen` until `HOUR_CLEAR` |
| Advice | Talk to Corin before `HOUR_CLEAR` | §2.11 before the giant falls. Afterward `corin_locked` until the bakery scene, `corin_waiting` until the key, then `corin_hint`. Advice is optional |
| Key | A facing `CorinBench` (190, 3) after `HOUR_STARTED`, before `HOUR_CLEAR` | Set `FLAG_HOUR_KEY`, play the chest sound, and show `key`. Subsequent inspections repeat the clue (`hourglass_wait`). The key works even if the party owns `ITEM_BALANCED_HOURGLASS` |
| Clocks | A facing any tile of `ClockWallRegion` (191–193, 1) | Before the key, `wall_locked` directs the player to the bench. With the key, `wall` offers three clocks and a shake. Fast and slow give `wall_wrong`. Neither a wrong answer nor cancel changes anything. After `HOUR_CLEAR`, show `wall_done` |
| Backward clock | Pick backward | `wall_right` sets `FLAG_HOUR_CLEAR` and `FLAG_CUTSCENE_PENDING` without a fight |
| Shaken wall | Pick shake | `wall_shake` sets `FLAG_CUTSCENE_PENDING` for `CUTSCENE_HOUR_FIGHT` (`fight_cousin`). Playing or skipping starts spawn 62, two goblins on the store board. Only victory sets `FLAG_HOUR_CLEAR` (its defeat bit) and queues the restoring scene |
| Restoration | Pending scene in the shop after `HOUR_CLEAR` | `CUTSCENE_HOUR_RESTORED` shows Hesper finishing her word (`hesper_finish`) on either route |
| Hourglass | A facing `CorinBench` after `HOUR_CLEAR` | `ITEM_BALANCED_HOURGLASS` once, then `hourglass_empty` |
| Cleaver | Talk to Hesper after `HOUR_CLEAR` | `hesper_clear` and `cleaver_offer` until the party owns `ITEM_CLEAVER_AXE`. Yes with 36 G or more buys it for 36 G with the price sound and `cleaver_sold`. Otherwise `cleaver_short` for insufficient funds or `cleaver_declined` for no. Once owned, `hesper_thanks` |
| Report | Talk to Corin after `HOUR_CLEAR`, before `HOUR_REPORTED` | Set `FLAG_HOUR_REPORTED`, play `corin_report`, grant `ITEM_DAWN_PENDANT` with the chest sound and `dawn_pendant` on acquisition, and show reward panels. Later, `corin_thanks` |

- **Objectives and markers.** `objective_bench` points to `CorinBench`, then `objective_clock`
  points to the middle wall clock at `ClockWallRegion.tile_at(1, 0)`. Both point to
  `ClockmakerDoor` outdoors. After `HOUR_CLEAR`, `objective_report` tracks Corin at `CorinBank`.
- **Reward:** 10 XP per party member and 8 G, once, the Dawn Pendant at Corin's thanks, the Balanced
  Hourglass as a find and the Cleaver Axe for 36 G (§4.4, §7.18).
- **Invariants.** `HOUR_REPORTED => HOUR_CLEAR => HOUR_STARTED` and `HOUR_KEY => HOUR_STARTED`.
  The key is a quest fact independent of equipment. Earlier cleared saves remain valid (§1).
- **Both ways out.** The riddle and the fight give the same restoring scene, and everything after it
  is the same: the glass, the cleaver, the pendant and the pay (tested in `stolen_hour`).
- **Debug starts:** `DEBUG_START_HOUR_BAKERY` (in the bakery, facing Hesper, who has not asked),
  `HOUR_CLOCKS` (at the wall with the key) and `HOUR_REPORT` (on the east bank,
  facing Corin, with the hour restored), each with the veteran party.

### 2.27 `QUEST_GHOST_SHIP` — The Ghost Ship

Logic: `src/quests/ghost_ship.cpp`, `src/logic/headland.h`, `src/logic/cutscene_ship.cpp`; words:
`assets/dialog/ghost_ship.md`. Pell carries the post in Stonehaven. He needs a carrier to collect
the lost crew's letters. The captain and crew never speak.

The headland lies east of the road past the bridge, in `AREA_OUTDOOR`. A path leads from the road to
`HutDoor` (97, 39), a hut that the lost crew used for a galley (its room `HutRoomsRegion` shares the
village interiors, with `HutStove` at (146, 3)), past `LookoutChest` (109, 40) on a crag with a clear
view down the shore, to the shore itself: `ShipRegion` (118–122, 39–43), with the fight's catalog
place `ShipSite` (120, 41) and the captain's compass on the mooring stump `ShipCompass` (121, 41).
`FarChest` (122, 48) lies at the far end of the path.

| State or transition | Requirements | Action / result |
|---|---|---|
| Offer | Talk to Pell before `SHIP_STARTED` | Before the giant falls, §2.11 or `shorter_road::pell` after `FLAG_SEAL_MAP_READ`. After the giant falls, `letter` and `ask`. No plays `decline` and leaves the offer open. Yes plays `accept`, sets `FLAG_SHIP_STARTED` through `quest_start`, and offers tracking (§1.5) |
| Reminder | Talk to Pell during the investigation | `waiting` before `SHIP_SIGNAL`, then `reminder` until `SHIP_CLEAR` |
| Galley | A facing `HutStove` before `SHIP_CLEAR` | `hearth_ember_wait` before acceptance. Afterward `stove` sets `FLAG_SHIP_SIGNAL` and shows the code on every inspection |
| Mooring stump | A facing `ShipCompass` before `SHIP_CLEAR` | `lunar_dial_wait` before acceptance, then `signal_needed` until the clue is read. With the clue and no encounter pending, `signal` offers three knocks. One gives `water`, three give `danger`, and B cancels. All leave the signal available |
| Mail call | Two knocks | Play two step sounds and set `FLAG_CUTSCENE_PENDING`. Entering `ShipRegion` alone is safe. `CUTSCENE_SHIP` shows the crew advancing through the fog (`shore`, `attack`). Playing or skipping starts spawn 63 |
| Fight | Spawn 63 | A ghost and two skeletons on the meadow and riverbank boards. Only victory sets `FLAG_SHIP_CLEAR` (the defeat bit) and `FLAG_CUTSCENE_PENDING` |
| Handover | Pending scene on the shore after `SHIP_CLEAR` | In `CUTSCENE_SHIP_FAREWELL` the captain delivers the letters (`handover`) before the crew leaves (`farewell`). Possession of the letters follows from `SHIP_CLEAR && !SHIP_REPORTED`, including when skipped |
| Finds | A facing `ShipCompass` or `HutStove` after `SHIP_CLEAR` | `ITEM_LUNAR_DIAL` and `ITEM_HEARTH_EMBER`, each once. Owning either item early cannot block the signals |
| Chests | A facing `LookoutChest` or `FarChest` | `ITEM_CRAG_BOW` and `ITEM_HERMITS_COIN`, for any traveler, with no quest and no gold (§7.18) |
| Report | Talk to Pell after `SHIP_CLEAR`, before `SHIP_REPORTED` | Set `FLAG_SHIP_REPORTED`, play `report`, and show the reward panels. Later, `thanks` |

- **Objectives and markers.** `objective_stove` points to `HutDoor` outside and `HutStove` inside.
  After `SHIP_SIGNAL`, `objective_headland` points to `ShipCompass`. After `SHIP_CLEAR`,
  `objective_report` tracks Pell at `PellStreet`.
- **Reward:** 20 XP per party member and 15 G, once, and the compass and the stove's ember as finds.
  The chests hold the Crag Bow and the Hermit's Coin (§7.18).
- **Invariants.** `SHIP_REPORTED => SHIP_CLEAR => SHIP_STARTED` and `SHIP_SIGNAL => SHIP_STARTED`.
  Earlier cleared saves remain valid (§1).
- **Without a companion.** The fight is the hardest of the three: a ghost with two skeletons wins
  against a lone level-5 Alden with no equipment 0 games in 20, and in the Hunter's Blade, Leather
  Jerkin and Moon Shard 6 in 20 (a lone level-8 Alden, 9 in 20). Alden and Garrick at level 5 in the
  veteran gear (Cleaver Axe, Guardian Crest and Balanced Hourglass for Garrick) win 20 in 20, and a
  level-8 Alden with Maud at level 6 wins 20 in 20 (`tools/simulate_balance.py`, Charge and Reach,
  house boards by default, 20 games). After reloading a pre-fight save, repeat the signal at the stump.
- **Debug starts:** `DEBUG_START_SHIP_OFFER` (on the street, facing Pell, who has not asked),
  `SHIP_SHORE` (at the stump with the signal learned) and `SHIP_REPORT` (facing Pell, the
  ghost beaten), each with the veteran party.

### 2.28 `QUEST_FAMILIAR` — The Wizard's Familiar

Logic: `src/quests/wizards_familiar.cpp`, `src/logic/cutscene_familiar.cpp`, `FamiliarEnemies` in
`src/logic/area_village.h`; words: `assets/dialog/wizards_familiar.md`. It begins after the pie
(`FLAG_PIE`, §2.18), from Malrec's own place of custody. Malrec is `NPC_HOODED_FIGURE`. The rat and
the two it calls never speak. The quest has no giver to find: the traveler is simply visiting.
The fight is an actorless encounter on the house boards (§6.3), so the quest adds no NPC identity and
no map object. Neither custody blocks it, and neither is changed.

| State or transition | Requirements | Action / result |
|---|---|---|
| Visit | Talk to Malrec after `FLAG_PIE`, before `FAMILIAR_STARTED`, at the abbey (`MalrecAbbey`) or through the bars of the undercroft (`MalrecBars`) | `warning` in place of his usual remarks (§2.18), then set `FLAG_CUTSCENE_PENDING` |
| The sneeze | `CUTSCENE_FAMILIAR_ESCAPE`, pending in the abbey within two tiles of `MalrecAbbey`, or in the undercroft | A rat in a tiny crown blinks in beside Malrec, sneezes and bolts west while Alden looks after it (`bolted`). Playing or skipping calls `familiar_escape_played`, which starts the quest (`FLAG_FAMILIAR_STARTED`). The undercroft cannot be saved in, so nothing is saved there |
| Waiting | Talk to Malrec after the start, before `FAMILIAR_REPORTED` | `waiting` |
| The squeaks | In the hall of Eliza's house (`RatHall`) after the start, before `FAMILIAR_CLEAR` | `SFX_BAT_SQUEAK`, once when the traveler stands on the hall's marked tile (the same transient `RAT_HEARD` bit as the opening's scrape) |
| The nest | The traveler steps into Eliza's bedroom (`RatWreck`, then `ElizaBedroomRegion`) after the start, before `FAMILIAR_CLEAR`, and no encounter is pending | `FLAG_CUTSCENE_PENDING`. `CUTSCENE_FAMILIAR_NEST` frames the bedroom as the rat rampage did: Alden walks in (`nest`), the rat in its crown sneezes (`sneeze`), two Giant Rats come out of puffs of smoke on each side of it and it hides behind them (`summoned`). Playing or skipping starts spawn 64 |
| The fight | Spawn 64 | Three `ENEMY_GIANT_RAT`s on the house boards. Victory sets `FLAG_FAMILIAR_CLEAR` (its defeat bit) and `FLAG_CUTSCENE_PENDING`. A defeat sets nothing: the nest scene plays again |
| After | `CUTSCENE_FAMILIAR_AFTER`, pending in the bedroom after `FAMILIAR_CLEAR` | Alden steps up to the rat, which sneezes once and curls up in the plant pot (`beaten`). It records nothing |
| Eliza's home | Talk to Eliza after `FAMILIAR_CLEAR`, before `FAMILIAR_REPORTED` | `eliza_rat` and `eliza_ask`. Yes: `eliza_keeps`; set `FLAG_FAMILIAR_ELIZA` and `FAMILIAR_REPORTED`; the reward. No: `eliza_declines`, and the question repeats |
| Malrec's home | Talk to Malrec after `FAMILIAR_CLEAR`, before `FAMILIAR_REPORTED` | `malrec_return_abbey` or `malrec_return_keep` by custody; set `FAMILIAR_REPORTED`; the reward |
| After | Talk to Malrec or Eliza after `FAMILIAR_REPORTED` | Malrec: `malrec_home_*` or `malrec_eliza_*` by custody and by where the rat lives. Eliza after she kept it: `eliza_crumb` |

- **Objectives and markers.** `objective_follow` points to `ElizaDoor` outside and `RatNest` inside.
  After `FAMILIAR_CLEAR`, `objective_home` tracks Eliza at `ElizaAtAlden` (or `AldenDoor` outside).
  Malrec is not marked, because the traveler already knows where he is.
- **Reward:** 6 XP per party member and no gold, once, when the rat has a home (either home).
  The panels show through `story_show_rewards()`.
- **Invariants.** `FAMILIAR_STARTED => FLAG_PIE`, `FAMILIAR_CLEAR => FAMILIAR_STARTED`,
  `FAMILIAR_REPORTED => FAMILIAR_CLEAR` and `FAMILIAR_ELIZA => FAMILIAR_REPORTED`. A traveler who
  never visits Malrec after the pie loses nothing: the ending, the dragon's defeat and the broken
  circle are as they were, and the quest is optional.
- **Debug starts:** `DEBUG_START_FAMILIAR_ABBEY` and `FAMILIAR_KEEP` (facing Malrec after the pie),
  `FAMILIAR_NEST` (the squeaks heard, on the way to the bedroom) and `FAMILIAR_HOME` (the rats
  beaten, beside Eliza at Alden's house), each with the veteran party.

### 2.29 `QUEST_VANISHING_ACT` — The Vanishing Act

Logic: `src/quests/vanishing_act.cpp`, `src/logic/vanishing_act.h`, `src/logic/trade_board.cpp`,
`src/logic/area_old_fold.h`, `src/logic/area_hall_of_cabinets.h`, and
`src/logic/cutscene_vanishing.cpp`; words: `assets/dialog/vanishing_act.md`. It waits for
nothing in the story: it is open from a new game on, and hard for an early traveler, who may put it
off. Pettifer, a showman, has taken Agnes the weaver because
her cloth carries the rose of Rosalind, the assistant who vanished from his act thirty years ago.
Agnes is Rosalind. His hat trades its wearer, and anyone he holds, with a creature or a thing
somewhere else, and every trade leaves something standing where they stood.

**The gate.** Every place on the trail stands in the world from a new game on, and a traveler may
find any of them first. None lets anyone in or on until the quest has reached the weaver's house,
where Agnes left a silk rose torn from Pettifer's coat. His doors and practice hats answer
only to someone who carries it (`rose_carried()`, `FLAG_ROSE_HOUSE`). Before that the old fold's
hatch says `fold_door`, a hat says `hat_quiet`, a scarecrow of the islets says `scarecrow_quiet`,
the Hall's door says `hall_shut`, and the field and the green
hold no scene. The Hall also wants the brass rose of the bridge's guard.

| State or transition | Requirements | Action / result |
|---|---|---|
| Hearing of it | `rose_rumor` before `ROSE_HOUSE`: Greta, Maren, and Eliza (only before `ROSE_STARTED`, and the last two only after `TROUBLE_REPORTED`, when the bridge out of the village is open), Dunn, Pell, Hesper, Iven, Simeon, Tessa, Lowen, Piers, Malrec in custody, or the notice at Town Hall | The speaker's own beat follows what else they say. The first one starts the quest through `quest_start`, which offers tracking (§1.5). Dunn, Pell, Hesper, Iven, Tessa, Lowen, Piers, and Malrec speak of it only once their own business with the traveler allows (their quests' later lines) |
| Finding it | A facing `LoomStool` (64, 104) in the western field, or `RoseBridgeFigure` (36, 87) by the abbey bridge | `stool` or `bridge_figure_quiet`, and the quest starts the same way. The stool is gone after `ROSE_REPORTED` |
| Voss | Talk to Voss at home between `ROSE_STARTED` and `ROSE_AGNES` | `voss`: the showman of thirty years ago |
| The door | A facing `WeaverDoor` (84, 85) | `door`; the quest starts if it has not; `FLAG_CUTSCENE_PENDING`; and the traveler is inside. After `ROSE_HOUSE` it is an ordinary house door |
| The house | `CUTSCENE_ROSE_HOUSE` | Without a word: the room from the inside with a still figure at the loom, the bolted door breaking in, and Alden picking up a silk rose beside a scarecrow. Afterward set `FLAG_ROSE_HOUSE`, with the chest sound and `silk_rose`. The debris at `WeaverDoorWreck` (234, 6) stays until `ROSE_REPORTED` |
| Clues in the house | A facing `WeaverLoom`, `WeaverBasket`, or `WeaverSupper` | `scarecrow` (its tag names the western field), `basket` (the silk mask), and `supper`. After `ROSE_REPORTED`, a stool stands at the loom, and the others say `basket_after` and `supper_after` |
| The western field | Stand in `RoseFieldRegion` (61, 102, 7x5) after `ROSE_HOUSE`, before `ROSE_FIELD_CLEAR` | `CUTSCENE_ROSE_FIELD`, laid out to face the side that Alden comes from: Pettifer and Agnes argue, she sends him to the old sheepfold, and he trades the two of them for two wolves. Encounter 132 follows. Victory sets `ROSE_FIELD_CLEAR`. A defeat sets nothing, and the scene plays again |
| The old fold | A hatch, `OldFoldEntrance` (77, 67), at the back of a broken sheep pen; it opens onto a ladder after `ROSE_HOUSE` | The cellar's board (§7.21), then `FoldPoster`: `poster`, and before `ROSE_FOLD`, `CUTSCENE_ROSE_ACT`, then `poster_back` and `ROSE_FOLD`. Read again, it shows both sides |
| The islets | The board on the river northeast of Stonehaven (§7.21), working after `ROSE_HOUSE` | A facing `RiverNote` (126, 67): `river_note` and `ROSE_RIVER` |
| The bridge's guard | `rose_trail_read()`: `ROSE_FIELD_CLEAR && ROSE_FOLD && ROSE_RIVER`. The fold and the islets come in either order | Encounter 133 stands at `RoseBridgeGuard` (38, 87), beside the road, and the scarecrow's note reads `bridge_figure`. Victory sets `ROSE_BRIDGE_CLEAR`, with the chest sound and `brass_rose` |
| The Hall of Cabinets | `HallOfCabinetsEntrance` (53, 122) after `ROSE_BRIDGE_CLEAR` | The first board, the creature (encounter 134), and the second board (§7.21). `CUTSCENE_ROSE_AGNES`: Agnes is found, and Pettifer takes her to the fair green, leaving a scarecrow at `HallAgnes` (28, 6) that stays. The rose opens a door in the back wall, and the scene leaves Alden facing it: `HallWayOut` (28, 3), which leads straight outside |
| The fair green | Stand in `FairGreenRegion` (115, 120, 5x4) after `ROSE_AGNES`, before `ROSE_REPORTED` | `CUTSCENE_ROSE_FINALE`: Agnes takes her name back before the town. Encounter 135 follows, and its victory plays `CUTSCENE_ROSE_AFTER` at once. A defeat sets nothing, and the scene plays again |
| The end | `CUTSCENE_ROSE_AFTER` played or skipped | Set `ROSE_REPORTED`; grant `ITEM_SHOWMANS_HAT` with the chest sound and `showmans_hat`; show the reward panels |
| Agnes at home | Talk to Agnes after `ROSE_REPORTED` | `home` and `home_rose` |
| Pettifer | Talk to him, or a facing `PettiferBars` (9, 23), after `ROSE_REPORTED` | `cellmates` first while Malrec shares the cell (`CIRCLE_BROKEN && !ABBEY_CUSTODY`), then `pettifer_cell` and `pettifer_cell_again` |

- **Showing.** The scenes and the things to read carry the clues. Alden does not say what the player
  has just seen, and an item's own notice is the only word about finding it.
- **Continuity.** Each scene leaves the traveler where its last picture has him
  (`cutscene_leave_player`), played or skipped.
- **Objectives and markers.** The weaver's door, the field, the poster in the cellar, the river's
  note, the bridge's guard, Agnes's place in the hall, and the green, in that order. The marker of a
  place inside a dungeon stands at its entrance outdoors.
- **Reward:** 40 XP per party member and 60 G, once, and the Showman's Hat (§4.1).
- **Invariants.** `ROSE_HOUSE => ROSE_STARTED`, each of
  `ROSE_FIELD_CLEAR`, `ROSE_FOLD`, and `ROSE_RIVER` `=> ROSE_HOUSE`, `ROSE_BRIDGE_CLEAR =>` all three,
  and then `ROSE_REPORTED => ROSE_FINALE_CLEAR => ROSE_AGNES => ROSE_HALL_TWO => ROSE_HALL_CLEAR =>
  ROSE_HALL_ONE => ROSE_BRIDGE_CLEAR`. A load rejects a save that violates any of them.
- **Balance.** The fights are meant for the middle of the game. Win rates for a careful player, from
  `tools/simulate_balance.py --games 4 --nodes 8000` as a mean over every class pair, on each
  fight's own boards. Alden has the Hunter's Blade and the Leather Jerkin, and the Moon Shard when
  he is alone. "Together" is Alden at level 5 with Garrick at level 3, and "alone" is Alden at the
  level given. A defeat is a Game Over, as in any fight, and the last save is as it was. The Hall
  allows no saving, so one there costs the first board as well.

  | Encounter | Group | Together | Alone, level 6 | Alone, level 8 |
  |---|---|---:|---:|---:|
  | 132, the field | 2 Wolf | 100% | 86% | 99% |
  | 133, the bridge | Gargoyle, Snake | 100% | 52% | 79% |
  | 134, the hall | Manticore, Mushroom | 100% | 71% | 87% |
  | 135, the green | Pettifer, Wolf, Giant Spider | 100% | 49% | 70% |

  The veteran party of the debug starts wins every fight easily: 199 games in 200 or better, even
  for a player who looks at only 30 positions a choice.
- **Debug starts:** `DEBUG_START_ROSE_DOOR`, `ROSE_FIELD`, `OLD_FOLD`, `ROSE_RIVER`, `ROSE_BRIDGE`,
  `HALL_OF_CABINETS`, `ROSE_HALL_TWO`, and `ROSE_GREEN`, each with everything before it and the
  veteran party (`docs/content_authoring.md#debug-starts`).

### 2.30 `QUEST_UNBEATABLE` — The Unbeatable Sir Bertram

Logic: `src/quests/unbeatable.cpp`, `src/logic/unbeatable.h`, `src/logic/march_board.cpp`, the four
headers `src/logic/area_{tarn,tor,crag,strand}_cave.h`, and `src/logic/cutscene_unbeatable.cpp`;
words: `assets/dialog/unbeatable.md`. It waits for nothing in the story. Sir Bertram has never won a
fight. His coat turns aside one blow that would finish him, and then it tears, and his sister Linnet
follows him in a gray hood, sews it up, and is gone before he wakes.

**The gate.** All four caves stand open from a new game on. A jet of steam or wind fills the first
passage of each, and only Sir Bertram can stand in one (§7.22). He is in the three caves once he has
asked for help (`BERTRAM_HIRED`), and in the Strand's, with Linnet, after `BERTRAM_LINNET`.

| State or transition | Requirements | Action / result |
|---|---|---|
| Hearing of it | `bertram_rumor` before `BERTRAM_STARTED`: Brother Linus, Dunn in the carriers' hall, or Bram after `TROUBLE_REPORTED`, except while he speaks of the mine or of Venlor | The speaker's own beat follows what else they say, and starts the quest |
| Reading of it | A facing `StonehavenBallad` (216, 10) or `VillageBallad` (61, 4), a portrait in each inn, or a plaque: `TarnPlaque` (13, 58), `TorPlaque` (65, 27), or `CragPlaque` (7, 89) | The ballad's title, its three verses, and `ballad_torn`; or the plaque. The quest starts |
| Greta | Talk to Greta or face her counter | `greta_mop` before `BERTRAM_STARTED`. `greta_waiting`, which names his room, from the third piece of gear until `BERTRAM_THREAD` |
| His story | Talk to Sir Bertram at the inn before `BERTRAM_HIRED` | `CUTSCENE_BERTRAM_TALE`: he beats a mop, Pell brings news of the Beast, and he sends for his helmet, shield, and sword. The quest starts if it has not, and `BERTRAM_HIRED` is set |
| A site | The board of the cave (§7.22), in any order of the three | Standing on its goal sets `_OPEN`, and the creatures beyond appear. Victory sets `_CLEAR` and plays `CUTSCENE_BERTRAM_FALL` at once |
| The fall | `CUTSCENE_BERTRAM_FALL` | The gear's notice, his version of the fight, and then the fight as it was. The coat takes the last blow and tears. A gray figure comes for the coat, and then for him, and he wakes alone and says that he won. At the first site found something flashes in her hand, at the second she drags him off, and at the third it is a needle, whatever the order. After the first two she is seen outside, leaving |
| His room | A facing `BertramBasket` (208, 8) in the inn once `bertram_gear_found()` | `basket`, and `BERTRAM_THREAD`. A stool stands there before, and it answers nothing |
| The red thread | `BERTRAM_THREAD && !BERTRAM_LINNET` | `TILE_THREAD` shows at 23 points named `Thread...`, from `ThreadInn` (83, 112) through the town to `ThreadGate` (94, 76), up the road to `ThreadBridge` (91, 48), and by `ThreadRoad` (100, 42) and `ThreadCoast` (110, 51) to `ThreadShore` (114, 54). Each is at most six columns and five rows from the one before it |
| The shore | Stand in `StrandShoreRegion` (115, 57, 5x5) in that state | `CUTSCENE_BERTRAM_LUNCH`: the hood comes down, and Linnet goes in after her brother. Sets `BERTRAM_LINNET` |
| The den | Stand in `StrandDenRegion` (3, 1, 10x5) after `BERTRAM_STRAND_OPEN` | `CUTSCENE_BERTRAM_VERSE`: the Beast knocks him out of his coat, Linnet hits it with a pot lid, and he hears what the coat has been doing for him, and stands in front of her in his shirt. Encounter 139 follows. A defeat sets nothing, and the scene plays again |
| The plaque | Victory in encounter 139 | `CUTSCENE_BERTRAM_STORY`: the Beast gets up once more, and he hits it with his own plaque |
| The true version | Talk to Sir Bertram or Linnet at the inn after `BERTRAM_STRAND_CLEAR` | `CUTSCENE_BERTRAM_TRUTH`. Then set `BERTRAM_REPORTED`; grant `ITEM_HEROS_COAT` with the chest sound and `heros_coat`; show the reward panels |
| Afterward | `BERTRAM_REPORTED` | `table_bertram` and `table_linnet` at their table, `basket_after`, the corrected plaques (`plaque_*_after`), and the ballad's last verse (`ballad_last`). The den's plaque says `plaque_beast_after` from `BERTRAM_STRAND_CLEAR` |

- **The coat.** In every fall the seams burst and the coat comes off him, and the gray figure goes to
  the coat before she goes to him. On the shore Linnet says that it stops the blow that would have
  finished him, and in the den she calls out that it is torn and cannot save him this time.
- **He believes it.** He does not lie. His versions admit that he does not recall the middle. After
  each fall he wakes unhurt, looks round for the creature, finds none, and says that he won
  (`scene_woke_*`). Linnet says on the shore that he really thinks so. He learns the truth in the den,
  and stands in front of her without the coat.
- **Showing.** Nobody remarks on the red seams, the noses, or who the gray figure is before the hood
  comes down.
- **Continuity.** Each scene leaves the traveler where its last picture has him, played or skipped.
- **Objectives and markers.** Sir Bertram's table, the first site not yet cleared in the order Tarn,
  Tor, Crag, his basket, the thread, the Strand's cave, the den, and the table again. For the table and
  the basket, the marker is `StonehavenInnDoor` outdoors. The thread's marker keeps no state: it is the
  piece after the one nearest to the traveler, and the first piece while he is indoors
  (`bertram_thread_marker`).
- **Reward:** 40 XP per party member and 60 G, once, and the Hero's Coat (§4.1).
- **Invariants.** `BERTRAM_HIRED => BERTRAM_STARTED`; each site's `_OPEN => BERTRAM_HIRED` and its
  `_CLEAR => _OPEN`; `BERTRAM_THREAD =>` all three `_CLEAR`; and then `BERTRAM_REPORTED =>
  BERTRAM_STRAND_CLEAR => BERTRAM_STRAND_OPEN => BERTRAM_LINNET => BERTRAM_THREAD`. A load rejects a
  save that violates any of them.
- **Balance.** Middle-of-the-game fights, with win rates measured as in §2.29 at 4,000 positions a
  choice.

  | Encounter | Group | Together | Alone, level 6 | Alone, level 8 |
  |---|---|---:|---:|---:|
  | 136, the Tarn | 3 Slime | 100% | 85% | 98% |
  | 137, the Tor | Brute, Giant Bat | 100% | 94% | 100% |
  | 138, the Crag | 2 Giant Spider, Giant Bat | 100% | 83% | 96% |
  | 139, the Strand | Manticore, Wolf | 100% | 72% | 85% |

  The veteran party of the debug starts wins 40 of 40 of each at 30, 120, 480, and 4,000 positions a
  choice.
- **Debug starts:** `DEBUG_START_BERTRAM_INN`, `_TARN`, `_TOR`, `_CRAG`, `_ROOM`, `_SHORE`, `_STRAND`,
  `_BEAST`, and `_TRUTH`, each with everything before it and the veteran party
  (`docs/content_authoring.md#debug-starts`).

### 2.31 `QUEST_BACKWARD_BURGLAR` — The Backward Burglar

Logic: `src/quests/backward_burglar.cpp`, `src/logic/backward_burglar.h`, `src/logic/lock_board.cpp`,
the four headers `src/logic/area_{mill_cellar,lake_store,quarry_store,granary_vault}.h`, and
`src/logic/cutscene_burglar.cpp`; words: `assets/dialog/backward_burglar.md`. It waits for nothing in
the story. In the flood winter, nine years ago, the town put what it had in the Keep's strongroom.
Osbert, the treasurer, emptied it in a cloak that hides him until he is right behind you. The Old
Garrison was on the door, and took the blame. He hid everything in four stores behind locks that Bess's
husband made, and has fed the town free grain with its own gold since. She found her husband's drawings
this spring, and has been giving things back, one house a night.

**The gate.** Every store stands in the world from a new game on. The doors of the mill and the lake
want the brass key, the quarry's wants the key that Bess hands over, and she unlocks the granary
herself. A shut door shows a wren over its keyhole, and facing it starts the quest.

| State or transition | Requirements | Action / result |
|---|---|---|
| Hearing of it | `BURGLAR_HEARD` clear: talk to Osbert in the square, to Pell, or to Greta once `BERTRAM_STARTED`; or face `TownHallNotice`. Lowen tells of his bell until `BURGLAR_LAKE_OPEN` | The speaker's own beat follows what else they say. Sets `BURGLAR_HEARD`, and starts the quest |
| A shut door | Face `MillHatch` (52, 93), `LakeStoreDoor` (65, 76), or `QuarryStoreDoor` (19, 67) without its key | `door_shut`, or `door_quarry_key` with the brass key. Starts the quest, whose marker is then Osbert |
| The boot | Talk to Voss once he has been met or the quest has started | `voss_boot`, and `CUTSCENE_BURGLAR_VISIT`: he snores while a small dark shape leaves a boot, tucks him in, and drops something bright, and in the morning he shakes flour out of the boot. With Voss in the party, it plays on coming into his rooms. Then `voss_boot_after`, which tells of the strongroom, Iven's receipts, the flour, and where the mill stood; and `voss_flour` again until the mill is open |
| The key | `BurglarKey` (97, 5) in his rooms after `BURGLAR_VISIT` | `brass_key`, and `BURGLAR_KEY` |
| A store | The locks of the mill and the lake (§7.23), in either order | Walking through sets `_OPEN`. The shelf and the tally on the back wall say what was there, and which store is next. Reading the tally sets `BURGLAR_TALLY` or `BURGLAR_LAKE_TALLY`, which finishes the store |
| The creatures | In each store beyond its lock (spawns 140, 141, and 143) | Osbert leaves food for them so that they guard the store. They stand at his torn sack and chase the traveler at half his speed. He can fight them or run round them: nothing in the quest asks for the fight, and no marker points at them |
| Bess | At each place that she has just left, or is just leaving | `bess_mill`, `bess_lake`, and `bess_street`: she is resting her knees |
| The plan | Talk to Iven in his office after both tallies | `iven_plan`, and `BURGLAR_PLAN`. Before then he has receipts for the boot and the bell |
| The watch | Stand in `StakeoutRegion` (81, 102, 4x3) | `CUTSCENE_BURGLAR_WATCH`: Bess comes out of her door with a basket, and Iven and Voss wish her a good evening. She lets herself into the cooper's, comes out, and goes home. "Quiet night." |
| Dinner time | Stand in `HandcartRoadRegion` (67, 85, 5x6) after `BURGLAR_WATCHED` | `CUTSCENE_BURGLAR_DINNER`: every bundle in the cart has a name on it. A sack of meat lands beside her, somebody in a cloak is there for a moment, and encounter 142 follows. `CUTSCENE_BURGLAR_CART` then asks the traveler to tea |
| Tea | Talk to Bess in her kitchen, behind `WidowDoor` (85, 102) | `bess_kitchen`: why she does it, and the quarry's key. Her parcels and the four drawings stand along the wall |
| The quarry | Its lock | `QuarryLedger` (5, 1): `ledger`, and `CUTSCENE_BURGLAR_FLOOD`: Iven and Voss guard the strongroom, Osbert empties it behind them, blames them for it in the morning, dismisses them, and takes their spears, and then gives away grain. It can be read whether or not encounter 143 has been fought |
| The granary | `GranaryDoor` (103, 83) after `BURGLAR_LEDGER` | `bess_granary`. The third sack comes aside onto a trapdoor, and she goes round to the far side of the locks |
| The last room | Stand in `VaultRoomRegion` (10, 1, 9x6) after `BURGLAR_GRANARY_OPEN` | `CUTSCENE_BURGLAR_PAID`: Osbert counts out the traveler's 50 G until Bess says hello. The hood goes up, and he is behind them. Encounter 144 follows. A defeat sets nothing, and the scene plays again |
| Caught | Victory in encounter 144 | `CUTSCENE_BURGLAR_CAUGHT`: Voss comes to take him to a cell, Bess has him take everything home first, and she has the cloak off the floor |
| The rounds | Talk to Bess at `OsbertSquare` after `BURGLAR_OSBERT_CLEAR` | `CUTSCENE_BURGLAR_ROUNDS`: Osbert wheels everything home, door by door, Voss leads him off to his cell from the last one, and what is left in the barrow is on nobody's list. Then set `BURGLAR_REPORTED`; grant `ITEM_BURGLARS_CLOAK` with the chest sound and `burglars_cloak`; show the reward panels |
| Afterward | `BURGLAR_REPORTED` | Osbert is in the cell beside Pettifer's (`osbert_cell`), Bess keeps the grain (`bess_after`), Voss has read the new notice twice (`voss_after`), Iven has written four hundred receipts (`iven_after`), and somebody has drawn wrens on the square's sack and the kitchen wall |

- **Showing.** Nobody says who the burglar is before the handcart. The clues are flour in a boot and
  waterweed in a bell; Bess, who is at each store before the traveler; and the wren of her husband's
  locks on the doors, the key, and her door frame. The same sheaf is on Osbert's gift of grain, on the
  sacks in the stores, and on the granary's door.
- **Said plainly.** Osbert says that the burglar leaves things behind. Voss tells of the robbery and who
  was blamed; the tallies say that meat is left to keep people out; Iven says that the stores held what
  was stolen, and that the burglar gives it back; Bess says that she is the burglar, and that she does
  not know who hid it all; and the ledger has Osbert's name on it.
- **The journal** says only what has been shown. Lowen's bell is in it after `BURGLAR_BELL`, and the lake
  after the bell or the mill's tally.
- **Beliefs.** Osbert pays for the burglar because she is emptying his stores, and he says so to nobody.
  Iven and Voss look for a stranger, and Bess lives in the end house. Voss never thought that the
  garrison did it, and cannot say who did.
- **Continuity.** Each scene leaves the traveler where its last picture has him, played or skipped, and
  Bess leaves the pool with her handcart and with the wheelbarrow (`npc_leave_scene`).
- **Objectives and markers.** Osbert, Voss, the key, the mill, the tally on its back wall, the lake and
  its tally, Iven, the barrels, the handcart, the kitchen, the quarry, the granary, the vault, and the
  square. Indoors each has the door's marker outdoors. The announcement names the objective, so
  `BURGLAR_HEARD` is set before `quest_start`.
- **Reward:** 40 XP per party member and 60 G, once, and the Burglar's Cloak (§4.1). Osbert's 50 G is
  never paid.
- **Invariants.** `BURGLAR_HEARD => BURGLAR_STARTED`; then each flag of §1.4 requires those that its row
  names. A load rejects a save that violates any of them.
- **Balance.** Middle-of-the-game fights, with win rates measured as in §2.29 at 4,000 positions a
  choice.

  | Encounter | Group | Together | Alone, level 6 | Alone, level 8 |
  |---|---|---:|---:|---:|
  | 140, the mill | 2 Giant Rat, Giant Beetle | 100% | 64% | 96% |
  | 141, the lake | 2 Slime, Snake | 100% | 70% | 95% |
  | 142, the west road | Brute, Goblin | 100% | 69% | 85% |
  | 143, the quarry | 2 Giant Beetle, Giant Bat | 100% | 50% | 77% |
  | 144, the last store | Osbert, 2 Giant Rat | 100% | 74% | 89% |

  The veteran party of the debug starts wins 60 of 60 of each at 30, 120, 480, and 4,000 positions a
  choice.
- **Debug starts:** `DEBUG_START_BURGLAR_BOOT`, `_MILL`, `_LAKE`, `_WATCH`, `_CART`, `_KITCHEN`,
  `_QUARRY`, `_GRANARY`, `_LOCK`, `_LOCK_TWO`, `_OSBERT`, and `_ROUNDS`, each with everything before it
  and the veteran party (`docs/content_authoring.md#debug-starts`).

## 3. NPC conversations and signs

| Target | Result |
|---|---|
| Eliza | §2.3 |
| Bram | Until `FLAG_RAT_REPORTED`, says that he cannot let anyone pass (`bram::blocked`); after `FLAG_RAT_DEFEATED`, Alden answers that he has fought one of the creatures (`bram::rat_reply`). Then §2.5 and §2.6. After the king falls, §2.16 takes priority |
| Garrick | §2.6 |
| Brenna | §2.7 |
| Nessa, Jory | §2.8 |
| Tobin, Hale | Three lines each by the state of Clear the Mine (§2.7). Hale adds the cart story when pending (§7.10), and after them gives The Chains Below (§2.19). Tobin also answers a traveler sent by Ulf (§2.9) |
| `QuarryHoist` | §2.19 |
| Ulf | §2.9 |
| Edda | §2.11, then §2.10 |
| Osbert, Bess | §2.31. Osbert in his cell answers from `OsbertBars` (7, 21) as well |
| Iven | §2.13. The watch comes first when he has one to propose, and his receipts follow what else he says (§2.31) |
| `MillStone`, `MillWheel`, `OsbertSacks` | What is left of the mill west of Stonehaven, and the free grain in the square (§2.31) |
| Joss, Hesper, Lowen, Pell, Dara, Corin | §2.11. Before Bram's request, a few words (the same beats), and nothing is learned. Lowen and Pell tell of the burglar after them (§2.31) |
| Voss | §6.5. The boot comes before anything else that he has to say, and after §2.31 `voss_after` replaces his usual words at home |
| Nim, Orrin | A few words each (`dialog::stonehaven::nim`, `orrin`), with no state changes. Nim marks his barrels to identify his work. Orrin has spent three years writing about the bushel for his history of weights and measures |
| Alys, the apothecary counter | The apothecary (§4.4) |
| Maren, the shop counter | The shop (§4.4) |
| Corwin, the inn counter, the inn's beds | The inn (§4.4) |
| Greta, `StonehavenInnCounter`, and the beds of her inn | Stonehaven's inn (§4.4) |
| `AldenBed`, `GuestBed` | A free night's sleep (§4.4) |
| Isolde | §2.21. Her usual words (`dialog::inn::isolde`) come before the Moon Hunt's ask, and speak of the open bridge after `TROUBLE_REPORTED`. After the Moon Hunt and Garrick's return she offers to travel (§5.1) |
| Odile | A few words (`dialog::inn::odile`); no state changes, except that Odile, asked about the marks while `READER_STARTED` is set and `READER_REPORTED` is not, names Edda (§2.11). Odile speaks of a shrine near the village whose writing ordinary light would not show |
| `InnMendingBox`, Fenn | Inspecting the box sets visit bit 0 in `AREA_VILLAGE_INTERIORS`, and gives `ITEM_SPLIT_BUTTON` once (§7.18). Fenn talks about the coat and his jerkin, with a system box explaining the armor bonus and rest, in place of his pacing remark on the next conversation, clearing the bit, and after the Moon Hunt his ribbon (§2.21). No bed reservation needed |
| Oswin, Perrin, Hollis, Wendel, Colm, Ambrose, Linus, Benet, Simeon, Matthias, Odo, Gilbert, Hugh, Fabian, Anselm, Bede | A few words each (`dialog::abbey::<name>`); no state changes, except that Ambrose and Odo speak differently after `BELL_CLEAR` (§2.24), Fabian does after the pillow (§7.15), and Hugh sets visit bit 0 (`ABBEY_BIT_COOKS`) in `AREA_ABBEY_INTERIORS`, which lets the spare place at Gilbert's table give its cup (§7.18). Anselm reads the copies (§2.10). Oswin, Matthias, and Anselm have quest conversations in §2.12 |
| Cuthbert, Wilfrid, `OldestGrave` | §2.24. The brothers' talk has `dialog::bell_of_the_dead` for the quest's beats |
| Jerome, the workshop table | The workshop (§4.4) |
| `GuestPillow`, Fabian | §7.15. Fabian's `fabian_boots` replaces his usual words once, after the pillow has been lifted |
| Petra | §2.20: her words about the abandoned house, the request, and the robe |
| Dunn | §2.21: his call for help at the wagon, his thanks, and the carriers' hall |
| Tilda, Rook, Willa, Hamlin | A few words each (`dialog::village::<name>`); no state changes. Rook answers the bat's hunt from `TROUBLE_STARTED` and its end from `TROUBLE_REPORTED`; Willa speaks of prowlers by the mine while the clearing's creatures live; Hamlin speaks of the open bridge after `TROUBLE_REPORTED` |
| Boulders | §7.1; the cave's boulder, §7.3 |
| The laser vault's plaque and fixed mirror | §7.4 |
| The abandoned house's dresser; the shrine's pedestal and plaques | §7.5 |
| `AbandonedHouseMirror`, the mirror room's plaque, splitter and fixed mirror | The glass, §2.20. The room's three signs, §7.19 |
| `AldenSign`, `ElizaSign`, `BramSign`, `ShopSign`, `InnSign` | Name the building |
| `GarrickSign` | Names Garrick's home |
| `JorySign` | Names Jory's house |
| `SunkenHallPlaque`, `SunkenSplitter`, `SunkenInscription` | The sunken hall's plaque, its splitter and the inscription "Surround the center." (§7.14) |
| `AbandonedHouseSign` | An old house where no one lives |
| `BarnSign` | A storehouse |
| `BramDoor` | Locked |
| `StonehavenGateSign`, `StonehavenDirectorySign` | The way from the road in to the inn, the Archive, the Hall, and the shops, and from the square south of the Keep to each quarter of the town (§7.16) |
| Stonehaven's signs beside doors | Name the building (§7.16) |
| `AbbeySign` | Where the abbey's guest beds, church, workshop, and infirmary are (§7.15) |
| `GuestHouseSign`, `ScriptoriumSign`, `WorkshopSign`, `InfirmarySign` | Name the building, and at the guest house that travelers may sleep there |
| Stonehaven's closed doors | The ferryman's answers with a notice of its own (§7.16). The carriers' hall's door answers with its notice until the Moon Hunt is done (§2.21), the gatehouse's and the baker's until the giant has fallen (§2.25, §2.26), and the clockmaker's until the hour has stopped (§2.26) |
| `GarrickDoor` (before `WATCHMAN_REPORTED`) | No answer |
| `BarnCellarPlaque` | Advises the traveler to let the blades pass before crossing (§7.12) |
| `SouthRoadForkSign`, `WatchtowerSign`, `CampRemains`, `RuinPillar` | Countryside signs and remarks (§7.9) |
| The southern mine's chests | §7.13 |

Every character that stands on a map answers when spoken to.

The mending box, camp trail (§7.9), and crooked cart (§7.10) answer only on A while facing
the cell. All can be inspected repeatedly in any order. They have no quest, marker, reward,
equipment, rest, or movement effect. Talking before inspection keeps the usual conversations.
The inn and quarry follow-ups survive saving and loading during the visit and expire on teleport.

One press of A reaches one thing. Doors that open or are entered, levers, turning mirrors, seals and
the hidden wall act before any character. Next, an object on the faced tile, or a character whose
foot center is short of that tile, answers. Otherwise whatever else the faced tile does (a sign,
counter, chest, bed and so on) takes the press, and a character in or past that tile answers only if
the tile does nothing.

## 4. Items, inventory, services and rewards

### 4.1 Equipment item catalog

Ownership is one persistent bit per `ITEM_ID` (`equipment_flag(ID)`). Each member has
one weapon, armor, and relic slot. A slot stores zero for empty or the item ID plus one.
Each owned item has at most one wearer. A transfer clears the previous wearer's slot.
Both members must be conscious for a transfer. Equipping and unequipping also require a
conscious member. When an equipment change lowers maximum HP or AP, clamp the current
value to the new maximum, except for a member above the old maximum (§4.2), who keeps the same
margin above the new one: a member at 21/18 who removes a +4 piece is at 17/14. A change that
raises the maximum leaves the current value alone, so dressing a member never heals them
(`after_change` in `src/equipment.cpp`).

A deployed party member has one transient used bit for each slot in `BattleUnit`.
These share the byte holding enemy AP. All three clear at deployment, and each battle
simulation copy has its own bits. Previews leave the bits untouched.

#### Early game

All 34 entries below have engine support. New games start with no equipment owned.
The lights-out cave's chest grants `ITEM_LEATHER_JERKIN` (§7.3), the laser vault's chest grants
`ITEM_MOON_SHARD` (§7.4), the shrine's chest grants `ITEM_ASH_CLOAK` (§7.5) and the crystal cave's
chest grants `ITEM_SCOUT_SANDALS` (§7.6), the countryside's chest grants
`ITEM_HUNTERS_BLADE` (§7.9), the runic cave's chest grants `ITEM_STONEBREAKER` (§7.11),
the cellar's chest grants `ITEM_BARN_FORK` (§7.12), the mine's two chests grant `ITEM_MUD_SLING`
and `ITEM_GUARD_VEST` (§7.13), the sunken hall's chest grants `ITEM_FIRSTSTRIKE_SWORD` (§7.14),
Foreman Brenna gives `ITEM_LANTERN_WICK` for Clear the Mine (§2.7), and Ulf gives `ITEM_IRON_FANG` for Cold Iron (§2.9). Seven more lie about the village and the
countryside for a traveler who looks (§7.18): `ITEM_NEEDLE_SPEAR` in the barn's tool rack,
`ITEM_CRACKED_SABER` in the old camp's cookpot, `ITEM_OAK_SHIELD` in a hollow log in the western
meadow, `ITEM_SLUICE_TALLY` and `ITEM_LEAD_BOOTS` in chests on the lake's south shore and the
northeastern plateau, `ITEM_BRASS_KNUCKLE` in Garrick's tower locker once he is home, and
`ITEM_SOFT_BANDAGES`, which Maren sells once the rat is reported (§4.4). Nine more belong to the
people of the village and Stonehaven. Petra gives `ITEM_MOONWEAVE_ROBE` for The Hungry Mirror
(§2.20). Isolde gives `ITEM_PATHFINDERS_KNIFE` after the Moon Hunt and `ITEM_PADDED_SHAWL` once
Garrick is home, Fenn gives `ITEM_SURVIVORS_RIBBON` after the hunt, and Dunn gives `ITEM_PACK_TOTEM`
and sells `ITEM_TRAVELERS_BOOTS` for 48 G in his carriers' hall (§2.21). Ulf sells `ITEM_IRON_MAIL`
for 54 G after Cold Iron (§2.9). The spare place at Gilbert's table holds `ITEM_SHARED_CUP`, and the
inn's mending box `ITEM_SPLIT_BUTTON` (§7.18).

| `ITEM_ID` | ID | Slot | Implemented effect |
|---|---:|---|---|
| `ITEM_FIRSTSTRIKE_SWORD` | 0 | Weapon | The first normal attack each battle deals +2 damage. |
| `ITEM_HUNTERS_BLADE` | 1 | Weapon | The first normal hit against a previously injured target deals +3 damage. |
| `ITEM_NEEDLE_SPEAR` | 2 | Weapon | Normal hits against enemies at full HP deal +1 damage. |
| `ITEM_CRACKED_SABER` | 3 | Weapon | Normal hits deal +1 damage. The first normal hit made while the wielder is at or below half HP deals +3 damage instead. The wielder has 3 less maximum HP. |
| `ITEM_BRASS_KNUCKLE` | 4 | Weapon | Normal hits deal +1 damage while at least two enemies are adjacent to the wielder. |
| `ITEM_STONEBREAKER` | 5 | Weapon | Normal hits deal +1 damage if the target is adjacent to a solid obstacle. |
| `ITEM_WOLF_FANG` | 6 | Weapon | Normal hits deal +1 damage if another living party member is adjacent to the target. |
| `ITEM_THORN_PIKE` | 7 | Weapon | Each move deals +1 engagement damage to one adjacent enemy. |
| `ITEM_PATHFINDERS_KNIFE` | 8 | Weapon | On the first move that leaves cover and engages, deal +2 engagement damage to one adjacent enemy. Start next to a solid obstacle and land next to none. |
| `ITEM_WOODCUT_AXE` | 9 | Weapon | Normal hits deal +1 damage to a target on the battle board's outer edge. |
| `ITEM_MUD_SLING` | 10 | Weapon | A normal hit from three or more cells away deals +2 damage if the wielder stands adjacent to a solid obstacle. |
| `ITEM_BARN_FORK` | 11 | Weapon | Normal hits deal +1 damage while the wielder is at full HP. |
| `ITEM_GUARD_VEST` | 12 | Armor | Reduce the first enemy hit each battle by 2 damage. |
| `ITEM_LEATHER_JERKIN` | 13 | Armor | +3 maximum HP. |
| `ITEM_OAK_SHIELD` | 14 | Armor | Reduce enemy hits by 1 damage while the wearer is at or below half HP. |
| `ITEM_REED_ARMOR` | 15 | Armor | While the wearer has no adjacent ally, reduce the first enemy hit that would deal at least 3 damage by 2. |
| `ITEM_RIVER_CLOAK` | 16 | Armor | The first enemy hit from at least three cells away deals 3 less damage. |
| `ITEM_ASH_CLOAK` | 17 | Armor | +1 maximum HP. The first move without engagement costs 1 less HP. |
| `ITEM_SCOUT_SANDALS` | 18 | Armor | +1 maximum HP. The first move that ends with engagement costs 1 less HP. |
| `ITEM_SOFT_BANDAGES` | 19 | Armor | Potions heal the wearer for up to 2 extra HP. |
| `ITEM_PADDED_SHAWL` | 20 | Armor | The first enemy hit taken while adjacent to a living ally deals 3 less damage. |
| `ITEM_LEAD_BOOTS` | 21 | Armor | Reduce enemy hits by 1 damage and increase each move's HP cost by 1. |
| `ITEM_TURNSHOE` | 22 | Armor | Reduce the first enemy hit taken on a board edge each battle by 3 damage. |
| `ITEM_HOPPER_VEST` | 23 | Armor | +1 maximum HP. Elixirs heal the wearer for up to 1 extra HP. |
| `ITEM_MOON_SHARD` | 24 | Relic | +1 maximum AP. |
| `ITEM_SURVIVORS_RIBBON` | 25 | Relic | Restore 1 HP to the conscious wearer after each victory. |
| `ITEM_FERRY_BEAD` | 26 | Relic | At victory, heal an adjacent conscious ally for 2 HP if the wearer is still conscious. Pick the ally with the most missing HP, breaking ties by party order. |
| `ITEM_THORN_RING` | 27 | Relic | The first move that engages at least two enemies deals +1 damage to each adjacent enemy. |
| `ITEM_GRAVE_TOKEN` | 28 | Relic | At exactly 1 HP, each hit on the wearer's action deals +3 damage, including engagement and secondary hits. |
| `ITEM_SLUICE_TALLY` | 29 | Relic | Gain 1 extra G after every victory while equipped, up to wallet capacity. |
| `ITEM_SHARED_CUP` | 30 | Relic | When the party uses a Potion on another member, the conscious wearer also heals up to 1 HP. |
| `ITEM_LANTERN_WICK` | 31 | Relic | The first enemy hit against a conscious ally adjacent to the wearer deals 2 less damage, once per battle. |
| `ITEM_TESSAS_ROSETTE` | 32 | Relic | +1 maximum HP. A Revive used on the wearer returns them to up to 7 HP. |
| `ITEM_SPLIT_BUTTON` | 33 | Relic | If the wearer finishes a victory at exactly 1 HP, restore 4 HP to them. |

Normal weapon damage bonuses modify the selected normal attack target unless the item names
additional targets. Range for equipment checks
counts orthogonal grid steps. Cover means sharing an edge with blocked terrain. For a
single engagement target, use the lowest pre-hit HP among adjacent enemies, breaking ties by
battle-unit index. Scout Sandals and Ash Cloak spend their activation only when the move
would cost HP and battle continues after engagement. Lead Boots add 1 HP to the final
movement cost, including when Footwork waives the base cost.

Primary enemy hits apply movement-rank protection first, followed by armor and Lantern Wick.
Reed Armor tests the damage remaining after movement-rank protection. Armor and the wick can
both activate on the same hit, with a floor of 1 damage. The first-hit triggers are spent on
their first qualifying hit. Lantern Wick requires a living adjacent wearer and protects only
another party member. Victory healing uses the final board and HP snapshot before recovery and
XP awards. Sluice Tally contributes 1 G to the party's victory reward whenever equipped,
including on a fallen wearer, subject to wallet capacity.

#### Midgame

All 30 entries have engine support. Hale's apron is the reward of The Chains Below (§2.19). Four
more are found near the quarry (§7.18): `ITEM_JAGGED_HALBERD` at the shed's tool rack,
`ITEM_SIEGE_HAMMER` in the far terrace's chest, `ITEM_TETHER_BELT` on the winch hook and
`ITEM_WINCH_HOOK` in Hale's locker, and `ITEM_WALLGUARD_ARMOR` lies in the ruin's wall. The other
23 entries other than Ulf's `ITEM_IRON_FANG` have no acquisition source.

| `ITEM_ID` | ID | Slot | Implemented effect |
|---|---:|---|---|
| `ITEM_IRON_FANG` | 34 | Weapon | Normal and special attacks deal +1 damage to their primary target. |
| `ITEM_DUELISTS_RAPIER` | 35 | Weapon | Normal hits deal +2 damage if the target has no adjacent enemy allies. |
| `ITEM_JAGGED_HALBERD` | 36 | Weapon | Each move deals +1 engagement damage to every adjacent enemy that was already injured. |
| `ITEM_VANGUARD_LANCE` | 37 | Weapon | The first move with an orthogonally adjacent enemy at the landing deals +3 engagement damage to one such enemy. |
| `ITEM_MERCY_BLADE` | 38 | Weapon | Normal hits deal +1 damage. The first normal hit that defeats its primary target heals the surviving wielder for 2 HP. |
| `ITEM_CLEAVER_AXE` | 39 | Weapon | A normal hit also deals 1 damage to every enemy adjacent to the target's original cell. |
| `ITEM_SIEGE_HAMMER` | 40 | Weapon | Normal hits deal +2 damage to targets adjacent to a solid obstacle. |
| `ITEM_CRAG_BOW` | 41 | Weapon | The first normal hit from at least three cells away deals +3 damage. |
| `ITEM_SPARRING_MACE` | 42 | Weapon | Normal hits deal +2 damage if the wielder is adjacent to a living ally. |
| `ITEM_WINCH_HOOK` | 43 | Weapon | After a move that spans at least two cells along either axis, push each surviving enemy still adjacent to the landing one cell directly away if its landing cell is open. |
| `ITEM_RAGE_AXE` | 44 | Weapon | Normal hits deal +2 damage at or below half HP. |
| `ITEM_TRAVELERS_BOOTS` | 45 | Armor | +4 maximum HP. |
| `ITEM_GUARDIAN_CREST` | 46 | Armor | Reduce the first enemy hit each battle by 3 damage. |
| `ITEM_IRON_MAIL` | 47 | Armor | Reduce enemy hits by 1 damage. Longer moves that span at least two cells along either axis cost 1 extra HP. |
| `ITEM_HARE_BOOTS` | 48 | Armor | The first straight orthogonal walk each battle may land one cell beyond its usual range if the entire path is clear. An ordinary first walk also spends the use. Leaps, vaults, and glides use their usual ranges. |
| `ITEM_THORNMAIL` | 49 | Armor | After the first hit from an adjacent enemy, deal 3 damage back to the attacker if the wearer survives. |
| `ITEM_MOONWEAVE_ROBE` | 50 | Armor | +2 maximum HP and +1 maximum AP. |
| `ITEM_WALLGUARD_ARMOR` | 51 | Armor | Reduce enemy hits by 1 damage while next to a solid obstacle. |
| `ITEM_TETHER_BELT` | 52 | Armor | Cancel the first legal forced displacement of the wearer from an enemy attack. Damage still resolves. A canceled swap leaves both units in place. |
| `ITEM_FIELD_ROBE` | 53 | Armor | After winning at or below half HP, the conscious wearer recovers 2 HP. |
| `ITEM_RIVETED_APRON` | 54 | Armor | +3 maximum HP. Reduce the first hit from an adjacent enemy by 2 damage. Hits from enemies two or more cells away deal +1 damage. |
| `ITEM_DAWN_PENDANT` | 55 | Relic | Recover 1 additional AP after each victory, up to maximum AP. |
| `ITEM_VITAL_PENDANT` | 56 | Relic | +4 maximum HP. |
| `ITEM_BALANCED_HOURGLASS` | 57 | Relic | +1 maximum AP. The first normal hit each battle deals +1 damage. |
| `ITEM_LUNAR_DIAL` | 58 | Relic | Restore 2 HP to the conscious wearer after victory if they finished the battle at 0 AP before victory recovery. |
| `ITEM_SIPHON_TOOTH` | 59 | Relic | Heal the surviving wearer for 3 HP the first time their normal hit defeats its primary target with at least 3 HP before damage. |
| `ITEM_RAM_HORN` | 60 | Relic | On the first move that deals engagement damage, push each surviving enemy still adjacent to the landing one cell directly away if its landing cell is open. |
| `ITEM_PACK_TOTEM` | 61 | Relic | If at least two other living party members are adjacent to the target, the wearer's normal hit deals +4 damage. |
| `ITEM_HERMITS_COIN` | 62 | Relic | Normal attacks deal +2 damage while the wearer is the only conscious party member on the battlefield. |
| `ITEM_HEARTH_EMBER` | 63 | Relic | If the whole deployed party survives, the conscious wearer heals 2 HP and the conscious other member with the most missing HP heals 1 HP. Break ties by party order. |

Direct-hit armor uses the primary hit. Thornmail reflects after primary damage if the
wearer survives. Tether Belt also covers displacement attached to secondary attack hits.
Winch Hook and Ram Horn resolve after engagement damage and movement perks. Each enemy can
be pushed one cell by the equipment in a single move, even if both items activate. Recovery
effects read the victory snapshot before AP recovery and XP awards. HP and AP recovery cap
at the affected member's maximum.

#### Late game

Ideas only. See the [late-game proposals](ideas_for_items_perks_abilities.md#late-game).

#### Rewards for long quests

Three pieces are meant as the prize of a longer side quest. The Showman's Hat is the reward of The
Vanishing Act (§2.29), the Hero's Coat that of The Unbeatable Sir Bertram (§2.30), and the Burglar's
Cloak that of The Backward Burglar (§2.31).

| Item | ID | Slot | Effect |
|---|---|---|---|
| `ITEM_HEROS_COAT` | 64 | Armor | The first time the wearer falls in a battle, they get back up at once with 3 HP (`HEROS_COAT_HP`). Every cause counts: an attack, a reflected or splash hit, engagement, the dragon's fire, a move's price or a pass. A wearer is never counted as down, so the fall that would end the battle does not, and attacks that reward a kill reward nothing. The battle then shows the wearer standing back up. |
| `ITEM_SHOWMANS_HAT` | 65 | Relic | Once in a battle, the wearer trades places with any other living unit, friend or foe, at any distance. It is the side's action for the turn. Nobody pays HP or AP, nothing is engaged, and movement rules such as terrain between them and Pike Fence do not apply. The dragon cannot be moved. |
| `ITEM_BURGLARS_CLOAK` | 66 | Armor | During formation the wearer may start on any unblocked cell that no enemy holds, including beside or behind the enemy. The party still moves first. An ally can trade places with the wearer only where the ally may also stand. |

To use the Showman's Hat, the player selects its wearer and confirms on the other unit. While the
swap is unused, selecting the wearer puts the attack's brackets on every unit they can swap with,
friend or foe, in reach or not. Confirming opens the attack panel with **Swap** as its last row. A foe within the wearer's reach lists the attack and
specials above it; a friend, or a foe out of reach, lists **Swap** alone, and B closes the panel. So
while the swap is unused, confirming on an ally offers the swap instead of selecting that ally (B
drops the selection first). The enemy's search does not plan for the swap, which is the player's
alone. It does count an unused coat as 3 more HP on its wearer, so that the blow that knocks them
down never looks like one that healed them.

#### Endgame

Ideas only. See the [endgame proposals](ideas_for_items_perks_abilities.md#endgame).

### 4.2 Consumable supplies

A supply is an owned **stack quantity**, not an equipment flag. Each of the four ordinary supplies
has a maximum stack size of **15**, and each drink of **2**. Using an invalid supply or targeting an
ineligible member consumes nothing.

| `SUPPLY_ID` | Effect when used outside combat | Eligible target / condition |
|---|---|---|
| `SUPPLY_POTION` | Heal up to **8 HP** | One living, injured member |
| `SUPPLY_ELIXIR` | Heal up to **4 HP** to each eligible member | Whole party; at least one living injured member; does not revive |
| `SUPPLY_REVIVE` | Set a fallen member to up to **5 HP** | One member at 0 HP |
| `SUPPLY_ETHER` | Restore up to **3 AP** | One member below max AP, including one at 0 HP |
| `SUPPLY_FORTIFYING` (Fortifying Draught) | Add **3 HP** to the current value, up to **3 above the maximum** | One living member below `max HP + 3`. Refused at the ceiling |
| `SUPPLY_CLEARBELL` (Clearbell Tea) | Add **1 AP** to the current value, up to **1 above the maximum** | One living member below `max AP + 1`. Refused at the ceiling |

A new game has none. Eliza gives the first Potion and opens the Supplies menu (§2.3); the shop
sells the four ordinary supplies (§4.4), and what is bought before then waits until the menu opens.
Chest rewards use `src/logic/container_rewards.h`. The drinks are sold by the apothecary and the
workshop once their quests are done (§4.4), and one of each lies in a chest of its own (§7.18).

**Above the maximum.** The two drinks are the only way to hold more than the maximum, and the surplus
is ordinary current HP or AP: nothing is temporary, and nothing expires with a battle. A member may
hold up to `PARTY_HP_MARGIN` (3) HP and `PARTY_AP_MARGIN` (1) AP above the equipped maximum
(`party_hp_ceiling`, `party_ap_ceiling`). Drinks are used from the Supplies screen outside combat,
as a Potion is; the battle pause menu has no Supplies row, and there is no Prepare action.

- **Recovery never lowers a member.** `recover(current, maximum, amount)` returns `current` at or
  above the maximum and `min(current + amount, maximum)` below it. Potion, Elixir, Revive, Ether,
  `party_rest` (the inn and the watchtower cot), the victory healing and AP recovery, the relics'
  victory heals, kill and drain healing in battle and Voss's duel all use it. A heal at 15/12 leaves
  15, and a rest at 15/12 leaves 15/12. A Potion, an Elixir and an Ether are refused for a member who
  is not below the maximum, as before.
- **Only damage and spending remove it.** A member at 15/12 hit for 2 is at 13/12 and stays there
  after the fight; hit for 5 they are at 10/12, and the margin is gone for good.
- **Equipment.** Removing a piece keeps the margin (§4.1). Wearing one never heals, so a member at
  15/12 who puts on a +4 piece is at 15/16, and removing it clamps them to 12/12.
- **Battle rules read the maximum.** "Full health" tests in `src/battle.cpp` are `>=` the maximum
  (Keen Edge, the Needle Spear, the Barn Fork and `special_damage_bonus`). Half-health and injury
  tests use the equipped maximum, so a member at 15/12 is neither injured nor at half. The duel
  with Voss restores at least the maximum and keeps a surplus that the traveler entered with.
- **Save and load.** `save_valid` and `party_add` accept up to 3 HP and 1 AP above the maximum that
  the saved level and equipment give, and reject anything beyond. A drink stack of more than 2 is
  rejected. `PartyMember` stores HP and AP in plain bytes, so a member's record is unchanged.
- **The list.** The Supplies list shows carried supplies and displays "No Supplies!" when empty.
  More than four rows scroll with the journal's arrows. Using the last unit of a stack removes its
  row and selects the first remaining supply. A target page lists every member, with `-` for one who cannot drink
  it. The drinks' names fill the title, so their target page omits the "Choose target" hint. The
  feedback is "HP at the limit" or "AP at the limit" when nobody can drink.

### 4.3 Rewards

| Source | Effect | Replay |
|---|---|---|
| Any victorious battle | 2 XP to each roster member, 3 G per deployed enemy, eligible equipment rewards and AP recovery | Per battle |
| Go Home | 3 XP per member | Once |
| Eliza's Giant Rat | 5 XP per member, 10 G and 1 `SUPPLY_POTION` | Once |
| Trouble Close to Home | 15 XP per member and 20 G | Once |
| The Missing Watchman | 15 XP per member and 30 G | Once |
| Cold Iron | 25 XP per member, 40 G and `ITEM_IRON_FANG` | Once |
| The Reader of Marks | 15 XP per member and 25 G | Once |
| The Chains Below | 22 XP per member, 18 G and `ITEM_RIVETED_APRON` | Once |
| Rubbings | 30 XP per member and 60 G | Once |
| Countryside chest | 15 G and `ITEM_HUNTERS_BLADE` | Once |
| Lights-out cave chest | 20 G and `ITEM_LEATHER_JERKIN` | Once |
| Laser vault chest | 25 G and `ITEM_MOON_SHARD` | Once |
| Inscription shrine chest | 30 G and `ITEM_ASH_CLOAK` | Once |
| Crystal cave chest | 35 G and `ITEM_SCOUT_SANDALS` | Once |
| Runic cave chest | 20 G and `ITEM_STONEBREAKER` | Once |
| Barn cellar chest | 15 G and `ITEM_BARN_FORK` | Once |
| Clear the Mine | 20 XP per member, 40 G and `ITEM_LANTERN_WICK` | Once |
| Southern mine, goblins' chest | 25 G and `ITEM_MUD_SLING` | Once |
| Southern mine, side chest | 30 G and `ITEM_GUARD_VEST` | Once |
| The Lost Explorer | 20 XP per member and 30 G | Once |
| Sunken hall chest | 30 G and `ITEM_FIRSTSTRIKE_SWORD` | Once |
| Barn tool rack | `ITEM_NEEDLE_SPEAR` | Once |
| Camp cookpot | `ITEM_CRACKED_SABER` | Once |
| Hollow log, western meadow | `ITEM_OAK_SHIELD` | Once |
| Niche in the ruin's wall | `ITEM_WALLGUARD_ARMOR` | Once |
| Lakeshore chest | `ITEM_SLUICE_TALLY` | Once |
| Plateau chest | `ITEM_LEAD_BOOTS` | Once |
| Garrick's tower locker, after The Missing Watchman | `ITEM_BRASS_KNUCKLE` | Once |
| Quarry shed's tool rack | `ITEM_JAGGED_HALBERD` | Once |
| Far terrace chest | `ITEM_SIEGE_HAMMER` | Once |
| Winch hook, after The Chains Below | `ITEM_TETHER_BELT` | Once |
| Hale's locker, after The Chains Below | `ITEM_WINCH_HOOK` | Once |
| Maren's counter, after Eliza's Giant Rat | `ITEM_SOFT_BANDAGES` for 18 G | Once |

The finds and lockers in the last twelve rows pay no gold and set no flag beyond the item's own
ownership bit (§7.18).

Gold credits up to the wallet limit. The Quest Complete panel names the quest and reports party
XP and gold, before any level-up notice. Where a character hands over the reward (Eliza's potion,
Bram's two reports, Brenna's report and Nessa's report), the dialog closes for these panels at once and the conversation then goes
on (`story_show_rewards`); otherwise they follow the dialog. Quest Start, Quest
Complete and level-up notices each play their own sound effect; the level-up sound also plays
for a level earned in battle. At most three quest panels wait at once. Further starts and
completions are not announced, but they happen and reward as usual. Alden earns 10 XP (level 2)
from Go Home, the rat's battle and Eliza's Giant Rat, and with the clearing's battle and Trouble
Close to Home reaches level 3 before the countryside. The first four quests pay 63 G with their battles'
gold. Gold is spent only at the shop and the inn.

### 4.4 Services

Both are in `src/logic/village_services.cpp`. A keeper is served by speaking to them or by facing
any cell of their counter and pressing A.

**Shop.** Maren says one line, and the shop screen opens once it closes. It sells one supply at a
time while the party has the gold and the stack is below its limit (15, or 2 for a drink): Potion
**12 G**, Elixir **22 G**, Revive **30 G**, Ether **18 G**, Fortifying Draught **14 G** and Clearbell
Tea **12 G** (`src/shop.cpp`). Maren sells the first four only (`SHOP_STOCK_GENERAL`).

Once `FLAG_RAT_REPORTED` is set, and until the traveler owns `ITEM_SOFT_BANDAGES`, Maren follows
her welcome with an offer of the bandages for **18 G** (`BANDAGES_PRICE`, `offer_bandages`). No
leaves everything as it was, and she offers again on the next visit. Yes with less than 18 G: one
line (`bandages_short`) and nothing changes. Yes with 18 G or more: pay, receive the item, the
price sound and `bandages_sold`. The shop screen opens afterwards in every case.

**Apothecary.** Alys keeps the counter of Stonehaven's apothecary (`AlysPost`). Speaking to her, or
facing any of the four cells of the counter (`ApothecaryCounter`, handler `apothecary_counter`) and
pressing A, runs `apothecary_serve`: she says her two lines (`dialog::stonehaven::alys`), and the
shop screen opens once the talk closes, titled "Apothecary". It is the same screen as Maren's, and it
sells on the same terms, but only two of the four ordinary supplies: Potion at **12 G** and Revive at
**30 G**, with the same stack limit of 15. Elixir and Ether are not stocked, and are neither listed
nor selectable. Once `FLAG_CHAINS_REPORTED` is set (Hale has thanked the traveler), she adds a second
paragraph (`dialog::stonehaven::alys_draught`: the quarry crew has her brew Fortifying Draughts, 14 G,
two at most) and stocks the **Fortifying Draught** at **14 G** (`SHOP_STOCK_FORTIFYING`). The Black
Knight opens it as well: once `FLAG_KNIGHT_REPORTED` is set, and `FLAG_CHAINS_REPORTED` is not, she
adds `alys_draught_guard` (the gatehouse guards have her brew it) in place of that paragraph. Either
quest is enough, and with both she says the quarry's. Splint Roll is not stocked: it waits on
`docs/suggestions.md` §9. What a screen sells is a bitmask of supplies, `shop_requested`
(`uint8_t`, zero for none): `SHOP_STOCK_GENERAL` (the four ordinary supplies) for Maren, and
`SHOP_STOCK_APOTHECARY` for Alys, both in `src/shop.h`. `shop_screen(stock)` passes it to `shop_stock`, which picks the
first stocked item, and Up and Down skip what is not stocked. The request is not saved, and static RAM
is unchanged: `shop_requested` was already one byte, and `ShopUi::stock` is one more byte in the
stack frame of `shop_screen`, whose bound stays 256 B. Alys sets no flag. She speaks her lines, then
the draught's two once Hale has thanked the traveler, then the pendant's offer below, and the shop
opens last.

**Workshop.** Brother Jerome keeps the table of the abbey's workshop (`JeromeWorkshop`). Speaking
to him, or facing any of the three cells of the table (`WorkshopCounter`, handler
`workshop_counter`) and pressing A, runs `workshop_serve`: he says his two lines
(`dialog::bell_of_the_dead::jerome`), and the shop screen opens once they close, titled
"Workshop". It stocks Ether at **18 G** (`SHOP_STOCK_WORKSHOP`, the same screen and terms as the
others, with the same stack limit of 15). Once `FLAG_BELL_REPORTED` **or** `FLAG_MIRROR_REPORTED` is
set, he adds a second paragraph (`dialog::bell_of_the_dead::jerome_tea`) and stocks **Clearbell Tea**
at **12 G** (`SHOP_STOCK_CLEARBELL`, a stack of 2). Peppermint Cordial waits on
`docs/suggestions.md` §9. He sets no flag.

**Pendant.** Once `FLAG_BELL_REPORTED` is set, and until the traveler owns `ITEM_VITAL_PENDANT`,
Alys follows her lines with an offer of the pendant for **60 G** (`PENDANT_PRICE`,
`bell_pendant_offer`). No leaves everything as it was, and she offers again on the next visit. Yes
with less than 60 G: one line (`pendant_short`) and nothing changes. Yes with 60 G or more: pay,
receive the item, the price sound and `pendant_sold`. The shop screen opens afterwards in every case.

**Inn.** Four rooms open off a hall, each with one bed. Three have a guest; the fourth, at the east
end (`InnBed`), is free.

| Step | Requirements | Result |
|---|---|---|
| Offer | Served while `!FLAG_INN_ROOM_RESERVED` and `!FLAG_PIE` | Corwin offers a room for **10 G** (`INN_ROOM_PRICE`). No: nothing changes |
| Free room | Served while `!FLAG_INN_ROOM_RESERVED` after `FLAG_PIE` | `homecoming::inn_offer` offers the room for nothing, and no gold is asked, so a traveler with an empty purse can sleep. Yes: set `FLAG_INN_ROOM_RESERVED`; Corwin directs the player to the free room. No: nothing changes |
| Too poor | Yes with less than 10 G | One line; nothing changes |
| Reservation | Yes with 10 G or more | Pay 10 G, set `FLAG_INN_ROOM_RESERVED`; Corwin directs the player to the free room |
| Reminder | Served while reserved | Corwin repeats the directions; no charge |
| Unpaid bed | A facing `InnBed` while `!FLAG_INN_ROOM_RESERVED` | One line; no rest |
| Rest | A facing `InnBed` while reserved | Clear the flag, restore every member to full HP and AP (`party_rest`, which also revives), fade out, hold black for 50 frames, fade in; one line |
| Taken bed | A facing `InnBedA`, `InnBedB` or `InnBedC` | One line; nothing changes |

A reservation is saved and lasts until the party sleeps. The next night must be paid for again.

**Stonehaven's inn.** A lobby with Greta's counter, a passage, and two halls of four private rooms
each. The room she lets is at the east end of the back hall (`StonehavenInnBed`); the beds of the
other seven (`StonehavenInnBedA`–`G`) belong to other guests. Speaking to Greta, or facing a cell of
`StonehavenInnCounter` and pressing A, runs `stonehaven_inn_serve`. A night costs **10 G**
(`INN_ROOM_PRICE`) at any point of the story.

| Step | Requirements | Result |
|---|---|---|
| Offer | Served while `!FLAG_STONEHAVEN_ROOM_RESERVED` | Greta offers a room. No: nothing changes |
| Too poor | Yes with less than 10 G | One line; nothing changes |
| Reservation | Yes with 10 G or more | Pay 10 G, set `FLAG_STONEHAVEN_ROOM_RESERVED`; Greta directs the player to the room |
| Reminder | Served while reserved | Greta repeats the directions; no charge |
| Unpaid bed | A facing `StonehavenInnBed` while not reserved | One line; no rest |
| Rest | A facing `StonehavenInnBed` while reserved | Clear the flag, then the same night as the village inn's |
| Taken bed | A facing `StonehavenInnBedA`–`G` | One line; nothing changes |

**Free beds.** A facing Alden's bed in his home (`AldenBed`, `alden_sleep`) or the made-up bed in the
abbey's guest house (`GuestBed`, `guest_sleep`) asks whether to sleep until morning. Yes restores the
party as a night at an inn does, with the same fade. No changes nothing. Neither costs gold, takes a
flag, or has a requirement. The watchtower's cot also rests the party (§7.9).

## 5. Character classes, progression and perks

### 5.1 Starting party and base progression

- New game: Alden alone, `MOVEMENT_STEP` / `ATTACK_STRIKE` until the class choice, **level 1**,
  **12/12 HP**, **4/4 AP**, no owned equipment, **0 G**, and no supplies.
- The chooser lists each track from simpler to more demanding in class ID order. Its descriptions
  explain the base action and where the class shines. Step, Strike, and Reach are marked
  `[Easy]`. Leap, Arc, and Flank are marked `[Hard]`.
- Party capacity: **4**. Identities are unique. A recruit begins at full derived HP/AP, at the
  first-hire level below.
- **Companions** (`src/game.cpp`): Garrick, `MOVEMENT_CHARGE` / `ATTACK_REACH`;
  Brenna, `MOVEMENT_VAULT` / `ATTACK_IMPACT`; Jory, `MOVEMENT_LEAP` / `ATTACK_SHOOT`; Voss,
  `MOVEMENT_GLIDE` / `ATTACK_RECOIL`; Matthias, `MOVEMENT_STEP` / `ATTACK_BLAST`;
  Tamsin, `MOVEMENT_VAULT` / `ATTACK_ARC`, Isolde, `MOVEMENT_CHARGE` / `ATTACK_FLANK`, Tessa,
  `MOVEMENT_LEAP` / `ATTACK_REND`, and Cuthbert, `MOVEMENT_GLIDE` / `ATTACK_DRAIN`. Tamsin requires
  `FLAG_BRIDGE_BUILT`.
  Matthias requires `FLAG_FALLEN_NOTEBOOK`. Brenna can join only after `FLAG_MINE_QUEST_REPORTED`, Jory only
  after `FLAG_EXPLORER_THANKED`, and Voss only after the duel with him is won (§6.5). Isolde
  needs both `FLAG_MOON_REPORTED` and `FLAG_WATCHMAN_REPORTED` (§2.21), and Tessa
  `FLAG_BRIAR_CLEAR` (§2.23): `party_recruit` refuses her before then, and she offers after
  `FLAG_BRIAR_REPORTED`. She waits at `TessaPost`, and a dismissed Tessa returns there. Cuthbert
  needs `FLAG_BELL_CLEAR` (§2.24), and he offers after `FLAG_BELL_REPORTED`. He waits at
  `CuthbertInfirmary`, and a dismissed Cuthbert returns there. No story step needs any companion, a
  living companion, or a dismissal.
- **First hire.** A companion who has never been dismissed (an empty record) joins at level
  `max(1, min(5, Alden level - 2))`, which is 1 up to Alden's level 3, 2 at level 4, and 5 from
  level 7. The perk choices that level has earned (`floor(level / 2)`) start unspent. The rule is
  applied by `companion_member` in `src/game.cpp`, so it holds for every companion, and only on
  the first hire: a returning companion never scales up.
- **Dismissal** (Party panel, only for companions, `party_dismiss`) sends the companion home and
  returns their equipment to the party. Each 16-bit record holds the level (bits 0–3, zero for an
  empty record), the ranks for both perk tracks (bits 4–9) and the XP toward the next level
  (bits 10–15, 0–49, which a level 9 member needs at most). Recruiting them again at home
  restores their level, ranks and XP exactly, whatever Alden's level has become, and clears the
  record. They join with full unequipped HP and AP. A load rejects a record with an invalid
  level, ranks or XP (XP at or above `5 × (L + 1)`, or any XP at level 10), an invalid empty
  record, or a record for a current party member.
- **Roster rotation** is not a healing exploit worth closing. A return refills only the
  returning member's HP and AP, revives a member who was down, and happens only at that
  companion's home, so it never beats the free cot in the watchtower (§7.9), and it leaves the
  traveler and the others as they were. `companion_records` in `tests/test_story.cpp` pins it.
- Party member levels: **1–10**. XP to the next level from level `L`: `5 × (L + 1)` (10 at level 1,
  15 at level 2). XP counts toward the next level, carries over, and is discarded at level 10.
- Maximum HP: **12** for every member, **+2 at level 3**, **+2 more at level 7**, plus equipped HP
  bonuses. Leveling does not restore current HP, and does not lower a member above the maximum.
- Normal and special direct attack base damage gains **+1 at level 5** and **+1 more at level 9**.
  Engagement and secondary damage use their own base damage and perks.
- Maximum AP: **4**, plus 1 with Moon Shard.
- Victory AP recovery: **1** per member, capped at the member's maximum.
- Perk choices at **levels 2, 4, 6, 8 and 10**, derived as
  `floor(level / 2) - movement_perk_rank - attack_perk_rank`. Each member has one movement and one
  attack track of four ranks, learned in order and cumulative. Unspent choices remain.

### 5.2 Battle movement classes

| Movement class | Code | Base move geometry | Mechanical distinctions |
|---|---|---|---|
| `MOVEMENT_STEP` | 0 | Orthogonal, **1 cell** | Must pass through/land on empty nonblocking cell |
| `MOVEMENT_CHARGE` | 1 | Orthogonal, **1–2 cells** | Every traversed cell and the destination must be clear |
| `MOVEMENT_VAULT` | 2 | Orthogonal, **exactly 2 cells** | The landing must be open. The intermediate cell can hold terrain or a unit |
| `MOVEMENT_GLIDE` | 3 | Diagonal, **1–2 cells** | Both axes move the same distance. The diagonal path and landing must be open, regardless of the two orthogonal corner cells |
| `MOVEMENT_LEAP` | 4 | Knight leap: **2 cells on one axis + 1 perpendicular** | Can pass over units/obstacles, but landing cell must be free |

### 5.3 Battle attack classes (normal actions)

Each attack selects one living enemy. The table shows base attack geometry. Perk changes to targeting
are listed under implemented perks. Orthogonal attacks follow a shared row or column, with
intervening living units and blocked terrain screening longer-range attacks. Reach's Through the
Ranks allows a range-2 hit through a living ally. Arc normally reaches an adjacent diagonal. Open
Angle adds a weaker orthogonal normal attack, and Crosscut reaches two cells along a clear diagonal.
Normal attacks cost **0 AP** and take one team turn.

| Attack class | Code | Base geometry | Base primary damage | Extra effect |
|---|---:|---|---:|---|
| `ATTACK_STRIKE` | 0 | Orthogonal 1 | 3 | |
| `ATTACK_REACH` | 1 | Orthogonal 1–2 | 3 | |
| `ATTACK_DRAIN` | 2 | Orthogonal 1 | 2 | Restore up to 1 HP to the attacker, including on a killing blow |
| `ATTACK_REND` | 3 | Orthogonal 1 | 2, or 4 if target HP is below half its maximum | |
| `ATTACK_IMPACT` | 4 | Orthogonal 1 | 2 | Push a surviving target one open cell directly away |
| `ATTACK_SHOOT` | 5 | Orthogonal 2–4 | 3 | |
| `ATTACK_RECOIL` | 6 | Orthogonal 1 | 3 | Retreat one open cell directly away from the target after damage, even on a kill. If the retreat is blocked, remain in place |
| `ATTACK_BLAST` | 7 | Orthogonal 2–3 | 2 | Deal 1 splash damage to each other living enemy orthogonally adjacent to the primary target's original cell, even on a primary kill |
| `ATTACK_ARC` | 8 | Diagonal 1 on each axis | 3 | |
| `ATTACK_FLANK` | 9 | Orthogonal 1 | 2, or 4 with allied support | Support requires another living ally of the attacker orthogonally adjacent to the target immediately before the hit |

Apply direct attack perk bonuses to the selected base primary damage for both sides. Party members
also receive their level and weapon bonuses. Secondary damage from Blast, Piercing Shot, and
Collision uses the primary attack's line of sight and hits each qualifying enemy once.
When the target survives, Drain healing is capped at one
less than the target's actual HP loss, with a floor of zero. A finishing blow allows full Drain
healing, even against a target at 1 HP. All Drain healing is capped at the attacker's maximum HP.

### 5.4 Special abilities

Each attack class grants a **2 AP starter at level 3** and a **3 AP signature at level 5**.
Both use one selected enemy eligible for the normal attack, including any learned targeting
perks. Hooking Thrust and Wall Slam also require the setup below. A on the target offers Attack
and any unlocked, affordable, legal specials. Below level 3 or with less than 2 AP, A attacks
normally. A special spends AP once and takes one team turn. Party unlocks use the member's saved
level. When an enemy attacks, it uses an affordable, legal signature if available, then an
affordable, legal starter if available, then its normal attack. Its AP comes from its preset at
deployment and is spent independently for each unit. Enemy AP has no level gate or recovery
during combat. The AI predicts the same spending rule in its search.

#### Starting specials

The starter's damage is normal direct damage including bonuses, plus the following bonus based
on whether the primary target is at full HP or below full HP.

| Special | Attack class / ID | AP | Bonus vs full HP | Bonus vs below full HP | Additional effect |
|---|---|---:|---:|---:|---|
| **Power Strike** | `ATTACK_STRIKE` | 2 | +3 | +3 | None |
| **Opening Shot** | `ATTACK_SHOOT` | 2 | +4 | +1 | None |
| **Driving Thrust** | `ATTACK_REACH` | 2 | +1 | +1 | Knockback surviving target one open cell |
| **Crushing Bash** | `ATTACK_IMPACT` | 2 | +2 | +2 | Knockback (also provided by normal Impact) |
| **Wound Hunter** | `ATTACK_REND` | 2 | +1 | +3 | None |
| **Crescent Cut** | `ATTACK_ARC` | 2 | +4 | +4 | Diagonal target |
| **Siphon** | `ATTACK_DRAIN` | 2 | +3 | +3 | Retains healing |
| **Spring Blow** | `ATTACK_RECOIL` | 2 | +2 | +2 | Retains retreat |
| **Pincer Strike** | `ATTACK_FLANK` | 2 | +1 | +1 | Retains conditional base damage |
| **Detonation** | `ATTACK_BLAST` | 2 | +2 | +2 | Retains splash at the normal amount |

#### Signature specials

Determine additional victims, damage, support, and open destinations from the board before the
hit. Signatures use their class's normal attack effects unless specified below. Full damage for
Split Shot, Wall Slam, Backsweep, and Implosion is the primary attack's normal pre-defense
damage, including its level, equipment, and perk bonuses. These extra hits are secondary damage.
Apply the whole attack before deciding victory or defeat.

| Signature | Attack class | Effect |
|---|---|---|
| **Breach Cut** | `ATTACK_STRIKE` | +2 primary damage. Occupy the target's original cell. If it survives, move it into the attacker's vacated cell. |
| **Split Shot** | `ATTACK_SHOOT` | Deal full damage to each enemy in the two lateral cells beside the selected target, perpendicular to the firing line. Piercing Shot and Throughshot still follow that line. |
| **Hooking Thrust** | `ATTACK_REACH` | Requires range 2. +2 primary damage. Pull the survivor into the middle cell. If Through the Ranks let the hit pass through a living ally, swap that ally and the target. |
| **Wall Slam** | `ATTACK_IMPACT` | +3 primary damage. Requires blocked terrain, the board edge, or a living enemy immediately behind the target along the attack line. Deal full damage to each enemy in the two lateral cells beside the target. |
| **Feeding Frenzy** | `ATTACK_REND` | +1 primary damage. Each other wounded, orthogonally adjacent enemy takes its own normal Rend damage. At Blood Hunt rank, other enemies strictly below half maximum HP also qualify at orthogonal range 2 with an open middle cell. |
| **Whirlwind** | `ATTACK_ARC` | +2 primary damage. Every other diagonally adjacent enemy takes its own normal Arc damage. With Open Angle, every other orthogonally adjacent enemy takes normal Arc graze damage. The selected target must still be diagonal. Corner Sweep at the selected target can also damage enemies hit by a graze. |
| **Life Channel** | `ATTACK_DRAIN` | +2 primary damage. Heal each other living ally for the actual HP the primary target lost, reduced by 1 if it survives. On a kill with Soul Dividend, each other living ally instead heals up to 5 HP. Healing caps at each recipient's maximum HP. |
| **Backsweep** | `ATTACK_RECOIL` | +2 primary damage. If the attacker retreats, each other enemy orthogonally adjacent to the attacker's original cell or any cell entered during the retreat takes full damage once. Dragback still applies to the surviving primary target. |
| **Combined Arms** | `ATTACK_FLANK` | Each other living ally who can legally attack the target adds their own normal primary attack damage, with level, gear, and perk bonuses. Each other living ally orthogonally adjacent to the target who cannot attack it adds 2 damage. Apply target defenses to the combined hit. |
| **Implosion** | `ATTACK_BLAST` | +2 primary damage. Enemies exactly two cells away along the target's row or column take full damage. Each survivor moves one cell toward the primary target if that cell was open before the hit. The usual local splash retains its damage and Concussion rules. |

### 5.5 Implemented perks

Party members learn perks through the Party menu. Enemies use ranks from their presets. The
implementation catalog is `src/perks.def`. Attack perks apply to normal attacks and specials.
Movement damage bonuses apply to
engagement after voluntary moves. All tracks have four learnable ranks. Rank 4 effects are
resolved from the current board and the original target or destination, using the usual turn and AP rules.

| Track | Rank | Perk ID | Effect |
|---|---:|---|---|
| `MOVEMENT_STEP` | 1 | `HOLD_TOGETHER` | Reduce incoming direct damage from a normal attack or special by 1, to a minimum of 1, while orthogonally adjacent to a living ally before the hit. |
| `MOVEMENT_STEP` | 2 | `FOOTWORK` | A Step that deals engagement damage costs 0 HP. Quiet Steps and passes cost 1 HP. |
| `MOVEMENT_STEP` | 3 | `SHIELD_WALL` | Hold Together reduces direct damage by 2 total while next to a living ally, to a minimum of 1. |
| `MOVEMENT_STEP` | 4 | `SHIELD_REBOUND` | When orthogonally adjacent to at least one living ally, reflect half the incoming direct damage rounded down to the attacker as secondary damage. Apply Shield Wall to the remainder. Reflected damage applies as part of the same hit. |
| `MOVEMENT_LEAP` | 1 | `LANDING_STRIKE` | +1 engagement damage to the enemy when the Leap lands orthogonally adjacent to exactly one living enemy. |
| `MOVEMENT_LEAP` | 2 | `WIDE_LANDING` | +1 engagement damage to each enemy when the Leap lands orthogonally adjacent to exactly two living enemies. |
| `MOVEMENT_LEAP` | 3 | `SKYFALL` | +1 engagement damage to each orthogonally adjacent enemy when at least two are beside the landing. Total damage per enemy is 3 with exactly two and 2 with one, three or four. |
| `MOVEMENT_LEAP` | 4 | `SKYHOOK` | If exactly one living enemy is orthogonally adjacent to the landing before engagement, pull it onto the vacated takeoff cell if it survives the hit. |
| `MOVEMENT_CHARGE` | 1 | `SPEARHEAD` | On a one- or two-cell Charge, deal +1 engagement damage to the living enemy one cell directly ahead of the landing, in the direction traveled. |
| `MOVEMENT_CHARGE` | 2 | `MOMENTUM` | +1 engagement damage to every adjacent enemy after a two-cell Charge. A forward enemy takes 3 total engagement damage from both ranks. |
| `MOVEMENT_CHARGE` | 3 | `OVERRUN` | After engagement on a one- or two-cell Charge, push the surviving enemy directly ahead one open cell farther in the direction of travel. |
| `MOVEMENT_CHARGE` | 4 | `TRAMPLE` | A two-cell Charge can cross an enemy in the middle cell if the landing is open. The crossed enemy stays in place and takes Spearhead in addition to its ordinary landing engagement. Overrun still applies to a different surviving enemy directly ahead of the landing. |
| `MOVEMENT_VAULT` | 1 | `VAULT_STRIKE` | +1 engagement damage to the living enemy in the jumped cell. |
| `MOVEMENT_VAULT` | 2 | `VAULT_FORCE` | +1 engagement damage to every enemy adjacent to the landing cell. The jumped enemy takes 3 total engagement damage when both perks apply. |
| `MOVEMENT_VAULT` | 3 | `SHOCK_LANDING` | Deal 1 engagement damage to each enemy diagonally adjacent to the landing. |
| `MOVEMENT_VAULT` | 4 | `HIGH_VAULT` | A blocked or occupied two-cell landing can be replaced by the open cell three steps away on the same line. Both crossed enemies take Vault Strike. A crossed enemy beside the landing also takes normal landing engagement. Each direction offers one landing at most. |
| `MOVEMENT_GLIDE` | 1 | `CUTBACK` | +1 engagement damage after a one-cell Glide that lands beside exactly one living enemy. |
| `MOVEMENT_GLIDE` | 2 | `SLIPSTREAM` | +1 engagement damage to every adjacent enemy after a two-cell Glide. |
| `MOVEMENT_GLIDE` | 3 | `PASSING_CUT` | Deal 1 engagement damage to enemies orthogonally beside the takeoff cell or midpoint. Each enemy takes damage once, using landing damage when eligible. Cutback counts only orthogonal landing neighbors. |
| `MOVEMENT_GLIDE` | 4 | `DIAMOND_WAKE` | For a two-cell Glide, Passing Cut also reaches enemies diagonally adjacent to the takeoff or midpoint. Each enemy eligible for Passing Cut or landing engagement takes full two-cell landing damage once. |
| `ATTACK_STRIKE` | 1 | `KEEN_EDGE` | +1 direct damage against an enemy at full HP before the hit. |
| `ATTACK_STRIKE` | 2 | `SWORD_MASTERY` | +1 direct damage on every hit. |
| `ATTACK_STRIKE` | 3 | `DUELIST` | +2 direct damage if the target has no living orthogonally adjacent ally. |
| `ATTACK_STRIKE` | 4 | `BLADE_LOCK` | An isolated enemy beside a rank 4 Strike fighter cannot move voluntarily. Isolation uses the same condition as Duelist. |
| `ATTACK_SHOOT` | 1 | `LONGSHOT` | +1 direct damage at range 4. |
| `ATTACK_SHOOT` | 2 | `SHARPSHOOTER` | +1 direct damage at every legal range. |
| `ATTACK_SHOOT` | 3 | `PIERCING_SHOT` | Deal 2 damage to an enemy in the cell immediately behind the primary target along the shot, including on a primary kill. |
| `ATTACK_SHOOT` | 4 | `THROUGHSHOT` | Shoot the first enemy in a row or column at range 2 or farther. The same shot deals full damage to every enemy behind it through any gaps until terrain, a living ally, or the board edge stops it. Evaluate range and HP bonuses separately for each target. |
| `ATTACK_REACH` | 1 | `LUNGE` | +1 direct damage at range 2. |
| `ATTACK_REACH` | 2 | `SHORT_GRIP` | +2 direct damage at range 1. |
| `ATTACK_REACH` | 3 | `THROUGH_THE_RANKS` | Range-2 hits can pass through a living ally in the middle cell. Blocking terrain and enemies still screen attacks. |
| `ATTACK_REACH` | 4 | `PIKE_FENCE` | An enemy outside this fighter's legal Reach cannot voluntarily move to a cell the fighter could attack after it lands. Evaluate the intended board with the mover's origin vacated. Any newly threatening Pike Fence bars the move. |
| `ATTACK_IMPACT` | 1 | `BODY_CHECK` | +1 direct damage if a living unit occupies the cell directly behind the target before the hit. A board edge or blocked terrain alone grants no bonus. |
| `ATTACK_IMPACT` | 2 | `HEAVY_BLOW` | +1 direct damage on every hit. |
| `ATTACK_IMPACT` | 3 | `COLLISION` | Deal 3 damage to an enemy in the push destination, including on a primary kill. The occupied cell blocks the push for that hit. |
| `ATTACK_IMPACT` | 4 | `WRECKING_LINE` | Every enemy in the contiguous line directly behind the primary target takes Collision damage. Count the consecutive open cells beyond the original line before damage, then push every survivor that many cells away together. |
| `ATTACK_REND` | 1 | `BLOODLETTING` | Raises the threshold for 4 base damage to strictly below three quarters of the target's maximum HP. |
| `ATTACK_REND` | 2 | `BLOOD_SENSE` | +1 direct damage against an enemy below full HP before the hit. |
| `ATTACK_REND` | 3 | `BLOOD_RUSH` | +2 direct damage while the attacker is at or below half their own maximum HP. |
| `ATTACK_REND` | 4 | `BLOOD_HUNT` | Rend and Wound Hunter can hit an enemy strictly below half its maximum HP from range 2 along a clear row or column. The attacker stays in place. |
| `ATTACK_ARC` | 1 | `OPEN_ANGLE` | +2 direct damage on a normal attack or special against a diagonally adjacent target when both orthogonal corner cells are unblocked and free of living units. A normal attack can also graze an orthogonally adjacent target for 2 base damage plus level and equipment bonuses. The graze uses no Arc damage or splash perks. |
| `ATTACK_ARC` | 2 | `CROSSCUT` | +1 direct damage on every diagonal hit. Normal attacks and specials can target an enemy two cells along a diagonal when the middle cell is empty and unblocked. The Open Angle damage bonus, Inside Angle, and Corner Sweep require a diagonally adjacent primary target. |
| `ATTACK_ARC` | 3 | `INSIDE_ANGLE` | +2 direct damage if either orthogonal corner cell contains a living enemy. |
| `ATTACK_ARC` | 4 | `CORNER_SWEEP` | Any enemies in the two orthogonal corner cells take the primary hit's pre-mitigation damage as secondary damage. |
| `ATTACK_DRAIN` | 1 | `LIFE_TAP` | Raises healing from up to 1 HP to up to 2 HP. The surviving-target and maximum-HP caps still apply. Weapon and level damage bonuses can increase the surviving-target cap. |
| `ATTACK_DRAIN` | 2 | `DEEP_CUT` | +1 direct damage on every hit. |
| `ATTACK_DRAIN` | 3 | `DEEP_SIPHON` | Raises healing to up to 3 HP. The surviving-target and maximum-HP caps still apply. |
| `ATTACK_DRAIN` | 4 | `SOUL_DIVIDEND` | A finishing blow heals all living allies including the attacker for up to 5 HP each, capped at their own maximum HP. A surviving target uses the usual Drain healing. |
| `ATTACK_RECOIL` | 1 | `PARTING_BLOW` | +1 direct damage when the retreat cell is open and the attack completes the retreat, including on a killing blow. |
| `ATTACK_RECOIL` | 2 | `COUNTERFORCE` | +1 direct damage on every hit. |
| `ATTACK_RECOIL` | 3 | `SPRINGBACK` | Retreat up to two cells away from the target, stopping at the first obstruction. A retreat of either distance activates Parting Blow. |
| `ATTACK_RECOIL` | 4 | `DRAGBACK` | When the attacker retreats, the surviving target moves into the attacker's vacated cell. |
| `ATTACK_FLANK` | 1 | `ENCIRCLE` | +1 direct damage with allied support. |
| `ATTACK_FLANK` | 2 | `TACTICAL_EDGE` | +1 direct damage on every hit. |
| `ATTACK_FLANK` | 3 | `CONVERGING_BLADES` | +1 direct damage per other living ally orthogonally adjacent to the target. |
| `ATTACK_FLANK` | 4 | `BLIND_SIDE` | Flank can hit an enemy two cells away along a row or column, or one cell diagonally, if a living ally is orthogonally adjacent to both attacker and target. All living allies orthogonally adjacent to the target count for support as usual. |
| `ATTACK_BLAST` | 1 | `CLUSTER_BURST` | +1 primary damage if the attack hits at least two living splash targets. |
| `ATTACK_BLAST` | 2 | `SHRAPNEL` | +1 splash damage to each orthogonal secondary target. |
| `ATTACK_BLAST` | 3 | `SHOCKWAVE` | Deal 1 splash damage to each enemy diagonally adjacent to the primary target. Orthogonal splash still deals 2, and both types count toward Cluster Burst. |
| `ATTACK_BLAST` | 4 | `CONCUSSION` | Each surviving splash victim is pushed one cell straight away from the original primary target, including diagonal pushes, if its destination was open before the hit. |

The choice count is derived from level and learned ranks. Learned movement rank occupies `perk_ranks` bits 0–2; attack rank bits 3–5; bits 6–7 reserved. Learning a perk consumes one earned choice but does not directly spend gold, AP, or equipment.

## 6. Combat, encounters, and Malrec's practice sessions

### 6.1 Tactical combat core

- Combat board is **8×4 cells**. Up to **four** deployed party units and **four** enemies; battlefield selection chooses among the allowed map/tileset boards. Initial positions are randomized within designated deployment rectangles, respecting blocked cells.
- **Formation:** Before the first turn, the player may select a deployed party member and place them on any unblocked cell in the party's deployment rectangle. Choosing another party member swaps their cells. Formation changes only the starting positions for this encounter and costs no HP, AP or turn. B clears a pending selection or opens the confirmation. Canceling the confirmation keeps the current arrangement, and accepting it starts combat.
- The wearer of the Burglar's Cloak may start on any open cell, and the markers show every such cell
  while that member is selected (§4.1).
- The Formation panel appears while the cursor is on a legal starting cell. Hovering over a deployed party member or enemy shows the same actor information as in combat. Moved and swapped party members slide to their new cells together.
- The battle hover panel shows the unit's name above its class and HP/AP lines, on the half of the board opposite the cursor.
- One **unit action** (move, normal attack, special) consumes **the whole acting side's turn**. Sides alternate; a team may also pass. Automatic pass occurs if no legal action exists and no
  Showman's Hat swap is open (§4.1).
- **Move sequence:** Move to the destination, deal **1 base engagement damage** to every
  orthogonally adjacent living enemy, then apply movement perk and equipment effects. Overrun pushes a surviving
  forward enemy after engagement damage. The mover pays **1 HP** before any Footwork or equipment adjustment.
  Actors with **1 HP may move** and may fall from the movement price. If engagement kills the
  last opponent, victory is decided **before** movement HP is paid.
- **Attack sequence:** Spend AP once for a special. Determine primary damage, positional bonuses,
  and secondary victims from the original position. Apply Hold Together and Shield Wall to the
  primary hit if the target has learned them and is supported, then apply equipment protection. Apply all primary and secondary
  damage, then any Drain healing. Resolve knockback for a surviving victim or retreat for the
  attacker, using the original positions. Forced displacement requires an empty, unblocked cell inside the board and
  ignores movement class. It costs no HP and triggers no engagement or voluntary-move restriction. Check
  victory or defeat after all attack effects, then hand the turn to the other team if play continues.
  Ordinary damaging actions remove at least 1 HP from an opponent. Ash Cloak can waive the
  cost of one quiet move. Life Channel can restore more total HP than it removes and spends
  3 AP from the attacker's finite battle pool.
- Battle presentation follows the resolved action. Step walks, Leap arcs high, Charge accelerates,
  Vault springs over the crossed cells, and Glide leaves a diagonal trail. Attacks use class-specific
  contact effects, with arrows for Shoot and an orb for Blast. Starters and signatures cue their
  different wind-ups before contact. Damage, healing, and forced displacement animate on the units
  actually affected, including secondary hits, reflected damage, and perk effects. Damage bursts
  show actual HP lost, capped at 99 for display.
- During an attack, a centered banner reads `<actor> attacks <victim>!` or `<actor> uses <ability>!`
  for a starter or signature. The banner fits the measured text and uses the edge with fewer units
  involved in the action, favoring the edge farther from the target when both are equally clear.
- **Pass:** every living unit on that side loses **1 HP**, then battle checks for defeat. Passing is not a free defensive action.
- The enemy uses the deepest completed iteration up to four activations ahead. A one-ply pass
  orders the search, and the two-ply iteration finishes even if it exceeds the normal budget.
  The budget is 240 positions with four or fewer living units, scaled by `4 / living` on
  larger boards. A duel gets 264 positions. Two enemies against one party member get 156.
  From depth three onward, starting an iteration requires more budget when more actions are
  available or when the last two depths favored the same action.
- At a position that could improve the current search result, the enemy checks up to one
  counterattack against the last unit to act. The unit must have attacked or moved into a
  newly legal attack from the responder. It orders these replies by estimated kills, HP
  damage, and reflected damage, then resolves the best one using the ordinary search rules.
  The reply counts against the normal budget and can lower the position score.
- The position score values surviving units and remaining HP on both sides. A living unit below
  4 HP loses part of its survival value for each HP below that threshold. The best immediate
  strike is worth three times as much for the side that acts next. Base damage, likely kills,
  formation bonuses, and clear ranged attacks outside ordinary return range count toward the
  threat. A blocked firing lane counts as additional distance to an attack.
- The enemy applies a penalty to a prospective move's nonterminal search score when the move
  deals no damage and increases the mover's minimum geometric attack gap to any living party
  member. The gap uses the mover's base attack class and the party's positions before the move.
  The penalty applies once to the action under consideration for the current turn.
- When the enemy search predicts a party victory within its search depth regardless of its move,
  it chooses the line that leaves the party with the fewest total HP against the party's best
  reply. The number of turns until defeat carries no weight in that comparison.
- Hovering over a living unit shows its movement and attack class names above its current and
  maximum HP. Ranks 1–4 follow the class name, as in `Step 2 / Strike 3`. Rank 0 uses the name
  alone. Enemy panels show AP while the unit has AP remaining. Party panels show AP from level 3,
  including 0 AP. The panel fits the wider rendered line.
- A member in the Hero's Coat gets back up the first time they fall in a battle (§4.1).
- Zero-HP party members do not deploy in subsequent encounters until revived/rested. Battle outcome is victory/defeat, never a draw. Defeat returns to the title screen rather than applying quest rewards.
- Victory writes surviving and fallen party HP back to saved members; grants each roster member (including those not deployed or at 0 HP) **2 XP** and victory AP recovery; credits **3 G for each deployed enemy** plus any equipment gold bonus, subject to wallet cap. Then, if Alden is at 0 HP, **Alden revives with 1 HP**; other fallen members stay down.

Each tileset supplies six random boards. The defense uses a dedicated world board,
`BATTLEFIELD_VILLAGE_BRIDGE`, with a two-row crossing between the banks. Geometry and obstacles reside in `src/battlefields.cpp`.

| Tileset | Battlefield IDs |
|---|---|
| World | `BATTLEFIELD_GROVE`, `BATTLEFIELD_MEADOW`, `BATTLEFIELD_RIVERBANK`, `BATTLEFIELD_WOODLAND_PATH`, `BATTLEFIELD_QUARRY`, `BATTLEFIELD_RUINED_WALL` |
| Cave | `BATTLEFIELD_MINE_GALLERY`, `BATTLEFIELD_MINE_CROSSING`, `BATTLEFIELD_MINE_CHAMBER`, `BATTLEFIELD_CAVE_ROCKFALL`, `BATTLEFIELD_MINE_TRACKS`, `BATTLEFIELD_CRYSTAL_POOL` |
| Dungeon | `BATTLEFIELD_VAULT_HALL`, `BATTLEFIELD_VAULT_CRYPT`, `BATTLEFIELD_VAULT_COURT`, `BATTLEFIELD_VAULT_PASSAGE`, `BATTLEFIELD_VAULT_SHRINE`, `BATTLEFIELD_VAULT_TOMBS` |
| House | `BATTLEFIELD_HOUSE_TAVERN`, `BATTLEFIELD_HOUSE_STORE`, `BATTLEFIELD_HOUSE_HALL`, `BATTLEFIELD_HOUSE_DINING_ROOM`, `BATTLEFIELD_HOUSE_KITCHEN`, `BATTLEFIELD_HOUSE_LIBRARY` |

Each board has two disjoint deployment rectangles with at least four open cells each. On empty
terrain every legal starting cell has a route to the opposing deployment rectangle for each base
movement class. Cave Rockfall uses a cracked wall, fallen rocks and stalagmites to break up
firing lanes. The southern mine's encounters use the cave boards, and the sunken hall's the dungeon
boards (§6.3).

### 6.2 Enemy type presets

Enemy stats are fixed. Party size, composition, level, and equipment never scale them.

| `ENEMY_ID` | Name | Max HP | Movement | Attack | Starting AP | Sprite row |
|---|---|---:|---|---|---:|---:|
| `ENEMY_WOLF` | Wolf | 9 | Charge | Rend | 0 | 17 |
| `ENEMY_BRUTE` | Brute | 12 | Step | Impact | 0 | 25 |
| `ENEMY_GIANT_BAT` | Giant Bat | 6 | Glide | Arc | 0 | 18 |
| `ENEMY_GIANT_SPIDER` | Giant Spider | 7 | Leap | Flank | 0 | 19 |
| `ENEMY_SKELETON` | Skeleton | 10 | Step 2 | Reach 1 | 2 | 23 |
| `ENEMY_FLOATING_EYE` | Floating Eye | 8 | Vault 1 | Blast 2 | 3 | 29 |
| `ENEMY_GIANT_RAT` | Giant Rat | 5 | Step | Strike | 0 | 16 |
| `ENEMY_GIANT_BEETLE` | Giant Beetle | 10 | Charge 1 | Impact | 0 | 20 |
| `ENEMY_SNAKE` | Snake | 7 | Leap | Recoil 1 | 0 | 21 |
| `ENEMY_SLIME` | Slime | 8 | Step | Drain | 0 | 22 |
| `ENEMY_ZOMBIE` | Zombie | 12 | Step 1 | Rend 2 | 0 | 24 |
| `ENEMY_GOBLIN` | Goblin | 8 | Leap 1 | Shoot 1 | 2 | 26 |
| `ENEMY_GHOST` | Ghost | 11 | Glide 3 | Drain 2 | 2 | 27 |
| `ENEMY_MUSHROOM` | Mushroom | 10 | Step 1 | Blast 1 | 2 | 28 |
| `ENEMY_GOLEM` | Golem | 24 | Step 3 | Impact 4 | 3 | 30 |
| `ENEMY_MANTICORE` | Manticore | 14 | Vault 2 | Shoot 4 | 5 | 44 |
| `ENEMY_VETERAN` | Veteran | 17 | Glide 2 | Recoil 2 | 2 | 4 |
| `ENEMY_KING_SLIME` | King Slime | 24 | Step 3 | Impact 4 | 3 | 40 |
| `ENEMY_STONE_GIANT` | Stone Giant | 28 | Step 3 | Impact 4 | 3 | 39 |
| `ENEMY_MALREC` | Malrec | 22 | Vault 3 | Blast 3 | 5 | 31 |
| `ENEMY_DRAGON` | Dragon | 32 | Flight | See below | 6 | `BOSS_SPRITES` |
| `ENEMY_GARGOYLE` | Gargoyle | 17 | Glide 2 | Recoil 2 | 2 | 45 |
| `ENEMY_DIRE_MANTICORE` | Dire Manticore | 18 | Vault 3 | Shoot 4 | 6 | 44 |
| `ENEMY_DREAD_GARGOYLE` | Dread Gargoyle | 22 | Glide 3 | Recoil 3 | 3 | 45 |
| `ENEMY_SENTINEL` | Sentinel | 32 | Step 3 | Impact 4 | 4 | 30 |
| `ENEMY_WRAITH` | Wraith | 20 | Glide 3 | Drain 4 | 3 | 27 |
| `ENEMY_SEER` | Seer | 15 | Vault 2 | Blast 4 | 4 | 29 |
| `ENEMY_SHOWMAN` | Pettifer | 18 | Step 2 | Shoot 2 | 3 | 46 |
| `ENEMY_OSBERT` | Osbert | 16 | Step 2 | Flank 2 | 3 | 54 |

The manticore and the gargoyle are summoned beasts, like everything else abroad on the map: no
roaming enemy is a person. `ENEMY_VETERAN` is Voss alone, in his duel (§6.5), and `ENEMY_SHOWMAN` is
Pettifer alone, on the fair green (§2.29), and `ENEMY_OSBERT` Osbert alone, in his last store (§2.31).

**The ambush.** An encounter made with `battle_ambush` sets its enemies out on any open cells of the
board that no hero holds, in place of their own columns. Osbert's cloak does what the Burglar's Cloak
does for its wearer (§4.1).

**The showman's trade.** When an attack or special is aimed at Pettifer and leaves him standing, he
trades places with the living creature of his side that is farthest from him in grid steps, the first
in unit order among equals (`showman_trade`). It costs nothing, engages nobody, and comes after the
attack's own effects. Alone, he has nobody to trade with. The enemy's search plans with the same rule.

The five before Pettifer in the table are the **Venlor kin**, tougher forms of the manticore, gargoyle, golem, ghost, and
floating eye. Each wears its original's artwork and plays by its class rules, with more health and
a higher rank in each track, and none appears outside the ring of groups around the castle (§6.3).
The Sentinel's rank 4 Impact is Wrecking Line, the Wraith's rank 4 Drain heals every ally when it
kills (Soul Dividend), and the Seer's rank 4 Blast pushes the splash victims (Concussion).
Careful-player win rates for some groups of them, from `tools/simulate_balance.py` as a mean over
every class pair of Alden at level 8 with the Hunter's Blade and Leather Jerkin and Garrick at level
6 with the Cleaver Axe and Guardian Crest, are in §6.3's table of the ring.

#### The dragon on the ritual circle

The dragon fights alone on `BATTLEFIELD_RITUAL`, an open dungeon board. Heroes deploy
in the leftmost two columns. The dragon starts at (6,1) and fills a 2×2 square.
The dragon always starts with 32 HP and 6 AP. Its panel shows `??? / ???`, HP,
and remaining AP, including zero.

Each reachable part is a valid target for ordinary and special attacks. The near
side blocks shots through the body. All four cells belong to one unit, so a hit,
a splash, or a landing can damage it only once per action. Push, pull, and swap
effects cannot displace it. Movement costs and engagement bonuses still apply.

| Action | Rule |
|---|---|
| Flight | Shift the whole square one cell in any direction. The landing must fit and contain no hero. Deal 1 to each orthogonally adjacent hero, then pay 1 HP unless this wins the fight. |
| Bite | Deal 5 to a lone adjacent hero, including diagonals. |
| Tail Sweep | If multiple heroes are adjacent, deal 3 to each instead of biting. |
| Fireball | Deal 3 to one hero two to four cells away in any direction. Other heroes provide no cover. |
| Dragon Breath | Spend 2 AP to mark the most populated row, preferring the upper row on a tie. After one party action, burn that row for 6 per hero, even if all targets moved away. The attack uses the whole turn. |

`src/battle_dragon.cpp` selects actions independently of the ordinary enemy search.
Distance is the larger coordinate difference from the nearest occupied cell. Prefer
the nearest living hero, then the lowest HP, then deployment order. Fly toward a
hero beyond firing range. In range, prepare breath whenever at least 2 AP remain
and the last action was not a breath attack. The turn after fire, fly toward a
hero two cells away if possible and above 1 HP. Otherwise use the applicable
direct or ranged attack. After three breaths, the dragon can still shoot.

At 16 HP or below, the dragon roars once, Malrec interrupts, and the wings beat
faster. Bite increases to 6 and breath to 7. A killing hit ends the fight immediately.
The live unit's AP byte packs AP in bits 0–2, the marked row plus one in bits 3–5
(0 idle, 5 recovering). Bits 6–7 are unused. This state lasts only for the battle.

### 6.3 Authored map encounters (catalog order is save-sensitive)

The catalog is `VillageEnemies`, `SouthRoadEnemies`, `StoneGuardianEnemies`, `CountrysideEnemies`,
`LowlandEnemies`, `SouthernMineEnemies`, `SunkenHallEnemies`, `StonehavenEnemies`, `RuinEnemies`, `MalrecCellarEnemies`, `UndercroftEnemies`, `BridgeEnemies`, `HollowEnemies`, `SealEnemies`, `CrossingEnemies`, `VenlorEnemies`, `ChainsEnemies`, `MoonEnemies`, `FordEnemies`, `BriarEnemies`, `GraveyardEnemies`, `GatehouseEnemies`, `ClockmakerEnemies`, `HeadlandEnemies`, and `FamiliarEnemies`. List order defines each spawn's defeat flag via `enemy_defeated_flag_at`.
Except where listed, battles use the world boards. Victory gives the ordinary rewards from §6.1.

| Spawn / NPC ID | Marker | Availability and behavior | Battle | Respawn |
|---|---|---|---|---|
| **0 / 76** (giant rat) | `RatNest` | `FLAG_RAT_ACCEPTED`. Stands still (`ENEMY_WANDER`, zero range) until `FLAG_MENU_PARTY`, then chases: detect 10 tiles, disengage and leash 12 tiles | `ENEMY_GIANT_RAT` ×1, house boards | `RESPAWN_NEVER` |
| **1 / 77** (giant bat) | `MineBat` | `FLAG_TROUBLE_STARTED`. Wanders 16x8 pixels | Clearing group: `ENEMY_GIANT_BAT` and `ENEMY_GIANT_RAT`, world boards | `RESPAWN_NEVER` |
| **2 / 78** (giant rat) | `MineRat` | As spawn 1 | Clearing group | `RESPAWN_NEVER` |
| **3 / 79** (skeleton) | `TowerSkeleton` | `FLAG_WATCHMAN_STARTED`. Wanders 16x8 pixels | Tower group: `ENEMY_SKELETON` and `ENEMY_GIANT_BAT`, world boards | `RESPAWN_NEVER` |
| **4 / 80** (giant bat) | `TowerBat` | As spawn 3 | Tower group | `RESPAWN_NEVER` |
| **5 / 81** (snake) | `RoadSnake` | `FLAG_TROUBLE_REPORTED`. Wanders 32x16 pixels | `ENEMY_SNAKE` ×1 | `RESPAWN_SUMMONED` |
| **6 / 82** (slime) | `RoadSlime` | As spawn 5 | `ENEMY_SLIME` ×1 | `RESPAWN_SUMMONED` |
| **7 / 83** (giant spider) | `RoadSpider` | `FLAG_TROUBLE_REPORTED`. Chases with the distances below | `ENEMY_GIANT_SPIDER` ×1 | `RESPAWN_SUMMONED` |
| **8 / 84** (wolf) | `RoadWolf` | As spawn 7 | `ENEMY_WOLF` ×1 | `RESPAWN_SUMMONED` |
| **9 / 85** (golem) | `StoneGuardian` | Scripted approach at the landslide (§7.10) | `ENEMY_GOLEM` ×1 | `RESPAWN_NEVER` |

The following encounters are available with `FLAG_TROUBLE_REPORTED` north of the Stone Guardian
and with `FLAG_STONE_GUARDIAN_DEFEATED` to the south. All use `RESPAWN_SUMMONED`. Each has one map
actor, using the sprite of the first enemy listed. It moves at `SPEED_NORMAL` and wanders up to
16 pixels on each axis with the default 48-frame pause and walk plus jitter. The chasing actors
(`ENEMY_CHASE`) wander until detection at Manhattan distance 3 tiles, disengage at 5 tiles or a
6-tile home leash, and then return home.

| Spawn / NPC ID | Marker | Behavior | Battle |
|---|---|---|---|
| **10 / 86** | `MeadowBat` | Wander | `ENEMY_GIANT_BAT` ×1 |
| **11 / 87** | `EastMeadowBeetle` | Chase | `ENEMY_GIANT_BEETLE` ×1 |
| **12 / 88** | `CampRats` | Wander | `ENEMY_GIANT_RAT` ×2 |
| **13 / 89** | `ForkSnakes` | Wander | `ENEMY_SNAKE` ×2 |
| **14 / 90** | `WestBankBat` | Wander | `ENEMY_GIANT_BAT`, `ENEMY_GIANT_RAT` |
| **15 / 91** | `HillsideSkeleton` | Wander | `ENEMY_SKELETON`, `ENEMY_GIANT_RAT` |
| **16 / 92** | `PondSpiders` | Chase | `ENEMY_GIANT_SPIDER`, `ENEMY_GIANT_BAT` |
| **17 / 93** | `RidgeBrute` | Wander | `ENEMY_BRUTE`, `ENEMY_GIANT_BEETLE` |
| **18 / 94** | `QuarryBeetles` | Wander | `ENEMY_GIANT_BEETLE` ×2 |
| **19 / 95** | `QuarryBrute` | Wander | `ENEMY_BRUTE`, `ENEMY_GOBLIN` |
| **20 / 96** | `QuarryGhost` | Chase | `ENEMY_GHOST`, `ENEMY_GIANT_BAT` |
| **21 / 97** | `LowlandMushroom` | Wander | `ENEMY_MUSHROOM`, `ENEMY_SLIME` |
| **22 / 98** | `OakSpiders` | Chase | `ENEMY_GIANT_SPIDER`, `ENEMY_SNAKE`, `ENEMY_GIANT_BAT` |
| **23 / 99** | `StreamBeetle` | Wander | `ENEMY_GIANT_BEETLE`, `ENEMY_MUSHROOM` |
| **24 / 100** | `EastRoadGoblin` | Wander | `ENEMY_GOBLIN`, `ENEMY_ZOMBIE` |
| **25 / 101** | `CragSkeleton` | Wander | `ENEMY_SKELETON`, `ENEMY_ZOMBIE`, `ENEMY_GIANT_BAT` |
| **26 / 102** | `WestMeadowWolves` | Chase | `ENEMY_WOLF` ×2, `ENEMY_GIANT_SPIDER` |
| **27 / 103** | `SouthMeadowWolf` | Chase | `ENEMY_WOLF`, `ENEMY_GIANT_SPIDER` |
| **28 / 104** | `FarBankMushroom` | Wander | `ENEMY_MUSHROOM`, `ENEMY_SLIME`, `ENEMY_GIANT_RAT` |
| **29 / 105** | `EastLowlandBrute` | Wander | `ENEMY_BRUTE`, `ENEMY_GOBLIN`, `ENEMY_GIANT_BEETLE` |

The southern mine's three encounters (§7.13) are available from the start of the game, all with
`RESPAWN_NEVER`, and use the cave boards (`BATTLEFIELDS_CAVE`). Each has one map actor.

| Spawn / NPC ID | Marker | Behavior | Battle |
|---|---|---|---|
| **30 / 106** | `MineSkeleton` | Wander 32x16 pixels | `ENEMY_SKELETON` ×1 |
| **31 / 107** | `MineGoblins` | Chase: stands still until detection at 4 tiles, disengages at 6 tiles, 7-tile home leash | `ENEMY_GOBLIN` ×2 |
| **32 / 108** | `MineRats` | Wander 48x32 pixels | `ENEMY_GIANT_RAT` ×4 |

The sunken hall's two spiders (§7.14) are one group: one battle against `ENEMY_GIANT_SPIDER` ×2 on
the dungeon boards (`BATTLEFIELDS_DUNGEON`), `RESPAWN_NEVER`. Both actors chase.

| Spawn / NPC ID | Marker | Behavior | Battle |
|---|---|---|---|
| **33 / 109** | `SunkenSpiderWest` | Chase: wanders 32x16 pixels, detects at 4 tiles, disengages at 6 tiles, 7-tile home leash | The spiders' group |
| **34 / 110** | `SunkenSpiderEast` | As spawn 33 | The spiders' group |

Spawn 35 is the duel with Voss (§6.5). It has no map actor and is never available as an encounter
of its own: `veteran_talk` starts it by `encounter_contact`. Spawn 36 is the creatures of the
meadow mark (§7.17). Careful-player win rates for the ghost and the skeleton, from
`tools/simulate_balance.py --enemies ghost+skeleton --party "alden:level=3 garrick:level=1"`: 100%.

| Spawn / NPC ID | Marker | Behavior | Battle |
|---|---|---|---|
| **35 / 111** | `VossQuarters` | No actor; contact only from the conversation (§6.5) | `ENEMY_VETERAN` ×1 on the house boards (`BATTLEFIELDS_HOUSE`) |
| **36 / 112** | `EastMarkCreatures` | `FLAG_RUBBINGS_STARTED`. Wanders 16x8 pixels beside the meadow mark (§7.17), `RESPAWN_NEVER` | `ENEMY_GHOST`, `ENEMY_SKELETON`, world boards |
| **37 / 113** | `RuinsMark` | No map actor, triggered by the ruin scene (§2.6), `RESPAWN_NEVER` | `ENEMY_SLIME` ×1, world boards |
| **38 / 114** | `MalrecCellarSlime` | Wanders 32x16 pixels, `RESPAWN_NEVER` | `ENEMY_SLIME` ×1, dungeon boards |
| **39 / 115** | `MalrecCellarEye` | Wanders 32x16 pixels, `RESPAWN_NEVER` | `ENEMY_FLOATING_EYE` ×1, dungeon boards |
| **40 / 116** | `UndercroftRat` | North gate wedged, wanders 16x16 pixels, `RESPAWN_NEVER` | Three giant rats, dungeon boards |
| **41 / 117** | `UndercroftGhost` | North gate wedged, wanders 16x16 pixels, `RESPAWN_NEVER` | Ghost and giant bat, dungeon boards |
| **42 / 118** | `TimberBeetles` | `FLAG_SEAL_MAP_READ`, wanders 16x16 pixels, `RESPAWN_NEVER` | Two giant beetles, world boards |
| **43 / 119** | `HollowBats` | Wanders 16x16 pixels, `RESPAWN_NEVER` | Giant bat, mushroom, and giant beetle, cave boards |
| **44 / 120** | `HollowGhost` | Wanders 16x16 pixels, `RESPAWN_NEVER` | Ghost, snake, and slime, cave boards |
| **45 / 121** | `SealChamberKing` | Actorless after Malrec's scene, `RESPAWN_NEVER` | King Slime, dungeon boards (§2.16) |
| **46 / 122** | `BarnLaneBat` | Wanders after the alarm, `RESPAWN_NEVER` | Giant bat, giant rat and mushroom |
| **47 / 123** | `CrossingWave` | Actorless, `RESPAWN_NEVER` | Brute, snake and up to two others (§2.17) |
| **48 / 124** | `CrossingGiant` | Actorless, `RESPAWN_NEVER` | Stone giant and optional giant bat (§2.17) |
| **49 / 125** | `BanquetRats` | Wanders after the statues align | Four giant rats |
| **50 / 126** | `LooseMonsters` | Wanders after the banquet | Ghost, zombie, and giant spider |
| **51 / 127** | `FirstSummons` | Actorless | Mushroom, brute, and giant bat |
| **52 / 128** | `SecondSummons` | Actorless | Floating eye, snake, and giant beetle |
| **53 / 129** | `WizardDuel` | Actorless | Malrec |
| **54 / 130** | `LastDragon` | Actorless | Dragon |
| **55 / 131** | `ChainsCell` | Actorless, `RESPAWN_NEVER` | Brute and two goblins, cave boards (§2.19) |
| **56 / 132** | `MoonWagon` | Actorless, `RESPAWN_NEVER` | Two wolves, on the woodland path's board (§2.21) |
| **57 / 133** | `FordCoil` | Actorless, `RESPAWN_NEVER` | Snake and slime, on the riverbank's board (§2.22) |
| **58 / 134** | `OrchardHeart` | Actorless, `RESPAWN_NEVER` | Giant spider and two mushrooms, on the grove's board (§2.23) |
| **59 / 135** | `BellGuard` | Actorless, `RESPAWN_NEVER` | Two skeletons and a zombie, world boards (§2.24) |
| **60 / 136** | `GardenGhost` | Available once the stone guardian has fallen, like the lowland creatures. Stands still on the old garden path (`ENEMY_WANDER`, zero range) | Ghost and slime, world boards (§7.15) | `RESPAWN_NEVER` |
| **61 / 137** | `ArmorStand` | Actorless, `RESPAWN_NEVER`. A bout (§6.6) | `ENEMY_GOLEM` ×1, house boards (§2.25) |
| **62 / 138** | `CorinBench` | Actorless, `RESPAWN_NEVER` | Two goblins, on the store's board (§2.26). Its defeat bit is also set by the riddle |
| **63 / 139** | `ShipSite` | Actorless, `RESPAWN_NEVER` | Ghost and two skeletons, meadow and riverbank boards (§2.27) |
| **64 / 140** | `RatHall` | Actorless, `RESPAWN_NEVER` | Three `ENEMY_GIANT_RAT`s, house boards (§2.28). Its defeat bit is `FLAG_FAMILIAR_CLEAR` (`ENEMY_DEFEAT_CAPACITY` is 131) |
| **65 / 141** | `TollBridgeGuard` | `FLAG_TROUBLE_REPORTED`. Guard: stands still (`ENEMY_WANDER` with zero range). `RESPAWN_NEVER` | `ENEMY_MANTICORE`, `ENEMY_FLOATING_EYE`, world boards |
| **66 / 142** | `VenlorRoadPatrol` | `FLAG_TROUBLE_REPORTED`. Patrol: walks to and fro along its route from (82, 20) to (91, 20), pausing 24 frames at each end and releasing its place when out of sight. `RESPAWN_SUMMONED` | `ENEMY_ZOMBIE` ×2, `ENEMY_SKELETON`, world boards |
| **67 / 143** | `VenlorForkManticores` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_MANTICORE` ×2, `ENEMY_FLOATING_EYE`, world boards |
| **68 / 144** | `NorthShoreGhosts` | `FLAG_TROUBLE_REPORTED`. Wanders 32 pixels across and 16 up and down. `RESPAWN_SUMMONED` | `ENEMY_GHOST` ×2, `ENEMY_ZOMBIE`, world boards |
| **69 / 145** | `PlateauGate` | `FLAG_TROUBLE_REPORTED`. Guard: stands still (`ENEMY_WANDER` with zero range). `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_SKELETON` ×2, world boards |
| **70 / 146** | `PlateauChestGuard` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_SKELETON`, `ENEMY_GIANT_BEETLE`, world boards |
| **71 / 147** | `PlateauEye` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_FLOATING_EYE`, `ENEMY_GIANT_BAT`, `ENEMY_GIANT_SPIDER`, world boards |
| **72 / 148** | `NorthMeadowWolves` | `FLAG_TROUBLE_REPORTED`. Fast keen hunter: as `K`, at the speed of the traveler. `RESPAWN_SUMMONED` | `ENEMY_WOLF` ×3, world boards |
| **73 / 149** | `FarNorthSkeletons` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SKELETON` ×2, `ENEMY_GHOST`, world boards |
| **74 / 150** | `KeepLawnPatrol` | `FLAG_TROUBLE_REPORTED`. Patrol: walks to and fro along its route from (100, 35) to (112, 35), pausing 24 frames at each end and releasing its place when out of sight. `RESPAWN_SUMMONED` | `ENEMY_SKELETON` ×2, `ENEMY_ZOMBIE`, world boards |
| **75 / 151** | `KeepLawnGargoyle` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_GARGOYLE`, `ENEMY_MANTICORE`, `ENEMY_SKELETON`, world boards |
| **76 / 152** | `EastLawnGolem` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GOLEM`, `ENEMY_ZOMBIE`, `ENEMY_GIANT_BAT`, world boards |
| **77 / 153** | `KeepShoreManticores` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_MANTICORE` ×3, world boards |
| **78 / 154** | `HeadlandRoadGhost` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GHOST`, `ENEMY_MANTICORE`, `ENEMY_SKELETON`, world boards |
| **79 / 155** | `BridgeheadBats` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GIANT_BAT` ×2, `ENEMY_GIANT_SPIDER`, world boards |
| **80 / 156** | `EastRoadBrute` | `FLAG_TROUBLE_REPORTED`. Wanders 32 pixels across and 16 up and down. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_GOBLIN`, world boards |
| **81 / 157** | `ForkSignZombies` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_ZOMBIE` ×2, world boards |
| **82 / 158** | `LakeChestGuard` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_SKELETON`, `ENEMY_BRUTE`, world boards |
| **83 / 159** | `RoadSpiders` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GIANT_SPIDER` ×2, `ENEMY_GIANT_BAT`, world boards |
| **84 / 160** | `OrchardWolves` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_WOLF` ×2, world boards |
| **85 / 161** | `EastMeadowMushrooms` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_MUSHROOM`, `ENEMY_SLIME`, world boards |
| **86 / 162** | `MeadowMarkSkeletons` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SKELETON`, `ENEMY_ZOMBIE`, world boards |
| **87 / 163** | `EastRoadPatrolNorth` | `FLAG_TROUBLE_REPORTED`. Patrol: walks to and fro along its route from (93, 54) to (93, 64), pausing 24 frames at each end and releasing its place when out of sight. `RESPAWN_SUMMONED` | `ENEMY_GOBLIN` ×2, `ENEMY_GIANT_BEETLE`, world boards |
| **88 / 164** | `EastRoadPatrolSouth` | `FLAG_TROUBLE_REPORTED`. Patrol: walks to and fro along its route from (93, 68) to (93, 78), pausing 24 frames at each end and releasing its place when out of sight. `RESPAWN_SUMMONED` | `ENEMY_SKELETON`, `ENEMY_ZOMBIE`, `ENEMY_GIANT_BAT`, world boards |
| **89 / 165** | `RiverbankSnakes` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SNAKE` ×2, `ENEMY_SLIME`, world boards |
| **90 / 166** | `MidRidgeGoblins` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GOBLIN` ×2, world boards |
| **91 / 167** | `EastStripBrute` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_GOBLIN`, world boards |
| **92 / 168** | `EastStripBeetles` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_GIANT_BEETLE` ×2, world boards |
| **93 / 169** | `SouthRoadWolves` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_WOLF` ×2, world boards |
| **94 / 170** | `StonehavenNorthBrute` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_GIANT_BEETLE`, world boards |
| **95 / 171** | `RuinNicheGuard` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SKELETON`, `ENEMY_ZOMBIE`, world boards |
| **96 / 172** | `NorthMeadowRats` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_GIANT_RAT` ×2, `ENEMY_GIANT_BAT`, world boards |
| **97 / 173** | `CaveRoadSlimes` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SLIME` ×2, world boards |
| **98 / 174** | `NorthwestBrute` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_GIANT_RAT`, world boards |
| **99 / 175** | `NorthRidgeSpiders` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GIANT_BAT`, `ENEMY_GIANT_SPIDER`, world boards |
| **100 / 176** | `NortheastSnakes` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SNAKE` ×2, world boards |
| **101 / 177** | `QuarryTerraceGuard` | `FLAG_STONE_GUARDIAN_DEFEATED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_GIANT_BEETLE`, world boards |
| **102 / 178** | `AbbeyNorthBeetles` | `FLAG_STONE_GUARDIAN_DEFEATED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_GIANT_BEETLE`, `ENEMY_GIANT_RAT`, world boards |
| **103 / 179** | `AbbeyEastGhost` | `FLAG_STONE_GUARDIAN_DEFEATED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GHOST`, `ENEMY_GIANT_BAT`, world boards |
| **104 / 180** | `SouthRoadWest` | `FLAG_STONE_GUARDIAN_DEFEATED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_WOLF`, `ENEMY_GIANT_SPIDER`, world boards |
| **105 / 181** | `SouthCentralBrute` | `FLAG_STONE_GUARDIAN_DEFEATED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_GOBLIN`, world boards |
| **106 / 182** | `SouthBankSlimes` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SLIME`, `ENEMY_MUSHROOM`, `ENEMY_GIANT_RAT`, world boards |
| **107 / 183** | `FarSouthwestSnakes` | `FLAG_STONE_GUARDIAN_DEFEATED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SNAKE` ×2, `ENEMY_GIANT_BAT`, world boards |
| **108 / 184** | `AbbeySouthSkeletons` | `FLAG_STONE_GUARDIAN_DEFEATED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SKELETON`, `ENEMY_GIANT_RAT`, world boards |
| **109 / 185** | `SouthmostBrute` | `FLAG_STONE_GUARDIAN_DEFEATED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_BRUTE`, `ENEMY_GIANT_BEETLE`, world boards |
| **110 / 186** | `CenterHillSkeletons` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SKELETON`, `ENEMY_ZOMBIE`, world boards |
| **111 / 187** | `CenterRidgeSpiders` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GIANT_SPIDER` ×2, world boards |
| **112 / 188** | `WestOfStonehavenWolves` | `FLAG_TROUBLE_REPORTED`. Hunter: notices at 3 tiles, gives up at 5 tiles or a 6-tile leash. `RESPAWN_SUMMONED` | `ENEMY_WOLF`, `ENEMY_GIANT_SPIDER`, world boards |
| **113 / 189** | `SouthRoadGoblins` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_GOBLIN` ×2, world boards |
| **114 / 190** | `StonehavenSouthSlimes` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SLIME` ×2, `ENEMY_MUSHROOM`, world boards |
| **115 / 191** | `MidSouthMushrooms` | `FLAG_STONE_GUARDIAN_DEFEATED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_MUSHROOM` ×2, world boards |
| **116 / 192** | `CastleGateWest` | `FLAG_TROUBLE_REPORTED`. Guard: stands still (`ENEMY_WANDER` with zero range). `RESPAWN_SUMMONED` | `ENEMY_SENTINEL`, `ENEMY_GOLEM`, `ENEMY_DIRE_MANTICORE`, `ENEMY_SEER`, world boards |
| **117 / 193** | `CastleGateEast` | `FLAG_TROUBLE_REPORTED`. Guard: stands still (`ENEMY_WANDER` with zero range). `RESPAWN_SUMMONED` | `ENEMY_SENTINEL` ×2, `ENEMY_WRAITH` ×2, world boards |
| **118 / 194** | `CourtyardPatrol` | `FLAG_TROUBLE_REPORTED`. Patrol: walks to and fro along its route from (108, 21) to (119, 21), pausing 24 frames at each end and releasing its place when out of sight. `RESPAWN_SUMMONED` | `ENEMY_SENTINEL`, `ENEMY_DREAD_GARGOYLE`, `ENEMY_WRAITH`, `ENEMY_DIRE_MANTICORE`, world boards |
| **119 / 195** | `CourtyardHunters` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_DREAD_GARGOYLE` ×2, `ENEMY_DIRE_MANTICORE`, `ENEMY_SEER`, world boards |
| **120 / 196** | `BridgeheadManticores` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_DIRE_MANTICORE` ×3, `ENEMY_SEER`, world boards |
| **121 / 197** | `BridgeheadGargoyles` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_DREAD_GARGOYLE`, `ENEMY_GARGOYLE` ×2, `ENEMY_MANTICORE`, world boards |
| **122 / 198** | `EastStripWatch` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SENTINEL`, `ENEMY_GARGOYLE`, `ENEMY_MANTICORE` ×2, world boards |
| **123 / 199** | `NorthCliffEyes` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SEER` ×2, `ENEMY_DREAD_GARGOYLE`, `ENEMY_DIRE_MANTICORE`, world boards |
| **124 / 200** | `NorthLawnGhosts` | `FLAG_TROUBLE_REPORTED`. Wanders 32 pixels across and 16 up and down. `RESPAWN_SUMMONED` | `ENEMY_WRAITH` ×2, `ENEMY_SENTINEL`, `ENEMY_MANTICORE`, world boards |
| **125 / 201** | `RoadForkGargoyles` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_DREAD_GARGOYLE`, `ENEMY_GARGOYLE`, `ENEMY_SKELETON`, `ENEMY_MANTICORE`, world boards |
| **126 / 202** | `WestRoadManticores` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_DIRE_MANTICORE` ×2, `ENEMY_MANTICORE`, `ENEMY_SEER`, world boards |
| **127 / 203** | `RoadsideGhosts` | `FLAG_TROUBLE_REPORTED`. Wanders 32 pixels across and 16 up and down. `RESPAWN_SUMMONED` | `ENEMY_WRAITH` ×2, `ENEMY_GHOST` ×2, world boards |
| **128 / 204** | `PlateauFootGolems` | `FLAG_TROUBLE_REPORTED`. Keen hunter: notices at 4 tiles, gives up at 7 tiles or a 9-tile leash. `RESPAWN_SUMMONED` | `ENEMY_GOLEM` ×2, `ENEMY_MANTICORE`, `ENEMY_GIANT_BAT`, world boards |
| **129 / 205** | `SouthBankGargoyles` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_DREAD_GARGOYLE`, `ENEMY_GARGOYLE`, `ENEMY_MANTICORE`, `ENEMY_SKELETON`, world boards |
| **130 / 206** | `WestBankEyes` | `FLAG_TROUBLE_REPORTED`. Wanders 16 pixels on each axis. `RESPAWN_SUMMONED` | `ENEMY_SEER` ×2, `ENEMY_WRAITH`, `ENEMY_DIRE_MANTICORE`, world boards |
| **131 / 207** | `SealChamberRing` | No actor; a chamber slime's touch starts it (§2.16). No defeat flag | `ENEMY_SLIME` ×1, dungeon boards |
| **132 / 208** | `LoomStool` | Actorless, `RESPAWN_NEVER` | `ENEMY_WOLF` ×2, the meadow's board (§2.29) |
| **133 / 209** | `RoseBridgeGuard` | `rose_trail_read()`. Wanders 8 pixels on each axis, `RESPAWN_NEVER` | `ENEMY_GARGOYLE`, `ENEMY_SNAKE`, the riverbank's board (§2.29) |
| **134 / 210** | `HallCreature` | Wanders 8 pixels on each axis, `RESPAWN_NEVER` | `ENEMY_MANTICORE`, `ENEMY_MUSHROOM`, dungeon boards (§2.29) |
| **135 / 211** | `FairGreenStage` | Actorless, `RESPAWN_NEVER` | `ENEMY_SHOWMAN`, `ENEMY_WOLF`, `ENEMY_GIANT_SPIDER`, the meadow's board (§2.29) |
| **136 / 212** | `TarnSlimes` | `BERTRAM_TARN_OPEN`. Wanders 8 pixels on each axis, `RESPAWN_NEVER` | `ENEMY_SLIME` ×3, cave boards (§2.30) |
| **137 / 213** | `TorBrute` | `BERTRAM_TOR_OPEN`. Wanders 8 pixels on each axis, `RESPAWN_NEVER` | `ENEMY_BRUTE`, `ENEMY_GIANT_BAT`, cave boards (§2.30) |
| **138 / 214** | `CragSpiders` | `BERTRAM_CRAG_OPEN`. Wanders 8 pixels on each axis, `RESPAWN_NEVER` | `ENEMY_GIANT_SPIDER` ×2, `ENEMY_GIANT_BAT`, cave boards (§2.30) |
| **139 / 215** | `StrandStage` | Actorless, `RESPAWN_NEVER` | `ENEMY_MANTICORE`, `ENEMY_WOLF`, cave boards (§2.30) |
| **140 / 216** | `MillNest` | `BURGLAR_MILL_OPEN`. Chase: stands at the torn sack until detection at 7 tiles, disengages at 10 tiles, 9-tile home leash, `RESPAWN_NEVER` | `ENEMY_GIANT_RAT` ×2, `ENEMY_GIANT_BEETLE`, dungeon boards (§2.31) |
| **141 / 217** | `LakeNest` | `BURGLAR_LAKE_OPEN`. As the mill's | `ENEMY_SLIME` ×2, `ENEMY_SNAKE`, dungeon boards (§2.31) |
| **142 / 218** | `Handcart` | Actorless, `RESPAWN_NEVER` | `ENEMY_BRUTE`, `ENEMY_GOBLIN`, world boards (§2.31) |
| **143 / 219** | `QuarryNest` | `BURGLAR_QUARRY_OPEN`. As the mill's | `ENEMY_GIANT_BEETLE` ×2, `ENEMY_GIANT_BAT`, dungeon boards (§2.31) |
| **144 / 220** | `VaultStage` | Actorless, `RESPAWN_NEVER` | `ENEMY_OSBERT`, `ENEMY_GIANT_RAT` ×2, dungeon boards, an ambush (§2.31, §6.2) |

Spawns 65 to 130 are the wilderness (`src/logic/wilderness.h`, appended to the catalog after the
Familiar's rats, so no earlier identity moves). Each has one map actor, `RESPAWN_SUMMONED`, and a
defeat bit in the run that begins at `FLAG_WILD_FIRST`, except `TollBridgeGuard`, the guard on the
bridge to Venlor, whose win is permanent. Every group is a battle of two to four on the world
boards. They come in five kinds. A **guard** stands on its tile and holds a pass or a crossing, so
the traveler cannot go by without touching it. A **wanderer** walks about its post. A **hunter**
wanders until the traveler comes within its detect distance, chases, and gives up at its
disengage distance or leash. A **keen hunter** (`WILD_KEEN`) sees at 4 tiles. A **fast hunter**
(`NorthMeadowWolves`) is keen and moves as fast as the traveler, so only its leash ends the chase.
A **patrol** follows a route of the outdoor map's Routes layer to and fro. Four of the groups guard
the chests of §7.18. The creatures of the lowlands, west of tile column 64 and south of row 62,
wait for `FLAG_STONE_GUARDIAN_DEFEATED`, and the rest for `FLAG_TROUBLE_REPORTED` (`RoadHooks` and
`LowlandHooks`, §6.3's earlier rows). The nearer to Venlor, the more of them there are and the harder:
at least 15 of them stand within 50 tiles of the door, at least 7 of those with a manticore, golem,
floating eye, or gargoyle, and the groups past 90 tiles are of beasts alone.
`tests/test_content.py` proves that every site is open ground clear
of the handlers, the doors and the other spawns, that each route is clear and that the
guard at the bridge and the plateau's ramp cannot be passed without contact.

**The ring around Venlor's castle** is spawns 116 to 130, the densest and strongest ground of the
map. Every group of it has four creatures, where no group elsewhere has more than three, and at
least two of each four are hard. Fourteen of the fifteen include the Venlor kin of §6.2, which
nothing else fields. Nine stand on the castle's side of the bridge (the gates, the courtyard, the
two corridors by the bridgehead, the east strip and the north lawn and cliff) and six on the west
bank, along the road and the meadows beyond the fork. The ring's difficulty runs the whole span, so
that one party meets fights that it can only flee and others that it wins most times. Every group
is avoidable, and none adds a second mandatory fight: the toll guard stays the only one on the road
to the keep, and the content test proves that the two gate guards (`CastleGateWest` and
`CastleGateEast`) leave the way from the bridge to the keep door open. Careful-player win rates from
`tools/simulate_balance.py`, as a mean over every class pair of the traveler, for two parties: A, level 8
Alden with the Hunter's Blade and Leather Jerkin and level 6 Garrick with the Cleaver Axe and
Guardian Crest; B, level 10 Alden with the Vanguard Lance, Traveler's Boots and Balanced Hourglass
and level 10 Garrick with the Cleaver Axe, Iron Mail and Vital Pendant.

| Spawn | Group | A wins | B wins |
|---|---|---:|---:|
| `CastleGateWest` | Sentinel, Golem, Dire Manticore, Seer | 10% | 74% |
| `CastleGateEast` | 2 Sentinel, 2 Wraith | 14% | 32% |
| `CourtyardPatrol` | Sentinel, Dread Gargoyle, Wraith, Dire Manticore | 24% | 60% |
| `CourtyardHunters` | 2 Dread Gargoyle, Dire Manticore, Seer | 56% | 100% |
| `BridgeheadManticores` | 3 Dire Manticore, Seer | 60% | 96% |
| `BridgeheadGargoyles` | Dread Gargoyle, 2 Gargoyle, Manticore | 68% | 100% |
| `EastStripWatch` | Sentinel, Gargoyle, 2 Manticore | 28% | 98% |
| `NorthCliffEyes` | 2 Seer, Dread Gargoyle, Dire Manticore | 62% | 100% |
| `NorthLawnGhosts` | 2 Wraith, Sentinel, Manticore | 26% | 58% |
| `RoadForkGargoyles` | Dread Gargoyle, Gargoyle, Skeleton, Manticore | 74% | 100% |
| `WestRoadManticores` | 2 Dire Manticore, Manticore, Seer | 68% | 96% |
| `RoadsideGhosts` | 2 Wraith, 2 Ghost | 78% | 100% |
| `PlateauFootGolems` | 2 Golem, Manticore, Giant Bat | 64% | 100% |
| `SouthBankGargoyles` | Dread Gargoyle, Gargoyle, Manticore, Skeleton | 78% | 100% |
| `WestBankEyes` | 2 Seer, Wraith, Dire Manticore | 72% | 100% |

Every simulated group outside the ring wins 100% for party A. The density follows the frame budget rather than the
other way around. Each creature in the tile cache's view (11 by 7 tiles about the player) costs
the whole party 15,000 to 25,000 cycles a frame, whether it moves or stands, so the ring keeps at most
three groups in any view west of the river and four in the castle's ground, and none at all in the
river corridor where the toll guard, the road patrol and the lake's ghosts already stand. The
`wilderness` device scenario walks it with three companions, and its worst frame is 313,457
cycles ([performance](performance.md#the-ring-around-venlors-castle-2026-12-20)).

Spawns 49–53 use the random dungeon boards. Spawn 54 uses the ritual circle. All six use `RESPAWN_NEVER`.
Spawn 55 is the fight below the quarry lift (§2.19). It has no map actor: `CUTSCENE_CHAINS_DESCENT`
starts it by `encounter_contact` when the scene ends, and its defeat bit is `FLAG_CHAINS_CLEAR`.
Spawn 56 is the fight at the trader's wagon (§2.21). It has no map actor either:
`CUTSCENE_MOON_HUNT` starts it by `encounter_contact` when the scene ends, and its defeat bit is
`FLAG_MOON_CLEAR`. Its board is `BATTLEFIELD_WOODLAND_PATH` alone, whose trees and broken path give
the cover.
Spawns 57 and 58 are the fights at the ford (§2.22) and in the orchard (§2.23). Neither has a map
actor: `CUTSCENE_FORD` (the pull) and `CUTSCENE_BRIAR` start them by `encounter_contact` when the scene ends,
and their defeat bits are `FLAG_FORD_CLEAR` and `FLAG_BRIAR_CLEAR`. The ford's board is
`BATTLEFIELD_RIVERBANK` alone, a narrow strip that keeps the snake and the slime to one or two at a
time. The orchard's is `BATTLEFIELD_GROVE` alone, whose trees give the spider cover to leap behind.
Spawn 59 is the fight at the oldest grave (§2.24). It has no map actor: `CUTSCENE_BELL` starts it
by `encounter_contact` when the scene ends, its defeat bit is `FLAG_BELL_CLEAR`, and its `victory`
hook sets `FLAG_CUTSCENE_PENDING`, so the farewell plays from the black of the battle. Spawn 60 is a
ghost and a slime on the old garden path, whose defeat bit is `FLAG_GARDEN_CLEAR`. Its
`after_victory` hook gives the Siphon Tooth once (§7.15).
Careful-player win rates for the two fights, from `tools/simulate_balance.py` as a mean over every
class pair: at the ford (`--enemies snake+slime --fields riverbank`), a lone level-3 Alden wins 75%
with no equipment, 79% with the Hunter's Blade, 100% with the Blade and the Leather Jerkin, and
100% with the Moon Shard added. At the orchard (`--enemies giant_spider+mushroom+mushroom --fields
grove`), a lone level-3 Alden with no equipment wins 25%, a level-4 Alden with the Hunter's Blade and
the Leather Jerkin wins 61%, and a level-3 Alden with a level-1 Garrick wins 100%. The orchard is
the harder fight, and nothing gates it: a traveler who loses is asked again (§2.23), and may come
back with more levels, equipment or a companion.

Careful-player win rates for the wolves, from `tools/simulate_balance.py --enemies wolf+wolf
--fields woodland_path`, as a mean over every class pair of a lone Alden: with no equipment, 67% at
level 3 and 78% at level 4; with the Hunter's Blade and Leather Jerkin, 85% and 91%. With Garrick at
level 1, every class pair wins at both levels. A defeat costs nothing, and the next walk to the wagon
plays the scene again.

Careful-player win rates for the spiders on the dungeon boards, from `tools/simulate_balance.py
--enemies giant_spider+giant_spider --fields
vault_hall+vault_crypt+vault_court+vault_passage+vault_shrine+vault_tombs`, as a mean over every
class pair of a lone Alden at level 3: 83% with no equipment, and 97% with the Hunter's Blade and
Leather Jerkin. With Garrick at level 1, every class pair wins.

Careful-player win rates for these fights on the cave boards, from `tools/simulate_balance.py
--fields mine_gallery+mine_crossing+mine_chamber+cave_rockfall+mine_tracks+crystal_pool`, as a mean
over every class pair of a lone Alden at level 4: with the Hunter's Blade and Leather Jerkin, the
skeleton 100%, the goblins 93% and the rats 80%; with no equipment, 100%, 62% and 38%. With
Garrick at level 1, every state wins every fight.

The fight below the quarry lift (spawn 55) is a brute and two goblins on those boards. From
`tools/simulate_balance.py --enemies brute+goblin+goblin` with the same fields, a lone level 5
Alden with the Hunter's Blade, Leather Jerkin and Moon Shard wins 22% of games as a mean over every
class pair, with the perk ranks of the debug starts (movement 0, attack 2). With Charge and Reach
that is 17 games in 20. With Garrick at level 1 the mean is 99%, no pair is below 90%, and Charge
and Reach win every game.

A **group** fights as one battle whichever member is met: victory sets every member's defeat bit and
removes all of them (`defeat_enemy_group`). The save reserves 61 defeat bits in eight ranges in
§1.4. A battle begins when
a hostile actor comes within a tile of the player: its position and the player's differ by at most
16 pixels (`ENEMY_CONTACT_RANGE`) along both axes, whichever of the two moved. A solid tile between
them keeps them farther apart than that. Overlap is also contact, and neither can walk into the
other.

Debug starts for walking the wilderness (`DEBUG_START_MIDWAY_*`, [content authoring](content_authoring.md#debug-starts)) put a level 10 party of four at fourteen places around the outdoor map, midway through the main story.

### 6.4 Malrec's practice sessions

- A victory against an enemy marked `RESPAWN_SUMMONED` sets its defeat bit and
  `game.practice_timer = PRACTICE_DELAY_FRAMES` (15,000 exploration frames, about five minutes).
- When the countdown ends, the next safe exploration frame plays `CUTSCENE_PRACTICE` (words in
  `assets/dialog/practice.md`). It waits while the traveler stands in Malrec's chamber
  (`AREA_RITUAL`). Its parts, in order:
  1. In the chamber, Malrec announces a dragon with one of six boasts.
  2. One of eight mishaps answers: a crate with a rat in it, slimes that multiply, a boulder that
     rolls at him, a bell that will not stop, skeletons that walk off, a wolf that chases him, a bolt that
     strikes him, or a very small dragon (a bat). Mishaps are drawn without repeats until the round
     is used up, and the next round leaves out the one just shown, so none plays twice running. The
     round is one unsaved byte.
  3. He shrugs it off with one of four lines about the leftover magic.
  4. The scene cuts quickly to four of the five burned marks outdoors (`EastMark`, `OakMark`,
     `QuarryMark`, `RuinsMark`, `MineMarking`), and three creatures of any kind arrive around each.
     The creatures and their arrivals are the scene's own: they say nothing about which enemies
     return or where.
- Playing or skipping the scene clears the defeat bits of respawnable spawns and returns to
  exploration.
- Malrec's fall (`FLAG_MALREC_BEATEN`, the defeat bit of spawn 53) ends the practice for good.
  The victory that sets it clears a running countdown, no later victory starts one, and loading
  a game with the flag set clears a countdown that it holds. Whatever the wilderness has lost stays
  lost: the defeat bits that are set remain set, and the creatures never return.
- All 24 wilderness encounters from §6.3 return, and so do the 65 spawns of the wild (65 to 130) except `TollBridgeGuard`, which stays beaten. The giant rat quest, clearing and tower groups,
  the Stone Guardian, the southern mine's creatures and the sunken hall's spiders keep their defeat
  flags. The duel with Voss (spawn 35), the creatures of the meadow mark (spawn 36), the ruin slime (spawn 37), the cellar and undercroft groups (38–41), the timber beetles (42), and the old mine and seal chamber groups (43–45) are `RESPAWN_NEVER`.

### 6.5 The duel with Voss

Logic: `src/logic/veteran.cpp`, `src/logic/area_stonehaven.h`; words: `assets/dialog/veteran.md`. Voss, a
veteran of the Old Garrison, lives at `VossQuarters` in the veteran's rooms of Stonehaven (§7.16). He
has no quest. Alden fights him alone, and winning the duel makes him a companion.

| State or transition | Requirements | Action / result |
|---|---|---|
| First meeting | Talk to Voss with `FLAG_VOSS_MET` clear | Set `FLAG_VOSS_MET`; `meet`, then `challenge` and a yes/no choice |
| Rematch | Talk to Voss after the first meeting, before the duel is won | `rematch` and the same choice |
| Accept | Yes | `accept`; the duel begins once the conversation has returned (`encounter_contact`), on the house boards |
| Decline | No | `decline`; nothing changes |
| Won | The duel is won (the spawn-35 defeat bit, `enemy_defeated_flag_at(35)`) | `won`, then the offer below |
| Lost | Alden falls, or passes until he falls | `lost`. The world continues where it was, with no Game Over; Voss can be fought again at once |
| Offer | After a win, now or on any later talk (`home` first on a later one) | Four party members: `join_full`. Otherwise `join_offer` and a choice: yes is `join_yes` and `party_recruit(NPC_VOSS)`, no is `join_no` |

- **Alden alone.** The battle deploys only `members[0]`, whatever the party. The companions stay
  where they stood and rejoin when the duel ends. The enemy search sees a lone traveler against a lone
  veteran.
- **No pay.** A duel gives no experience, gold, equipment or AP recovery (`battle_finish_duel`).
  Alden's HP is restored to the maximum after the duel, won or lost, and his AP is what it was before.
  Neither outcome changes anything else, and neither is a Game Over. A result panel (`DUEL WON` or
  `DUEL LOST`, "Health restored") follows the battle in place of the Victory and Defeat panels.
- **Companion.** `NPC_VOSS` has a record of 12 bits like Garrick, Brenna and Jory, and can join only
  after the duel is won. His classes are `MOVEMENT_GLIDE` and `ATTACK_RECOIL`. He starts at level 1,
  like any recruit (§5.1), and goes home to `VossQuarters` when dismissed, to be asked again.
- **Balance.** The Veteran has 17 HP, Glide 2, Recoil 2 and 2 AP, and fights on the house boards.
  Careful-player win rates for a lone Alden, from `tools/simulate_balance.py --enemies veteran
  --fields tavern+store+hall+dining_room+kitchen+library`, as a mean over every class pair: 1% at
  level 1, 21% at level 3 and 38% at level 5 with no equipment, and 47% at level 3 with the Hunter's
  Blade and Leather Jerkin. A loss costs nothing, so the duel is a test to come back to.

### 6.6 Bouts

A bout is a fight of the whole party against an actorless encounter that costs nothing and risks
nothing (`BATTLE_DUEL_PARTY`, `battle_bout(fields, enemies...)` in `src/battle.h`). The Black Knight's
armor is the first (§2.25). `BattleEncounter::duel` holds `BATTLE_FOUGHT` for an ordinary fight,
`BATTLE_DUEL_ALONE` for a duel (§6.5) and `BATTLE_DUEL_PARTY` for a bout.

- **Whole party.** The battle deploys every party member, at the health and AP that each had.
- **No pay and no risk.** A bout gives no experience, gold, equipment or AP recovery, and a loss is no
  Game Over. Win or lose, nobody's health changes, and everyone has the AP that they had before
  (`battle_finish_bout`, which restores AP from `duel_ap`, three more bytes of static RAM than the
  single duel needed). A result panel (`BOUT WON` or `BOUT LOST`) follows the battle in place of the
  Victory and Defeat panels, and a loss ends in `PLAY_DUEL_LOST`.
- **Retry.** A loss runs the spawn's `after_loss` hook (the armor's `lost`), sets no defeat bit, and
  leaves the encounter to be started again. A win sets the spawn's defeat bit, as any fight does.

## 7. Environmental mechanics, puzzles and world objects

The `Companion Exclusions` layers keep companions off the boulder gate, both Lights Out boards,
the runic cave's sliding-stone board, the laser vault floor, and the cellar mirror room. The inscription shrine also
excludes the lantern trail, hidden wall, cursed floor, and seal hall. The dresser's slide, the
barn crate and hatch, and the cellar's saw rails are kept clear so those mechanisms stay visible.
The sunken hall excludes its block chamber, its light chamber, its nine plates and the web arch.
Jory never walks or stands on any of them, so he can follow from wherever he joins.
Companions can follow Alden on the surrounding floor.

### 7.1 Boulder gate

The gate is `BoulderGateRegion` (tiles x 24–28, y 12–15), inside one 8x4 chunk. Its terrain walls
and four boulders are the only barrier between the clearing and the village.

- A while facing a resting boulder slides it one tile away at one pixel per frame
  (`npc_push`). The destination must lie in the region and in the boulder's chunk, have no
  terrain collision, and not hold or await another boulder. A push that moves plays a grinding
  sound that ends as the 16-frame slide does; a blocked push plays the error tone.
- Boulders return to their sites only when they unload (§1.2). Saving and loading keeps them
  where they are.
- The authored arrangement takes at least four pushes. No order of pushes from either side can
  trap the player: every reachable arrangement can still reach the village. The content test
  checks both properties.

### 7.2 Barriers and clearings

Stepped cliffs, water and stands of trees surround the clearings and the village. The only
exit from the village is the bridge south, which Bram holds until Trouble Close to Home is complete. The road
runs on from it into the countryside (§7.9), the quarry and the southern lowlands (§7.10), all on
the same map.

Each clearing has its own way to the village, and neither leads to the other. The starting
clearing is reached through the boulder gate. A path along the south of the lake leads from the
village to the southern clearing (`SouthClearingRegion`), which is open. A low outcrop in its west
holds a mine door (`LaserVaultEntrance`) between two torches, the way into the laser vault
(§7.4). No quest or flag is needed.

In the northeast of the village, the cliffs behind Eliza's house hold a cave mouth
(`CrystalCaveEntrance`), the way into the crystal cave (§7.6). No quest or flag is needed.

### 7.3 Lights-out cave

An optional cave off the starting clearing, in `AREA_VILLAGE_CAVES` to the song `MUSIC_CAVE`,
with no encounters. Its logic is in `src/logic/area_village_caves.h` and
`src/logic/lights_out_cave.cpp`.

**Entrance.** `LightsOutCaveEntrance` is a hole with a ladder in a niche one cell wide, lined
with rocks, in the northern cliffs of the starting clearing (`LightsOutCaveAlcoveRegion`).
`NPC_LIGHTS_OUT_CAVE_BOULDER` rests on it, with a little of the rim showing around its base as
a clue. Until `FLAG_LIGHTS_OUT_CAVE_OPENED` the
hole does nothing.

- A while facing the boulder from below pushes it to the back of the niche
  (`LightsOutCaveBoulderAside`) with the rolling sound and sets the flag. The niche's walls give it
  no other way, and nothing can push it back. From then on every cast places it there.
- With the flag set, walking onto the hole enters the cave on the floor below
  `LightsOutCaveLadder`, facing south. Walking onto the ladder returns the player to the cell below
  the hole, facing south.

**Board.** An antechamber 4 cells wide and 5 tall holds nine pressure plates
(`LightsOutCavePlatesRegion`) as a dense 3x3 board against its east side, centered from north to
south. Plate `i`, counted row by row from the northwest, is transient bit `i`, set while it is down.

- Walking onto a plate (the foot center entering its cell) toggles it and each plate that shares a
  side with it, and plays the sound of the stepped plate sinking or rising.
- All nine plates down at once sets `FLAG_LIGHTS_OUT_CAVE_SOLVED`: the plate is heard, then the
  gate grinding open. A solved board is locked: every plate shows down and steps do nothing.
- An unsolved board starts with every plate up on each visit.
- No arrangement is a dead end. Walking out the way one came in toggles the earlier plates again,
  which leaves only the farthest plate's step, so every press of ordinary Lights Out can be walked.
  From all plates up, the four corners and the center solve it; the shortest walk steps onto plates
  seven times. The content test checks every arrangement that walking can reach.

**Gate and chest.** `LightsOutCaveGate`, east of the board's middle row, is shut until the board is
solved, and shows from every cell of the board. It leads to a small room whose chest
(`LightsOutCaveChest`) gives **20 G** and the **Leather Jerkin** once
(`FLAG_LIGHTS_OUT_CAVE_LOOTED`).

### 7.4 Laser vault

An optional dungeon behind the southern clearing's mine door, in `AREA_LASER_VAULT` to the song
`MUSIC_CAVE`, with no encounters. Its logic is in `src/logic/area_laser_vault.h`,
`src/logic/laser_vault.h` and `src/logic/laser_vault.cpp`.

**Entrance.** Walking north into `LaserVaultEntrance` enters the dungeon on the floor above
`LaserVaultExit`, facing north. Walking south onto the exit returns the player to the cell below
the mine door, facing south. An antechamber holds a plaque (`LaserVaultPlaque`, "Turn the mirrors
until the light finds its crystal.") beside the archway into the puzzle room.

**Room.** The puzzle floor (`LaserVaultFloorRegion`) is 14x6 tiles, wider and taller than the
view and across four chunks. A source (`LaserVaultSource`) in the west casts a beam east. A "/"
mirror swaps north with east and south with west; a "\" mirror swaps north with west and east with
south. The beam passes over floor and stops at the first wall, brazier (`LaserVaultBrazierWest`,
`LaserVaultBrazierEast`) or other solid object. It is only light: it blocks nothing, and the
player walks through it.

| Marker | Rests as | Role in the solution |
|---|---|---|
| `LaserVaultMirrorA` | "/" | Turned |
| `LaserVaultMirrorB` | "/" | Turned |
| `LaserVaultMirrorC` | "/" | Left at rest |
| `LaserVaultMirrorD` | "\" | Turned |
| `LaserVaultFixedMirror` | "/" | Fixed: A answers "This mirror is set fast in stone." |

**Turning.** Facing a turning mirror and pressing A turns it to the other facing, with the lever
sound (`SFX_LEVER_ON` for a turn from rest, `SFX_LEVER_OFF` back to rest). Mirror `i` of A–D is
transient bit `i`, set while it stands turned. Every visit starts at rest, and a second turn
undoes the first, so no arrangement can be lost or trap anyone.

**Solution.** Exactly one of the 16 arrangements leads the beam into the receptor
(`LaserVaultReceptor`): A, B and D turned, C at rest. Followed from rest, each correct turn leads
the light on to the next mirror: B, then D, then A, and the light crosses its own first run on the
way through C into the crystal. The turn that lights the receptor sets
`FLAG_LASER_VAULT_SOLVED`; the receptor is heard to wake and then the gate to grind open. From
then on the mirrors hold that arrangement and take no more turns, the beam and the lit receptor
show on every visit, and `LaserVaultGate` stays open.

**Picture.** The beam is derived from the mirrors in every tile pass and never saved. It is drawn
on the [overlay](chunk_world.md#overlay), with the mirrors turned from rest and the lit receptor;
the map's tiles show the rest. Its pictures for all 16 arrangements are worked out at compile time
from the markers (`LASER_VAULT_TURNING`, `LASER_VAULT_FIXED`, `LASER_VAULT_BLOCKERS` and the
`LaserVaultBeam` region).

**Vault and chest.** The gate, in the east wall, leads to a small room whose chest
(`LaserVaultChest`) gives **25 G** and the **Moon Shard** once (`FLAG_LASER_VAULT_LOOTED`).

### 7.5 The abandoned house and the Forgotten Inscription

An optional dungeon under the village's abandoned house, in `AREA_INSCRIPTION_SHRINE` to the song
`MUSIC_CAVE`, with no encounters and no prerequisite. Its logic is in
`src/logic/area_inscription_shrine.h`, `src/logic/inscription_shrine.h` and
`src/logic/inscription_shrine.cpp`.

**Abandoned house.** Its door (`AbandonedHouseDoor`) opens into a littered room where
`NPC_ABANDONED_HOUSE_DRESSER` stands on a trapdoor (`AbandonedHouseTrapdoor`), beside a scratched
floor cell (`AbandonedHouseDresserAside`).

- A while facing the dresser from the west slides it east onto the scratched cell, with the rolling
  sound, and sets transient bit 8. The push region (`AbandonedHouseDresserSlideRegion`) is those
  two cells, so no other push moves it, and once aside it cannot be pushed back. A push that cannot
  move it plays the error tone, and while it covers the trapdoor Alden remarks on the scratches.
- It is cast aside while `FLAG_INSCRIPTION_SHRINE_SOLVED` or bit 8 is set, and on the trapdoor
  otherwise. Until the shrine is solved it therefore covers the trapdoor again on each new visit to
  the house. Climbing up from the shrine sets bit 8, so the player never arrives under it.
- Walking onto the uncovered trapdoor enters the shrine on the floor below
  `InscriptionShrineLadder`, facing south. Walking onto the ladder returns the player to the cell
  below the trapdoor, facing south.

**Visit state.** Until the shrine is solved, everything the player does there lasts one visit, in
transient bits; leaving puts it all back.

| Bit | Meaning |
|---:|---|
| 0 | The lantern is in hand |
| 1 | The hidden wall is open |
| 2–4 | The number of lit seals, 0–3 |

Solving sets `FLAG_INSCRIPTION_SHRINE_SOLVED`, from which the lantern, the open wall, every lit
seal, both open gates and the dresser aside all follow for good. The only world flags are that one
and `FLAG_INSCRIPTION_SHRINE_LOOTED`.

**Lantern.** A facing the pedestal (`InscriptionShrinePedestal`) takes the lantern, with
`SFX_ORB_LIGHT` and one line. The empty pedestal answers that it is empty. Nothing can lose or
spend the lantern. While held, it shows every hidden marking within a Manhattan distance of
**2** tiles of the tile under the player's feet, drawn on the [overlay](chunk_world.md#overlay)
with a pulsing frame. Nothing else shows them.

**Hidden wall.** A trail of path runes (`InscriptionShrineTrailA`–`E`) leads from the pedestal to
`InscriptionShrineHiddenWall`, whose own mark the lantern shows. With the lantern, A while facing
it opens an archway, with the grinding sound.

**Cursed floor.** `InscriptionShrineCursedFloorRegion` is 5x5 tiles. Ten of them, `PathA`–`PathJ`
(`SHRINE_PATH`), make one winding way from its south side to its north, and path runes mark them.
While walking, the foot center entering any other tile of the floor plays `SFX_ARCANE_SURGE`,
flashes the screen white for 6 frames and puts the player, facing north, on
`InscriptionShrineCurseReturn`, just inside the archway. It costs nothing and ends nothing: the
visit's bits stay, the held direction takes no step in that frame, and the room fades back in. The
floor stays cursed after the shrine is solved.

**Inscriptions and seals.** Four clues, each a symbol with a number east of it, and four seals lie
about the northern hall. A facing an unlit seal lights it if it is next in the order
(`SHRINE_ORDER`) with a chime; any other puts all the seals out with the error tone. A lit seal
takes no more touches. The fourth in order sets `FLAG_INSCRIPTION_SHRINE_SOLVED`; the seal is heard
to wake and then the gates to grind open.

| Order | Seal | Clue region | Seal marker |
|---:|---|---|---|
| 1 | Circle | `InscriptionShrineCircleClueRegion` | `InscriptionShrineCircleSeal` |
| 2 | Square | `InscriptionShrineSquareClueRegion` | `InscriptionShrineSquareSeal` |
| 3 | Diamond | `InscriptionShrineDiamondClueRegion` | `InscriptionShrineDiamondSeal` |
| 4 | Triangle | `InscriptionShrineTriangleClueRegion` | `InscriptionShrineTriangleSeal` |

**Sealed chamber.** Solving opens `InscriptionShrineVaultGate`, which leads to the chest
(`InscriptionShrineChest`: **30 G** and the **Ash Cloak**, once,
`FLAG_INSCRIPTION_SHRINE_LOOTED`), and `InscriptionShrineShortcut`, a way back to the first chamber
that passes by the cursed floor. Plaques (`InscriptionShrineEntrancePlaque`,
`InscriptionShrineSealPlaque`) hint that some words show only by their own light, and that the
seals wake in a written order.

Every part can be tried again without limit: after a mistake, after leaving, and after loading a
save.

**The mirror.** On the house's north wall, beside its window, hangs a mirror (`AbandonedHouseMirror`).
Its glass leads to the room of mirrors once Petra has asked (§2.20, §7.19), and from the quest's end
it is a framed portrait.

### 7.6 Crystal cave

An optional cave of reflexes and timing in `AREA_CRYSTAL_CAVE`, to the song `MUSIC_CAVE`, with no
encounters, prerequisite or transient bits. Its logic is in `src/logic/area_crystal_cave.h`,
`src/logic/crystal_cave.h` and `src/logic/crystal_cave.cpp`.

**Entrance.** Walking north into `CrystalCaveEntrance` enters the cave on the floor above
`CrystalCaveExit`, facing north. Walking south onto the exit returns the player to the cell below
the cave mouth, facing south. It is the cave's only way in and out.

**Way through.** The cave is a loop. From the antechamber a winding way leads east and down, past
a small cavern, into the spike gallery; a passage leads north into the grotto of pulse crystals,
walked westward; another leads north to the east bank of a chasm, crossed westward; and past its
west bank lies the vault, above the antechamber. A short passage joins the vault to the
antechamber.

**Companions.** The map's `Companion Exclusions` layer covers the spike gallery, shockwave grotto,
and chasm. Companions wait outside those tiles while Alden crosses. Once Alden is back on ordinary
ground, companions resume following. Those outside the terrain cache can walk in from offscreen,
using Alden's exit tile to choose the approach.

**Vault and shortcut.** The chest `CrystalCaveChest` gives **35 G** and the **Scout Sandals** once
(`FLAG_CRYSTAL_CAVE_LOOTED`). In the passage, the gate `CrystalCaveShortcut` is shut until the
plate `CrystalCavePlate`, on the vault's side of it, is stepped on. The step sets
`FLAG_CRYSTAL_CAVE_SHORTCUT`: the plate is heard to sink and the gate to grind open, and both stay
so for good. The shortcut can then be walked either way, past every obstacle.

**Clock.** Every obstacle runs on the shared obstacle clock (§7.7) at rate 256: a cycle of 256
ticks (5.12 s) of `game.ticks`, whose clock is `(uint8_t)(game.ticks - delay)`.

**Spike fields.** `CrystalCaveSpikesA`–`D`, west to east, each 2x3 tiles across the whole gallery
with at least two safe columns between neighbors, with delays 0, 128, 64 and 192.

| Clock | State | Tile | Effect |
|---|---|---|---|
| 0–95 | Raised | `SPIKES_UP`; `spike_thrust` at 0 | Defeats a player whose foot box overlaps the field |
| 96–207 | Resting | `SPIKES_DOWN`, as painted | Safe |
| 208–255 | Warning | `SPIKES_WARNING`; `spike_rattle` at 208 | Safe |

The spikes are walkable in every state. Their sounds play for a player within 5 columns and 4 rows
of the field's northwest tile.

**Pulse crystals.** `CrystalCavePulseA` (delay 0) and `CrystalCavePulseB` (delay 128) stand in
the 20x6 floor `CrystalCaveShockwaves`. The two never charge or pulse at once.

| Clock | State | Picture and sound | Effect |
|---|---|---|---|
| 208–255 | Charging | The crystal flashes, motes rise from every tile that its wave will cross; `crystal_charge` at 208 | Safe |
| 0–47 | Wave | Ring `clock / 8 + 1` of 1–6 on the overlay; `crystal_pulse` at 0 | Defeats a player whose foot box overlaps a tile of the ring |
| 48–207 | Quiet | — | Safe |

A tile is in ring *k* when its distance from the crystal, in tiles, rounds to *k*. A wave passes
over it only when no rock (`CrystalCaveRockA`–`N`: formations and the places where the grotto's
walls step in) and no crystal lies between the centers of the crystal and the tile: the line
between them must not cross the inside of such a cell, though it may graze a corner. Sheltered
tiles and ground beyond six tiles are never struck. Sounds play for a player within 8 columns and 6
rows of the crystal.

The shared shockwave generator takes the floor region, number of rings, crystal positions and rock
regions from each area. It builds row-major wave and omen pictures and a reach table for program
memory. Area handlers set the timing and apply the pictures and effects. [Generator](../src/logic/shockwave.h)

**Stepping stones.** `CrystalCaveStoneA`–`L` cross the chasm from east to west in four groups of
three, with a permanent stone (`STONE_FIXED`, always walkable) between one group and the next.
Stone *i*, counted from 0, has delay `(i / 3) * 64 + (i % 3) * 24`.

| Clock | State | Tile | Terrain |
|---|---|---|---|
| 0–127 | Standing | `STONE_PHASING` | Walkable |
| 128–175 | Cracking | `STONE_CRACKING`; `stone_crack` at 128 under the player | Walkable |
| 176–223 | Gone | The chasm that the map paints | Solid |
| 224–255 | Forming | `STONE_FORMING` | Solid |

A stone is real terrain, laid by the tile pass, so ordinary collision applies. A player whose foot
center lies on a stone that is gone or forming is defeated. A foot box that only overlaps a
vanished stone, with the center elsewhere, is moved off it by the ordinary overlap repair.

**Passage.** Every obstacle can be crossed in either direction. From safe ground the next safe
ground can be reached whatever the tick, and each crossing leaves a window of at least 56 ticks
(1.1 s) in which setting out gets across without waiting on the way. `rpg_crystal_cave_tests`
checks both, that no obstacle can be walked around, and that only the opened shortcut leads past
them.

### 7.7 Environmental defeat

Shared by every area with obstacles that kill (`src/hazard.h`); the crystal cave is the first.

- **Judgment.** An obstacle judges the player in its gameplay handler, from `game.ticks` and the
  player's position, and calls `player_defeat()`. The gameplay stage precedes the tile reload and
  the overlap repair, so ground that vanishes beneath the player is judged where they stood. A
  scene that is only prepared, after a load or a teleport, is never judged.
- **Timing.** The obstacle clock (`src/logic/obstacle_clock.h`) turns `game.ticks` into a cycle of
  256 steps that lasts 65536 / rate ticks, offset by a delay in steps. It also tells the one tick of
  each cycle on which a mark is reached, which starts a sound, and the steps that a length in ticks
  needs. It keeps no state and skips nothing when the tick counter wraps. The ticks stand still in
  menus and dialog, so the obstacles do too.
- **Freeze.** The update that defeats the player runs the tile pass and nothing after it: no
  overlap repair, NPC, dialog or story stage, no step and no tick.
- **Sequence.** The frame shows the strike. For 90 frames (1.8 s) the player then blinks five
  times, 6 frames shown and 6 hidden, and stays gone, while `perish` plays. The game then ends as a
  lost battle does: the Defeat panel with `defeat`, A to continue, a fade to black and the title.
  The title continues the last save or starts a new game. A defeat changes no save and no
  persistent state, so every obstacle can be tried again without limit.
- **Saving.** No area with obstacles allows saving (§1.6), so every attempt starts from a save
  made outside it, and a defeat loses whatever the attempt gained since then.

### 7.8 Mechanism support

The lights-out cave, the laser vault and the shrine use gates, chests and passages, and the
crystal cave and barn cellar use latching pressure plates with their gates and chests. Levers, doors, orbs and steam
vents remain implemented in `src/logic/mechanisms.h` for later areas.

### 7.9 The south road and the watchtower

The countryside is rows 32 to 63 of `AREA_OUTDOOR`; the river, and the lake and heights west
of it, separate it from the village, with the bridge as the only way across. Its content and Garrick's are in
`src/logic/south_road.h`, and its signs and chest are rows of the outdoor tables in
`src/logic/area_village.h`. It shares the outdoor song, which also plays in `AREA_WATCHTOWER`.
Saving is allowed in both areas. The Map screen scrolls over the outdoor map (§1.6).

**Countryside.** The road runs from the village bridge to the landslide (§7.10). Its first branch
leads east to the bridge works (§2.15). Its second leads west to the watchtower. `SouthRoadForkSign` stands beside the junction and directs travelers
west to the watchtower, north to the village and south toward Stonehaven. An old camp
(`CampRemains`) lies northwest. Garrick leads the traveler across the meadows to the eastern edge,
where a broken ring of stones surrounds the mark (`RuinsMark`, `RuinPillar`). The content test
checks that a traveler can reach the tower's door without coming within reach of any creature,
that Garrick's route is open, and that the mark shows wherever the ruin scene can start.
Twelve repeatable encounters occupy the surrounding ground. Most are single creatures or small
groups suited to the level-3 traveler. `RidgeBrute` is a stronger optional encounter off the road.

**Camp trail.** `CampRemains`, `CampFootprints`, `CampBootprints`, and `CampHorse` each
give a different observation. Both tracks are walkable. Without Garrick in the party, any
inspection sets `FLAG_CAMP_TRACKS`. Garrick tells his account once before his usual home
conversation after `WATCHMAN_REPORTED` and clears the flag. With Garrick in the party,
inspecting the horse gives his account immediately. The tower, escort, bridge, and recruitment
conditions are unchanged.

**The trader's wagon.** From `TROUBLE_REPORTED` until `MOON_REPORTED`, a trader's wagon stands three
tiles east of the south road, below the fork, with torn pennants on the road above it (§2.21). It is
painted into the map, so that the scene, which runs no handlers, shows it: `MoonWagon` (36, 43) is
the loaded cart's tile with the tipped cart east of it, and the pennants are flag tiles along the
road. `moon_road` and `moon_road_north` (tile-stage handlers on `MoonWagon` and `MoonRoadNorth`)
redraw the cells as grass whenever `moon_wagon_standing()` is false. Dunn stands in front of the
wagon on `MoonTrader` (36, 44), with a wolf prowling from `MoonWolfNorth` (37, 44) and another from
`MoonWolfSouth` (37, 45) until the fight is won. `MoonWagonApproachRegion`, seven by five tiles of the road and the camp, is
where Dunn calls out (the dialog stage of `moon_road`) and where the wagon scene may play. It covers
every cell from which Dunn can be spoken to. `moon_pennant` (dialog stage, `MoonPennant` (35, 41))
reads the first pennant. The loaded cart's picture is the quarry's, so the track check of the
content test passes over this cell. The wolves are spawn 56 at the wagon (§6.3).

**Finds.** Six places in the countryside hold equipment: the old camp's cookpot, a hollow log in
the western meadow, the ruin's broken wall, a chest on the lake's south shore, a chest on the
northeastern plateau, and Garrick's locker in the tower (§7.18).

**Chest.** `SouthRoadChest`, past the pond: **15 G** and the **Hunter's Blade**, once
(`FLAG_SOUTH_ROAD_CHEST_LOOTED`).

**Watchtower.** `WatchtowerDoor` leads into one room with Garrick's cot (`WatchtowerCot`). A facing
the cot restores every member to full HP and AP (`party_rest`) with the inn's night fade, at no
cost, any number of times.

### 7.10 The abandoned quarry and the southern lowlands

The landslide blocks the paved road to the quarry and lowlands. A hidden route reaches the lowlands
before the road opens. Saving follows the usual outdoor rules.

**Landslide.** The old road ends against the fallen rock at `LandslideNorth`. The Stone Guardian
(`ENEMY_GOLEM`) wakes and starts battle when the south edge of the player's foot box is within
2 pixels of the rock face, with the foot center in either of the two tiles directly north of the
boulder. Victory sets `FLAG_STONE_GUARDIAN_DEFEATED` and permanently clears the road through rows
61–66 to `LandslideSouth`. The active encounter keeps the guardian visible through the victory
scene, in the column where the player approached. Defeat ends the game, and loading a pre-battle
save finds the guardian asleep.

**Quarry** (about columns 6–32, rows 61–79). A branch of road below the landslide leads west
and becomes overgrown paving, which runs down a cutting into the quarry and out east to the road
below the landslide. The quarry has stepped faces, a recessed working yard (`QuarryWorkYard`, one
8x4 chunk of walkable floor, left for a later puzzle), mine track with carts, a hoist, dressed stone, a
shut equipment shed with the crew's tool rack beside it (`QuarryTools`), a loading terrace with a
ramp, and, at the south edge, a far terrace that a ramp from the meadow below climbs to, with a
chest on it (§7.18). A second path leaves it south to the meadow. Inspecting `QuarryCrookedCart` sets outdoor visit bit 0. Hale adds his account after
his usual mine conversation on the next visit to him in the same outdoor stay, clearing the bit.
The other carts and hoist remain scenery.

**Southern lowlands** (rows 64–127). The road crosses a stream below the quarry and runs south
into the southwestern meadow, where it ends at the abbey (§7.15). East of the road
a clearing holds a great oak. Low crags, stands of round trees and small coves border the meadow.
The eastern road reaches the fortress
settlement on the river from the village. That river passes under both settlement bridges
and leaves the map to the south. A fence encloses the outer streets where the river, coves
and cliffs leave approaches open. Each road entrance has three clear tiles between the fence
ends. The western entrance serves the lowland road. The northern branch crosses the river
upstream, giving access to the meadow outside the east bank fence. The settlement buildings
are exteriors.

**Northeastern fortress.** The spired keep stands on an island in the far northeast, with
open sea beyond its northern and eastern shores. At (79,33) the road between the village crossing
and Stonehaven forks. `VenlorForkSign` at (80,32) points north to Venlor, west to the
village crossing, and east to Stonehaven. The northern branch winds around the trees,
joins the old approach at (72,23), and crosses the six-tile timber bridge between two coves.
Inside the west gate, the paving turns north across the court to the arched door. The bridge is the
island's only crossing. Enter the keep with A after Edda explains the circle (§2.18).

After the guardian falls, twelve repeatable encounters spawn in the quarry and lowlands, mostly
off the road. Their battles use two or three enemies. The crag and meadows south of the stream
and the far east have the stronger optional groups. Bridge approaches and the quarry work yard
stay clear of spawn sites.

The content test verifies that the bypass reaches the far side while the landslide blocks the road,
that the road and the yard can be reached after victory, and that the track joins.

### 7.11 Runic cave

- **Access.** Walk north into `RunicCaveEntrance` at outdoor tile (15, 6). The passage places the
  traveler at `RunicCaveSpawn`, one cell north of `RunicCaveExit`. Walking south onto the exit
  returns the traveler to the cell south of the mouth. There is no quest prerequisite or saving.
- **Board.** `RunicCaveBoardRegion` is 6×6 with a continuous walkable perimeter. Nine
  sarcophagi named A–I take up two or three cells each. Press A in line with a carved end
  to push the stone one cell away, or face the end from the side to slide the stone one cell
  toward that end. A middle segment has no interaction. A blocked move plays `SFX_ERROR`.
  The player can walk while one stone moves one pixel per frame for 16 simulated frames to
  `SFX_BOULDER_ROLL`. The carved ends and diamond floor tiles provide the clues.
- **Reset.** The lever at `RunicCaveReset` returns the player to the entrance landing and restores
  the initial arrangement, even during a slide. Leaving also discards the visit state.
- **Completion.** When A, the royal stone, finishes its slide onto both cells of
  `RunicCaveTargetRegion`, the cave sets `FLAG_RUNIC_CAVE_SOLVED`, then plays
  `SFX_ORB_LIGHT` followed by `SFX_GRIND_OPEN`. `RunicCaveGate` opens in that tile pass.
  The stones and reset lever lock for that visit. Later visits show `SOLVED_OFFSETS`
  with the gate open. The `RunicCaveChest` behind it grants 20 G and
  `ITEM_STONEBREAKER` once and sets `FLAG_RUNIC_CAVE_LOOTED`.
- **Visit state.** Bits 0–26 encode block positions, 27–31 the queued or active block and direction,
  32–35 animation progress, 36–40 the queued move's off-cache floor check or the first temporary
  segment's identity relative to `NPC_MANUAL_FIRST`, and 41 whether this visit produced the solved
  arrangement. The native state-space search checks all reachable activation stances for access to the perimeter
  after a move and replays a shortest solution of 29 single-tile movements.

### 7.12 Barn and cellar

- **Access.** Face `BarnDoor` and press A to enter the storehouse. Walking onto `BarnExit` goes
  back to the village. Neither passage has a quest prerequisite.
- **Crate.** Press A facing east from the freight aisle to push the crate at `BarnHatch` one tile
  into the pocket at `BarnCrateAside`. The push requires a clear destination. The slide takes
  16 simulation frames and uses byte 0 of the barn's visit state. Saving is available before
  the push and after the slide. When the slide finishes, it sets `FLAG_BARN_HATCH_REVEALED`.
  The hole and ladder stay exposed. On any simulated frame when the traveler's feet overlap the
  exposed hatch, the cellar passage places them south of `BarnCellarLadder`. Climbing back up
  lands south of the hatch.
- **Saws.** Seven manual NPCs shuttle along four marked rails in the dungeon tileset. Each rail
  runs between its named endpoints. The south crossing has one saw (128-tick cycle, delay 0).
  The east ascent has two on its wide rail (256 ticks, delays 56 and 116), then two on the neck
  rail (128 ticks, delays 12 and 24). The final crossing has two on the north rail (128 ticks,
  delays 40 and 84), with the shortest shared opening. The four sprite frames advance every two ticks.
  Feet touching a saw's 16x16 body trigger environmental defeat (§7.7). The cellar's visit bytes
  0–3 hold the four rail groups' temporary NPC identities.
- **Tool rack.** `BarnToolRack`, the rack on the north wall behind the sack, gives
  `ITEM_NEEDLE_SPEAR` once (§7.18).
- **Reward and return.** The chest in the last room grants 15 G and `ITEM_BARN_FORK` once.
  That chest is the only source of the fork, and the fork's ownership bit records the claim.
  Stepping on `BarnCellarPlate` after the saw galleries sets `FLAG_BARN_CELLAR_SHORTCUT`.
  `BarnCellarGate` retracts into the floor permanently, opening a short path back to the ladder.

### 7.13 Southern mine

- **Access.** Face `MineEntrance` (the cliff mouth in the lowlands, with torch posts and a boulder
  beside it) and press A, or walk onto it. The passage leads to `SouthernMineSpawn`; walking onto
  `SouthernMineExit` goes back out. `MinerDwellingDoor` is 6 tiles east of the entrance. No passage
  has a quest prerequisite, but the creatures inside are the quest's task (§2.7). The game saves
  nowhere in the mine.
- **Chambers.** (1) The skeleton's gallery, below the entrance, with the rail along its north side.
  (2) The goblins' chamber, with a nook north of it that holds `SouthernMineGoblinChest`, and a
  passage east. (3) The lights-out chamber at the end of that passage. (4) The rats' chamber, north
  of the goblins. The shortcut is a corridor from chamber 4 back to chamber 1, shut by
  `SouthernMineShortcutGate`.
- **Creatures.** The skeleton wanders in chamber 1. The goblins stand in the mouth of their nook
  and chase from 4 tiles, so the chest is reached only through them. The rats wander in chamber 4,
  and all four fight as one battle. None respawns (§6.3).
- **Goblins' chest.** Grants 25 G and `ITEM_MUD_SLING` once. Until the goblins' defeat bit is set
  it stays shut and says that it is guarded, however the traveler got past them.
- **Lights-out board.** A 4x4 board of plates, `SouthernMineLightsOutPlatesRegion`, in chamber 3.
  Walking onto a plate toggles it and its orthogonal neighbors, as in §7.3, with the numbering
  left to right and top to bottom. The state is the sixteen transient bits 0–15. Every arrangement
  can be solved. The turn that puts every plate down sets `FLAG_MINE_LIGHTS_OUT_SOLVED`, which
  opens `SouthernMineLightsOutGate`, locks the board and keeps the plates down. The chest behind the
  gate grants 30 G and `ITEM_GUARD_VEST` once and sets `FLAG_MINE_LIGHTS_OUT_LOOTED`.
- **Shortcut.** `SouthernMineShortcutPlate` lies directly in front of `SouthernMineShortcutGate`.
  Stepping on it sets `FLAG_MINE_SHORTCUT`: the plate stays down and the gate stays open, so the
  way from chamber 4 to chamber 1 stays open for good.
- **Reachability.** Every floor cell is reachable once the two gates are open, and the goblin nook
  is reachable only past the goblins' post. No one-tile corridor holds an object.

### 7.14 Sunken hall

A dungeon of The Lost Explorer (§2.8) in `AREA_SUNKEN_HALL` to the song `MUSIC_CAVE`. Its logic is
in `src/logic/area_sunken_hall.h`, `src/logic/sunken_hall.h` and `src/logic/sunken_hall.cpp`. The
game saves nowhere in it.

- **Access.** `SunkenHallEntrance` is among the fallen stones south of the river, off the road to
  the watchtower. It is a hole with a ladder from the start of the game, and walking onto it leads to
  the entrance chamber. Walking onto `SunkenHallExit` goes back out. `SunkenHallPlaque` reads "Set
  each stone upon a seal."
- **Antechamber.** The entrance chamber. `SunkenKeyGate` bars the way to the block chamber until
  `FLAG_EXPLORER_GATE`, and `JoryNote`, a paper pinned to the wall beside it, reads as in §2.8.
- **Ring.** Entrance chamber, block chamber, spiders' chamber, light chamber and the cell's hall, in
  that order, then a hallway back down to the entrance chamber, shut by `SunkenReturnTopGate` and
  `SunkenReturnGate` until `FLAG_EXPLORER_FREED`. Nobody has to walk back through the chambers.
  Passages of 4 to 8 cells hold the chambers apart, so that none shows or runs another's puzzle.
  The block gate, the web, and the light gate each stand at the end of their passage beside the
  chamber that opens them.
- **Pushing.** Facing a block, the sliding mirror or a shutter and pressing A slides it one tile
  away at one pixel per frame, with the rolling sound. It plays the error tone and stays if a push
  is already under way, or the cell ahead is outside the piece's board or rail, solid, a passage, a
  drain grate, or taken by the traveler or an actor.
- **Block chamber.** Three stone blocks (`SunkenBlockA`–`C`) on a 9x6 board
  (`SunkenBlockBoardRegion`) among columns, barrels, a crate and two drain grates, and three seals
  in a row (`SunkenSealsRegion`). The grates take no block, which keeps both doorways clear. Blocks on all three seals set `FLAG_SUNKEN_BLOCKS_SOLVED`, which opens
  `SunkenBlockGate`. The shortest solution takes 23 pushes. An unsolved chamber starts afresh on
  every visit, and there is no reset inside it: leaving the hall resets it. No arrangement of the
  blocks can shut the traveler in.
- **Spiders' chamber.** Two giant spiders (§6.3). `SunkenWebArch`, the way north, is shut by their
  web until they are defeated.
- **Light chamber.** `SunkenLightSource` casts a beam east, and both `SunkenCrystalNorth` and
  `SunkenCrystalSouth` must hold it at once. It has:
  - four mirrors that A turns (`SunkenMirrorA`–`D`), which rest as `\`, `/`, `/` and `\`;
  - two fixed `/` mirrors (`SunkenFixedWest`, `SunkenFixedEast`);
  - a fixed splitter (`SunkenSplitter`), which passes the beam on and also turns it as a `\` mirror
    would, and says "The dark glass lets part of the beam through and reflects the rest.";
  - a sliding `/` mirror on a rail of three cells (`SunkenMirrorRailRegion`, starting in the
    middle);
  - two shutter stones on rails of two cells, which stop the beam: `SunkenShutterWest` slides east
    and west (starting west), and `SunkenShutterNorth` slides north and south (starting north).

  Exactly one of the 192 arrangements lights both crystals: all four mirrors turned, the sliding
  mirror at the west end of its rail, the west shutter where it starts and the north shutter south.
  Reaching it sets `FLAG_SUNKEN_LIGHT_SOLVED`, which opens `SunkenLightGate` and locks the mirrors
  and pieces. An unsolved chamber starts afresh on every visit. No arrangement of the pieces cuts
  the traveler off from either doorway.
- **Plates.** A 3x3 board (`SunkenPlatesRegion`) in the cell's hall. Walking onto a plate (the foot
  center entering its cell) toggles that plate alone, with the sound of a plate sinking or rising.
  A lit plate shows pressed (`PRESSURE_PLATE_DOWN`).
  The eight outer plates lit and the middle one dark sets `FLAG_EXPLORER_FREED`, which opens
  `SunkenCellGate`, `SunkenReturnTopGate` and `SunkenReturnGate` and holds the pattern.
  `SunkenInscription`, on the wall beside the board, reads "Surround the center." An unsolved board
  starts dark on every visit.
- **Cell.** Jory waits at `JoryCell` behind the bars of `SunkenCellGate`, and can be spoken to
  through them. One column of ordinary floor lies between the door and the plates. `SunkenChest`, inside, grants 30 G and `ITEM_FIRSTSTRIKE_SWORD` once and sets
  `FLAG_SUNKEN_CHEST_LOOTED`.
- **Visit state.** Bits 0–3 the turned mirrors, 4–7 the cells of the sliding mirror and shutters,
  8–31 the cells of the three blocks, 32–47 the push in progress and its frame, 48–52 its actor,
  and 55–63 the plates (`src/logic/sunken_hall.h`). A piece in motion is one manual static NPC.

### 7.15 The abbey

A settlement in the southwest of `AREA_OUTDOOR`, about columns 4–43 and rows 99–121, where the
south road ends. Its brothers are in §1.2 and their content is in `src/logic/area_abbey.h`.

- **Buildings.** A church with a bell tower, a dormitory west of the court, a refectory east of it,
  and four houses along the lane. Facing any of the seven doors and pressing A enters that building,
  at any time, and walking onto its exit returns in front of the door (§1.1).
- **Inside.** Each building is a room or two of `AREA_ABBEY_INTERIORS`
  (`assets/maps/abbey_interiors.tmx`, the house tileset). The scratches beside the last dormitory bed hide a stair (§2.12). One bed rests the party: the guest
  house's second bed, `GuestBed` (§4.4).

  | Building | Door (column, row) | Inside | Brothers within |
  |---|---|---|---|
  | `Church` | 17, 105 | Altar, lectern, and pews, with the bell rope in a tower room to the east | Simeon, Matthias, Odo |
  | `Refectory` | 26, 111 | A dining room with a long table, and a kitchen | Gilbert, Hugh |
  | `Dormitory` | 10, 110 | Five beds | Fabian |
  | `GuestHouse` | 34, 103 | Two beds, a table, and a fireplace. A muddy pillow lies on the nearest bed | None |
  | `Scriptorium` | 39, 107 | Bookcases and three writing desks | Anselm, Bede |
  | `Workshop` | 34, 112 | Cauldron, drying herbs, jars, and stores, with a table in front of the cauldron | Jerome |
  | `Infirmary` | 40, 115 | Three sickbeds and an herb store, with a cabinet of bandages in the nook | Cuthbert, and Wilfrid after `FLAG_BELL_REPORTED` |
- **Grounds.** A paved court with a fountain, a vegetable garden, a graveyard, and beehives. Most
  tiles are scenery: they do not respond to A, change state, or block sight or saving. The exceptions
  are the oldest grave (§2.24) and the oak of the hare boots, below.
- **Workshop.** Jerome stands at `JeromeWorkshop` (91, 3), two rows behind the table
  (`WorkshopCounter`, 90–92, 5), and sells Ether (§4.4). A bench stands against the west wall at
  `WorkshopBench` (88, 5), where a Field Robe lies folded (§7.18). The bench takes the place of a
  stack of crates, and the room's floor stays connected.
- **Finding a bed.** `AbbeySign` (30, 100), where the road comes in, and `GuestHouseSign` (35, 104)
  say that travelers sleep in the guest house, and so do Oswin, Linus, Benet, and Matthias
  (`assets/dialog/abbey.md`). The scriptorium, the workshop, and the infirmary have signs too.
- **Guest house.** Pressing A at `GuestPillow` (75, 3) asks whether to lift the pillow (`pillow`).
  Yes sets the visit bit `ABBEY_BIT_PILLOW` and shows `pillow_lifted`: a clean pair of boots lies
  under it. The next word that Fabian says is `fabian_boots`, which clears the bit; after that he
  says his usual words. No: `pillow_left`. The gag gives nothing to carry, and it is the same every
  time.
- **Infirmary.** After `FLAG_BELL_REPORTED`, Wilfrid stands at `WilfridCabinet` (102, 4), facing south, and
  hands over the Mercy Blade (§2.24). His place and Cuthbert's leave the room's floor connected.
- **Garden and oak.** The old garden path at (16, 118) holds a ghost and a slime (spawn 60, §6.3),
  once the stone guardian has fallen. Beating them gives the Siphon Tooth, once, with the chest sound
  and `siphon_tooth_found` (`bell_garden_won`). Behind the beehives, the oak at `OakBoots` (27, 117)
  holds the Hare Boots (§7.18).
- **Cellar.** The laboratory plays `MUSIC_CAVE` and disables saving. Elsewhere saving is
  allowed on its grounds and inside, and the song is `MUSIC_ABBEY` in both (§1.6). The nearest outdoor encounter
  spawn, `WestMeadowWolves`, is nine rows
  north of the abbey, and its 6-tile home leash ends short of it.

### 7.16 Stonehaven

A settlement in the southeast of `AREA_OUTDOOR`, about columns 76–124 and rows 80–121, at the end of
the south road. Its twenty-four doors are all placed. Eighteen open: eleven from the start, the Keep among them, the carriers' hall after the Moon Hunt (§2.21), and six that a story opens (the gatehouse and the baker's after the giant falls, the clockmaker's after the hour has stopped, the weaver's when the traveler breaks it in, Bess's when she asks him to tea, and the granary when she waits in it, §2.25, §2.26, §2.29, §2.31). Six stay shut, one of them with a notice of its own.

- **Doors that open.** Facing the door and pressing A enters, at any time, and walking onto the
  exit returns in front of the door (§1.1). Ten buildings are rooms of
  `AREA_STONEHAVEN_INTERIORS` (`assets/maps/stonehaven_interiors.tmx`, the house tileset) from the
  start, with the inn the eleventh, and the six that open later make seventeen; the Keep
  is the whole of `AREA_STONEHAVEN_FORTRESS` (`assets/maps/stonehaven_fortress.tmx`). Nine have residents. Ulf works in the smithy (§2.9), Voss lives in the veteran's rooms
  (§6.5), Edda works in the Archive (§2.10–2.13), Iven minds the tollkeeper's office (§2.13), Alys
  keeps the apothecary's counter (§4.4), Nim works in the cooperage and Orrin writes in the study
  (§3), Dunn keeps the carriers' hall once the road is clear (§2.21), and Greta keeps the inn (§4.4). The fisher's house, the Town Hall and the Keep are empty.
  The Town Hall's council table (`TownHallNotice` at 23,8) holds the notice of §2.11.
  The locked doors in the Archive and armory open during Beneath Stonehaven.

  | Building | Door (column, row) | Inside |
  |---|---|---|
  | `Archive` | 120, 101 | A reading hall with a long table, and stone stacks up an archway behind it, which a locked door to a vault leaves shut. On the east bank, as the story requires. Edda stands beside the writing desk at `EddaTable` |
  | `TownHall` | 104, 112 | A stone hall with a council table and benches, and a wood-paneled office above it |
  | `Smithy` | 86, 116 | A stone room with a fireplace forge, a counter, a worktable, and barrels. Ulf stands behind the counter at `UlfForge` |
  | `Apothecary` | 98, 113 | A tiled shop with a counter, herbs, and a cauldron. Alys stands behind the counter at `AlysPost`, and the counter's four cells are `ApothecaryCounter` (§4.4) |
  | `Tollkeeper` | 108, 87 | Iven keeps receipts in the small office with a bed, a record table, and a stove |
  | `Fisher` | 109, 110 | A one-room home with a bed, a table, and barrels |
  | `Veteran` | 86, 94 | A bed, a survey table, a chest, and a trophy on the wall. Voss stands in the room at `VossQuarters`, clear of the door |
  | `Cooper` | 80, 101 | A workshop with two beds, a stove, a counter, and barrels. Nim stands in the corner between the bed head and the stove at `NimBench`, which leaves every other cell reachable |
  | `Scholar` | 121, 94 | A study with a writing desk, a record table, a bed, and a rug. Orrin stands in the nook between the bed and the writing desk at `OrrinDesk` |
  | `StonehavenInn` | 82, 110 | Greta's inn (19×13 at (204, 2)): the lobby and her counter, a front hall with four private rooms, a passage, and a back hall with four more. Every room is behind an archway of its own and holds one bed. Greta stands at `GretaPost` (§4.4) |
  | `CarriersHall` | 100, 120 | Dunn's hall: a counter of tables with Dunn behind it at `CarriersHallCounter` (137, 3), crates, sacks, a barrel, a plant, a banner and a window with curtains. It is the easternmost room of the map, at columns 133–140, with nothing near it, and opens only after `FLAG_MOON_REPORTED` (§2.21). Its exit is `CarriersHallExit` at (136, 6) and its floor `CarriersHallRooms`, six columns by four rows |
  | `Gatehouse` | 80, 91 | The guards' gate hall (9×7 at (149, 2)): an armory niche with a suit of armor on a stand (`ArmorStand`), a rack and a crate, and the practice rack `GateYardRack`. Maud stands in the hall at `MaudPost`, and Dara has it after the armor is beaten. Opens once `FLAG_GIANT_DEFEATED` is set (§2.25) |
  | `Baker` | 92, 111 | The bakery (8×4 at (169, 2)), with its oven `BakeryOven`. Hesper stands at her oven at `HesperBakery` once the giant has fallen. Opens once `FLAG_GIANT_DEFEATED` is set (§2.26) |
  | `Clockmaker` | 107, 118 | The clockmaker's shop (8×4 floor at (189, 2), marker region includes row 1) with the bench `CorinBench` and the wall of clocks `ClockWallRegion`. Opens once `FLAG_HOUR_STARTED` is set (§2.26) |
  | `Weaver` | 84, 85 | A bed, a loom, a wool basket, and a table laid for supper (8×5 at (230, 2)). A scarecrow sits at the loom until Agnes is home at `AgnesAtLoom`. Opens with the scene of §2.29 |
  | `Widow` | 85, 102 | Bess's kitchen (8×5 at (63, 10)): the table where she sits at `BessKitchen`, a stove, parcels along the wall (`KitchenParcelsRegion`), and the four drawings (`KitchenDrawings`). A wren is carved on the door frame. Opens once `FLAG_BURGLAR_ROAD_CLEAR` is set (§2.31) |
  | `Granary` | 103, 83 | Osbert's granary (8×5 at (79, 10)): rows of sacks with his sheaf on them, and the trapdoor under the third (`GranaryTrapdoor`). Opens once `FLAG_BURGLAR_LEDGER` is set (§2.31) |
  | `Keep` | 99, 96 | A barracks to the west, an armory with a counter to the east and a locked door to an undercroft, and a great hall between them with a rug, tables, and a war room above, behind an archway |
- **Doors that stay shut.** Six doors answer through `AreaMessages<AREA_OUTDOOR>`: `Carter`
  (97, 81), `Chandler` (90, 82), `Shepherd` (119, 86), `Boatwright` (120, 109),
  `Ferryman` (118, 115), and `Undertaker` (93, 118).
  Five say `dialog::signs::locked_door()`, and `Ferryman` carries a notice of its own in
  `assets/dialog/signs.md`, a line of the town and not the direction that a quest needs
  (`ferryman_closed`, "Gone to the river. Back when the river is."). The three doors that
  open later answer with notices of their own until they do, through handlers that enter the house
  once their flag is set (`gatehouse_door`, `baker_door` and `clockmaker_door`): `Gatehouse`
  (`gatehouse_closed`, "Travelers see the tollkeeper."), `Baker` (`baker_closed`, "Out of flour, and
  the baker is in a mood.") and `Clockmaker` (`clockmaker_closed`, "Back in an hour. The notice has
  said so since spring."). Bess's door and the granary's answer the same way through `bess_door`
  (`door_nobody`) and `granary_door` (`door_granary`). The directions the traveler needs stay on the signs beside the open
  doors. The names are the handles a later quest takes the other doors by. Nothing is behind any of
  them. The
  carriers' hall's door, `CarriersHall` (100, 120), is not always
  open. Its handler (`carriers_hall_door`) shows the notice `carriers_hall_closed` ("No parcels
  today. Ask the ferryman about the post.") until `FLAG_MOON_REPORTED`, and enters afterward (§2.21).
- **Signs.** Signs stand beside the doors the traveler needs: `ArchiveSign`, `TownHallSign`,
  `SmithySign`, `ApothecarySign`, `StonehavenInnSign`, `CooperSign`, `ScholarSign`, `VeteranSign`,
  `TollkeeperSign`, `CarriersHallSign`, and `GatehouseSign`. `StonehavenGateSign` stands where the
  road comes in from the northwest and says where the inn, the Archive, the Hall, and the shops are.
  `StonehavenDirectorySign` (97, 106), on the square south of the Keep, lists what lies each way.
  Their texts are in `assets/dialog/signs.md`.
- **Townspeople.** Six people keep to their sites on the paved streets, and five of them wander
  (Hesper stands, and goes into her bakery once the giant has fallen; Dara goes into the gate hall
  once the armor is beaten, §2.25) (`JossRoad` and
  `HesperStreet` on the road in from the gate, `LowenStreet` and `PellStreet` in the market street,
  `DaraBank` and `CorinBank` on the banks of the river), each within 16 pixels of the site along the
  street. They answer the traveler asking about the marks (§2.11). A wanderer leaves the pool once the
  traveler has gone on; a route that loops would not, because scripted movement pins its actor until
  it completes (`npc_stage_begin`), so five such people were still in the pool at the abbey, and
  that court's worst frame rose to 334,345 cycles. A wanderer's leash cost 3,000 to 9,000 cycles more in
  the worst frame than the same person standing still.
- **Content hooks.** The smithy, the veteran's rooms and the Archive hold Cold Iron (§2.9), the duel
  with Voss (§6.5), The Reader of Marks (§2.11) and Rubbings (§2.10), through `story_talk` and the
  enemy catalog; the townspeople and the Town Hall's notice hold The Reader of Marks; the
  apothecary holds a shop (§4.4); the cooperage and the study hold a short exchange each (§3), whose
  words are in `assets/dialog/stonehaven.md`; no other building has a quest, encounter, chest, flag
  or service. Saving is allowed on the streets and
  inside, and the song is `MUSIC_STONEHAVEN` in both areas (§1.6). Stonehaven's handlers add no
  exploration hook: the worst frame measured walking its streets with three companions is 308,893
  cycles on the road in from the gate, 267,800 in the market street and 241,784 on the banks, with
  the townspeople about, and with the same companions in the smithy, the veteran's rooms and the
  Archive it is 238,066, 241,181 and 258,859, and in the apothecary, the cooperage and the study
  (walking three tiles in) 254,970, 273,565 and 267,833. (The road in from the gate costs 301,162 with its
  two townspeople standing still: the road itself, with three companions, is the heavy part. Its
  worst frame moves a few thousand cycles with the layout of the code: 306,495 before the three
  new residents.)

### 7.17 The burned marks

Only the four real `decor_scorch_*` footprints accept paper. Their northwest handlers
check the player's foot against all four cells. A pending encounter or scene takes precedence,
as does Garrick's unfinished demonstration while he is present. A first overlap gives one
hint per site per outdoor visit. A completed copy keeps its solved appearance. Teleporting
before a copy clears its preparation. A field save preserves it.

| Site | Local box from northwest corner, inclusive | Action and marker |
|---|---|---|
| East | x −4…5, y −3…4 | `MeadowSurvey` repeats the hint. Stand within a ring facing another quarter and press A. Confirm the grooved ring at `EastMark` to request its scene. `MeadowAshWest` and `MeadowAshEast` cost nothing to try and disappear after the real copy |
| Oak | x −4…3, y −3…4 | Trace the curve at `OakOldCut` with A, then stand on `OakMark` |
| Quarry | x −3…5, y −3…3 | Turn the wheel at `QuarryBrake`. The glint moves to `QuarryRunoff`. Stand on `QuarryMark` |
| Ruin | x −3…5, y −3…3 | Face north from the southeast quarter and push the northeast slab with A. It moves to `RuinStoneRest`. Stay on `RuinsMark` for the next update |

Local objectives follow the indicated mechanism, then the exposed mark. Outside these boxes
the traveling objective covers all four. Declining or canceling leaves the task open.
Only playback or skip writes a copy bit, after rechecking the real footprint. The fourth
copy compares all breaks. The quarry compares with another sheet only as copy two or three.
`MineMarking` remains independent.

| Site | Mark (column, row) | Where | Creatures beside it |
|---|---|---|---|
| East | `EastMark` (101, 61) | The meadow east of the road, north of Stonehaven | `EastMarkCreatures` (spawn 36), from `RUBBINGS_STARTED` |
| Oak | `OakMark` (58, 72) | Beside the great oak in the southern lowlands | `OakSpiders` (spawn 22) |
| Quarry | `QuarryMark` (10, 77) | On the terrace above the quarry's river | `QuarryGhost` (spawn 20) |
| Ruins | `RuinsMark` (56, 51) | Among the ruin's stones by the watchtower | Slime during The Missing Watchman (§2.6) only |

The content test checks the four real footprints separately from the eight temporary ash cells.
The meadow, oak and quarry marks each fit one 8×4 chunk. The ruin spans two chunks and keeps its
original ground. The test checks reachable interaction positions and nearby guards.

### 7.18 Finds, lockers and the equipment that lies about

Thirty-four pieces of equipment wait for a traveler who looks, or who comes back (`src/logic/finds.h`,
`src/logic/riverbank.h`, `src/logic/orchard.h`, `src/logic/graveyard.h`, `src/logic/area_abbey.h`,
`src/logic/gatehouse.h`, `src/logic/stolen_hour.h`, `src/logic/headland.h`).
A rescue pays a headline reward, such as Hale's apron (§2.19); these are the smaller finds, and a
trip that goes straight to its quest's end meets none of them (the tower's locker and Hale's belt
and hook follow those quests, but the traveler still has to ask). No place of equipment keeps a flag of its own: **the item's ownership bit is the
claim** (§4.1). The two drink samples below hold a supply and have flags of their own. An item that the party holds, by any road, including a debug start, leaves its place
empty, and a place that is taken shows the empty text for a traveler who looks again.

- **Find** (`take_find`, `FindReward<POS>` in `src/logic/mechanisms.h`): press A facing the cell.
  If the item is owned, the place's `EMPTY` text shows. Otherwise `claim()` takes the item, the chest
  sound plays and `MESSAGE` shows (`assets/dialog/finds.md`). A place whose picture changes sets
  `TAKEN`, the tile shown once the item is owned (`CampPot` turns into a broken pot). Only such a
  place has a tile-stage handler, so the other finds add no chunk to that stage.
- **Chest or locker** (`open_chest`, `ChestReward<POS>`): a `MECHANISM_CHEST` row whose flag is the
  item's `equipment_flag`, so the flag is not new either. A locker overrides `claim()` to refuse
  until its gate is met, with a line that explains the lock (`assets/dialog/chests.md`).
- **Hoist and counter.** The belt and the bandages have no place of their own: `chains_hoist`
  (§2.19) and `shop_serve` (§4.4) test the same ownership bit.

| Item | Where | Cell | Gate |
|---|---|---|---|
| `ITEM_NEEDLE_SPEAR` | The barn's tool rack, in the alcove beside the sack | `BarnToolRack` (2, 0) in the barn | None |
| `ITEM_CRACKED_SABER` | The old camp's cookpot | `CampPot` (5, 40) | None. The pot turns broken |
| `ITEM_OAK_SHIELD` | A hollow log in the western meadow, either half | `HollowLogWest`, `HollowLogEast` (27, 53), (28, 53) | None |
| `ITEM_WALLGUARD_ARMOR` | A niche in the ruin's broken wall | `RuinNiche` (58, 48) | None |
| `ITEM_SLUICE_TALLY` | A chest on the lake's south shore | `LakeshoreChest` (85, 47) | None. `LakeChestGuard` (82, 48) stands beside it (§6.3) |
| `ITEM_LEAD_BOOTS` | A chest on the northeastern plateau | `PlateauChest` (69, 4) | None. `PlateauGate` holds the ramp, and `PlateauChestGuard` the plateau (§6.3) |
| `ITEM_BRASS_KNUCKLE` | Garrick's locker in the tower | `WatchtowerLocker` (6, 3) in the tower | `FLAG_WATCHMAN_REPORTED`, when Garrick tells the traveler that the key is in the lock |
| `ITEM_JAGGED_HALBERD` | The crew's tool rack beside the miners' shed | `QuarryTools` (12, 71) | None |
| `ITEM_SIEGE_HAMMER` | A chest on the far terrace, up a ramp from the meadow south of the quarry | `QuarryFarChest` (23, 80), ramp (22, 81) | None. `QuarryTerraceGuard` hunts on the terrace once the stone guardian has fallen (§6.3) |
| `ITEM_TETHER_BELT` | The winch hook beside the lift | `QuarryHoist` | `FLAG_CHAINS_REPORTED` |
| `ITEM_WINCH_HOOK` | Hale's locker in the miners' dwelling | `MinerLocker` (121, 5) in the village interiors | `FLAG_CHAINS_REPORTED` |
| `ITEM_SOFT_BANDAGES` | Maren's counter, for 18 G | `shop_serve` | `FLAG_RAT_REPORTED` |
| `ITEM_SHARED_CUP` | The spare place at the end of Gilbert's table in the abbey refectory | `RefectorySparePlace` (26, 4) in the abbey interiors | Hugh has told the traveler of it: the visit bit `ABBEY_BIT_COOKS` (§3). Before that, `shared_cup_wait` and nothing is taken |
| `ITEM_SPLIT_BUTTON` | The inn's mending box, for a traveler who looks at the inn and takes no job from it | `InnMendingBox` (67, 5) in the village interiors | None. The first look gives the button with its text; later looks only describe the box (`mending_box`). It also sets the inn's visit bit (§3) |
| `ITEM_REED_ARMOR` | The ferryman's bench: a log on the north bank | `FordBenchLog` (51, 25) | `FLAG_FORD_REPORTED`. Before it, `reed_armor_wait` and nothing is taken (§2.22) |
| `ITEM_RIVER_CLOAK` | A chest on the north bank, east of the ford | `RiverChest` (58, 27) | None (§2.22) |
| `ITEM_THORN_PIKE` | The roots of the old tree where the web hangs, in the orchard | `OrchardRoots` (84, 58) | None (§2.23) |
| `ITEM_THORN_RING` | The web in the old tree's hollow | `OrchardHollow` (83, 58) | `FLAG_BRIAR_CLEAR`. Before it, `thorn_ring_wait` and nothing is taken (§2.23) |
| `ITEM_WOODCUT_AXE` | The chopping block outside the orchard's west fence, reached by going round it | `OrchardBlock` (80, 60) | None (§2.23) |
| `ITEM_HOPPER_VEST` | The picking rack beside the orchard's gate | `OrchardRack` (90, 58) | None (§2.23) |
| `ITEM_RAM_HORN` | By the gate of the upper meadow, which Lowen points to | `MeadowGateHorn` (78, 56) | None (§2.23) |
| `ITEM_GRAVE_TOKEN` | The knight's oldest grave in the abbey's graveyard | `OldestGrave` (7, 102) | `FLAG_BELL_CLEAR`. Before it, the knock (`knock`) and nothing is taken (§2.24) |
| `ITEM_HARE_BOOTS` | The oak behind the abbey's beehives | `OakBoots` (27, 117) | None |
| `ITEM_FIELD_ROBE` | The bench against the west wall of the abbey workshop | `WorkshopBench` (88, 5) in the abbey interiors | None |
| `ITEM_RAGE_AXE` | The foreman's crate in the Hollow Mountain's northwest corner, behind the landing, outside the way through | `ForemanCrate` (2, 2) in the Hollow Mountain | None. The mountain allows no saving, so the crate is taken and left empty within a visit, and the axe's ownership bit is the record afterward |
| `ITEM_DUELISTS_RAPIER` | The armor's own sword, laid on its stand once the armor is beaten | `ArmorStand` (153, 1) in the Stonehaven interiors | `FLAG_KNIGHT_CLEAR` (§2.25). Not a `FindReward`: `black_knight_stand` tests the same ownership bit |
| `ITEM_VANGUARD_LANCE` | The armory's rack beside the armor | `ArmoryRack` (150, 1) | `FLAG_KNIGHT_CLEAR`. Before it, `armory_rack_wait` (§2.25) |
| `ITEM_TURNSHOE` | The crate of lost property in the armory | `ArmoryCrate` (156, 3) | `FLAG_KNIGHT_CLEAR`. Before it, `lost_crate_wait` (§2.25) |
| `ITEM_SPARRING_MACE` | The practice rack in the gate hall | `GateYardRack` (150, 4) | `FLAG_KNIGHT_REPORTED`. Before it, `yard_rack_wait`, because the rack is chained until the relief has come (§2.25) |
| `ITEM_BALANCED_HOURGLASS` | The recovered glass on Corin's bench in the clockmaker's shop | `CorinBench` (190, 3) | `FLAG_HOUR_CLEAR`. Before it, the key and notebook (§2.26) |
| `ITEM_LUNAR_DIAL` | The captain's compass on the mooring stump at the shore | `ShipCompass` (121, 41) | `FLAG_SHIP_CLEAR`. Before it, `lunar_dial_wait`, directions, or the mail call (§2.27) |
| `ITEM_HEARTH_EMBER` | The old stove in the hut on the headland path | `HutStove` (146, 3) in the village interiors | `FLAG_SHIP_CLEAR`. Before it, `hearth_ember_wait` or the signals (§2.27) |
| `ITEM_CRAG_BOW` | A chest on the crag over the shore | `LookoutChest` (109, 40) | None (§2.27). `HeadlandRoadGhost` hunts on the road below (§6.3) |
| `ITEM_HERMITS_COIN` | A chest at the far end of the headland path | `FarChest` (122, 48) | None (§2.27) |

**Drink samples.** The first of each drink lies in a chest of its own, with nothing else in it, so
that a full pack can never keep back an item or a quest's progress. They are `MECHANISM_CHEST` rows
with their own flag, because the ownership bit that claims an equipment find does not exist for a
supply. `ContainerReward<0, ItemReward{}, SupplyReward{id, 1}>` refuses with "You cannot carry all
the supplies." while the stack holds two, and the chest keeps its drink until there is room. Neither
is behind a quest: a sample comes before the shop that sells more, so a traveler can try a drink
before paying for it.

| Supply | Where | Cell | Flag |
|---|---|---|---|
| Fortifying Draught ×1 | The crew's chest south of the quarry's work shed, along the route of The Chains Below | `QuarryShedChest` (15, 75) | `FLAG_DRAUGHT_SAMPLE_TAKEN`; `dialog::chests::quarry_shed` |
| Clearbell Tea ×1 | The old chest in the corner of the abandoned house, along the route of The Hungry Mirror | `AbandonedHouseChest` (95, 5) in the village interiors | `FLAG_TEA_SAMPLE_TAKEN`; `dialog::chests::abandoned_house` |

The quarry chest replaces a plain stretch of the work yard, three rows below the crew's tool rack
and out of the tool rack's view, and the house chest replaces the crate in the corner. The content
test treats the quarry chest as a find (it stands on a chest tile, can be reached and shares no view
with another find) and checks that the house chest stands in the house's rooms and can be faced with
the dresser either way. A debug start hands out no drink, so a chest is full in every one.

Ten more pieces of the lowland and gatehouse quests are given, not found: the Ferry Bead by Hamlin
(§2.22), Tessa's Rosette by Tessa at her thanks, Thornmail by Tessa for 48 G, and the Wolf Fang by
Lowen once the orchard is clear (§2.23), and the Mercy Blade by Wilfrid, the Vital Pendant by Alys
for 60 G (§4.4) and the Siphon Tooth by the garden fight (§7.15), and the Guardian Crest by Maud
at her thanks (§2.25), the Dawn Pendant by Corin at his (§2.26) and the Cleaver Axe by Hesper for
36 G (§2.26). Each is the quest's own reward or
trade, so the finds' rule that ownership is the whole claim holds for the gifts as well: Lowen gives
the fang once, and a traveler who has any of them by any road is not given it again.

**All 64 pieces in one playthrough.** Every `ITEM_ID` below `ITEM_LATE_FIRST` has a source, and the
sources do not exclude one another. By how the traveler comes by each:

| Source | Pieces |
|---|---|
| A chest behind a puzzle or a fight in a dungeon or on the road (§7.3–§7.14): Firststrike Sword, Hunter's Blade, Stonebreaker, Mud Sling, Barn Fork, Guard Vest, Leather Jerkin, Ash Cloak, Scout Sandals, Moon Shard | 10 |
| A find, chest or locker of the table above, except the bandages | 33 |
| A giver's reward, thanks or gift: Lantern Wick (§2.7), Iron Fang (§2.9), Riveted Apron (§2.19), Moonweave Robe (§2.20), Pathfinder's Knife, Padded Shawl, Survivor's Ribbon and Pack Totem (§2.21), Ferry Bead (§2.22), Wolf Fang and Tessa's Rosette (§2.23), Mercy Blade (§2.24), Guardian Crest (§2.25), Dawn Pendant (§2.26) | 14 |
| A price: Soft Bandages 18 G (§4.4), Iron Mail 54 G (§2.9), Traveler's Boots 48 G (§2.21), Thornmail 48 G (§2.23), Vital Pendant 60 G (§2.24) and Cleaver Axe 36 G (§2.26), 264 G in all | 6 |
| The garden fight (§7.15): Siphon Tooth | 1 |

No source needs a choice that excludes another. Whether the traveler took a place for a
companion or refused it, lost the bout and tried again, opened the clock wall with the backward
clock or by shaking it, or refused a price and came back for it, the same pieces are there. The
test `all_pieces` plays it twice from the world that the giant's fall leaves (`start_crossing` at
`DEBUG_START_CROSSING_GIANT_ALONE` with the giant down), the veteran gear taken off and every
ownership bit and chest flag cleared, and the eleven quests that pay a piece standing at their
thanks: once saying yes to every offer of a place in the party and every price on the way, which
fills the party to four, and once saying no, which leaves it at two. Each way of taking a piece is
asserted to add exactly the pieces expected, no others, and the six that cost gold are asked for last.
Only the gold of the reports and the chests counts, and none of the main line's after Bram's and the
watchtower's 80 G and none of a battle's: the eleven reports pay 181 G and the chests 245 G, so 506 G
meet the 264 G of the six prices with 242 G to spare.

**Placement rules.** The finds lie in stretches that had nothing else in view (a house, a resident,
a creature or a feature), so the countryside's density of content stays even
(`tools/review_content_density.py`). The content test checks that each stands on the tile that
shows it, can be reached on foot, and shares no 8x4 view with another find. The far terrace's
ramp is the only way up. A chest has a tile-stage handler, so it counts toward the chunk limit
of six: the far chest stands one chunk row south of the terrace's back row for that reason, where
the quarry's block of chunks has room.

**Tests.** `tests/test_story.cpp` (`all_pieces`, above; `equipment_finds`: found, again, saved, no other state;
`soft_bandages`; the hoist and the locker in `chains_below`; Garrick's key in `missing_watchman`;
the gated bench and hollow in `serpent_of_the_ford` and `briar_queen`; the grave, the oak, the
robe, the blade, the pendant and the tooth in `bell_of_the_dead` and `bell_afterwards`) and `tests/test_content.py` (`FINDS`, the far terrace, the abandoned house's chest, and the watchtower's and barn's cells). `black_knight`, `stolen_hour` and `ghost_ship` play the armory, the bakery and clockmaker's shop, and the headland, with their finds (the foreman's crate in `hollow_mountain`). `drink_samples` and `drink_shops` in `tests/test_story.cpp` play both chests (refused at a full stack, one drink, empty after, saved) and both counters.

### 7.19 The mirror room

A puzzle room behind the glass of the abandoned house (§2.20): `AREA_MIRROR_ROOM` (23, 16x12,
`assets/maps/mirror_room.tmx`, the dungeon tileset, the song `MUSIC_CAVE`). Its logic is in
`src/logic/mirror_room.h`, `src/logic/mirror_room.cpp` and `src/logic/area_mirror_room.h`. Like every
puzzle dungeon it has no saving, and it has a debug start of its own (`DEBUG_START_MIRROR_ROOM`).
The glass (`AbandonedHouseMirror`) and the arch in the room's south wall (`MirrorRoomExit`,
(3, 11)) are the two ends of one passage: the traveler arrives at `MirrorRoomSpawn` (3, 10), facing
north, and walking onto the arch leaves in front of the glass.

A beam of light must reach both crystals at once. It leaves `MirrorRoomSource` (2, 4) toward the east,
and four mechanisms act on it together.

- **Five turning mirrors**, `MirrorRoomMirrorA`–`E`, turn between `/` and `\` when the traveler
  faces them and presses A (`SFX_LEVER_ON` from rest, `SFX_LEVER_OFF` back to it), as in the laser vault
  (§7.4). They rest as `\` at A (13, 4), B (13, 7) and D (10, 2), and as `/` at C (10, 7) and E (3, 6).
  `MirrorRoomFixedMirror` (9, 5) is a sixth, fixed as `/`, and answers "This mirror is fixed in the stone."
- **A pane of smoked glass**, `MirrorRoomSplitter` (3, 4), at the beam's start. The light passes on to
  the east, and a second beam leaves the pane to the south, onto E. Its text is the sunken hall's
  splitter text (§7.14).
- **Three plates**, `MirrorRoomPlateA`–`C` at (13, 1), (7, 7) and (2, 1). Walking onto one presses it
  down, and walking onto it again lifts it (`SFX_PLATE_DOWN`, `SFX_PLATE_UP`).
- **Four blocks** stand in the light's way and in the traveler's: `MirrorRoomPillarA`–`D` at (10, 3),
  (10, 4), (9, 6) and (5, 1). A raised block is solid and stops the beam, and a lowered one is
  floor. Each answers to the plates in its `mask` by parity (`PILLARS`): it is lowered when an
  even or odd number of those plates are down, as its rule says. A has plate C alone (lowered when
  down). B has plates B and C (lowered when none or both are down). C has all three (lowered when an
  odd number are down). D has plates A and B (lowered when none or both are down). One plate may
  move several blocks, and one block may answer to several plates.

The beam ends at a crystal (`MirrorRoomCrystalNorth` (14, 2) and `MirrorRoomCrystalSouth` (14, 6), in the
east wall on either side of the girl's niche), a raised block, the source, the splitter's far side
or any cell that is not floor. Mirra stands in her niche at `MirrorRoomGirl` (14, 4), where no beam
goes, between two columns, and the corners of the wall are braziers. `MirrorRoomPlaque` (4, 8) in
the south wall names the room.

**State.** One byte of `game.transient_bits`: bit i (0–4) is mirror i turned from rest, and bits 5–7 are
plates A–C pressed. A visit starts afresh. When a turn or a step brings the room to the one arrangement that lights both
crystals, `FLAG_MIRROR_SOLVED` is set (§2.20) with `SFX_ORB_LIGHT` and `SFX_GRIND_OPEN` in place of the usual
sound, and from then on the room holds the
arrangement that solved it, so mirrors turn no more and plates stay down. The tile pass draws the
blocks and plates as the state has them and the beam, one picture per arrangement.

**The solution is one arrangement of 256**: mirror A at rest, mirrors B to E turned, and all three plates
down (`0xFE`). `count_solutions()` is a static assertion on the arrangements that the compiler
works out, so a map edit that makes a second one, a beam that crosses itself or one that never ends,
fails to compile. The shortest walk from the arch that gets there takes 36 actions (steps and
turns), four of them turns, and it presses all three plates. The story test finds it by search over
every cell and arrangement, with the blocks as each plate arrangement has them.

**Nothing can trap the traveler.** Every toggle is undone by the same toggle. The content test works
the room out in all eight plate arrangements: the floor is connected, and every plate, mirror and the
plaque can be reached with the blocks as that arrangement has them. No plate stands beside a block.

**The tile pass.** The map puts `mirror_room_beam` on the whole of the beam's region (`MirrorRoomBeam`,
cols 1–14, rows 0–8), and the first tile of each chunk's part of it runs. The one whose part holds the region's
first tile in view draws the room. The beams are worked out and packed at compile time (`PackedBeams`: the distinct rows of the 256
pictures, and the pictures as rows), and only the byte of state is in RAM. The unused constexpr tables take no storage (`docs/arch.md` §51.1).

**Tests.** `tests/test_story.cpp` (`hungry_mirror`: the walk from the arch to the solution in the
real game, with plates, turns and every block, and the checks of every arrangement's floor),
`tests/test_content.py` (the mirror room's section: a second implementation of the beam, the
single solution, the connected floor in all eight plate arrangements, the tiles and regions) and
the device scenario `mirror` in `tests/device_tests.cpp`.

### 7.20 The ford and the orchard

Two stretches of the lowlands that had nothing in view, between the village and the road to
Stonehaven. Both are painted into `assets/maps/outdoor.tmx` with the world tileset and no new tile,
and both have a debug start (§2.22, §2.23).

- **The ford** (50–52, 26–29), upstream of the bridge. A stepped causeway of three stone slabs
  reaches into the river from the south bank, ending at `FordRock`. The channel is three tiles
  deep just west of the rock and two tiles deep between it and the north bank. Two logs are the ferryman's
  bench (`FordBenchLog`, the Reed Armor) with Piers beside it, and a chest stands east of the ford
  (`RiverChest`). The pull's scene region is `FordRegion` (50, 28, 4x2). Piers, `FordCoil` and the
  bench stand on tiles without collision, and `FordFloat` and `FordRodSnag` are water.
- **The orchard** (82–89, 56–63) in the east meadow, off the road at its bend. A fence of
  `TILE_FENCE_*` pieces surrounds loose trees and stumps, with a gate gap two tiles tall at
  (89, 59–60), and Tessa stands outside it at `TessaPost`. `OrchardGateRegion` (89, 58, 3x4) is
  the scene's region. The old tree and its web are at the northwest corner of the rows. A tool rack
  (`TILE_QUARRY_TOOLS`) hangs beside the gate. The upper meadow's gate is a fence across the
  meadow at (73–81, 55), with the horn on a small rock beside it.
- **Handlers.** The seven finds and the chest are `take_find` and `open_chest` points, which are
  tile- and dialog-stage handlers: with the ford, the orchard and the road between them the
  compiler's chunk limit of six holds in every block of nine chunks (`src/chunk_limit.h`), and
  neither quest has an exploration hook. `ford_float` and `ford_rod` are dialog-stage handlers.
  The scenes start from conversations and examinations, so no region handler runs for them.
- **Cost.** The scenes' worst frames, and the stack, RAM and save sizes of the build with both
  quests, are in docs/performance.md.

### 7.21 The showman's boards

Four boards of practice hats, in `src/logic/trade_board.h` and `trade_board.cpp`: the cellar of the
old fold (`AREA_OLD_FOLD`, `FoldBoardRegion` (1, 4, 9x13)), the islets of the river northeast of
Stonehaven (`AREA_OUTDOOR`, `RiverBoardRegion` (112, 64, 16x8)), and two rooms of the Hall of Cabinets
(`HallBoardOneRegion` (1, 14, 10x6) and `HallBoardTwoRegion` (12, 4, 12x8)). Neither dungeon allows
saving, and each has a debug start (`DEBUG_START_OLD_FOLD`, `DEBUG_START_HALL_OF_CABINETS`). Nothing on
a board works before `FLAG_ROSE_HOUSE` (§2.29).

- **The lesson.** The cellar's lower room teaches the rest, in five trades and pushes: a scarecrow
  stands in the only way in and must be pushed, a cabinet is the only way through the wall, and its
  hat hangs on both sides. The sign `OldFoldRules` says the same in words.
- **Cabinets** are for scarecrows alone. The traveler never enters or leaves a place by one.
- **A hat** hangs on a post, and the scarecrow in the same hat stands somewhere on the same board.
  A facing a post trades the traveler and that scarecrow: each stands where the other stood. The
  traveler must be standing where a scarecrow may stand, or the error tone answers.
- **A push.** A facing a scarecrow pushes it one cell, if nothing is in the way. It slides a pixel
  each frame. A **hollow cabinet** lets a scarecrow through to the cell beyond, and stops the
  traveler. Between the islets, a scarecrow pushed into the **current** drifts south to the next
  **shoal** and is carried east across it to the far bank.
- **Plates and gates**, in the hall only. A plate holds its gates up while a scarecrow or the
  traveler stands on it. The plate at the end of each board opens the next door for good, and that
  board's gates with it (`FLAG_ROSE_HALL_ONE`, `FLAG_ROSE_HALL_TWO`).
- **State.** The scarecrows' cells, the push in progress, and the board they belong to are in
  `transient_bits` bytes 3 to 7. Leaving the area, or trading or pushing on another board, puts a
  board's scarecrows back. No saved state.
- **Difficulty.** The fewest trades and pushes that lead to each goal: 16 in the cellar, five of them the lesson, 12 on the
  islets, 16 in the hall's first room, and 20 in its second. From every arrangement of every board
  that can be reached, the way on or the way back can still be reached, so no board traps anyone.
- **Tests.** `tests/test_trade_board.cpp` compares each layout with its map, searches every
  arrangement with the game's own rules, plays the shortest answer to each board with the buttons,
  and checks that nothing answers without the silk rose.

### 7.22 Sir Bertram's marching orders

Four boards in `src/logic/march_board.h` and `march_board.cpp`, one in each cave of §2.30:
`TarnBoardRegion` (2, 8, 9x9), `TorBoardRegion` (2, 7, 10x9), `CragBoardRegion` (2, 8, 11x8), and
`StrandBoardRegion` (2, 8, 10x9). None of the caves allows saving.

- **An order.** A facing Sir Bertram sends him the way that Alden faces, until something stops him:
  rock, a shut gate, Linnet, Alden, or a cell at the way in or the way on, which are kept clear of him.
  The error tone answers if he cannot take a step. He marches 2 pixels a frame, and Alden stands still
  until he is at rest (`hold_player`), so nobody runs past a jet in between.
- **Jets** of steam, or of wind in the Tor, blow from a spout until something solid stops them. They
  bar Alden's way like a wall, and never harm him: one that starts where he stands stops at him. Sir
  Bertram is knocked flat for 18 ticks on each cell of a jet that he enters, and marches on. **He stops
  a jet**, marching or at rest: it ends at the cell that he has last come to, and the cells beyond him
  are clear.
- **A valve plate**, in the Tarn, shuts the first jet for the rest of the visit when Alden steps on it.
- **A plate and its gate**, in the Tor and the Strand. The plate holds the gate up while anyone stands
  on it, and the gate never comes down on somebody. On both boards the gate stands across the only way
  on, and its plate is within three columns and one row of it, so that they show together. Alden can
  reach the plate as soon as he comes in: the gate goes up under his eyes, and shuts behind him when he
  steps off. Somebody else has to stand there.
- **Webs**, in the Crag. A web bars Alden and jets. Sir Bertram marching into one tears it for the rest
  of the visit, and stops in its cell.
- **Linnet**, on the Strand. She takes orders as he does, and turns to face the way she is sent even if
  she cannot take a step. A jet that meets her from the side leaves the way that she faces, once, and
  does so along her march as well. Otherwise she stops it.
- **The way on.** Standing on a board's goal cell sets its `_OPEN` flag. From then on its jets are off,
  its gate is up, and its webs are gone, whoever leaves or loads.
- **The lesson.** The Tarn's first jet fills the only way in, with Sir Bertram beside it, and the valve
  plate is what he uncovers. He speaks twice in that cave: at the first order, and once he has been
  knocked flat. No sign explains a rule.
- **State.** `transient_bits` bytes 0 and 1 hold the two cells, 2 the webs, the valve, and the facings, 3
  and 4 the march, 5 and 6 the bodies' manual identities, and 7 what has been said. Leaving the cave sets
  the board out afresh. No saved state besides the `_OPEN` flags.
- **Bodies.** Both are manual static NPCs whose frame is `NPC_STATIC_ACTOR` plus an actor row, so that
  they have a facing and a walk.
- **Difficulty.** The fewest orders that open each board: 8 in the Tarn, 8 in the Tor, 9 in the Crag, and
  11 on the Strand. From every arrangement that can be reached, the way on or the way out can still be
  reached, so no board traps anyone.
- **Tests.** `tests/test_march_board.cpp` compares each layout with its map, searches every arrangement
  with the game's own rules, plays the shortest answer to each board with the buttons, and checks that
  nobody passes a board before Sir Bertram comes, and that an open board stays open.

### 7.23 The walk-in locks

Five boards in `src/logic/lock_board.h` and `lock_board.cpp`: `MillBoardRegion` (1, 6, 9x9),
`LakeBoardRegion` (1, 5, 9x8), `QuarryBoardRegion` (1, 5, 9x7), and two in the granary's vault, one
behind the other, `GranaryBoardRegion` (1, 16, 9x8) and `VaultBoardRegion` (9, 8, 10x8). None of the
stores allows saving.

- **Pins and plates.** Stone pins stand in the way, and carry one of four marks. A plate with the same
  mark flips all of them when Alden steps onto it: a raised pin drops, and a lowered one rises. A pin
  never rises beneath anything, and waits until it is clear. A flip takes 15 ticks, and the pin is solid
  from the first of them.
- **The raft**, at the lake, drifts around its moat with the current, clockwise, until a raised pin
  stops it. It waits while he stands on it, and he crosses the water on it.
- **The ore cart**, in the quarry and the vault, rolls along its rail, away from where he faces it and
  presses A, until a raised pin or the end of the rail stops it, and flips each plate that it passes. In
  an open lock it stands at the far end of its rail, out of the way.
- **Bess**, behind the vault's grille, walks to the next of her three plates each time he pulls the bell
  cord.
- **The camera and standing still.** Alden walks on while pins move, as long as half or more of the pins
  with that mark are in the picture when the plate goes down. Otherwise he stands still (`hold_player`),
  and the camera goes to the pins (`camera_watch`). The camera goes with the raft, the cart, or Bess only
  once they are out of the picture, and comes back from Bess before her pins move. He always waits for
  the cart and for Bess, so that he cannot pass a pin that they are about to raise. The raft drifts while
  he walks, because it only goes where he cannot, and a plate that he comes to meanwhile holds him and
  goes down once the raft rests.
- **The way on.** Standing on a lock's goal cell sets its flag. From then on its pins are down, whoever
  leaves or loads.
- **The lesson.** The mill's first room has one plate, with the pins that it moves beside it, and no way
  past them but by stepping on it. No sign explains a rule, and Bess speaks only when he first meets her
  at each of the vault's locks.
- **State.** `transient_bits` byte 0 holds the flipped marks and the marks on the move, 1 the raft or
  the cart, 2 and 3 the move under way, 4 which plate Bess is on and whether the camera follows, 5 and 6 the bodies' manual identities,
  and 7 the plate that he stands on. The vault's two locks share them: the state belongs to the first
  that is still shut. Leaving a store sets its lock out afresh. No saved state besides the flags.
- **Difficulty.** The fewest actions that open each lock: 8 in the mill, 8 at the lake, 9 in the quarry,
  and 7 and 11 in the vault. From every arrangement that can be reached, the way on or the way out can
  still be reached, so no lock traps anyone.
- **Tests.** `tests/test_lock_board.cpp` compares each layout with its map, searches every arrangement
  with the game's own rules, plays the shortest answer to each lock with the buttons, and wanders each at
  random.

## 8. Global invariants and design extension checklist

### 8.1 Logical invariants

1. **Story order:** every story flag requires its predecessor in §1.4; a load rejects a violation.
   **Cutscenes:** a cutscene leaves the saved game as it found it, and what the story records for
   it, `story_cutscene_played` records afterwards. `FLAG_CUTSCENE_PENDING` is clear in every save.
2. **Gate:** the player can never be trapped in the clearing by pushes, unloading or loading.
   **Cave:** the lights-out board can be solved from every arrangement, and the boulder never
   covers the opened entrance.
   **Vault:** every mirror turn can be undone, exactly one arrangement solves the vault, and a
   solved vault stays solved.
   **Shrine:** the dresser can always be moved off the trapdoor and never covers the player's way
   up; the safe path crosses the cursed floor; every seal order can be retried; a solved shrine
   stays solved.
   **Crystal cave:** every obstacle can be crossed both ways from safe ground at any tick, the
   shortcut opens only from the vault and stays open, and the obstacles keep no state.
   **Southern mine:** every plate arrangement of its board can be solved, the goblins' chest
   opens only after their defeat bit is set, and every floor cell is reachable once both gates are
   open.
   **Sunken hall:** no arrangement of blocks or sliders traps the traveler, exactly one
   arrangement of the light chamber solves it, every solved puzzle stays solved, and the way back
   opens with the cell.
   **Saving:** no puzzle dungeon allows it, so no save can hold the player inside one.
3. **Enemy flags.** Defeat flag meaning follows spawn-index order. A quest group's bits are equal.
   Malrec's practice sessions clear only the ordinary wilderness defeats.
4. **Equipment:** an owned item has at most one wearer; changing equipment requires conscious
   wearers and clamps current HP/AP, keeping a surplus's margin (§4.1).
5. **Party/perks:** no duplicate members; party size ≤ 4; ranks bounded by earned milestones;
   current HP ≤ derived maximum + 3 and current AP ≤ derived maximum + 1 (§4.2); Alden is always the first member and cannot be dismissed, and
   after a victory Alden has at least 1 HP; a companion record exists only for a member away.
6. **Quests:** status, objectives and markers are read-only derivations; loads never replay
   rewards. Clear the Mine's completion requires every creature of the mine to be defeated.
7. **Defeat:** the player returns to the title screen; a lost battle or an obstacle's strike grants
   nothing and changes no save.

### 8.2 Future content entry template

Copy and fill this structure **in this document before or together with each new implementation**:

```md
### QUEST_ID — Name
- **Implementation status:** Implemented / Planned (only use Planned in an explicitly separate future section)
- **Owner:** source files / area / responsible quest header
- **NPCs:** IDs and roles (giver, witness, adversary, reacting residents)
- **Places:** symbolic `positions::` markers, areas and passage dependencies
- **Start prerequisites / trigger:** exact predicates and events
- **Saved facts:** flags and any other saved fields; name the owner of each fact
- **Progression:** numbered logical steps and optional/reorderable paths
- **Completion predicate:** precise flag expression
- **Outcomes/branches:** choice labels or symbolic branch IDs; permanent state changes
- **Rewards:** XP per member, G, item IDs/quantities, shortcut access; identify one-time behavior
- **Journal/markers:** objective stages; where markers point and when they disappear
- **NPC reactions:** post-completion/branch-dependent behavior
- **Dependencies:** other quests, objects, services; distinguish clue linkage from prerequisite
- **Save constraints / replay:** invariants; cancellation, repeat use, early completion, save/load
- **Tests:** normal, alternate, out-of-order and persistence cases
```

For **new items** record ID, ownership/stack state, slot/target, exact numerical effect, acquisition source and reusability. For **new perks/specials** record track/class, rank/unlock, cost, target legality, damage/effect ordering, interactions with level and equipment, and tests. For **new encounters** record marker, roster, battlefield pool, behavior, respawn mode, index ownership, hooks, rewards and quests affected.

### 8.3 Source index

| Concern | Executable implementation |
|---|---|
| Saved world state, classes, progression formulas | [`src/rpg.h`](../src/rpg.h), [`src/game.cpp`](../src/game.cpp), [`src/save.cpp`](../src/save.cpp) |
| Stable flag, quest, NPC and item identities | [`src/flags.h`](../src/flags.h), [`src/quest_ids.h`](../src/quest_ids.h), [`src/npc_ids.h`](../src/npc_ids.h), [`src/equipment_ids.h`](../src/equipment_ids.h) |
| Story, per-quest logic and class choice | [`src/logic/story.cpp`](../src/logic/story.cpp), [`src/quests/`](../src/quests/), [`src/class_choice.cpp`](../src/class_choice.cpp) |
| Dialog scripts and their compiler | [`assets/dialog/`](../assets/dialog/), [`tools/compile_dialog.py`](../tools/compile_dialog.py) |
| Cutscene scripts, player and scene state | [`src/logic/cutscene_opening.cpp`](../src/logic/cutscene_opening.cpp), [`src/cutscene.h`](../src/cutscene.h), [`src/cutscene.cpp`](../src/cutscene.cpp), [`src/cutscene_stage.h`](../src/cutscene_stage.h) |
| Quests, journal tracking and event delivery | [`src/quests/`](../src/quests/), [`src/quest.h`](../src/quest.h), [`src/quest_runtime.cpp`](../src/quest_runtime.cpp) |
| NPC content, houses, signs, enemies and locations | [`src/logic/area_village.h`](../src/logic/area_village.h), [`src/npc_policy.h`](../src/npc_policy.h), [`generated/map_positions.h`](../generated/map_positions.h) |
| NPC engine, static objects and casting | [`src/npc.cpp`](../src/npc.cpp), [`src/npc.h`](../src/npc.h) |
| Mechanisms and chest policy | [`src/logic/mechanisms.h`](../src/logic/mechanisms.h), [`src/logic/container_rewards.h`](../src/logic/container_rewards.h) |
| Finds, lockers and the equipment that lies about | [`src/logic/finds.h`](../src/logic/finds.h), [`src/logic/mechanisms.h`](../src/logic/mechanisms.h), [`assets/dialog/finds.md`](../assets/dialog/finds.md), [`assets/dialog/chests.md`](../assets/dialog/chests.md) |
| Village caves and the lights-out board | [`src/logic/area_village_caves.h`](../src/logic/area_village_caves.h), [`src/logic/lights_out_cave.h`](../src/logic/lights_out_cave.h), [`src/logic/lights_out_cave.cpp`](../src/logic/lights_out_cave.cpp) |
| Laser vault | [`src/logic/area_laser_vault.h`](../src/logic/area_laser_vault.h), [`src/logic/laser_vault.h`](../src/logic/laser_vault.h), [`src/logic/laser_vault.cpp`](../src/logic/laser_vault.cpp) |
| Crystal cave | [`src/logic/area_crystal_cave.h`](../src/logic/area_crystal_cave.h), [`src/logic/crystal_cave.h`](../src/logic/crystal_cave.h), [`src/logic/crystal_cave.cpp`](../src/logic/crystal_cave.cpp) |
| Southern mine and its quest | [`src/logic/area_southern_mine.h`](../src/logic/area_southern_mine.h), [`src/quests/clear_the_mine.cpp`](../src/quests/clear_the_mine.cpp), [`src/logic/lights_out_cave.cpp`](../src/logic/lights_out_cave.cpp) |
| Sunken hall and its quest | [`src/logic/area_sunken_hall.h`](../src/logic/area_sunken_hall.h), [`src/logic/sunken_hall.cpp`](../src/logic/sunken_hall.cpp), [`src/quests/lost_explorer.cpp`](../src/quests/lost_explorer.cpp) |
| Stonehaven's smith, the veteran and the duel | [`src/logic/area_stonehaven.h`](../src/logic/area_stonehaven.h), [`src/quests/cold_iron.cpp`](../src/quests/cold_iron.cpp), [`src/logic/veteran.cpp`](../src/logic/veteran.cpp), [`src/battle_screen.cpp`](../src/battle_screen.cpp) |
| The Reader of Marks | [`src/quests/reader_of_marks.cpp`](../src/quests/reader_of_marks.cpp), [`src/quests/reader_of_marks.h`](../src/quests/reader_of_marks.h), [`src/logic/area_stonehaven.h`](../src/logic/area_stonehaven.h) |
| Rubbings and the marks | [`src/quests/rubbings.cpp`](../src/quests/rubbings.cpp), [`src/logic/area_marks.h`](../src/logic/area_marks.h), [`src/logic/area_stonehaven.h`](../src/logic/area_stonehaven.h) |
| The Hungry Mirror and the mirror room | [`src/quests/hungry_mirror.cpp`](../src/quests/hungry_mirror.cpp), [`src/logic/area_mirror_room.h`](../src/logic/area_mirror_room.h), [`src/logic/mirror_room.h`](../src/logic/mirror_room.h), [`src/logic/mirror_room.cpp`](../src/logic/mirror_room.cpp), [`src/logic/cutscene_mirror.cpp`](../src/logic/cutscene_mirror.cpp), [`assets/maps/mirror_room.tmx`](../assets/maps/mirror_room.tmx), [`assets/dialog/hungry_mirror.md`](../assets/dialog/hungry_mirror.md) |
| The Moon Hunt and the carriers' hall | [`src/quests/moon_hunt.cpp`](../src/quests/moon_hunt.cpp), [`src/logic/south_road.h`](../src/logic/south_road.h), [`src/logic/cutscene_moon.cpp`](../src/logic/cutscene_moon.cpp), [`assets/dialog/moon_hunt.md`](../assets/dialog/moon_hunt.md), [`assets/maps/stonehaven_interiors.tmx`](../assets/maps/stonehaven_interiors.tmx) |
| Runic cave and sliding blocks | [`src/logic/area_runic_cave.h`](../src/logic/area_runic_cave.h), [`src/logic/runic_cave.cpp`](../src/logic/runic_cave.cpp), [`src/logic/sliding_blocks.h`](../src/logic/sliding_blocks.h) |
| Environmental defeat | [`src/hazard.h`](../src/hazard.h), [`src/world.cpp`](../src/world.cpp), [`src/screens.cpp`](../src/screens.cpp) |
| Obstacle clock | [`src/logic/obstacle_clock.h`](../src/logic/obstacle_clock.h) |
| Where saving is allowed | [`src/save_areas.h`](../src/save_areas.h), [`src/screens.cpp`](../src/screens.cpp) |
| Abandoned house and inscription shrine | [`src/logic/area_inscription_shrine.h`](../src/logic/area_inscription_shrine.h), [`src/logic/inscription_shrine.h`](../src/logic/inscription_shrine.h), [`src/logic/inscription_shrine.cpp`](../src/logic/inscription_shrine.cpp) |
| Shop, inn and villagers' lines | [`src/logic/village_services.h`](../src/logic/village_services.h), [`src/logic/village_services.cpp`](../src/logic/village_services.cpp), [`src/shop.cpp`](../src/shop.cpp), [`src/shop_ui.cpp`](../src/shop_ui.cpp) |
| Abbey and its brothers | [`src/logic/area_abbey.h`](../src/logic/area_abbey.h), [`src/logic/village_services.cpp`](../src/logic/village_services.cpp), [`assets/dialog/abbey.md`](../assets/dialog/abbey.md), [`assets/maps/abbey_interiors.tmx`](../assets/maps/abbey_interiors.tmx) |
| The Bell of the Dead, the graveyard and the workshop | [`src/quests/bell_of_the_dead.cpp`](../src/quests/bell_of_the_dead.cpp), [`src/quests/bell_of_the_dead.h`](../src/quests/bell_of_the_dead.h), [`src/logic/graveyard.h`](../src/logic/graveyard.h), [`src/logic/cutscene_bell.cpp`](../src/logic/cutscene_bell.cpp), [`src/logic/area_abbey.h`](../src/logic/area_abbey.h), [`assets/dialog/bell_of_the_dead.md`](../assets/dialog/bell_of_the_dead.md) |
| The Black Knight, the gatehouse and bouts | [`src/quests/black_knight.cpp`](../src/quests/black_knight.cpp), [`src/quests/black_knight.h`](../src/quests/black_knight.h), [`src/logic/gatehouse.h`](../src/logic/gatehouse.h), [`src/logic/cutscene_knight.cpp`](../src/logic/cutscene_knight.cpp), [`src/battle.cpp`](../src/battle.cpp), [`assets/dialog/black_knight.md`](../assets/dialog/black_knight.md) |
| The Stolen Hour, the bakery and the clockmaker's shop | [`src/quests/stolen_hour.cpp`](../src/quests/stolen_hour.cpp), [`src/quests/stolen_hour.h`](../src/quests/stolen_hour.h), [`src/logic/stolen_hour.h`](../src/logic/stolen_hour.h), [`src/logic/cutscene_hour.cpp`](../src/logic/cutscene_hour.cpp), [`assets/dialog/stolen_hour.md`](../assets/dialog/stolen_hour.md) |
| The Ghost Ship and the headland | [`src/quests/ghost_ship.cpp`](../src/quests/ghost_ship.cpp), [`src/quests/ghost_ship.h`](../src/quests/ghost_ship.h), [`src/logic/headland.h`](../src/logic/headland.h), [`src/logic/cutscene_ship.cpp`](../src/logic/cutscene_ship.cpp), [`assets/dialog/ghost_ship.md`](../assets/dialog/ghost_ship.md) |
| The Vanishing Act, its boards, and its two dungeons | [`src/quests/vanishing_act.cpp`](../src/quests/vanishing_act.cpp), [`src/quests/vanishing_act.h`](../src/quests/vanishing_act.h), [`src/logic/vanishing_act.h`](../src/logic/vanishing_act.h), [`src/logic/trade_board.cpp`](../src/logic/trade_board.cpp), [`src/logic/area_old_fold.h`](../src/logic/area_old_fold.h), [`src/logic/area_hall_of_cabinets.h`](../src/logic/area_hall_of_cabinets.h), [`src/logic/cutscene_vanishing.cpp`](../src/logic/cutscene_vanishing.cpp), [`assets/dialog/vanishing_act.md`](../assets/dialog/vanishing_act.md), [`assets/maps/old_fold.tmx`](../assets/maps/old_fold.tmx), [`assets/maps/hall_of_cabinets.tmx`](../assets/maps/hall_of_cabinets.tmx) |
| The Unbeatable Sir Bertram, his boards, and his four caves | [`src/quests/unbeatable.cpp`](../src/quests/unbeatable.cpp), [`src/quests/unbeatable.h`](../src/quests/unbeatable.h), [`src/logic/unbeatable.h`](../src/logic/unbeatable.h), [`src/logic/march_board.cpp`](../src/logic/march_board.cpp), [`src/logic/area_tarn_cave.h`](../src/logic/area_tarn_cave.h), [`src/logic/area_tor_cave.h`](../src/logic/area_tor_cave.h), [`src/logic/area_crag_cave.h`](../src/logic/area_crag_cave.h), [`src/logic/area_strand_cave.h`](../src/logic/area_strand_cave.h), [`src/logic/cutscene_unbeatable.cpp`](../src/logic/cutscene_unbeatable.cpp), [`assets/dialog/unbeatable.md`](../assets/dialog/unbeatable.md), [`assets/maps/tarn_cave.tmx`](../assets/maps/tarn_cave.tmx), [`assets/maps/tor_cave.tmx`](../assets/maps/tor_cave.tmx), [`assets/maps/crag_cave.tmx`](../assets/maps/crag_cave.tmx), [`assets/maps/strand_cave.tmx`](../assets/maps/strand_cave.tmx) |
| The Backward Burglar, its locks, and its four stores | [`src/quests/backward_burglar.cpp`](../src/quests/backward_burglar.cpp), [`src/quests/backward_burglar.h`](../src/quests/backward_burglar.h), [`src/logic/backward_burglar.h`](../src/logic/backward_burglar.h), [`src/logic/lock_board.cpp`](../src/logic/lock_board.cpp), [`src/logic/area_mill_cellar.h`](../src/logic/area_mill_cellar.h), [`src/logic/area_lake_store.h`](../src/logic/area_lake_store.h), [`src/logic/area_quarry_store.h`](../src/logic/area_quarry_store.h), [`src/logic/area_granary_vault.h`](../src/logic/area_granary_vault.h), [`src/logic/cutscene_burglar.cpp`](../src/logic/cutscene_burglar.cpp), [`assets/dialog/backward_burglar.md`](../assets/dialog/backward_burglar.md), [`assets/maps/mill_cellar.tmx`](../assets/maps/mill_cellar.tmx), [`assets/maps/lake_store.tmx`](../assets/maps/lake_store.tmx), [`assets/maps/quarry_store.tmx`](../assets/maps/quarry_store.tmx), [`assets/maps/granary_vault.tmx`](../assets/maps/granary_vault.tmx) |
| Stonehaven | [`src/logic/area_village.h`](../src/logic/area_village.h), [`src/logic/area_stonehaven.h`](../src/logic/area_stonehaven.h), [`assets/dialog/signs.md`](../assets/dialog/signs.md), [`assets/dialog/stonehaven.md`](../assets/dialog/stonehaven.md), [`assets/maps/stonehaven_interiors.tmx`](../assets/maps/stonehaven_interiors.tmx), [`assets/maps/stonehaven_fortress.tmx`](../assets/maps/stonehaven_fortress.tmx) |
| South road, watchtower and companions | [`src/logic/south_road.h`](../src/logic/south_road.h), [`src/game.cpp`](../src/game.cpp) |
| Debug starts | [`src/logic/debug_start.h`](../src/logic/debug_start.h), [`src/logic/debug_start.cpp`](../src/logic/debug_start.cpp) |
| Overlay layer | [`src/overlay.h`](../src/overlay.h), [`src/overlay.cpp`](../src/overlay.cpp) |
| Combat, specials, classes, enemies, battlefields | [`src/battle.h`](../src/battle.h), [`src/battle.cpp`](../src/battle.cpp), [`src/battle_enemies.cpp`](../src/battle_enemies.cpp), [`src/battlefields.cpp`](../src/battlefields.cpp), [`src/logic/enemy_spawn.h`](../src/logic/enemy_spawn.h), [`src/logic/enemy_catalog.h`](../src/logic/enemy_catalog.h) |
| Encounter respawns and hooks | [`src/encounter.cpp`](../src/encounter.cpp), [`src/encounter.h`](../src/encounter.h) |
| Perks and rewards | [`src/perks.def`](../src/perks.def), [`src/party_progress.cpp`](../src/party_progress.cpp), [`src/equipment.cpp`](../src/equipment.cpp), [`src/supplies.cpp`](../src/supplies.cpp), [`src/shop.cpp`](../src/shop.cpp) |
| World canon and authoring requirements | [`docs/world_bible.md`](world_bible.md), [`docs/content_authoring.md`](content_authoring.md) |

**Maintenance rule:** after a feature changes, update its ledger entry, any dependent quests, the cross-reference matrix, the flag/identity registry, and the relevant tests **in the same change**. The aim is one usable shared source of truth, not a second unofficial implementation.
