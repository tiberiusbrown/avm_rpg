# Venlor content expansion and balance review

**Scope** — Analysis of the local `projects/avm_rpg` checkout at `7e461e4`, including its authored maps, dialog, quest logic, item and combat systems, and existing RelWithDebInfo build. The audit describes that baseline. Checked steps below are implemented in the working tree. Unchecked steps and the ten side quests are proposals. **Full story spoilers follow.**

## The decision in brief

**Keep the main story open to a player who skips every side quest.** Keep the existing route to Venlor playable from start to finish. Another player might spend an evening following boot prints, rescuing a miner from goblins, or arguing with a ghost. Both should have a good game.

Fill the roads with short errands and quick fights in the manner of a traditional fantasy RPG, funny where the situation allows: someone has a problem, something is behind it, and Alden sorts it out. Tell each story in a few lines and let it end. Add no lore and no new tile art. A quest can hinge on a fight or on a puzzle built from existing mechanisms. Some finds should be complete in a single interaction, with no Journal entry, reward panel, or errand. Let a player notice something on the way out and understand it on the way home.

Keep the current main quest rewards and entry conditions while adding content. Test the shortest route alongside the exploring route. A challenge run can be difficult, but a player who declines a recruit, ignores a rumor, or avoids an item should never encounter a new story lock.

### Reading guide

- [Prioritized implementation order](#prioritized-implementation-order)
- [World audit](#2-where-the-world-needs-attention), [ten simple side quests](#3-ten-simple-side-quests), and [what to build with](#4-build-with-what-already-exists)
- [All 52 equipment placements](#5-where-every-remaining-implemented-item-belongs) and [four companions](#6-companions-who-change-how-the-party-plays)
- [Small finds and rewards](#7-small-finds-and-rewards), [battle results](#8-what-the-combat-experiments-show), and [specialty shops and boosts above maximum](#9-shops-supplies-and-bonuses-above-maximum)
- [Release and playtest plan](#10-deliver-and-balance-the-same-content-together) and [implementation constraints](#11-implementation-constraints-and-verification)
- Outlines for two long quests, both built since: [The Backward Burglar](#12-long-quest-outline-the-backward-burglar) and [The Unbeatable Sir Bertram](#13-long-quest-outline-the-unbeatable-sir-bertram), and [how to build them](#14-building-the-two-long-quests)

## Prioritized implementation order

**A1, A2, A3, A4, B and C are complete, and D's gatehouse and coast quests are built (steps 1–12).** The first playable milestone covers steps 1–4. The letters match the [release plan in §10](#10-deliver-and-balance-the-same-content-together). They describe the order of development. Players can follow whichever leads interest them, walk away midway, or pass them all by.

### Priority 1 — Give the village road and quarry something to discover (A)

1. [x] **Added three unmarked discoveries.** The inn's mending box, the trail to the carved horse, and the quarry's crooked cart each tell a short story (§7). Walk past freely or face the clue and press A.
2. [x] **Added reactions from Fenn, Garrick, and Hale.** Fenn explains the coat and how resting fills the extra HP from armor. Garrick tells the child's story at home or at the stump. Hale remembers the loan of the mill wheel. The [interaction rules](game_logic.md#3-npc-conversations-and-signs) cover revisits and saves.
3. [x] **Built The Chains Below** ([§2.19](game_logic.md#219-quest_chains_below--the-chains-below)). Hale asks for help, the lift scene takes Alden down, the goblin fight follows, and the reunion and ride up close it. The southern mine is the scene's backdrop and a cave board holds the fight. Check that the old road, the hidden bypass, the mine, and the rubbing remain accessible without touching it.
4. [x] **Placed the 13 A items** (§5, [§7.18](game_logic.md#718-finds-lockers-and-the-equipment-that-lies-about)). Hale's Riveted Apron stays the rescue's one headline reward. Five items lie in free finds (barn rack, camp cookpot, hollow log, ruin niche and shed rack), three in chests (lakeshore, northeast plateau and far terrace), and four wait behind a story gate (Garrick's locker, Hale's locker, the winch hook and Maren's counter). Ownership is the claim, so no find or chest has a flag of its own. The sites fill the stretches of the map that had nothing in view, so the density of content stays even. A direct trip meets none of them, and the content test keeps any two finds out of one view. Every find tells in its own words why the gear was there.

### Priority 2 — Make familiar places change on a return visit (B)

5. [x] **Gave Stonehaven's cooperage, apothecary, and scholar's study a resident each** ([§7.16](game_logic.md#716-stonehaven)). Nim, the cooper, signs the inside of every barrel; Orrin, the scholar, is three years into a history of the town's weights and measures; each trades a few lines with Alden and nothing changes. Alys keeps the apothecary's counter and opens a shop of **Potion 12 G and Revive 30 G** ([§4.4](game_logic.md#44-services)); the Fortifying Draught joined it in step 11, and Splint Roll waits for the comparison of shops in §9. Six closed doors (baker, clockmaker, carriers' hall, gatehouse, ferryman, and inn) carry notices of their own, and the other eight keep the plain locked-door line. The signs beside the open doors still give every direction. Orrin's name is a choice: the audit named no occupant for the study. All three reuse existing sprites and portraits, so there is no new art. The three identities move the enemy identities up by three and add no saved byte, and the save version stays 50.
6. [x] **Added The Hungry Mirror and The Moon Hunt** ([§2.20](game_logic.md#220-quest_hungry_mirror--the-hungry-mirror), [§2.21](game_logic.md#221-quest_moon_hunt--the-moon-hunt), [§7.19](game_logic.md#719-the-mirror-room)). Petra asks, and the old house's mirror carries Alden into a room of mirrors, a new area with a debug start of its own and no saving. Its puzzle joins four mechanisms: five turning mirrors, a pane of smoked glass that splits the beam, three floor plates, and four blocks that the plates raise and lower by parity. One arrangement of 256 lights both crystals, and the shortest walk takes 36 actions. A scene in the house lets the girl step out with the bitten sandwich. Petra will not touch it and gives the Moonweave Robe (12 XP, 8 G). Isolde, once the bridge is open, hears a horn: torn pennants lead down the south road to a camp beside it, where two wolves hold a trader against his wagon. He asks for help, and a short scene leads into the fight, an actorless two-wolf encounter on a board with cover (12 XP, 10 G). Afterward the wagon is gone from the road, and the trader's carriers' hall in Stonehaven, a tenth interior, opens in place of its notice. Preserved: the shrine entrance, the quiet camp scene, and the old road. The nine B items are placed: Moonweave Robe (Petra), Pathfinder's Knife and Padded Shawl (Isolde), Survivor's Ribbon (Fenn), Pack Totem and Traveler's Boots (Dunn, who gives the first and sells the second for 48 G), Iron Mail (Ulf sells it for 54 G after Cold Iron), Shared Cup (the spare place at Gilbert's table, once Hugh has been spoken to), and Split Button (the inn's mending box, the find for a traveler who looks at the inn and declines the job). Mirra and Dunn are names chosen here: the audit named neither. The six flags add one saved byte (335), the two characters move the enemy identities up by two, and the save version stays 50.
7. [x] **Made Isolde the first optional companion, and changed what every recruit keeps** ([§5.1](game_logic.md#51-starting-party-and-base-progression), [§2.21](game_logic.md#221-quest_moon_hunt--the-moon-hunt)). A dismissed companion now keeps the experience toward the next level: each record is 16 bits (four for the level, six for the perk ranks, six for XP), seven in all, so the flag set grows by five bytes (340 saved bytes) and every flag after Garrick's record moves. A first hire joins at `max(1, min(5, Alden level − 2))` with its perk choices unspent, and a companion who returns is exactly as they left, whatever Alden has become. Rotating the roster is not a healing exploit worth closing: a return heals only the member who returns, at that companion's home, and the watchtower cot rests everyone for nothing. Isolde offers once the wagon and Garrick are both home, after the knife and the shawl. She can be refused (the offer repeats), waits with a full party (she says where her room is, and the offer stands), and can be sent home and brought back. Her bed stays taken. Fenn remarks on her absence while she travels, and in the carriers' hall she finds the stop that the board does not name, once a visit. The wagon, the hall, the knife, the shawl and the ribbon are the same for a traveler who never asks her. Her third body decides the hardest board tried (two golems and a ghost: 1, 12 and 7 wins in 20 without her, against 18, 20 and 20) and changes nothing on the ordinary ones, so declining costs no fight that the party could win. Loading a save with the longer records took a flag-run path that read a bit per call, past the transition budget, so `FlagSet` runs now work on whole bytes (§1.5, [performance](performance.md#isolde-and-the-companion-records-2026-12-14)). Debug starts `ISOLDE_OFFER` and `ISOLDE_FULL` skip to her room.
8. [x] **Played a story-only run and a run without recruitment.** The native test `story_only_run` stops at eleven points of the main line, from the watchman's report to the door of the keep, once with the party that the story has gathered by then and once with Alden alone. At each it refuses every offer twice (Petra, Hale and Isolde, with Fenn's talk between), walks the south road to the trader's wagon, agrees to help him, and plays the scene and the fight. Nothing starts but the Moon Hunt, the Journal keeps the objective, the party and purse are as they were, and Edda's plan still opens the keep with the Moon Hunt waiting in the Journal. The first run found one defect: the wagon's scene, the one lead that the road itself begins, started the Moon Hunt and took the arrow from whatever the traveler was following. It now tracks the quest only when nothing else is tracked, and the start panel offers it as it does for every quest. `after_the_pie` eats the pie and then plays every lead that was passed by, from nothing started: Hale's lift and the reunion, Petra's room of mirrors solved by walking, the wagon and its thanks, Isolde's gifts and the refused offer, and eight of the finds, and then applies the reset that Malrec's practice makes. All of them work as in mid-story, and what they settled stays settled. No main-line quest reads a new flag, and the main line mentions a companion only for flavor (a line about Voss, where Garrick tells the camp story, and who walks onto the bridge in the crossing scene), so nothing the story needs depends on the release or on a recruit. The road to Stonehaven passes the wagon. A traveler who follows it sees the wolves and hears Dunn call, and no fight starts unless the traveler talks to him and says yes.

### Priority 3 — Give the lowlands distinct places to wander (C)

9. [x] **Added the riverbank and orchard quests** ([§2.22](game_logic.md#222-quest_serpent_ford--the-serpent-of-the-ford), [§2.23](game_logic.md#223-quest_briar_queen--the-briar-queen), [§7.20](game_logic.md#720-the-ford-and-the-orchard)). Hamlin asks the traveler to see to the man on the rock (a snake and a slime in the reeds, on the riverbank board), and Lowen or Tessa sends the traveler to the orchard (a giant spider and two mushrooms, on the grove board). Each is an ask in town, a scene at the site that walks the creatures in, and one actorless fight. Both pay what the suggestions list (10 XP and 8 G, 14 XP and 10 G). Piers, the ferryman, is a fixed character who stays on the rock until Hamlin has paid and is at his bench from then on; the change happens while the traveler is in the village, because a visible walk from the rock would cross water, and the device suite measured one frame of it over budget (326,649 cycles). Tessa keeps the orchard's gate. Tessa is the second optional companion (Leap and Rend, a 16-bit record like Isolde's). She offers once the orchard is clear and the traveler has her thanks, can be refused (the offer stands), waits with a full party, and returns to her gate when dismissed. The balance test recruits her only after `FLAG_BRIAR_CLEAR`, as the game does. Eleven of the 17 C items are placed: Reed Armor, the River Cloak and the Ferry Bead at the ford; Thorn Pike, Thorn Ring, Woodcut Axe, Hopper Vest, Tessa's Rosette and Thornmail in the orchard; and Wolf Fang (Lowen's gift) and Ram Horn (the horn by the upper meadow gate, which Lowen points to). The other six wait for step 10. The ford quest has since been reframed as The One That Got Away (§2.22): Hamlin's lucky rod is dragged off, the float and Piers give the trail, and pulling it from the stones brings up the same fight. Three decisions need a look. The orchard has a tool rack beside the gate in place of the shed and loft that the plan named, so Hopper Vest lies on the rack and the map has no ladder. Both scenes start from a talk (the pending flag), not from walking into a region, so that no exploration hook is new. Piers reuses Corwin's sprite and face; Tessa has a new sprite row and face. The orchard is the harder fight: a lone level-3 Alden with no equipment wins 25%, a level-4 Alden in the Hunter's Blade and Jerkin 61%, and a level-3 Alden with a level-1 Garrick 100%. One `always_inline` on `ambient_drip` keeps the QA and probe images within the 256-byte stack bound. Two fixed characters, two quests, six flags and Tessa's record widen the saved record to 342 bytes, and the version stays 50.
10. [x] **Added The Bell of the Dead at the abbey** ([§2.24](game_logic.md#224-quest_bell_dead--the-bell-of-the-dead), [§7.15](game_logic.md#715-the-abbey), [§7.18](game_logic.md#718-finds-lockers-and-the-equipment-that-lies-about)). Cuthbert, the infirmarian, asks the traveler to look at the oldest grave in the graveyard; pressing A on the grave is the other way in, and both lead to the same scene: the ground heaves, a knight's ghost rises with a bell above his head that swings, Brother Ambrose reads the burial book (the invitation went to the wrong abbey), and the knight's honor guard, two skeletons and a zombie, marches in late. The fight is actorless, and its victory plays a farewell from the black of the battle: the bell rings once as the ghost salutes, and the ghost and the bell drift away. The knight leaves the Grave Token on his stone. Cuthbert pays 18 XP and 12 G, Brother Wilfrid, from the abbey that was sent the invitation, takes over the infirmary, and Cuthbert offers to travel (Glide and Drain, a 16-bit record like Isolde's and Tessa's; the offer can be refused and stands, waits with a full party, and he returns to the infirmary when dismissed). The workshop has a keeper, Brother Jerome, who sells Ether at 18 G (Clearbell Tea joined it in step 11, and Peppermint Cordial waits for the comparison of shops in §9). The guest house has a gag: lift the muddy pillow and a clean pair of boots lies under it, and Fabian remarks on them once. All 17 C items are now placed: the Grave Token on the grave, the Hare Boots in the oak behind the hives, the Field Robe on the workshop bench, the Mercy Blade from Wilfrid, the Vital Pendant from Alys for 60 G once Cuthbert has been thanked, and the Siphon Tooth from an optional ghost and slime on the old garden path. Both entrances were played with the sound off (set on the Audio screen) on the device: the scene, the fight and the farewell run the same, and the audio hardware never starts. That run found that the dialog's typing blips ignored the Audio screen's Off setting, and `reveal_letter` now skips them as every effect is skipped. Six decisions need a look. The ghost never speaks: Ambrose carries the story, and the drawn bell and the salute make the scene readable with no sound. The hare boots lie at the oak, because the map has no hedge tile. The Siphon Tooth needed a fight of its own, so the garden path holds a ghost and a slime once the stone guardian has fallen. Wilfrid appears when the traveler has thanked Cuthbert, and gives the Mercy Blade whether or not Cuthbert travels. A traveler who knocks unasked is started on the quest once the farewell is over, so that its notice (which offers tracking) never comes between the scene and the fight; the wagon of The Moon Hunt and Tessa's gate follow the same rule. Cuthbert has a new sprite row and face (neutral, with eye bags); Jerome and Wilfrid reuse the faces of Hollis and Perrin. The honor guard is the hardest fight of the three lowland quests: a lone Alden loses (0% at level 3, 4% at level 4 in the Hunter's Blade and Jerkin), a level-4 Alden in that gear with a level-1 Garrick wins 59% (99% for the same party in the lowland fight of a skeleton, a zombie and a bat), and a level-5 Alden in it with a level-2 Garrick 76%. The garden's ghost and slime are lighter (a level-4 Alden in the Hunter's Blade and Jerkin wins 72%, and a level-3 one with a level-1 Garrick 100%). The scene's worst frame is 291,880 cycles. Three fixed characters, one quest, four flags and Cuthbert's record widen the saved record to 345 bytes, and the version stays 50.
11. [x] **Tried the specialist shops and the two boost drinks** ([§4.2](game_logic.md#42-consumable-supplies), [§4.4](game_logic.md#44-services), [§7.18](game_logic.md#718-finds-lockers-and-the-equipment-that-lies-about), §9). The **Fortifying Draught** adds 3 current HP up to 3 above the maximum, and **Clearbell Tea** adds 1 AP up to 1 above it. Each is drunk from the Supplies screen outside combat on one living member, is refused at the ceiling, and is carried two at a time. Alys sells the draught for 14 G once Hale has thanked the traveler, and Jerome sells the tea for 12 G once Cuthbert or Petra has. The surplus is ordinary current HP or AP: only damage and spending take it away, and every recovery (Potion, Elixir, Revive, Ether, resting, the victory heals and the duel) stops at the maximum and never lowers a hero who is above it. Taking a piece of equipment off keeps the margin (21/18 without a +4 piece is 17/14), and putting one on never heals; the "full health" tests in battle read `>=`; a save and `party_add` accept 3 HP and 1 AP above the maximum and reject more. **Samples** lie along the routes, in chests of their own with their own flags, so that a full pack cannot keep back a reward: a draught in the crew's chest south of the quarry's work shed (`QuarryShedChest`), and a tea in the old chest in the abandoned house (`AbandonedHouseChest`). Neither is behind a quest, and a full stack of two leaves the chest shut with its drink in it. The Supplies list shows the four ordinary supplies and a drink only while one is carried, so a player with none sees the list that they always did; six rows scroll four at a time, and the drinks' target page drops the "Choose target" hint that their long names would overlap. Two flags (397 of 400 bits, still 50 bytes) and two supply bytes widen the saved record to 347 bytes, static RAM is 839, 847 and 891 bytes in the shipping, QA and probe images (each 2 more), the complete stack bound stays 256 bytes, and the version stays 50. The suite takes 27.4 to 28.2 s. **The same battles without the drinks** (40 careful-player games, Charge and Reach, Cleaver Axe, Guardian Crest and Balanced Hourglass): a level-5 Alden with a level-1 Garrick wins the stone giant and bat 36, Malrec 40, the dragon 40 and the honor guard's skeleton, skeleton and zombie 38, and a level-7 Alden with a level-3 Garrick wins all four 40, so a party that has a companion needs neither drink. A level-5 Alden alone wins them 4, 15, 40 and 8: that is where the drinks matter (§9 has every number). **Equal-cost alternatives.** An ordinary supply cannot be used in a battle, so nothing that costs gold changes a fight that begins at full health except a drink: one draught takes the lone Alden's Malrec from 15 to 40 wins and the dragon for an Alden of level 5 with no equipment from 0 to 40, one tea his stone giant and bat from 4 to 17. After a fight the order reverses. Two Potions (24 G) beat two draughts (28 G) 11 to 2 over the skeleton fight and the giant's, and a draught adds 15 wins when it is drunk on top of two Potions (26 against 11). Four things need a look. A single draught flips a fight that the careful player wins or loses by a few HP (the lone Alden's Malrec, the unequipped level-5 Alden's dragon), because those fights are decided to the point; if that is too decisive, 2 HP is the first lever, ahead of the price. The tea is as strong as the draught in the giant's fight at 12 G (4 to 17 for the lone Alden, 20 to 34 with Garrick), so it could cost more. Only The Chains Below opened the draught in this step; step 12 added The Black Knight as the second way. The draught's sample lies in a chest south of the work shed, not in a locker in it, because the shed has no interior and the content test keeps every find out of the crew's tool rack's view.

### Priority 4 — Deepen Stonehaven, the coast, and the journey home (D)

12. [x] **Built the gatehouse and coast quests** ([§2.25](game_logic.md#225-quest_black_knight--the-black-knight), [§2.26](game_logic.md#226-quest_stolen_hour--the-stolen-hour), [§2.27](game_logic.md#227-quest_ghost_ship--the-ghost-ship), [§6.6](game_logic.md#66-bouts), [§7.16](game_logic.md#716-stonehaven), [§7.18](game_logic.md#718-finds-lockers-and-the-equipment-that-lies-about)). The giant's fall opens the gatehouse, the bakery and the clockmaker's (fourteen interiors are open and ten shut), and Pell's letter and the headland open with it. **The Black Knight.** Maud shows the split shield, and the traveler answers the armor's challenge in the armory: a scene in which the armor steps out and bows, and then a **bout**, a new kind of encounter in which the whole party fights a stone golem on a house board and nothing is paid. Nobody's HP changes, AP is as it was, and a loss costs nothing and is tried again (18 XP and 12 G, and the Guardian Crest at Maud's thanks). **The Stolen Hour.** Hesper stands caught in the middle of a word, an imp runs out past the traveler, and the clockmaker's door opens with the quest. At the wall of clocks the traveler picks the clock that runs backward (no fight) or shakes the wall (the imp's cousin and two goblins fall out); both give the same restoring scene and the same items (10 XP and 8 G, the Dawn Pendant at Corin's thanks). **The Ghost Ship.** Pell's letter sends the traveler east of the road to a headland: a path past a lookout chest and a hut to a shore where the fog brings the ghost captain and two skeletons of his crew, and a farewell scene follows the fight (20 XP and 15 G). **Maud** is the fourth optional companion (Step and Strike, a 16-bit record like the others). She offers once the knight is beaten and she has been thanked, can be refused (the offer stands), waits with a full party, and returns to her post when dismissed. The pay, the crest, the finds and the draught do not depend on her. Dara moves from the bank to the gate once Maud has been thanked, and Alys stocks the Fortifying Draught after either The Chains Below or The Black Knight. **The 13 D items** are placed: the Duelist's Rapier (the armor's stand), the Vanguard Lance and the Turnshoe (the armory's rack and crate), the Sparring Mace (the yard's rack, once Maud is thanked), the Guardian Crest (Maud), the Balanced Hourglass (Corin's bench), the Dawn Pendant (Corin), the Cleaver Axe (Hesper, 36 G), the Lunar Dial (the captain's compass) and the Hearth Ember (the hut's stove) after their fights, the Crag Bow and the Hermit's Coin (two chests on the headland, for any traveler), and the Rage Axe (a foreman's crate in the Hollow Mountain's north-west corner). **All 64 pieces in one playthrough.** The native test `all_pieces` starts from the giant's fall, takes everything from nothing in one run (ten dungeon chests, 33 finds, 14 gifts, the garden fight's Siphon Tooth and six purchases) with every quest started or done in the way that opens its items, and checks that every piece is owned at the end and that the save reloads. It runs twice, once joining all four companions and once refusing every offer, and the two ways through the clock wall and the knight's loss and retry are played in their own tests. The six priced pieces cost 264 G (Bandages 18, Iron Mail 54, Boots 48, Thornmail 48, Vital Pendant 60, Cleaver Axe 36) and the playthrough earns 506 G beyond its 80 G start from the eleven reports and the chests, so it ends with 242 G spare whichever way the offers go. A few decisions need a look. The imp, the armor and the ghost captain never speak: Maud, Hesper and Pell tell what they do, and the scenes show it. The Rage Axe lies in a crate in the Hollow Mountain, not a niche, and because the mountain cannot be saved in, the test of it sits with the mountain's. The gatehouse's practice rack stood behind a candelabra and could not be reached, so its tile moved one over. Hesper now stands (she is caught mid-word) at the street until the giant falls and at her oven after it. Maud's first drawing did not read as the female that `actors16_descriptions.md` calls her; her sprite now uses the long-hair and dress template with a helmet dome, and her face is Nessa's with the dome, in row 18 of the portrait sheet. The three new objectives were 41 to 52 characters, and the Quest Start notice that draws them took one frame to 343,277 cycles; they are 24 to 28 now, and the content guide says to keep a label to about 30. Garrick's Cleaver Axe, Guardian Crest and Balanced Hourglass in the debug veteran party now come from quests that exist, and the tests that want him bare take them away (`forget_garrick_things`). The ship's fight is the hardest of the three coast fights: a lone level-5 Alden in the Hunter's Blade, Leather Jerkin and Moon Shard wins 6 games in 20, a lone level-8 one 9, Alden and Garrick at level 5 in the veteran gear 20, and a level-8 Alden with a level-6 Maud 20 (the knight's bout is 20 in 20 for the lone level-5 Alden). The scene after the knight's bout is now the longest frame of the device suite at 315,435 cycles (98.6% of the budget). Twenty-five flags (422 of 424 bits, 53 bytes) and Maud's identity (66, which moves the enemy identities up by one) widen the saved record to 350 bytes, static RAM is 847 and 855 bytes in the shipping and QA images (each 8 more), the complete stack bound stays 254 bytes, and the version stays 50. The suite takes 27.0 to 27.7 s.
13. [x] **Let the journey home reflect the player’s choices** ([§2.28](game_logic.md#228-quest_familiar--the-wizards-familiar), [§2.18](game_logic.md#218-quest_madness--malrecs-madness), [§4.4](game_logic.md#44-services)). **The Wizard's Familiar** begins after the pie, when Alden visits Malrec at the abbey or through the keep's bars: "Whatever you do, don't say his name," and a rat in a tiny crown sneezes and bolts from beside him (a scene that plays in either place; the undercroft cannot be saved in, so nothing is saved there). Squeaks in Eliza's hall lead to the bedroom, where a second scene shows the rat summoning two Giant Rats out of smoke and hiding behind them, and then the fight (three `ENEMY_GIANT_RAT`s on the house boards, an actorless spawn 64 with no new art). A third scene shows the beaten rat curling up in the plant pot. Alden then chooses a home by whom he asks: Eliza (who names it Crumb) or Malrec, each with its own greeting for the abbey and for the keep (6 XP and 0 G, once, whichever home). The crown, the rat and its two helpers never speak; Malrec and Eliza carry every line. **The pie now closes the journey home.** Eliza's news names how Malrec was kept and whether the bridge is built or still open for work. Then each companion in the party has a word, in party order (a variant by custody for Matthias and Cuthbert and by the bridge for Tamsin). Tilda, Rook, Willa (by custody), Hamlin (by the bridge) and Petra (by the mirror) have new lines after the pie, Bram has one, and Tamsin at an unfinished bridge first says she heard of the dragon. **The inn charges nothing** after the pie, so a traveler with an empty purse can sleep; the shop's stock and prices are as they were, and a test checks that the Fortifying Draught is still sold after the pie. **A traveler who skipped every side story** hears the same news, the same party words and the same village lines; nothing in them depends on a side quest, and `homecoming` tests the lone party, both custody places and both bridge states. The dragon's defeat, the broken circle and the ending are as they were, and the quest is optional. Four flags (428 bits, 54 bytes) and spawn 64 (`ENEMY_DEFEAT_CAPACITY` 65, no extra byte, because the defeat bit is `FLAG_FAMILIAR_CLEAR`) widen the saved record to 351 bytes; the version stays 50. Static RAM is 848 and 856 bytes in the shipping and QA images (each 1 more), and the complete stack bound is 256 bytes (it was 254). The longest device frame is still the knight's scene at 316,721 cycles (99.0% of the budget), and the three new scenes are not among the device suite's frames, which I have not measured; check them on a device before shipping. The device suite takes 22.2 s, and the native suites and ctest pass. Four new debug starts reach each stage (`FAMILIAR_ABBEY`, `KEEP`, `NEST` and `HOME`).
14. [ ] **Review the whole world before expanding the rules again.** Walk the [playtest routes](#playtest-routes-and-proposed-acceptance-targets) without markers. Check for repeated errands, missed clues, interruptions, and places worth revisiting. Compare combat results with the existing game before adjusting enemies, rewards, or abilities.

## 1. Where to start

**Make the quarry the first substantial adventure.** A player can already find an abandoned hoist, carts, a loading terrace, and a prepared work yard. Let Hale's worry and the crooked cart's rut lead to the hoist, then show the descent in a short scene and fight the goblins who hold his sister. The reunion is the payoff, and the rescued miner is rude about it.

The walk to the watchtower is a good place to test how much a player can learn just by looking. A distinctive footprint can lead to the camp, an old watch marker can point to shelter, and a discarded pack can hold a useful item. Leave room to walk straight through.

| What exists | What the player experiences | Recommended response |
|---|---|---|
| 22 map areas, including one 128×128 outdoor map | The starting village has rich optional interiors. Later settlements have many buildings with little to do inside. | Add one small puzzle room, for The Hungry Mirror, built from existing mechanisms. Open shared interiors in stages, and set scenes and fights on the existing map. |
| 16 Journal quests | The world bible groups 12 as the main story. Clear the Mine, The Lost Explorer, Cold Iron, and A Shorter Road are the four side quests. Voss's duel is an additional unjournaled activity. | Add ten simple side quests in regional releases, with small finds between them. Retain activities without markers. |
| 64 defined pieces of equipment | Ten chest items and two quest gifts have normal sources. Only two relics are obtainable for up to four wearers. | Place the missing 52, with 17 relics among them. Test each release before adding more effects. |
| Six recruitable companions, three companion slots | All five movement classes have a representative. Strike, Flank, Rend, and Drain have none among companions. Alden can select any of them. | Give those four attacks to four distinct recruits. Address late recruitment and dismissal first. |
| 55 essential identity values before the enemy range | Six are objects. The remaining 49 include Alden and Malrec. There are already 17 named brothers at the abbey. | Give existing people more to say and do. Add newcomers chiefly where a trade, relationship, or recruit needs one. |
| 131 spawn records, 26 enemy presets | Some records share a battle. Eighty-nine wilderness encounters can return, 66 of them in the wild (§6.3). | Reuse familiar opponents in new formations. Reserve new enemy behavior for an optional challenge after testing. |

**Keep the ending intact.** The defense already rewards helping the miners, finding Jory, supplying Ulf, winning Voss's duel, and building Tamsin's bridge. Extra choices should mostly change the road home, trades, and people. Leave the dragon as the final boss, the one-gold treasury as a joke, and Eliza's pie as the last mandatory beat. Leave room to finish everything afterward.

## 2. Where the world needs attention

I ran `python3 -B tools/review_content_density.py --bounds 0 0 127 127` in the RPG project. It flagged **439 of 10,469 reachable tile centers (4.2%)**. Its static flood fill counts scenery and logic points as landmarks. It cannot tell whether a door opens, a person has anything new to say, or a site is currently available. The numbers are a guide for walking the map.

| Area | Finding | Spend the next unit of effort here |
|---|---|---|
| Village and clearings | Six nearby optional puzzle destinations already include the lights-out cave, runic tomb, mirror vault, shrine, crystal cave, and barn cellar. | Add The Hungry Mirror: the mirror in the abandoned house leads to a small room of turnable mirrors, with a report for Petra. Add clues and return conversations where they are cheap, and one useful roadside find. |
| South road | The watchtower has a free full-rest cot. The old camp now has a visible trail to a carved horse. A group of 25 sparse views begins near (31, 50). | Put The Moon Hunt's wagon and wolves on the road, and a toll goblin with a sign. Lead back to the cot and give a clear warning about the two enemies. Keep Garrick's route clear. |
| East meadow | The largest cluster, 154 views near (76, 50), lies south of the bridge works, well away from the east rubbing. | Build the orchard for The Briar Queen from existing trees, and leave most of the meadow open. |
| Quarry | The existing `QuarryWorkYardRegion` is an 8×4 usable space, originally reserved for a puzzle. | Use the work yard for Hale's request and the lift scene. Preserve the hidden landslide bypass, the old road, and access to the southern mine and quarry rubbing. |
| Abbey and lowlands | All seven buildings open. The workshop and guest house are empty. The fountain, hives, garden, and graves are scenery. There are 52 sparse views near (56, 104) and 33 near (64, 89). | Use the graves for The Bell of the Dead, and put a shopkeeper and a gag in the workshop and guest house. |
| Stonehaven | Ten of 24 doors open, and the carriers' hall opens as an eleventh after the Moon Hunt (step 6). Eight of the eleven buildings have inhabitants (the apothecary, cooperage, and study were added by step 5, and the hall by step 6). Five closed doors carry notices. Five street contacts give variations on the same Archive direction. | Occupy the fisher's house. Open the gatehouse, clockmaker's, and bakery in stages, replacing their notices. Let remaining doors have specific notices or sounds. |
| Venlor approach and return | The story moves quickly from the defense through the keep. The player can keep exploring after going home. | Put The Ghost Ship on the headland before the finale and a runaway familiar after it. Avoid a compulsory detour during the alarm. |

Coordinates identify review locations only. Walk both directions at game zoom before placing anything. Use named Tiled points for the eventual implementation.

## 3. Ten simple side quests

All ten are proposals. Each is a short, traditional errand: someone has a problem, something is behind it, Alden walks there, a scene shows the trouble, a fight or a puzzle settles it, and the person says thanks. A clear task and a memorable character carry the quest, with humor where it fits, so write the dialog first.

### How to write them

- **One line of task.** A player can repeat it in a few words: break the mirror, save the wagon, rescue the ferryman. If the ask needs a paragraph, cut it.
- **Distinct people, small stakes.** Give the person with the problem a complaint worth quoting. Humor is welcome where the situation invites it, such as a blustering monster or a bad excuse, but not every dialog box needs a joke. Keep every box short.
- **A familiar shape.** Ask in town, walk to the site, play a short scene, settle it with a fight or a puzzle, play a short thank-you, and collect the reward. A quest needs one of the two, not both. Vary one beat per quest rather than the whole structure.
- **No lore.** A quest explains itself in two lines and adds nothing to the [world bible](world_bible.md). No curses with histories, secret orders, or open mysteries. A monster is a monster.
- **No new mechanisms or tile art.** Use existing enemy presets and boards, shared interiors, doors, chests, props already in the tilesets, existing puzzle mechanisms, and the shared cutscene player (§4). Draw a new sprite only for a character who joins the party.
- **At most one choice.** A yes or no to accept. Where a quest has a flavor choice, both answers pay the same.

### Village and south road

**1. The Hungry Mirror · Free a sandwich from the glass.** Petra points to the abandoned house. “I waved at the girl in the glass. She waved back. Then my sandwich was gone.” Inside, Alden presses A on the mirror, and the glass ripples like water. A short scene carries him through to a small room of mirrors, where a pale girl waves from the far wall.

Turn the room's mirrors until the beam reaches the crystal beside her. Reuse the laser vault's turnable mirrors, beam, and receptor ([§7.4](game_logic.md#74-laser-vault)) on a floor of one chunk. Every mirror turns back, so no arrangement traps anyone, and an unsolved room starts afresh on each visit. When the light arrives, the girl hands back a sandwich with a bite out of it, apologizes, and fades. There is no fight. Petra refuses the sandwich and gives Alden the Moonweave Robe instead. Leave the dresser and the shrine accessible throughout.

**2. The Moon Hunt · Save a stranded caravan.** Isolde hears a hunting horn at the inn. “That's a merchant. He's shouting prices at something with teeth.” Follow torn pennants down the south road to a wagon with a trader standing on its roof. “Six for the lot, and not a copper less!” Two Wolves circle, unimpressed.

Fight two Wolves among the broken wheels, on an existing board with cover so the player can meet one charge at a time. The trader tips Alden, and a carrier goes back to the inn. Isolde offers to travel once the watchman is home. Keep the child's tracks a separate small find.

**3. The Serpent of the Ford · Rescue a ferryman.** *(Reframed as The One That Got Away; see §2.22.)* A boat spins in the reeds. Hamlin points to a man on a rock. “He's been waving for an hour. I thought he was being friendly.” At the ford, a coil slips off the rock and vanishes beneath the boat.

Fight a Snake and a Slime on a narrow bank. The Snake can knock a hero out of position while the Slime closes in. The ferryman rows back and insists he was never in danger, only “between customers.” Hamlin gives Alden the Ferry Bead.

### Quarry and lowlands

**4. The Chains Below · Rescue the miner under the lift.** Three knocks sound from the quarry lift shaft. Hale answers with two. “That's my sister down there. She taught me that signal. It means ‘come get me,’ but she says it like an order.” Alden steps into the cage and presses A.

A short scene lowers the cage, and a chain rattles in the dark. Goblins walk in from both sides and a brute comes down beside the chain, and none of them is Marit. The scene shows this and does not narrate it. Monsters never speak, so the goblins and the brute stay silent. Fight a Brute and two Goblins on an existing board. In the closing scene the miner has already picked her lock. “The goblins were in the way. I'm stubborn, not stupid.” Ride the lift back together. Hale runs to meet her, and his next word hands over the Riveted Apron. Marit speaks with her own name and portrait. Both scenes use the southern mine as their backdrop, so the quest needs no new map. Keep Clear the Mine independent. The wheel, rut, and hoist can lead someone here without a quest marker.

**5. The Briar Queen · Clear the orchard.** Tessa waits at the orchard with a pruning hook. “Something is eating my apples. And my ladder. And, briefly, my brother-in-law. He's fine. He's insulted.” Lowen adds that it has “a lot of legs and no manners.” Walk into the orchard, and a Giant Spider drops from the branches.

Fight a Giant Spider and two Mushrooms. The mushrooms threaten clusters while the spider leaps behind cover. Tessa swears the mushrooms were not there yesterday. After victory she gives Alden her rosette and offers a place beside him in battle.

**6. The Bell of the Dead · Quiet a noisy ghost.** Cuthbert looks tired. “Somebody rings the old bell every midnight. We have no bell ringer. I checked, twice, in my nightshirt.” Press A on the oldest grave in the abbey yard. The ground heaves, and a ghostly knight rises with a rusty clank. “I rang it because nobody came to my funeral. The invitation went to the wrong abbey.”

Fight two Skeletons and a Zombie, the knight's honor guard, who arrive late. The ghost salutes, apologizes for the bell, and fades, leaving a token on his grave. Cuthbert is free to travel.

### Stonehaven and the coast

**7. The Black Knight · Answer a duel.** Maud shows Alden a shield split neatly in two. “The challenger left that for the next volunteer. With a polite note. Spelled everything correctly. That's what scared me.” In the gatehouse armory, an empty suit of armor bows, draws its blade, and names Alden as its opponent.

Accept the duel in the armory. Use an existing heavy enemy preset, checked in the balance simulator, with no new art. Allow a full party. Restore entry resources after the bout and let the player retry. Victory lifts the visor to reveal a wisp of blue fire. “I'd like to file that under ‘not my problem,’” says Maud. She offers to join when her relief arrives. Voss keeps his own duel.

**8. The Stolen Hour · Catch a time thief.** A loaf hangs in the air above Hesper's oven. A flame stands still. Hesper, caught halfway through a shout, can manage only “THI—”. Only a little imp is moving, and it has Corin's golden hourglass under one arm. “Finders keepers,” it says, and runs for the clockmaker's shop.

Follow it inside. The imp poses a riddle about Corin's three clocks, and a line on each clock supplies the clue: one runs fast, one runs slow, and one runs backward. Picking the one that runs backward turns the imp's own spell on it. A wrong pick earns a taunt and another try, never a penalty. The riddle is a multiple-choice dialog and needs no tiles. A player who prefers to fight can challenge the imp and its cousin instead, two Goblins using the Goblin sprite, leap, and ranged attack. Both paths pay the same, and both restore the hour. Cut back to Hesper finishing “—EF!” as the loaf drops into her hands. Corin gives Alden the Dawn Pendant.

**9. The Ghost Ship · Settle a ghostly crew.** Pell holds a dripping letter. “I delivered this to the captain the day his ship went down. He's written back. His handwriting has improved.” At the headland, fog rolls in and a ghostly captain demands a toll. “Not that kind of toll. The moaning kind. We're behind.”

Fight a Ghost and two Skeletons. Afterward the crew trudges into the sea mist, and the captain tips his hat. Show it with mist and magic effects, with no ship art. Pell gets his reply. The ship gives no access to Venlor.

**10. The Wizard's Familiar · Catch Malrec's runaway pet.** After the pie, visit Malrec in either place of custody. “Whatever you do, don't say his name.” A rat in a tiny crown sneezes and bolts. Follow the squeaks to a familiar spot in Eliza's house.

The familiar summons two Giant Rats and hides behind them. Use the Giant Rat preset for all three, and leave the crown to the dialog. Afterward, Alden takes the rat to Malrec or leaves it with Eliza. Each home has its own greeting and needs no new props. Keep the dragon's defeat, the broken circle, and the ending intact.

### Rules for every quest

- Start with the existing [enemy presets](game_logic.md#62-enemy-type-presets) and boards. Try one encounter per fighting quest before adding waves. Test the quarry fight first with the gear available at the lift.
- Budget the battle and turn-in together using §7. Check what the battle already pays before assigning the rest. A quest without a fight pays the table's totals at the turn-in, so check that it is not faster XP than a fighting quest. Pay the knight's prize only once. Neither a retry nor Malrec's practice should replay a rescue or duplicate its reward.
- Keep a safe exit before every challenge, and offer a chance to walk away before combat. Begin each scene from an intentional interaction, and track a new quest only if the player chooses it. If someone finds the danger first, acknowledge their victory when they reach town. Preserve main quest dialog, services, and the ability to leave optional stories unfinished.
- A puzzle never traps the player: every move can be undone, the exit stays open, and an unsolved room starts afresh on each visit.
- Stage each scene within one screen. Keep the cutscenes readable with sound off. Show what happens by walking actors, drawing props and playing effects, and keep narration to a minimum: when something arrives, let it walk in. Skipping should lead to the same encounter or outcome.

### A few residents with a joke and no errand

- **Nim, the cooper**, puts his initials on the *inside* of every barrel. He is mildly offended that the only ones who see the work are fish.
- **Alys, the apothecary**, lends her best measuring spoon to Hesper and disagrees with Cuthbert about everything except sleep. Let the player ask for directions or buy supplies in the same visit.
- **Tilda** names clouds after people she knows. After the defense she stops calling one of them a bat in front of Rook. If the player visits Rook, he has a much better name for it.

## 4. Build with what already exists

Every quest in §3 is built from parts the game already has. Check this table before drawing a tile or writing a mechanism.

| Need | Use | Leave out |
|---|---|---|
| A fight | An authored encounter on an existing battlefield ([§6.3](game_logic.md#63-authored-map-encounters-catalog-order-is-save-sensitive)) with existing enemy presets. A scene can end by starting it, as the King Slime scene does. | New boards, waves, reversed rooms, new enemy art, and new enemy behavior. |
| A puzzle | An existing mechanism: pushable boulders ([§7.1](game_logic.md#71-boulder-gate)), toggling pressure plates ([§7.3](game_logic.md#73-lights-out-cave)), turnable mirrors and beams ([§7.4](game_logic.md#74-laser-vault)), sliding blocks and seals ([§7.14](game_logic.md#714-sunken-hall)), or levers and gates ([§7.8](game_logic.md#78-mechanism-support)). A riddle in a multiple-choice dialog needs no tiles at all. Follow the [puzzle rules](content_authoring.md#story-triggers-and-puzzles): one 8×4 chunk per piece, visit state in transient bits, one world flag for solved, no saving inside a puzzle dungeon, and a debug start. | New mechanisms, new tiles, and timed hazards. |
| A scene | The shared cutscene player ([§2.4](game_logic.md#24-cutscenes)): set a scene on any area, place and walk up to 10 actors, play up to 6 magic effects, speak, and fade. A handler or conversation sets the pending flag, and skipping still records the outcome. | Frozen-time visuals, ships, mirrors, and other new drawn pieces. A gag told in dialog costs nothing. |
| A place | The overworld map and the shared interiors, opened in stages. A scene can borrow another area as its backdrop, as the lift scene borrows the southern mine. | New tilesets and tiles. A puzzle room only where a quest in §3 needs one. |
| A prop | Carts, graves, doors, trees, signs, and chests already in the tilesets. If a prop is missing, use a sign or a person. | New animation and tile variants. |
| A person | Existing sprites and portrait rows for bystanders. A new sprite and face only for a recruit, and a new identity only where a trade or a one-line gag needs one. | Residents who exist to carry lore. |
| A reward | A one-time gift, purchase, or chest (§5). | Collections, counters, and completion notices. |

The existing puzzle areas stay as they are ([§7 of game logic](game_logic.md#7-environmental-mechanics-puzzles-and-world-objects)). This plan adds one small room, for The Hungry Mirror.

## 5. Where every remaining implemented item belongs

The [catalog](game_logic.md#41-equipment-item-catalog) and [idea list](ideas_for_items_perks_abilities.md) serve different purposes. The broad midgame statement about no sources is stale. [Ulf actually gives Iron Fang](../src/quests/cold_iron.cpp) for Cold Iron. Excluding debug grants, the 12 sourced IDs are 0, 1, 5, 10–13, 17, 18, 24, 31, and 34. Keep their current homes. The remaining pieces comprise **23 early and 29 midgame items**, or 17 weapons, 18 armor pieces, and 17 relics.

Use the table as a placement backlog. The number is the existing item ID. Each entry is a separate find, purchase, or one-time gift. Offers survive refusal, a full party, and the ending. Commission prices are starting points. The release letters are defined in §10. The stage of an item in the original catalog need not dictate the first moment it can be found.

| ID | Item | Proposed source and purpose | Release |
|---:|---|---|:---:|
| 2 | Needle Spear | Barn tool rack behind a loose sack. An early option for striking fresh enemies. | A |
| 3 | Cracked Saber | The old camp's cookpot, wrapped in oilcloth. Show the maximum HP loss before equipping. | A |
| 4 | Brass Knuckle | Watchtower locker after Garrick's report. Try it against a crowd. | A |
| 6 | Wolf Fang | Lowen's grateful gift after the orchard is cleared. | C |
| 7 | Thorn Pike | Left in the orchard roots beside the spider's web. | C |
| 8 | Pathfinder's Knife | Isolde’s gift after the caravan rescue. Moving out of cover becomes an attack opportunity. | B |
| 9 | Woodcut Axe | Chopping block at the far edge of the orchard, reached by circling the fence. | C |
| 14 | Oak Shield | Hollow log in the western meadow, with a visible shield strap. | A |
| 15 | Reed Armor | Fisher's bench at the ford, after Hamlin has his rod back. | C |
| 16 | River Cloak | A riverside chest downstream of the ford. | C |
| 19 | Soft Bandages | Maren's one-off 18 G dressing kit after the rat report. | A |
| 20 | Padded Shawl | Isolde's spare blanket after the watchman comes home. | B |
| 21 | Lead Boots | Chest on the northeastern plateau, beside a short route and a long one. | A |
| 22 | Turnshoe | Iven's unclaimed left boot, found in the gatehouse armory after the knight falls. | D |
| 23 | Hopper Vest | Orchard shed loft, reached by a ladder. | C |
| 25 | Survivor's Ribbon | Fenn's thanks when the caravan returns. | B |
| 26 | Ferry Bead | Hamlin gives it with the rod returned. | C |
| 27 | Thorn Ring | Found in the Giant Spider's web after the fight. | C |
| 28 | Grave Token | Left on the knight's grave after The Bell of the Dead. | C |
| 29 | Sluice Tally | The sluice keeper's chest on the lake's south shore. | A |
| 30 | Shared Cup | Take the spare place at Gilbert's table after meeting the cooks. | B |
| 32 | Tessa's Rosette | Tessa gives it for clearing the orchard, even if she stays behind. | C |
| 33 | Split Button | Investigate Corwin's box of repairs in the inn hall. | B |
| 35 | Duelist's Rapier | The Black Knight's own blade, taken after the duel. Voss's original duel remains unpaid. | D |
| 36 | Jagged Halberd | Retired crew's tool rack beside the miners' shed. | A |
| 37 | Vanguard Lance | Armory rack in the gatehouse, opened after the duel. | D |
| 38 | Mercy Blade | Infirmary cabinet opened by Cuthbert's substitute. | C |
| 39 | Cleaver Axe | Hesper's 36 G surplus-tool offer after time resumes. | D |
| 40 | Siege Hammer | Chest on the quarry's far terrace, up a ramp from the meadow and guarded by an optional Brute and Beetle. | A |
| 41 | Crag Bow | Chest on the headland lookout. An opening shot rewards a clear lane. | D |
| 42 | Sparring Mace | Gatehouse yard weapon rack, once Maud's relief arrives. | D |
| 43 | Winch Hook | Hale's tool locker, opened once his sister is home. | A |
| 44 | Rage Axe | Optional foreman's niche behind the Hollow Mountain shortcut. | D |
| 45 | Traveler's Boots | Carriers' hall, 48 G after the caravan returns. | B |
| 46 | Guardian Crest | Maud's thanks for defeating the knight, independent of enlistment. | D |
| 47 | Iron Mail | Ulf's 54 G commission after Cold Iron. | B |
| 48 | Hare Boots | Under the hedge behind the abbey hives. | C |
| 49 | Thornmail | Tessa's old equipment, 48 G from the orchard shed after the rescue. | C |
| 50 | Moonweave Robe | Petra's thanks for evicting the mirror monster. | B |
| 51 | Wallguard Armor | A niche in the ruin's broken wall. Its cover bonus suits the next fight. | A |
| 52 | Tether Belt | Hook beside the lift, at the top of the shaft. | A |
| 53 | Field Robe | A dry parcel left on the abbey workshop bench. | C |
| 54 | Riveted Apron | Hale's gift for rescuing his sister. | A |
| 55 | Dawn Pendant | Corin's thanks once the imp is caught and the hour restored. | D |
| 56 | Vital Pendant | 60 G commission at the apothecary after the infirmary has help. | C |
| 57 | Balanced Hourglass | Corin's spare, on his workbench after the imp is caught. | D |
| 58 | Lunar Dial | The ghost captain's compass, left on the headland after the fight. | D |
| 59 | Siphon Tooth | Defeat the optional Ghost and Slime on the abbey's old garden path. | C |
| 60 | Ram Horn | Lowen points to a discarded horn by the upper meadow gate. | C |
| 61 | Pack Totem | A carrier's gift at the hall once the caravan is home. | B |
| 62 | Hermit's Coin | A chest at the far end of the headland path. | D |
| 63 | Hearth Ember | The old stove in the headland hut, once the crew has gone. | D |

Several destinations offer multiple pieces. Stagger the second and third finds through optional rooms, later commissions, and return interactions. In particular, the quarry should yield one headline reward on the direct rescue route, Hale's Riveted Apron. The other rewards require looking, fighting, spending, or returning. If players routinely receive multiple items before trying one, move a secondary find elsewhere.

**Preserve scarcity where it matters.** The item picker scans the catalog by slot. With all existing gear available it could list 23 weapons, 22 armor pieces, or 19 relics. Start on the current item, show its wearer and effect, and try page jumps with left and right where free. Measure scrolling at full ownership. Offer a comparison before equipping a piece that reduces HP. Let each unique item's ownership bit stand for its one-time claim when there is no other consequence.

### What still needs new effects

There are **36 late and 36 endgame proposals** in the [ideas document](ideas_for_items_perks_abilities.md), plus 12 supply or key-item candidates. They are unapproved design options. Some names and locations in that file predate the current world. Do not introduce another village or mine to preserve those labels.

Prototype the following six only after measuring the 64-item economy. Use existing locations for extra challenges. Put the rewards before activities where they matter.

| Candidate | Trial rule | Where and what to watch |
|---|---|---|
| Counterweight | A normal hit that legally retreats beside a conscious ally gains 2 damage. | Optional fight at the quarry. Check Voss's two-cell retreat and a blocked landing. |
| Gate Maul | A normal push into solid terrain gains 3 damage. | Optional gatehouse fight. Distinguish walls from occupied cells and edges. Give Brenna a good matchup. |
| Ruin Cuirass | +6 maximum HP and −1 maximum AP, minimum 1. | A chest at the end of the abbey's old garden path. Check stacking with Vital Pendant and AP drinks, and the margin kept when it is removed (§9). |
| Banner Fragment | Another hero's first normal hit against an enemy beside the wearer gains 3 damage once per fight. | Gatehouse armory shelf. Test with Flank and Pack Totem on separate wearers. |
| Silver Fork | Opposite-side support grants 3 extra damage on a normal hit. | Bakery shelf. Check the dragon's footprint and avoid paying twice for the same ally. |
| Stoneweave Coat | Reduce primary hits by 2 in cover and take 1 extra away from it. | Headland chest. Show why changing boards changes its value. |

Defer items requiring map-wide tracking, altered targeting, new actions, per-enemy history, or resets on resting. Defer pure upgrades to victory healing until the resource tests in §8 show room for them. Treat quest props such as the lift, the mirror, and the bell as quest facts, not items.

## 6. Companions who change how the party plays

Keep Alden and at most three followers. More party slots would change every formation, the existing enemy search, and the value of every supply. Each recruit should offer a way of approaching a fight, a relationship, and a fresh reading of at least one old place.

| Proposed recruit | Availability and home | Movement and attack | Personality and useful pairing |
|---|---|---|---|
| Isolde | The Moon Hunt and the watchman report. Returns to her reserved inn room. | Charge / Flank | Plans exits before entrances. Runs to join an ally already in contact. Garrick can support from a second direction. Finds the unmarked stop at the carriers' hall. |
| Tessa | The Briar Queen. Returns to the orchard shed. | Leap / Rend | Knows the difference between cutting away damage and killing a tree. Jory wounds a distant target, Tessa lands behind its cover. Recognizes grafts in the abbey garden. |
| Cuthbert | The Bell of the Dead. A substitute takes over the infirmary. Returns to the infirmary. | Glide / Drain | A practical healer troubled by where the recovered life comes from. Life Channel becomes a reason to preserve 3 AP. His substitute covers the dispensary. |
| Maud | The Black Knight. Returns to the gatehouse. | Step / Strike | The newest guard keeps an immaculate list of things that never arrived. Easy to position beside Brenna. Interprets the Keep's empty racks and argues gently with Voss. |

**Recruitment economy.** First hires currently start at level 1. Dismissal returns equipment and keeps level and perk ranks, but loses XP within the level. A level-8 recruit can lose up to 44 XP. Rehiring also refills HP and AP. More recruits make both the penalty and the free refill more important.

- Trial a first-hire level of `max(1, min(5, Alden level − 2))`, with earned perk choices unspent. Keep the current record on return. Never scale up merely because someone was dismissed. Give a full-party player directions to the recruit's home and preserve the offer.
- Preserve partial XP on dismissal. Six bits cover 0–49. A 16-bit record could store four level bits, six rank bits, and six XP bits. Ten such records cost 20 bytes against nine today for six 12-bit records. Audit save compatibility and test roster rotation as a healing exploit before expanding the layout.
- Give each existing companion two reactions outside their recruitment story. Garrick now recognizes the boot prints. Let Brenna grumble at the lift chains, Jory critique the ghost captain’s aim, Voss judge the knight’s stance, Matthias heckle the bell ghost, and Tamsin condemn a bad pulley. A roster check can select one extra exchange per scene. Never require a particular recruit, a living companion, or a dismissal to solve a puzzle.
- Keep recruitment and quest rewards separate. Isolde's bed must still count as taken, the dispensary needs a fallback, and the carriers' hall should remain accessible when a recruit is absent. Use evidence or another resident for every lead.

**Class test.** I paired level-6 Alden with one level-5 companion at 75% HP and 3 AP, giving only Alden Hunter's Blade, Leather Jerkin, and Moon Shard. These are controlled comparisons of class pairs. They do not imply every recruit is available at this point.

| Partner | Crag skeleton, zombie, bat | Eastern brute, goblin, beetle |
|---|---:|---:|
| Garrick | 64% | 75% |
| Brenna | 35% | 39% |
| Jory | 61% | 52% |
| Voss | 52% | 43% |
| Matthias | 44% | 36% |
| Tamsin | 30% | 38% |
| Isolde | 40% | 35% |
| Tessa | 60% | 70% |
| Cuthbert | 64% | 44% |
| Maud | 53% | 36% |

This is a reason to vary the new boards. Give Brenna corners and enemies against walls, Tamsin an open diagonal, Matthias a cluster, and Isolde an early chance to support a pinned enemy. Test whether the new recruits replace favorites on *every* board before changing individual stats. Keep the fiction and the classes distinct even when they share a sprite.

## 7. Small finds and rewards

**A good small find ends where the player finds it.** A joke, a sign, a chest, or a quick fight is enough. Give someone who stops for ten seconds a complete moment, and let the rest of the world carry on. The inn, camp, and quarry finds are implemented. The other rows are proposals. None needs a new quest, a collection counter, or a completion notice.

### First pass through the world

| Place | What catches the eye | What the player can do | What turns up elsewhere |
|---|---|---|---|
| Village inn **(done)** | A cuff sticks out of Corwin's mending box. | Look inside. Three names are sewn over the same initials on one cuff. | Talk to Fenn during the same visit for the story of the shared coat and advice about resting in a leather jerkin. The Split Button becomes a separate optional find in release B. |
| Old camp **(done)** | Small bare footprints run beside the watchman's boot prints, then vanish. | Follow the larger, suddenly deeper prints a few paces to a stump with a child's carved horse. | Garrick remembers carrying a sleeping child home. He tells it on the next visit to his home or when examining the horse with him in the party. The horse stays where it was left. |
| Quarry **(done)** | A cart sits crooked on level track. | Inspect its two different-sized wheels. One bears a faint stamp from a mill. | Speak to Hale before leaving the outdoor area. He explains that the borrowed wheel has outlasted the mill. Behind the cart, a worn groove points toward the hoist. |
| South road toll | A hand-lettered sign reads “TOLL, 1 G. NO EXCEPTIONS.” A Goblin stands behind it with an open palm. | Press A. The Goblin takes offense and fights alone. | After the win, Garrick admits the same Goblin charged him 2 G last week. |
| Abbey guest house | The nearest bed is neatly made except for a muddy pillow. | Lift it to reveal a clean pair of boots wrapped in a pillowcase. | Fabian explains that a traveler took the instruction to keep muddy boots off the floor very seriously. |
| Stonehaven market | A loaf is suspended from a hook well above the stalls. | Read the card beneath it. It is the official measure of a loaf. The birds have made several revisions. | Hesper keeps the original weight under the counter. Keep the time thief's frozen loaf inside the bakery, away from this one. |
| Journey home | A small practice target by the watchtower is covered in new dents. | Look behind it after the defense. Someone has drawn the giant on the reverse, considerably taller than the board. | Rook insists the proportions are accurate. A player who never helped any optional character still gets the joke. |

### How to place small finds

- **Give the player control of the pace.** Let a passing player see the cart or the sign without stopping. Use A to investigate. Reserve automatic dialog for the existing story beats.
- **Mix finds of different lengths.** On the same walk, someone can read a joke, take a quick fight, or open a chest. Leave stretches of open ground between them. Avoid a repeating pattern of sign, fight, chest.
- **Keep most finds inexpensive.** The loaf, the boots, and the practice target need only scenery and text. Derive their changes from existing story facts. Save a new fact only for a lasting event such as a won fight. Keep every find legible in a single viewport and usable without audio or a companion.
- **Let a find stay small.** A find has done its job if a player smiles or nods at it. Resist turning every distinctive object into a key, trade, or set of collectibles.

### Rewards that preserve the direct route

Keep the existing [story conditions at Venlor](../src/logic/area_venlor.h) and [main Journal objectives](../src/quests/madness.h). A player can decline all extra jobs, leave every new site unexplored, and choose their own party, equipment, and supplies. Keep the existing benefits of optional help during The Last Crossing. A harder defense without that help is a legitimate challenge.

The story pays 338 XP and 295 G before Venlor on the full narrative route. The [level curve](../src/rpg.h) reaches level 10 at 270 XP. A late discovery should still matter to a capped character. A place to rest, a new way to move in battle, a familiar face in a new location, or an explanation for an odd detail can all do that. Preserve the existing story payouts, repeat encounters, rest options, and ability to leave the keep between fights while testing the new material.

Use these initial totals for each adventure, including its main battle and turn-in. Keep the optional side rooms separate. If the battle already exceeds the target, measure the excess before adding a quest payout. Keep the 52 equipment sources in §5 separate from these payouts. Ensure each job delivers its local outcome even if the player declines the related recruit or leaves the treasure behind.

| Quest | XP / G | Quest | XP / G |
|---|---:|---|---:|
| 1. The Hungry Mirror | 12 / 8 | 6. The Bell of the Dead | 18 / 12 |
| 2. The Moon Hunt | 12 / 10 | 7. The Black Knight | 18 / 12 |
| 3. The Serpent of the Ford | 10 / 8 | 8. The Stolen Hour | 10 / 8 |
| 4. The Chains Below | 22 / 18 | 9. The Ghost Ship | 20 / 15 |
| 5. The Briar Queen | 14 / 10 | 10. The Wizard’s Familiar | 6 / 0 |

Keep the first discoveries before the class choice light on rewards. If an optional reward overwhelms the next few encounters, try changing where it appears or what it does. Preserve the difficulty and resources of the direct route. A player who deliberately seeks out a powerful combination should feel the benefit.

## 8. What the combat experiments show

### The first difficulty jump comes early

Each row below covers 600 isolated battles across all 50 of Alden's class pairs. Unless stated otherwise, characters began at full resources. Percentages describe the simulator and are rounded.

| Fight | Comparison | Wins |
|---|---|---:|
| Bedroom rat | Level 1, bare | 600/600 |
| Clearing | Level 2, bare, full HP vs 75% HP | 494 vs 55 |
| Watchtower | Level 3, bare vs Needle Spear vs Leather Jerkin | 201 vs 200 vs 481 |
| Watchtower | Jerkin equipped but only 14 of 17 HP | 201 |
| Watchtower | Bare, starter specials disabled | 27 |
| Stone Guardian | Level 3, Hunter's Blade, Jerkin, Moon Shard, alone vs with level-1 Garrick | 21 vs 545 |
| East rubbing creatures | Same gear, level 5 alone vs with level-3 Garrick | 120 vs 600 |
| First defense wave | Same gear, level 10 alone, no help vs miners and Jory | 79 vs 428 |
| Giant and bat | Level 10/8 duo at 75% HP and 2 AP each, without vs with Pell removing the bat | 417 vs 466 |

**Early change.** Keep the rat and level-3 unlock. Eliza already gives a Potion and Garrick mentions his cot. Fenn now explains resting after equipping the jerkin when asked about the coat at the inn. Include a resting tip in the first armor's optional description. Equipping raises the cap without filling it. A second set of seeds with three different player policies gave 24–29% bare tower wins and 53–81% with a filled Jerkin. The exact rates move, but the direction holds.

If direct-route players consistently get stuck at the tower, test a **tower-specific** wounded skeleton and bat starting at 9 and 5 HP instead of 10 and 6. The simulator's 90% enemy starting HP trial gave 332/600 bare wins and 474/600 with a 15 HP Alden wearing Tessa's Rosette as a +1 HP proxy. Starting wounded also changes full-HP and Rend checks. Retest any change to enemy *maximum* HP separately. Keep the Guardian difficult, signal the danger, and preserve its existing discoverable bypass.

**Abilities.** Track player use and legal opportunities separately. At the tower, bare Arc won 2/60 and Flank 8/60, compared with Drain at 39/60. With a filled Jerkin those numbers became 42, 43, and 54. Teach diagonal access and how to fight before an ally arrives. If Flank stays weak before recruitment, trial a solo-only +1 on Pincer Strike. Avoid increasing all later Combined Arms hits. Preserve starter access at 2 AP and signatures at 3 AP. Test first-hit, on-kill, and splash bonuses against groups, then test the same loadout against a single target.

### Six encounters tell a different story

A fresh level 10/9/7 trio won all 600 isolated dragon trials in the comparison set. The story lets players recover between fights, but many will try to take the keep in one trip. I therefore ran a separate sequence through the four banquet rats, loose monsters, first summons, second summons, Malrec, and dragon. Each row below starts 300 runs at full HP/AP. A loss ends that run. The game applies ordinary HP carryover, deaths, victory recovery, XP, and actual consumable effects between fights.

| Party levels and gear | Supplies at entry | Beat second summons | Beat Malrec | Beat dragon |
|---|---|---:|---:|---:|
| 10/10/9, none | None | 1 | 0 | 0 |
| 10/10/9, none | 10 Potions, 120 G | 238 | 161 | 151 |
| 10/10/9, none | Large, 182 G | 300 | 291 | **248** |
| 6/5/4, none | Standard, 118 G | 229 | 28 | **4** |
| 6/5/4, none | Large, 182 G | 290 | 200 | **74** |
| 8/7/5, none | Standard | 280 | 66 | 14 |
| 8/7/5, exploration gear | Standard | 300 | 171 | 72 |
| 8/7/5, quest gear | Standard | 296 | 188 | **84** |
| 8/7/5, expanded gear | Standard | 298 | 239 | **151** |
| 8/7/5, quest gear | Large | 298 | 269 | 241 |
| 8/7/5, expanded gear | Large | 300 | 290 | 277 |
| 8/7/5/6, quest gear | Standard | 300 | 287 | **248** |
| 8/7/5/6, expanded gear | Standard | 300 | 293 | 274 |
| 10/9/8/8, expanded gear | Standard | 300 | 300 | 290 |

The standard pack is four Potions, one Elixir, one Revive, and one Ether. The large pack is six Potions, two Elixirs, one Revive, and two Ethers. Prices use Maren's current stock.

- **Ordinary supplies support a gear-free run.** A high-level trio with no equipment cleared 83% of runs with the large pack. Across the other two tactics the same setup cleared 54% and 78%. Keep basic resupply available to players who skip treasure and specialist shops.
- **Content is a balance change.** Holding levels and standard supplies fixed, the expanded trio moved from 84 to 151 clears. Adding Jory with his own gear to the quest trio moved it from 84 to 248. These are comparisons of packages, including the new member's gear. Do not attribute the whole change to one item or character.
- **Watch the last two transitions.** The quest trio reached Malrec 296 times with the standard pack. Only 188 won that fight and 84 finished. A better loadout or two additional Potions can change how much of the final encounter players see. Give a clear opportunity to leave, save, and resupply after each summons. Keep already-won fights won.
- **Keep the dragon at 32 HP for the first expansion.** A full party earns a safer finish. If stronger groups consistently skip the breath decision, test an earlier telegraph or an optional difficult encounter on the headland. Retain the one-action warning, visible row, and existing half-health scene. Avoid tuning every fight around four optimized members.
- **Measure help twice.** A duo on the bridge and a prepared trio need different tests. In a separate worn-party trial, a bare level 6/5 duo won just 28/600 against the giant with bat. Adding a level-4 Matthias made that 477/600. Let players ask Bram about available allies before confirming. If a lightly equipped duo stalls, make Pell's or Voss's help easier to discover first.

### How to interpret and repeat the study

The local [balance simulator](../tests/balance_sim.cpp) and [enemy presets](../src/battle_enemies.cpp) supplied the combat rules. For the primary single-battle comparisons use `rpg_balance_sim --study`, 12 seeds 5200–5211 for each class pair, cycling the six applicable boards in enum order within the family or the fixed boss board. Use balanced style, depth 4, 1,600 positions, default deployment, and all legal specials. Allocate movement ranks as floor(level / 4) and put the other earned ranks in attack. The sensitivity sweep used seeds 14360–14371, depth 5, 3,800 positions, and all three styles.

For the sequence I used a temporary native harness linked to the existing rules in the build directory. Use the same balanced search and rank allocation, 50 pairs, six starting samples per pair, zero partial XP, and the [six encounter rosters](../src/logic/area_venlor.h). For fight index i from zero, seed the simulator as in its study mode with 12000 + sample + 71 × i, using samples 0–5. After each win call [battle_finish](../src/battle.cpp). Before the next fight, revive fallen members in order, use one Elixir if at least two conscious members lack 3 HP or more, then at most one Potion per member missing at least 6 HP and one Ether per living member below 2 AP, in party order. Stop when defeated. Keep remaining stock and apply no extra rests or shopping.

| Kit | Alden | Garrick | Matthias | Jory if present |
|---|---|---|---|---|
| Exploration | Hunter's Blade, Leather Jerkin, Moon Shard | Barn Fork, Guard Vest | Stonebreaker, Ash Cloak | Firststrike Sword, Scout Sandals |
| Quest | Iron Fang, Leather Jerkin, Moon Shard | Barn Fork, Guard Vest, Lantern Wick | Stonebreaker, Ash Cloak | Firststrike Sword, Scout Sandals |
| Expanded | Iron Fang, Field Robe, Hearth Ember | Sparring Mace, Guard Vest, Lantern Wick | Crag Bow, Moonweave Robe, Dawn Pendant | Firststrike Sword, Scout Sandals, Ferry Bead |

For the isolated bridge duo use Hunter's Blade, Jerkin, and Moon Shard on Alden, Barn Fork and Guard Vest on Garrick. For the 600 isolated high-level dragon trials add Jory with Mud Sling and Scout Sandals to that duo and raise Garrick to level 9. Compare within each experiment.

These are deterministic stress tests with chosen levels, loadouts, and starting health. They omit human formation choices, retry behavior, travel, accidental discoveries, and returning to town. The sequence does not prove how often a fresh player will reach the keep, how much gold they will spend on the way, or how often they will beat the game. Use direct playthroughs to verify that a player can still finish the story while ignoring the new content. Test self-imposed restrictions separately.

## 9. Shops, supplies, and bonuses above maximum

**Keep basic recovery dependable. Make the unusual stock worth traveling for.** Maren currently sells all four supplies in the village. There are no equipment purchases in the [shop rules](../src/shop.cpp). The following changes would make a trip to the abbey, market, or quarry useful before a dangerous descent.

### A shopping route

| Seller | Stock and initial price | Why visit |
|---|---|---|
| Maren, village | Potion 12 G, Elixir 22 G, Revive 30 G, Ether 18 G. One Soft Bandages purchase for 18 G. | Retain every existing basic purchase at home. Introduce the difference between equipment and consumables. |
| Alys, Stonehaven apothecary | Potion 12 G, Revive 30 G, Splint Roll 22 G. Add Fortifying Draught 14 G after The Chains Below **or** The Black Knight. | Recovery and endurance specialist. No Ether or group healing. Recognizes the watch's work orders. |
| Abbey workshop | Ether 18 G and Peppermint Cordial 16 G. Add Clearbell Tea 12 G after The Bell of the Dead **or** The Hungry Mirror. | Support for special attacks. Either Petra’s recipe card or the knight’s blessing supplies the recipe. Keep a dispenser present when Cuthbert leaves. |
| Hesper's bakery | Trail Lunch 10 G. Add Elixir 22 G and a one-off sample after The Stolen Hour. | Group food. A cheaper choice for two travelers between encounters. |
| Quarry crew | Splint Roll 22 G and Potion 12 G after Clear the Mine. A free one-time field cache after The Chains Below. | Helps the player finish a local expedition. Hale covers the counter when Brenna is away. |
| Ulf, the orchard shed, and the carriers' hall | Only their named one-time commissions from §5. | No repeat-sale gear. Let the player read the short effect and identify who could use it before buying. |

Put first samples in exploration rewards before opening repeat sales. For the draught, put one in the quarry work shed locker. For tea, put one in the abandoned house or the abbey workshop. A player who chooses other paths can finish with ordinary supplies. Keep the base shop available during the alarm. Use separate supply caches so a full inventory cannot block a unique reward or quest progress.

### Supply candidates in priority order

| Supply | Exact trial effect | Limit and tradeoff |
|---|---|---|
| **Fortifying Draught** | Use from Supplies on one living member. Adds 3 current HP, up to 3 above the equipped maximum. A hero at 14/14 becomes 17/14. | Carry 2. Unusable at maximum plus 3. Good for an exposed front liner, drunk before the fight. A wounded hero gains only the 3 HP, so a Potion stays the better heal. |
| **Clearbell Tea** | Use from Supplies on one living member. Adds 1 current AP, up to 1 above the equipped maximum. A hero at 4/4 becomes 5/4, enough for a starter and a signature. | Carry 2. Unusable at maximum plus 1. Test a Moon Shard wearer at 6/5 for two signatures, and 7/6 with both capacity items. |
| **Trail Lunch** | Outside combat, heal the two living members missing the most HP by up to 3 each. Resolve ties by party order. | Carry 4. Use only if at least one hero benefits. A Potion remains better for one badly hurt traveler. |
| **Splint Roll** | Revive one fallen member at 3 HP and restore up to 1 AP. | Carry 3. A frailer return than a Revive. Tessa's Rosette stays specific to Revive. |
| **Peppermint Cordial** | One conscious hero recovers up to 4 HP and 1 AP outside battle. | Carry 3. Require at least one missing resource. Check whether the mixture makes single-purpose supplies unattractive. |
| **Bitter Tonic**, reserve candidate | Trade 2 HP for up to 4 missing AP, outside battle. Require at least 3 HP and missing AP. | Trial as a rare find only. Test deliberate 1 HP setups with Grave Token before deciding whether to sell it. |

Introduce the two drinks first. Add lunch and splints only after comparing actual shops and travel times. Keep the last two in reserve if the six-button interface gets crowded. New ordinary items obey the equipped maximum. Only the two drinks can exceed it.

### How above-maximum resources work

The two drinks raise a hero's current HP or AP above the maximum and leave it there. Nothing about them is temporary or tied to a battle.

1. **Drink from Supplies.** Use the Fortifying Draught and Clearbell Tea from the existing Supplies screen outside combat, choosing one living party member, as a Potion or an Ether does. Add no Formation action, confirmation step, or item use in the battle turn. A player who wants a boosted hero in a fight drinks beforehand. A drink is unusable when nobody could gain from it.
2. **The surplus is ordinary current HP or AP.** Each saved member already stores both as whole bytes, so nothing new is saved. The draught adds 3 HP and the tea adds 1 AP, each capped at 3 HP or 1 AP above the equipped maximum. A hero at 12/14 drinks to 15/14, and a hero at 17/14 cannot drink another. Only damage and spending remove it. A boosted hero hit for 2 goes from 17/14 to 15/14 and stays there after the fight. A hit for 5 leaves 12/14, and the margin is gone for good.
3. **Recovery never lowers a hero.** Potions, Elixirs, resting, victory healing from items and perks, kill and drain healing in battle, and victory AP fill only up to the maximum and add nothing at or above it. Each result is the larger of the current value and the capped sum. A heal at 15/14 leaves 15. It can never refill lost surplus, and resting at 17/14 leaves 17/14. At 5/4, spending 3 AP leaves 2, and ordinary victory recovery takes that to 3.
4. **Removing equipment keeps the margin.** When a removal lowers a hero's maximum, a hero above the maximum keeps the same margin above the new maximum. A hero at 21/18 who removes a +4 Vital Pendant becomes 17/14. A hero at 6/5 who removes a Moon Shard becomes 5/4. A hero who is not above the maximum follows the existing rule, so a wounded hero at 12/18 is 12/14 after the removal. Equipping an item or gaining a level raises the maximum without changing current HP or AP, as today, so neither ever heals. A boosted hero at 17/14 who equips the +4 piece is at 17/18 with the margin spent, and removing it later clamps them to 14/14. Players should dress their heroes before they drink.
5. **Battle rules read the maximum.** Treat current HP at or above maximum as full wherever a rule asks for full health, because several checks in [battle.cpp](../src/battle.cpp) test for equality. Keep half-health and injury thresholds based on the equipped maximum, so a hero at 17/14 is neither injured nor at half health. Determine zero-AP and exactly-1-HP triggers from the actual values. Voss's duel and refundable practice fights restore at least the maximum and never take away the surplus a hero entered with.
6. **Save and load.** The loader and the party-add check reject a member whose HP or AP exceeds the maximum. Allow up to 3 HP and 1 AP above the maximum derived from the saved equipment and level, and keep rejecting anything beyond that. Dismissal discards a companion's current values as it does today, and a rehired companion returns at the maximum. Test saving and loading a boosted hero, then AI simulations and previews at the new values.
7. **Display.** The existing HP and AP readouts already show current over maximum, such as 17/14 and 5/4. Add no panel. Verify the longest HP/AP pair, names, and choice prompts at 128×64.

A player without a drink sees the existing flow.

**Why limit the draught?** In a rough sensitivity test with the standard pack and quest trio, adding 3 HP to Alden before each of Malrec and the dragon changed clears from **84 to 136 of 300**. Adding 1 AP instead yielded **86**. For the expanded trio those figures were **151, 190, and 156**. These are approximations using extra starting resources and a clamp at victory that discarded unspent surplus. Existing effects still used their original caps and equality checks, and the simulator spent the doses automatically at no gold cost. They modeled one boosted hero entering each of those two fights. Without a per-battle limit, the three-point cap and the carry limit are the only brakes: two drinks can boost two heroes before the dragon, and a hero who avoids damage carries the margin into the next fight. Re-run the sensitivity test with the surplus kept between fights and two heroes boosted before the dragon before settling the carry limit of 2. Step 11 did, and the results are below. A player can aim tea at a particular signature user. Measure that before strengthening it.

**Price the boosts for specific moments.** At an initial trial price of 28 G per draught, the same 56 G buys one Potion and two Elixirs. Adding those ordinary supplies to the standard pack yielded **247/300** quest-trio clears, versus the estimated **136** with two draughts. At 24 G per tea, the same 48 G buys four Potions, which yielded **263/300** against **86** for two teas. The simulation prioritizes HP and never uses the tea to set up a planned combo. These results argue against a high price for rarity alone. Start playtests at **14 G and 12 G**, respectively, and ask whether a hero already at full resources would take one before a dangerous fight. At the revised prices, the 24–28 G budget also buys two Potions. Those yielded **193/300** clears for the quest trio. Even a single extra Potion gave **145/300**. Keep the drinks as ways to exceed a cap before one dangerous encounter. Test them with players who can deliberately choose the hero and the fight before treating the prices as settled.

### What the drinks did (step 11)

Both drinks are in the game, with the surplus carried between fights as designed. `tests/balance_sim.cpp` plays them: a member starts a fight with `:drink=draught`, `:drink=tea` or both, `--then` chains a second fight with the party as the first left it (with the game's own recovery and experience), and `--between potion+draught:0` uses supplies before it. Each row is 40 careful-player games with a Charge and Reach Alden in the Cleaver Axe, Guardian Crest and Balanced Hourglass, and a drink on Alden unless it says both.

| Party | Fight | No drink | Draught | Tea | Both |
|---|---|---:|---:|---:|---:|
| Alden level 5 alone | Stone giant and bat | 4 | 10 | 17 | 16 |
| Alden level 5 alone | Malrec | 15 | 40 | 15 | 40 |
| Alden level 5 alone | Skeleton, skeleton and zombie | 8 | 23 | 9 | 22 |
| Alden level 5, no equipment | The dragon | 0 | 40 | 0 | 40 |
| Alden level 4 | The dragon | 0 | 40 | 0 | 40 |
| Alden 3 and Garrick 1 | Stone giant and bat | 20 | 33 (39 for both heroes) | 34 (34) | 40 (all four) |
| Alden 3 and Garrick 1 | Malrec | 35 | 39 (40) | 35 (36) | 40 |
| Alden 3 and Garrick 1 | Skeleton, skeleton and zombie | 27 | 37 (40) | 29 (29) | 40 |

The same fights without a drink, with a companion of the level the story gives: Alden 5 and Garrick 1 win the stone giant and bat 36, Malrec 40, the dragon 40 and the honor guard 38; Alden 7 and Garrick 3 win all four 40. A traveler who has recruited anyone needs neither drink. The drinks matter to the party with one hero, or one level or two behind. The effect is a threshold: Malrec and the dragon are decided to the point, so three HP flips them for a hero who was a few short, and gives nothing to one who was far short (the dragon against Alden 3, any gear: 0 with every drink).

**Equal-cost alternatives.** A supply cannot be used in a battle, so a fight that begins at full health can be helped by a drink and by nothing else that gold buys. After a fight the order reverses. The chain below is the honor guard's fight and then the stone giant's, with no rest between (Alden 5 and Garrick 1, wins in 40; the careful player plays each fight to win, so Alden often ends the first at 1 HP):

| Supplies used between the fights | Cost | Wins |
|---|---:|---:|
| None | 0 G | 0 |
| One Potion | 12 G | 4 |
| An Elixir | 22 G | 2 |
| An Ether | 18 G | 0 |
| A draught on Alden | 14 G | 1 |
| A tea on Alden | 12 G | 0 |
| Two draughts (Alden, Garrick) | 28 G | 2 |
| Two Potions | 24 G | 11 |
| A Potion, then a draught | 26 G | 6 |
| A Potion and an Ether | 30 G | 9 |
| Two Potions, then a draught | 38 G | 26 |

A drink is a poor heal, as designed: three HP on a hero at 1 HP is not a Potion's eight. It is worth its price at full health: the draught adds 15 wins on top of two Potions, which have already brought the party back. The drinks and the Potions do not compete for the same moment, so no purchase makes the other pointless. The tea costs two gold less than the draught and does more in the giant's fight (4 to 17 wins for the lone Alden, against 4 to 10), so its price is the lever to move if it proves too cheap. The draught's is its three HP: two instead of three is the lever if the threshold above is too sharp.

### Make recovery matter between fights

- Moon Shard raises capacity. Dawn Pendant adds one recovery per victory. A hero with 4 AP who spends 2 every fight can repeat that indefinitely with Dawn Pendant if each fight ends in victory. An ordinary hero starts successive fights at 4, 3, 2, then 1 AP. Check how early the pendant can be found and whether it makes every other relic feel redundant. Test it before considering an even stronger recovery relic.
- Hearth Ember plus Field Robe can return up to 4 HP to a wounded wearer and 1 to someone else after a qualifying win. Add Ferry Bead and Survivor's Ribbon on different members and successful formation can replace a Potion's 8 HP across the party. Preserve those positional rewards. Separate their acquisition and count actual healing lost to caps.
- Check whether one Ether at 18 G still has a purpose once late battles and AP recovery are common. A specific difference worth preserving is that Ether restores a depleted member while tea can exceed a full reserve.
- Avoid universal price inflation. Gold already comes from repeated battles, and a resting trip can be free. Specialty recipes, first samples, one-off purchases, and boost drinks give gold a purpose without punishing a player who needs another attempt.

## 10. Deliver and balance the same content together

Each release should add things worth noticing even for a player who never accepts a side quest. Keep the existing story route as the comparison for each release. Start with the [prioritized steps](#prioritized-implementation-order) and use these questions to decide what needs another pass.

| Release | Playable changes | What to look for on a walk through the world | Balance check |
|---|---|---|---|
| **A. Watch and quarry** | Inn, camp, and cart discoveries, The Chains Below, the carriers' hall, and 13 item sources. | Does someone following the road notice the unusual wheel? Can they understand the story of the prints without a conversation? | Compare gear, gold, and remaining HP at the tower and after the quarry. Keep the original route and rewards intact. |
| **B. People on the road** | Stonehaven trades, The Hungry Mirror and its mirror room, The Moon Hunt, Isolde, and nine item sources. | Can the player identify a changed room or route on the way back? Can they decline a job and still talk to the resident? | Compare a party that recruits Isolde with one that declines. Test dismissal, saved XP, and access to existing services. |
| **C. Water and orchard** | The Serpent of the Ford, The Briar Queen, The Bell of the Dead, two recruits, specialty drinks, and 17 item sources. | Can someone find the orchard from the meadow and the graves from the abbey? Can they recognize the result of their choice without opening the Journal? | Compare equal spending at ordinary and specialty shops. Measure healing across fights and check early access by the landslide bypass. |
| **D. Stonehaven and the coast** | The last four side quests, Maud, both custody follow-ups, and 13 item sources. | Does walking home reveal familiar places in a new light, even for someone who skipped all optional jobs? | Compare the direct route with the strongest gear combinations. Keep advanced combat trials off the main path. |

### Playtest routes and proposed acceptance targets

Start the discovery tests without markers or an explanation of where to go. Ask what the player noticed, what they chose to investigate, and what they remember afterward. Passing something by is fine. If everyone misses it, inspect the sightline from both directions before adding a prompt.

| Route | What the tester does | What success looks like |
|---|---|---|
| Story only | Follow the main objectives, decline every side quest, and ignore all new interiors, items, and services. | The original story reaches Venlor and the pie. No extra objective, shopping trip, dialog interruption, or grind is needed. |
| Challenge runs | Try solo, no equipment, no purchases, and no consumables as separate runs. Compare the same restrictions in the current build. | No new rule invalidates a run. Distinguish a difficult fight from a forced recruitment, purchase, item use, or progression block. Record existing difficulty separately. |
| Curious passerby | Examine the cart, listen to Hale, read a notice, and walk away. Keep a main quest tracked. | Each stop makes sense alone. The player can leave at once, keep the tracked objective, and come back later. |
| Wanderer | Follow scenery and rumors across several regions. Find a quest site before meeting the person who asks. | The player can win the fight, learn something in town, and receive the outcome once without repeating work. |
| Errand runner | Take every quest in one region in a single trip, decline the recruits, and talk to everyone afterward. | Each errand ends cleanly alone, no joke depends on another quest, and nothing repeats or blocks. |
| Puzzle solver | Take only the quests without a fight: solve the mirror room and the clock riddle, and decline all combat and recruitment. | Each puzzle can be solved from its own clues, undone, and left, and each quest pays once. |
| Completionist | Seek all 64 pieces, rotate party members, and try healing and AP combinations. | Equipment offers distinct choices, each unique item has a working source, and an optional advanced encounter still rewards positioning. |
| Return visit | Finish the story first. Revisit the roads with the bridge unfinished, a recruit away, or either custody outcome. | Delayed offers, shortcuts, local reactions, and one-time rewards work after saving, loading, and Malrec's practice. |

Record any unrequested interruptions, lost objectives, repeated trips, or clues obscured by followers. For combat comparisons, record levels, gear, spending, supplies, rests, and retries. Test identical boards and levels first, then use the resources actually earned along each route. Check the weakest of Alden's 50 class pairs individually. A challenge run need not be as easy as a fully equipped run.

## 11. Implementation constraints and verification

- **Saved state.** The [flag ledger](game_logic.md#14-persistent-flag-ledger) uses 307 bits in 39 bytes, with five spare. The Chains Below took the last three. Fenn and Hale use local visit state. The existing 52 ownership bits are already allocated. Extra world facts, recruit records, and stacked supplies still cost space. As an order-of-magnitude example, 30 extra quest facts, about three per quest, one puzzle fact, and eight more defeat bits add five bytes. Ten enlarged recruitment records add 11 net bytes. Five new byte quantities add five. That example moves the 333-byte save toward 354 bytes before any other changes. Current HP and AP above the maximum fit the existing bytes of each saved member (§9). Inventory sizes are asserted in [supplies.h](../src/supplies.h).
- **Identity and save compatibility.** Version 50 uses the saved byte count and a version check. The contiguous equipment region precedes defeat bits, and [enemy IDs](../src/npc_ids.h) start immediately after the resident range. The current [defeat capacity](../src/flags.h) is 131: spawn 64 is the familiar's fight in Eliza's bedroom (spawn 55 is the fight below the quarry lift), and spawns 65 to 130 are the wilderness, whose bits follow the world flags in one run. Reserve an appended defeat range and preserve previous mappings. Review the NPC boundary before adding Tessa, Maud, Nim, or Alys. An appended item ID alone can shift later flags. Decide migration or an explicit development reset before changing the layout. Test old records and previously open keeps.
- **Quest and dialog integration.** Append stable quest IDs, register their headers, and derive status, markers, and consistency checks from facts using the [quest guide](quest_programming.md). Preserve Edda, Odile, Pell, Iven, Sella, and Bram's existing story dialog priority. Offer secondary topics after critical lines. Put player-facing words in the dialog scripts and add final accepted rules to [game logic](game_logic.md) and history to the [world bible](world_bible.md). Reconcile the midgame source sentence and the incomplete aggregate reward table then.
- **People and places.** The eight live actor slots also serve enemies and movable objects. Spread work between interiors and street corners. Check peak occupancy with three followers, full NPC activity, and a puzzle in view. Use the [authoring guide](content_authoring.md) and [map conventions](../assets/maps/AUTHORING.md), and add the mirror room's debug start. Test skipping each scene, quitting mid-quest, taking rewards twice, a full inventory, and returning with different companions.
- **Performance.** The inspected local release artifact reports 825 static bytes including 334 saved, and a complete 256-byte stack bound. QA has 833 static and a 256-byte bound. The project limits are 1,024 static and 256 stack. The latest local device verification recorded 309,221 of 320,000 cycles in the forging scene, the longest, and 306,194 on the Stonehaven gate road with followers. A cutscene that comes due during play now starts on the frame after the one that found it, which took the rubbing scene's longest frame from 319,739 to 214,881. Avoid global work per frame, deep dialog call chains, and new scratch arrays on the stack. Measure after linking each batch.
- **Regression checks.** The original baseline passed all 34 CTests. The Tiled pipeline took 10.70 seconds in the parallel run and 8.51 seconds alone against a 10-second target. Keep game rules and exhaustive puzzle checks native. Reserve device time for the busiest new sequence, maximum inventory, hot actor sites, and save behavior on both interpreters. Preserve the integration target's 30-second limit. After A3 the rebuilt game has a 334-byte save and a complete 256-byte stack bound. The story suite checks walking past, deliberate inspection, local responses, loading, and recruitment. The proposed adventures still need playtesting.

## Recommended first playable review

Ask a player to find the watchtower. Watch what they stop for. If they inspect the footprints, let them decide whether to ask Garrick about them. When they reach the quarry, see whether the crooked cart leads them to the hoist. Someone who spends a minute with Hale and moves on should come away with a story of their own.

Once A3 is playable, take Hale's request down the lift, win the fight, and ride back up to the reunion. Check what changed at the quarry and in town, and whether the dialog still holds up on a second visit. Finally, walk the direct route without touching any of it. The quickest trip should still be quick.

## 12. Long quest outline: The Backward Burglar

**Status:** built ([game logic §2.31](game_logic.md)). What differs from this outline is listed at its end. **Reward:** the Poacher's Cloak, renamed the **Burglar's Cloak**, with 40 XP per party member and 60 G. **Size:** five puzzles, five fights, and seven scenes, about as long as [The Vanishing Act](game_logic.md#229-quest_vanishing_act--the-vanishing-act). Full spoilers follow.

> Somebody is breaking into houses in Stonehaven. Nothing is ever missing in the morning. There is always something *extra*.

The rules of §3 for simple side quests do not bind this one or the next. Long quests may have a mystery, a mechanism of their own, and new art.

### The truth

- **Osbert** was Stonehaven's treasurer. In the flood winter, nine years ago, he emptied the Keep's strongroom. It held the garrison's pay and everything that the townspeople had carried there to keep dry.
- The Old Garrison was guarding the door, so it took the blame, and with no pay left it was closed. This answers an open question in the [world bible](world_bible.md#open-questions).
- Osbert is now the best-loved man in town. He hands out free grain every winter and pays for it with the town's own gold.
- He hid the loot in secret stores around the country. **Bess's** late husband, a locksmith, built the locks and never knew what they were for. Bess found his drawings this spring, and she has been returning things ever since, one house a night.
- Osbert has noticed. He leaves food at the stores that remain, so that creatures nest there and guard them for free.
- The cloak is his. Nobody sees its wearer arrive. He is simply there, behind you.

Bess has no magic at all. Nobody looks twice at an old woman with a basket.

### Clues the player can catch

Nobody explains any of these. Each is something on the screen.

| Clue | Where it shows | What it gives away |
|---|---|---|
| A **wren** carved on a lock | Every store, the key, and the lid of Bess's basket | Bess and the locks belong together |
| A **sheaf** stamped on a sack | Osbert's grain in the square, the scraps at every store, and the granary door | Osbert feeds the creatures |
| Bess herself | In the street, on a stump near the mill, and by the lake, always on her way somewhere | She is always one step ahead |
| A cup of tea on a shelf | The mill cellar. It is still warm | The burglar left minutes ago, and is not the frightening kind |
| Everyone is amused except Osbert | He alone offers money to have the burglar caught | He is the one with something to lose |

### Ways to start

It is open from the start of the game. Any one of these begins it:

- **Voss**, at home, is holding a boot. "Somebody broke in last night and left me this."
- **Lowen** has a sheep bell that he lost in the flood winter. It was on his pillow.
- The **Town Hall table** has Osbert's notice: 50 G for the burglar.
- **Osbert**, in the square with his grain, asks politely.
- **Greta** and **Pell** pass on the gossip.
- **Finding a store first.** A door with a wren on it has no handle, only a keyhole. The objective becomes finding what opens it.

**What holds the gate.** Every store outside town takes the same small brass key, and the burglar dropped it in Voss's room. The stores can be found at any time, and none of them opens without the key.

### The new mechanism: walk-in locks

Each store's lock is a room, and the traveler walks through it like a key.

- **Stone pins** stand in the way. A raised pin is a wall, and a lowered pin is floor.
- **A plate** carries a mark: a circle, a square, a triangle, or a diamond. Stepping on it flips every pin with that mark. Raised pins drop, and lowered pins rise.
- The rule never changes. What changes is **who steps on the plate**.

| Lock | Who steps on the plates | Fewest actions (target) |
|---|---|---|
| Mill, first room | Alden. One plate, one pin, and nowhere else to go. The pin drops in plain view | 2 |
| Mill, second room | Alden, with three marks | 10 |
| Lake cave | Also a barrel. A lever opens the sluice, and the current carries the barrel over a plate that Alden cannot reach | 14 |
| Quarry store | Also an ore cart, pushed along its rail from either end | 16 |
| Granary, first room | Also Bess, behind a grille. A bell cord sends her to the next of her three plates | 16 |
| Granary, second room | All of them | 20 |

This reuses the mirror room's rising blocks and plates ([§7.19](game_logic.md#719-the-mirror-room)), the islets' current ([§7.21](game_logic.md#721-the-showmans-boards)), and the pushing code. Every plate can be stepped on again, and leaving resets the room. A search over every arrangement must prove that no order of moves traps anyone, as it did for the hat boards.

### The stages

**1. The extra boot** · *Stonehaven*

- **Scene 1, "A Visitor."** Night in Voss's room, with no words. Voss is asleep. A small dark shape comes in, sets a boot at the foot of the bed, straightens his blanket, and leaves. Something small and bright falls by the door. Morning: Voss picks up the boot, looks under the bed, and puts it on. It fits.
- Play resumes in his room, and the brass key is on the floor where it fell.
- Voss's boot has flour in the seams. Lowen's bell is tangled in waterweed. Facing either one shows it.
- **Iven** has a receipt for everything. His for the boot reads "One boot, right. Held in the strongroom pending signature." His for the bell has the same date.
- This also pays off the old quarrel in Beneath Stonehaven, where Voss swears that Iven is wearing his right boot.

**2. The mill cellar** · *the river's east bank, near (50, 91)*

- Outside: the footings of the lost mill, half a millstone, and a hatch with a wren on it.
- **Puzzle 1:** the lesson room and the first lock.
- **Fight 1:** two Giant Rats and a Giant Beetle, around a torn sack stamped with a sheaf.
- The store: shelves thick with dust, and clean shapes in the dust where things stood. One is the shape of a boot. Beside it is the warm cup of tea.
- Outside again, Bess is resting on a stump. "Mind the bottom step on your way down, dear. It's wet." There is no way for her to know that.

**3. The lake cave** · *the crag above the lake west of town, near (61, 82)*

- This and the mill can be done in either order.
- **Puzzle 2:** the sluice and the barrel.
- **Fight 2:** two Slimes and a Snake.
- The store: empty hooks, one of them the width of a sheep bell, another sheaf sack, and one knitted mitten. Bess is knitting the other whenever she is seen after this.

**4. The stakeout** · *Stonehaven, night*

- With both stores read, Iven proposes keeping watch.
- **Scene 2, "Keeping Watch."** Alden, Voss, and Iven crouch behind barrels in the market street. Bess walks through with her basket. "Evening, dears." "Evening, Bess." She unlocks a door that is not hers, goes in, comes out, and locks it. "Night, dears." "Night, Bess." Voss goes on watching the other end of the street.
- Nobody in the scene notices. **The player does.** The scene ends with Alden behind the barrels, and Bess is a real person walking away up the west road. The objective stays "Catch the burglar."

**5. The handcart** · *the great boulder on the west road, near (69, 87)*

- Bess's cart is behind the boulder, piled with tagged bundles.
- **Scene 3, "Dinner Time."** Bess is tying down a bundle. A sack with a sheaf on it lands beside her and splits, and it is full of meat. For one moment a cloaked man stands on the road behind her. The next moment the road is empty, and two shapes are coming out of the trees.
- **Fight 3:** a Brute and a Goblin, with Alden between them and Bess. The player came to arrest her and ends up defending her, and nobody has to say that sides have changed.

**6. Bess's kitchen** · *the widow's house (85, 102), which opens now*

- She pours tea into the cup from the mill. The pantry door stands open on shelves of labeled parcels, each with a name in neat handwriting.
- Four drawings of locks hang on the wall. Three are crossed out, and the last is the quarry.
- Four or five lines at most: her husband made the locks, she found the drawings, and her knees will not do the quarry.

**7. The quarry store** · *the old quarry, near (19, 68)*

- Two rails already run straight into a blank cliff there. Today they are scenery. With the quest begun, the end of the track shows a keyhole and a wren.
- **Puzzle 3:** the ore cart.
- **Fight 4:** two Giant Beetles and a Giant Bat.
- The store: the garrison's pay chest, open and empty, and a ledger beside it.
- **Scene 4, "The Flood Winter."** Reading the ledger plays it, without words. Rain falls. Young Voss and Iven stand guard with their backs to the strongroom door. Behind them, a cloaked figure is suddenly in the room. The shelves are full, and then they are bare. Morning: Voss and Iven lay their spears on a table and walk away, while Osbert, standing exactly where the figure stood, hands out sacks of grain to a cheering crowd. Each sack has a sheaf on it.

**8. The granary** · *Stonehaven (103, 83), which opens now*

- Bess and her last key let the traveler in. Upstairs is honest grain. Under the third sack is a wren.
- **Puzzles 4 and 5:** Bess works the far side of the grille. She has opinions about the locks. "He always hid the last one behind the first."
- No saving inside, so a finished first room stays finished, as in the Hall of Cabinets.

**9. The treasurer** · *the vault under the granary*

- **Scene 5, "Paid in Full."** The vault is full to the ceiling. Osbert is feeding two enormous rats with a ladle. He sees Alden first and counts out 50 G, delighted: "You've found my burglar!" Alden never gets to take it. Then he sees who is holding the lamp. He puts up his hood, and he is gone. The ladle is still falling when he speaks from behind them.
- **Fight 5:** Osbert and two Giant Rats, who **start all around the party** instead of on their own side. That is the cloak's power, met from the wrong end.

**10. Put back** · *Stonehaven, morning*

- **Scene 6, "The Rounds."** Osbert pushes a wheelbarrow from door to door, with Voss two steps behind him in both boots. At each door he hands something over. Bess ticks her list. Voss's old spear is the last thing out of the barrow, and it goes to Voss.
- **Scene 7, "Not on the List."** Bess turns the page over, looks at the cloak, and looks at the list again. She puts it around Alden's shoulders. "Nobody's name on this one, dear."
- The item notice, then the reward panels.

### What changes afterward

- Osbert is in the cell under the Keep. Pettifer does not think much of his act.
- Bess runs the granary. Her house stays open, and she is always knitting.
- Voss's and Iven's lines change, and a line on the Town Hall table clears the Old Garrison.
- The other townspeople each have one returned thing on show or one line about it.

### Fights

Win rates from `rpg_balance_sim`, as a mean over every class pair, with two games a pair on each board and 4,000 positions a choice. "Together" is Alden at level 5 with Garrick at level 3. All have the gear used for the table in game logic §2.29, which is the target to match: 100% together, about 50% to 85% alone at level 6, and 70% to 99% at level 8.

| Fight | Group | Together | Alone, level 6 | Alone, level 8 |
|---|---|---:|---:|---:|
| 1, mill | 2 Giant Rat, Giant Beetle | 100% | 64% | 96% |
| 2, lake | 2 Slime, Snake | 100% | 86% | 99% |
| 3, road | Brute, Goblin | 100% | 85% | 92% |
| 4, quarry | 2 Giant Beetle, Giant Bat | 100% | 64% | 78% |
| 5, Osbert | Osbert, 2 Giant Rat | 100% | 66% | 89% |

Osbert has no preset yet, so fight 5 was measured with a Brute in his place, starting on the usual side. Being surrounded will make it harder. He may need less than the Brute's 12 HP. A Golem was tried as a guard for the vault and dropped, because a lone level 6 Alden won only 38%.

### What it needs

- **Two people** with portraits and actor rows: Bess and Osbert.
- **One enemy preset**, Osbert, and **one encounter setting** that places enemies on any open cell. Today they always start in their own rectangle.
- **Four small dungeon maps** (mill, lake, quarry, and granary vault), and two rooms added to the Stonehaven interiors.
- **Art:** a pin up and down, four plate marks, the wren lock, the sheaf sack, a handcart, and a cloaked figure.
- **State:** about 12 story flags and 5 defeat bits. The locks fit in the 64 bits that every room already has.
- **Map moves:** the wild mushrooms at (52, 90) and the wolves at (70, 83) shift aside.
- **Debug starts:** the boot, each store, the stakeout, the handcart, each granary room, and Osbert.

### What was built differently

- **The locks** are shorter than the targets: the fewest actions are 8 in the mill, 8 at the lake, 9 in the quarry, and 7 and 11 under the granary. The mill's lesson and its first lock are one room.
- **The lake** has a raft that drifts around a moat until a raised pin stops it. Alden rides it. The sluice and the barrel would have put a lever and the plate that it works on different screens.
- **A door for each store.** The brass key opens the mill and the lake, and Bess has the quarry's key, because it is the one that she never opened. That keeps the order of the story without a gate that nobody in the world explains.
- **Tally boards** on the back wall of each store count them, "Store 1 of 4, the mill. Next, the lake," in Osbert's tidy hand, with a note about feeding whatever lives there.
- **The watch** is in the west street, outside Bess's own door, and not in the market street.
- **The flood winter** ends in the square, with two men who have no spears walking down the street behind the crowd.
- **The rounds and the list** are one scene, and it shows what the cloak does: Alden puts it on, and is somewhere else.
- **Osbert** has 16 HP and attacks from the side. His ambush is harder than the outline's stand-in, and the fight is still won 74 times in 100 alone at level 6.
- **The Old Garrison's notice** stands on the Town Hall's table. Not every neighbor has a returned thing on show.

## 13. Long quest outline: The Unbeatable Sir Bertram

**Status:** built ([game logic §2.30](game_logic.md)). What differs from this outline is listed at its end. **Reward:** the Scarecrow's Coat, renamed the **Hero's Coat**, with the same rule reworded: "Keep 3 HP once." It also pays 40 XP per party member and 60 G. **Size:** four puzzles (and a lesson), four fights, and seven scenes. Full spoilers follow.

> Sir Bertram has fought every monster in the land, and not one of them has beaten him. The monsters are all still there.

### The truth

- Sir Bertram has never won a fight. He has only ever *survived* them. He does not remember how, and has filled the gaps in for himself.
- His coat turns aside one blow that would have finished him. Then it tears, and until someone mends it, it is only a coat. That is the item's rule, once in each battle, told as a story.
- His sister **Linnet** has followed him for years, in a gray hood, with a needle. She drags him out, sews up the coat, puts the sword back in his hand, and is gone before he wakes. She never told him, because he was so proud of being brave.
- He has seen the gray figure at the edge of every battle. He thinks it is his nemesis.

### Clues the player can catch

| Clue | Where it shows | What it gives away |
|---|---|---|
| **Red thread** | Seams all over his coat, and a loose end at every battle site | One person does all the mending |
| Four long red seams across his back | From the first time he turns around | Something with claws once caught him running away |
| Each plaque has its monster | A few steps behind the plaque | None of the victories happened |
| The gray figure | Across the water at the tarn, and on the ridge at the tor | Somebody is following him, and means it |
| Two very large noses | Bertram's portrait and, much later, Linnet's | Family |
| The ballad's last verse | Torn off every copy | There is one battle he does not sing about |

### Ways to start

It is open from the start of the game. Any one of these begins it:

- **The inn at Stonehaven.** He is there, telling a story with a mop.
- **The Ballad of Sir Bertram**, pinned up in both inns.
- **Any of the three plaques.** Reading "HERE SIR BERTRAM SLEW THE TERROR OF THE TARN" with the Terror audible below starts the quest from the other end.
- **Brother Linus** at the abbey, **Bram**, or **Dunn**, who sells the ballad for a copper and has read it.

**What holds the gate.** A jet of steam or wind fills the first passage of every site, and only Bertram can stand in it. He is not there until he has asked for help. The plaques and the caves can be found at any time.

### The ballad

It works as the quest's map. Each verse names a place, and is wrong about everything else.

> *At the Tarn he met a Terror, ten feet tall and black as night.*
> *Bertram struck it once, politely, and it never saw the light.*
>
> *On the Tor there lived a Giant who could split a hill in two.*
> *Bertram went to see him Monday, and was home by half past two.*
>
> *In the Crag the Spider Empress wove a web to catch the sun.*
> *Bertram only drew his weapon, and the Empress turned to run.*
>
> *On the Strand there came a* — (the rest is torn off)

### The new mechanism: marching orders

Sir Bertram always goes in first, so he is already stuck when Alden arrives. Face him and press A, and he marches the way Alden is facing.

- He marches **until something stops him**: a wall, a pillar, or a closed gate.
- **Steam and wind jets** stop Alden. They do not stop Bertram. He is knocked flat, gets up, says he is fine, and keeps going.
- **A jet stops at Bertram.** Where he stands, he shields everything beyond him.
- **He is heavy**, so he holds a plate down for as long as he stands on it.

So the player spends the quest using the coat's owner as a shield, and sees what the coat is for without a word about it. No jet ever harms Alden. It is only a way that is shut.

| Board | What it adds | Fewest orders (target) |
|---|---|---|
| Tarn, first room (the lesson) | One jet and one wall. Send him in, and walk past behind him | 1 |
| Tarn, second room | Three jets | 6 |
| Tor | Plates and gates, with wind in place of steam | 9 |
| Crag | Webs that he breaks by marching through, which opens new lines and removes places to stop | 11 |
| Strand | Linnet as a second piece. She marches too, and her pot lid **turns a jet** by a quarter | 14 |

The jets reuse the laser vault's beams, which already stop at anything solid and turn at mirrors ([§7.4](game_logic.md#74-laser-vault)). A search must prove that every arrangement can still be solved, and that Alden can always reach him to give another order. The crag's webs return when the room resets, so its search matters most.

### The stages

**1. The hero of the hour** · *the Stonehaven inn*

- **Scene 1, "The Terror of the Tarn."** Bertram fights a mop in front of a full lobby. Greta has seen it before. He wins, and there is applause. The door opens, and Pell comes in out of breath: the Beast is back on the Strand. Everyone turns to look at Bertram. The mop slowly comes down.
- Play resumes in the emptied lobby. He is behind Greta's counter.
- He needs his gear first. He left a helmet, a shield, and a sword at the sites of his three greatest victories. "As a courtesy."

**2. The Tarn** · *the reedy pond south of the watchtower, near (14, 58)*

- The plaque, and a hole among the reeds with steam coming out of it.
- **Puzzle 1:** the lesson room and the first board.
- **Fight 1:** three Slimes. The Terror is not ten feet tall. The smallest is wearing the **helmet**.
- **Scene 2, a flashback**, played on picking up the helmet, without words: Bertram strikes a pose. One Slime drops on him from the ceiling, and only his boots stick out. The Slimes lose interest. A gray figure steps in, and something thin and bright flashes in its hand as it bends over him. Cut to black.
- Outside, the gray figure stands across the water. It steps back into the trees.

**3. The Tor** · *the hill on the riverbank north of the old bridge, at (66, 26)*

- **Puzzle 2:** the wind cave.
- **Fight 2:** a Brute and a Giant Bat. The Brute is eating its dinner off the **shield**.
- **Scene 3, a flashback:** the Brute plays catch with Bertram, using the hillside. He lands. The gray figure takes him by the boots and drags him behind a rock.

**4. The Crag** · *the cliff northwest of the abbey, near (6, 89)*

- **Puzzle 3:** the web cave.
- **Fight 3:** two Giant Spiders and a Giant Bat. The **sword** hangs in the web, holding it up. Taking it brings the whole web down.
- **Scene 4, a flashback:** Bertram is wrapped up like a parcel. The gray figure cuts him loose, bends over him with the bright thing again, and this time the picture stays. It is a needle. The figure sews, folds his fingers around the sword, and hides. Bertram wakes, sees the sword, and raises both arms.

The three sites can be done in any order. Each flashback shows its own site's fall, and the gray figure's part goes by how many have been found, so the needle always comes third.

**5. The red thread** · *the Stonehaven inn*

- Bertram has all his gear, and his room is empty. There is a sewing basket by the bed, and a spool has rolled away from it, out of the door. The thread is still running.
- Bertram has gone to the Strand by himself, in a coat that is only half sewn.
- **Objective: "Follow the red thread."** Bits of it show on the inn's doorpost, the north gate, the bridge, a signpost, and a thornbush on the coast path, each in sight of a fork in the road.

**6. The Strand** · *the shore south of the headland, near (116, 59)*

- The gray figure is waiting at the cave.
- **Scene 5, "Lunch."** The hood comes down on a very familiar nose. "He's my brother," says Linnet, and holds up a wrapped sandwich. "He forgot this." Then she holds up the needle. "And I wasn't finished."
- **Puzzle 4:** Bertram has gone in and cannot get out, and Linnet has brought a pot lid. Both of them take orders. He is astonished to see her, and she tells him to stand up straight.

**7. The Beast** · *the open shore beyond the cave*

- The town has already put up the plaque. It says "HERE SIR BERTRAM SLEW THE BEAST" and is dated tomorrow.
- **Scene 6, "The Last Verse."** Bertram announces himself. The Manticore knocks him flat. The red seams burst one after another, and the coat falls off him in the sand. He gets up anyway. The paw goes back for a second blow, and there is a loud CLANG. The Manticore turns around. Linnet is holding the pot lid. She has not thought any further than that. Bertram, in his shirt, looks at the coat, and then walks past it and stands in front of her.
- **Fight 4:** a Manticore and a Wolf.
- **Scene 7, "A True Story."** The Manticore gets up one last time, behind Alden. Bertram pulls the plaque out of the ground and hits it. Silence. He reads the plaque. He faints.

**8. The true version** · *the Stonehaven inn, on returning*

- He is telling it again, with the mop. This time the mop is him, and it spends most of the story on the floor. Linnet takes the bow.
- She has finished the coat. There is more red in it now than anything else. "He won't be needing it. He's going to learn to sew."
- The item notice, then the reward panels.

### What changes afterward

- Each plaque has been corrected in chalk: "HERE SIR BERTRAM ~~SLEW~~ *was sat on by* THE TERROR OF THE TARN."
- The ballad in both inns has its last verse, in different handwriting.
- Bertram and Linnet keep a table at the inn. He is sewing, badly.

### Fights

Measured the same way as in §12.

| Fight | Group | Together | Alone, level 6 | Alone, level 8 |
|---|---|---:|---:|---:|
| 1, tarn | 3 Slime | 100% | 85% | 98% |
| 2, tor | Brute, Giant Bat | 100% | 94% | 100% |
| 3, crag | 2 Giant Spider, Giant Bat | 100% | 83% | 96% |
| 4, strand | Manticore, Wolf | 100% | 72% | 85% |

Bertram's blow is in a scene, not in the battle. That works with a full party, and needs no fifth fighter.

### What it needs

- **Two people** with portraits and actor rows: Bertram and Linnet. Linnet also needs a gray hooded sprite.
- **No new enemy** and no change to the battle rules. The coat already works. Only its name and wording change.
- **Four small cave maps.** The inn and the shore are already there.
- **Art:** jets of steam and wind, a breakable web, a plaque, a helmet, a shield, a sword, a spool, and thread on a post.
- **State:** about 11 story flags and 4 defeat bits. The boards fit in the 64 bits that every room already has.
- **Map moves:** the Brute at (117, 51) may need to shift aside.
- **Debug starts:** the inn, each site, the thread, the Strand's cave, and the Beast.

### What was built differently

- **The boards.** The Tarn's lesson and its first board are one board. The fewest orders are 8 at the Tarn, 8 at the Tor, 9 at the Crag, and 11 on the Strand.
- **The Tor** was first cut into the cliff beside the steps at (64, 45), and gave away a climb that the player is meant to find. It moved to a hill with nothing to hide.
- **Plates and gates.** On the Tor and the Strand, the gate stands across the way on with its plate beside it. The first boards had them too far apart to see together, and the Tor's could be solved without its gate.
- **The Beast's den** is at the back of the Strand's cave, with a sea pool, and not on the open shore, so that nobody walks into it before the end.
- **The red thread** runs from the inn's door to the shore in 23 pieces, after the basket in his room.
- **What the coat does, and what he believes.** The first version left both to the pictures, and neither came across. Now the coat tears off him in every fall, he wakes and concludes that he won, and Linnet explains both on the shore.
- **After his first scene**, Sir Bertram walks out ahead of Alden, because he always goes in first.

## 14. Building the two long quests

**Order.** Build The Unbeatable Sir Bertram first. It needs no change to the battle rules, and it is the smaller of the two. The Backward Burglar follows, with enemies that can start anywhere.

**Steps for each quest.** Build and prove the puzzle mechanism on its own debug start, then the maps, then the fights, then the scenes and words, and then the ways to start and the changes afterward. Play the first dungeon before building the rest.

**Both are built.** Bertram came first and the burglar second, as proposed. The rest of this section is the plan as it was.

**Checked for this outline:** both items' rules in the code, the ground at every outdoor site (each named spot is open ground that can be reached, apart from the hidden doors to be cut), and the win rates above.

**Not checked yet:** whether the puzzle targets can be met, frame costs, the win rates of the debug starts' party, and the fight with Osbert once his side starts all around the party.

**Rules for both,** from The Vanishing Act's playtest:

- Alden never says what the player can see, and never names an item before its notice.
- A scene ends where play resumes, and whatever it leaves behind stays in the world.
- The first room of a mechanism has one way on, and that way teaches the rule. No sign does the teaching.
- Fights stay in the middle of the game's range, and the debug starts' party must win each one easily.
- Neither quest waits for the story. Both may be found early, struggled with, and put off.
