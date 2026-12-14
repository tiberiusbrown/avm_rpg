# Venlor content expansion and balance review

**Scope** — Analysis of the local `projects/avm_rpg` checkout at `7e461e4`, including its authored maps, dialog, quest logic, item and combat systems, and existing RelWithDebInfo build. The audit describes that baseline. Checked steps below are implemented in the working tree. Unchecked steps and the ten side quests are proposals. **Full story spoilers follow.**

## The decision in brief

**Keep the main story open to a player who skips every side quest.** Keep the existing route to Venlor playable from start to finish. Another player might spend an evening following boot prints, answering knocks from below a quarry lift, or making a monk laugh. Both should have a good game.

Start by filling familiar paths with small discoveries. A few should lead into larger adventures. Many should be complete in a single interaction, with no Journal entry, reward panel, or errand. Let a player notice something on the way out and understand it on the way home.

Keep the current main quest rewards and entry conditions while adding content. Test the shortest route alongside the exploring route. A challenge run can be difficult, but a player who declines a recruit, ignores a rumor, or avoids an item should never encounter a new story lock.

### Reading guide

- [Prioritized implementation order](#prioritized-implementation-order)
- [World audit](#2-where-the-world-needs-attention), [ten side quests](#3-ten-side-quests-with-consequences), and [puzzles](#4-puzzles-with-a-reason-to-exist)
- [All 52 equipment placements](#5-where-every-remaining-implemented-item-belongs) and [four companions](#6-companions-who-change-how-the-party-plays)
- [Unmarked discoveries and optional rewards](#7-discoveries-beyond-the-quest-log), [battle results](#8-what-the-combat-experiments-show), and [specialty shops and temporary boosts](#9-shops-supplies-and-temporary-bonuses-above-maximum)
- [Release and playtest plan](#10-deliver-and-balance-the-same-content-together) and [implementation constraints](#11-implementation-constraints-and-verification)

## Prioritized implementation order

**A1 and A2 are complete. A3 is next.** The first playable milestone covers steps 1–4. The letters match the [release plan in §10](#10-deliver-and-balance-the-same-content-together). They describe the order of development. Players can follow whichever leads interest them, walk away midway, or pass them all by.

### Priority 1 — Give the village road and quarry something to discover (A)

1. [x] **Added three unmarked discoveries.** The inn's mending box, the trail to the carved horse, and the quarry's crooked cart each tell a short story (§7). Walk past freely or face the clue and press A.
2. [x] **Added reactions from Fenn, Garrick, and Hale.** Fenn explains the coat and how resting fills the extra HP from armor. Garrick tells the child's story at home or at the stump. Hale remembers the loan of the mill wheel. The [interaction rules](game_logic.md#3-npc-conversations-and-signs) cover revisits and saves.
3. [ ] **Build The Chains Below from either end.** Connect the hoist, Weigh House, captive miner, goblin fight, and return lift. Show the reunion before opening the shortcut. Let the player operate the scale before meeting Hale. Check that the old road, the hidden bypass, the mine, and the rubbing remain accessible without touching it.
4. [ ] **Place the 13 A items and play the route both ways.** Compare a direct trip with a trip that takes the detours. Check that a player can tell why a piece of gear was there and try it in a nearby fight. Keep the opening rewards unchanged.

### Priority 2 — Make familiar places change on a return visit (B)

5. [ ] **Give Stonehaven residents lives beyond the Archive directions.** Start with the cooperage, apothecary, and scholar's study. Add a short interaction at each, an object that connects two trades, and specific notices on a few closed doors. Preserve essential directions.
6. [ ] **Add The Hungry Mirror and The Moon Hunt.** Give the mirror and the stranded wagon their own interactions. Preserve the shrine entrance and the quiet camp scene. Show the outcomes in the restored room and on the road. Place the nine B items, including a find for someone who inspects the inn but declines the job.
7. [ ] **Make the first new companion optional from start to finish.** Test retaining partial XP and the first-hire rule in §6, then add Isolde. Check refusal, a full party, and rejoining. Make sure the caravan rescue and Fenn's reaction work even if she never joins.
8. [ ] **Play a story-only run and a run without recruitment.** Leave every new lead unresolved. Check that the Journal keeps the player's selected objective, the existing story opens the keep, and unfinished discoveries are still available after the pie.

### Priority 3 — Give the lowlands distinct places to wander (C)

9. [ ] **Connect riverbank and meadow landmarks.** Add the fish screens, orchard gate, The Serpent of the Ford, and The Briar Queen. Let players follow a ripple or a pruned branch before speaking to Hamlin or Lowen. Add Tessa and check that the stag opens the meadow path.
10. [ ] **Follow the water back to the abbey.** Build Knocking Spring and The Bell of the Dead. Give the fountain, workshop, and graves different reactions. Add Cuthbert and finish the 17 C item placements. Test both entrances to the story with sound muted.
11. [ ] **Try the specialist shops and temporary boosts.** Start with the Fortifying Draught, then Clearbell Tea (§9). Offer samples along their associated routes. Check cancellation, expiration, and equal-cost alternatives. Play the same battles without buying either drink.

### Priority 4 — Deepen Stonehaven, the coast, and the journey home (D)

12. [ ] **Build the gatehouse and coast adventures.** Add The Black Knight, The Stolen Hour, The Ghost Ship, Maud, the Old Muster, Shorelight Gallery, and the 13 D items. Verify that all 64 implemented pieces can be earned in one playthrough regardless of quest resolutions.
13. [ ] **Let the journey home reflect the player’s choices.** Add The Wizard’s Familiar after the pie. Check both custody outcomes, an unfinished bridge, changed services, and companion reactions. Give players who skipped the side stories a satisfying homecoming too.
14. [ ] **Review the whole world before expanding the rules again.** Walk the [playtest routes](#playtest-routes-and-proposed-acceptance-targets) without markers. Check for repeated errands, missed clues, interruptions, and places worth revisiting. Compare combat results with the existing game before adjusting enemies, rewards, or abilities.

## 1. Where to start

**Make the quarry the first substantial adventure.** A player can already find an abandoned hoist, carts, a loading terrace, and a prepared work yard. Let players follow the crooked cart’s rut to a rescue below the hoist. The miner’s escape changes the battlefield in front of Alden. Afterward, the lift itself is a reward players can use.

The walk to the watchtower is a good place to test how much a player can learn just by looking. A distinctive footprint can lead to the camp, an old watch marker can point to shelter, and a discarded pack can hold a useful item. Leave room to walk straight through.

| What exists | What the player experiences | Recommended response |
|---|---|---|
| 22 map areas, including one 128×128 outdoor map | The starting village has rich optional interiors. Later settlements have many buildings with little to do inside. | Add four distinct optional interiors and two small outdoor puzzles on the existing map. |
| 16 Journal quests | The world bible groups 12 as the main story. Clear the Mine, The Lost Explorer, Cold Iron, and A Shorter Road are the four side quests. Voss's duel is an additional unjournaled activity. | Add ten side quests in regional releases, with small discoveries between them. Retain activities without markers. |
| 64 defined pieces of equipment | Ten chest items and two quest gifts have normal sources. Only two relics are obtainable for up to four wearers. | Place the missing 52, with 17 relics among them. Test each release before adding more effects. |
| Six recruitable companions, three companion slots | All five movement classes have a representative. Strike, Flank, Rend, and Drain have none among companions. Alden can select any of them. | Give those four attacks to four distinct recruits. Address late recruitment and dismissal first. |
| 55 essential identity values before the enemy range | Six are objects. The remaining 49 include Alden and Malrec. There are already 17 named brothers at the abbey. | Give existing people more to say and do. Add newcomers chiefly where a trade, relationship, or recruit needs one. |
| 55 spawn records, 21 enemy presets | Some records share a battle. Twenty-four wilderness encounters can return. | Reuse familiar opponents in new formations. Reserve new enemy behavior for an optional challenge after testing. |

**Keep the ending intact.** The defense already rewards helping the miners, finding Jory, supplying Ulf, winning Voss's duel, and building Tamsin's bridge. Extra choices should mostly change the road home, trades, and people. Leave the dragon as the final boss, the one-gold treasury as a joke, and Eliza's pie as the last mandatory beat. Leave room to finish everything afterward.

## 2. Where the world needs attention

I ran `python3 -B tools/review_content_density.py --bounds 0 0 127 127` in the RPG project. It flagged **439 of 10,469 reachable tile centers (4.2%)**. Its static flood fill counts scenery and logic points as landmarks. It cannot tell whether a door opens, a person has anything new to say, or a site is currently available. The numbers are a guide for walking the map.

| Area | Finding | Spend the next unit of effort here |
|---|---|---|
| Village and clearings | Six nearby optional puzzle destinations already include the lights-out cave, runic tomb, mirror vault, shrine, crystal cave, and barn cellar. | Add clues, return conversations, and one useful roadside find. Give the player a reason to tell Petra what was underneath the house. |
| South road | The watchtower has a free full-rest cot. The old camp now has a visible trail to a carved horse. A group of 25 sparse views begins near (31, 50). | Put a recognizable watch marker on a safe detour. Lead back to the cot and give a clear warning about the two enemies. Keep Garrick's route clear. |
| East meadow | The largest cluster, 154 views near (76, 50), lies south of the bridge works, well away from the east rubbing. | A wind-bent fruit tree, a short line of pollarded trees, and an old sheep gate can point toward a small orchard. Leave most of the meadow open. |
| Quarry | The existing `QuarryWorkYardRegion` is an 8×4 usable space reserved for a puzzle. | Place the hoist controls here. Preserve the hidden landslide bypass, the old road, and access to the southern mine and quarry rubbing. |
| Abbey and lowlands | All seven buildings open. The workshop and guest house are empty. The fountain, hives, garden, and graves are scenery. There are 52 sparse views near (56, 104) and 33 near (64, 89). | Use the stretch east of the abbey for a spring and a visible trail of old water channels. Start at either end. Use the workshop for the consequence. |
| Stonehaven | Ten of 24 doors open. Four of the nine shared interiors have inhabitants. Five street contacts give variations on the same Archive direction. | Occupy the apothecary, fisher's house, cooperage, and study. Open the carriers' hall, gatehouse, clockmaker's, and bakery in stages. Let remaining doors have specific notices or sounds. |
| Venlor approach and return | The story moves quickly from the defense through the keep. The player can keep exploring after going home. | Add an optional shore gallery accessible before the finale and a runaway familiar after it. Avoid a compulsory detour during the alarm. |

Coordinates identify review locations only. Walk both directions at game zoom before placing anything. Use named Tiled points for the eventual implementation.

## 3. Ten side quests with consequences

All ten are proposals. Give each adventure a goal the player can repeat in a few words. Let someone hear about it in town or find the danger first. Offer a chance to walk away before combat. Only track a new quest if the player chooses it.

### Village and south road

**1. The Hungry Mirror · Break a curse.** Petra points to the abandoned house. “I waved at the girl in the glass. She kept waving.” Inside, Alden’s reflection walks away. Touch the mirror to follow. The room goes dark and a single eye opens in the glass.

Fight a Floating Eye in a reversed copy of the room. A table offers cover on one side only. Victory shatters the glass and releases the trapped girl, who runs outside to Petra. Odile can read the silver writing on the broken frame afterward. Leave the dresser and the shrine accessible throughout.

**2. The Moon Hunt · Save a stranded caravan.** Isolde hears a hunting horn. “I know that call. It means run.” Follow torn pennants to a wagon off the south road. A wolf leaps onto its roof. A second howl answers from behind Alden. Show both wolves for players using muted audio.

Fight two Wolves among the broken wheels. Place cover between their starting positions so the player can face one charge at a time. The survivors relight the camp and a carrier returns to the inn. Isolde offers to travel once the watchman is home. Keep the child’s tracks a separate story.

**3. The Serpent of the Ford · Rescue a ferryman.** A boat spins in the reeds. Hamlin points to a man on a rock. “He’s been waving for an hour. I thought he was being friendly.” Turn the fish screens to drain the shallows. A great coil slips off the rock and vanishes beneath the boat.

Fight a Snake and a Slime on a narrow bank. The Snake can knock a hero out of position while the Slime closes in. The ferryman rows back and offers free passage between two local fishing spots. Both stay on the same side of the story crossing.

### Quarry and lowlands

**4. The Chains Below · Bring a captive miner home.** Three knocks sound from the quarry lift. Hale answers with two. Something below strikes back hard enough to lift the cage. “That’s my sister down there. She taught me that signal.” A player who finds the hoist first can answer the knocks and descend without meeting Hale.

Balance the cage in the Weigh House. At the bottom, a goblin chief orders the captive to cut the chain. She looks up at Alden, grins, and pulls the release instead. A load of stone falls between the chief and his archers. Fight a Brute and two Goblins around the new cover. The miner stays clear of the battle.

Ride the lift back together. Hale runs to meet her. The cage becomes a shortcut, the rescued miner appears at the carriers’ hall, and Hale offers the Riveted Apron. Keep Clear the Mine independent. The wheel, rut, and hoist can lead someone here without a quest marker.

**5. The Briar Queen · Free the white stag.** Lowen saw a stag with gold antlers disappear into the orchard. Tessa waits beside a wall of thorns. “Hear that? It’s still fighting.” Turn two carved stones to face the stag on the gate. The thorns part and an enormous spider drops from the branches.

Fight a Giant Spider queen and two Mushrooms. The mushrooms threaten clusters while the queen leaps behind cover. Give the queen a crown of twigs. After victory, the stag breaks its bonds and opens a meadow path. Tessa offers her rosette and a place beside Alden in battle. The stag can later be spotted among the abbey trees.

**6. The Bell of the Dead · Lay a fallen knight to rest.** A bell tolls beneath the abbey fountain. A knight rises from a grave and kneels before Cuthbert. “He wants me to follow. I’d rather have company.” Follow the ghost to Knocking Spring and drain the pools to find the bell.

When Alden lifts it, two Skeletons pull themselves out of the mud. Defeat them and choose where to ring it. At the grave the knight salutes and fades. At the spring he keeps a silent vigil beside a new resting place. Either ending frees Cuthbert to travel and gives Ambrose the knight’s name.

### Stonehaven and the coast

**7. The Black Knight · Answer a duel.** Maud shows Alden a shield split neatly in two. “The challenger left that for the next volunteer.” Under the gatehouse, raise the fallen banners. An empty suit of armor bows, draws its blade, and names Alden as its opponent.

Accept the duel on the Old Muster drill yard. Use the Veteran as a starting point, with a fresh silhouette and a board where a retreat can leave a clear lane behind the knight. Allow a full party. Restore entry resources after the bout and let the player retry. Victory lifts the visor to reveal a wisp of blue fire. Maud offers to join when her relief arrives. Voss keeps his own duel.

**8. The Stolen Hour · Catch a time thief.** A loaf hangs in the air above Hesper’s oven. A flame stands still. Only a little red imp is moving, and it has Corin’s golden hourglass under one arm. Hesper, caught halfway through a shout, can manage only “THI—”. Follow the falling grains of gold into the clockmaker’s shop.

The imp offers a riddle. Pick the clock whose shadow moves backward to catch it in its own spell. A wrong choice starts a short fight against the imp using a Goblin’s leap and ranged attack. Players can also challenge it directly. Either victory restores the hour. Cut back to Hesper finishing “—EF!” as the loaf drops into her hands. Both paths give the same reward and open Corin’s chime case.

**9. The Ghost Ship · Save a lost crew.** Pell holds a dripping letter. “I delivered this to the captain the day his ship went down. He’s written back.” Enter Shorelight Gallery, aim the shutters, and flash the old signal. A spectral gangplank drops through the wall. The captain calls for one last boarding party.

Fight a Ghost and two Skeletons on a narrow deck with a gap down the middle. Then guide the ship out to sea or bring the crew ashore. The first ending leaves a blue light at the headland. The second fills the shelter with grateful shades. Pell gets his reply in either scene. The ship gives no access to Venlor.

**10. The Wizard’s Familiar · Catch Malrec’s runaway pet.** After the pie, visit Malrec in either place of custody. “Whatever you do, don’t say his name.” A rat in a tiny crown sneezes, doubles in size, and bolts. Follow the oversized paw prints to a familiar spot in Eliza’s house.

The familiar summons two Giant Rats and hides behind them. Try the King Slime’s movement and impact for the crowned rat, with its own art. Victory shrinks it back to pocket size. Let Alden take it to Malrec or give it a home with Eliza. Leave a tiny bed and a different greeting at the chosen home. Keep the dragon’s defeat, the broken circle, and the ending intact.

### Encounter and reward rules

- Start with the existing [enemy presets](game_logic.md#62-enemy-type-presets) and boards. Named variants above need art and balance work. Try one encounter per quest before adding waves. Test the quarry fight first with the gear available at the lift.
- Budget the battle and turn-in together using §7. Check what the battle already pays before assigning the rest. Give the imp’s riddle path the same total. Pay the knight’s prize only once. Neither a retry nor The World Remembers should replay a rescue or duplicate its reward.
- Keep a safe exit before every challenge. Begin the scene from an intentional interaction. If someone finds the danger first, acknowledge their victory when they reach town. Preserve main quest dialog, services, and the ability to leave optional stories unfinished.
- Stage the reveal within one screen. A chain snapping, a shadow moving backward, or a gangplank passing through a wall needs only a few poses. Keep the cutscenes readable with sound off. Skipping should lead to the same encounter or outcome.

### A few people who have no errand for Alden

- **Nim, the cooper**, puts initials on the *inside* of barrels. A chipped barrel at the quarry lets Alden see the initials for himself. Nim is mildly offended that the only people who see the work are fish.
- **Alys, the apothecary**, lends her best measuring spoon to Hesper and disagrees with Cuthbert about everything except sleep. Put the borrowed spoon in the bakery. Let the player ask for directions or buy supplies in the same visit.
- **The scholar's empty chair** has replies from Odile tucked beneath its short leg. After the shrine, the latest reply has been framed, and the chair wobbles again.
- **Tilda** names clouds after people she knows. After the defense she stops calling one of them a bat in front of Rook. If the player visits Rook, they have a much better name for it.
- **Sella and Willa** disagree about the age of a lamp. The initials on its successive repairs make both accounts true. Show this on a spare lamp after the stair is revealed. Keep the right torch's quest interaction clear.
- **The returning monsters** invite two accounts. A miner counts the same nick on a beetle after The World Remembers, while a brother insists it is a different beetle. Preserve the mystery and the existing reset rules. Avoid making a respawnable kill permanent evidence.

## 4. Puzzles with a reason to exist

| Proposed space | How it plays | Recovery and payoff |
|---|---|---|
| **Weigh House**, quarry, three chambers | Outside, place two marked loads on the hoist. Inside, one stone bears one notch, another two. Balance a three-notch cage, then discover a hidden one-notch weight already hanging on the second scale. A hand reaches through the bars when the cage comes level. Optional side bay has a brute and a beetle behind cover. | A release bar beside each scale resets that room. The entry remains open. The rescued miner’s lift returns to the entrance. Winch Hook makes long moves shove enemies in the next optional fight. |
| **Knocking Spring**, east of the abbey, three short pools | A wheel diverts flow between channels. Show dry footprints and a moving surface in the same view. The second wheel can be reached only by drying its channel from upstream. The last room asks the player to restore water behind them. Draining the final pool reveals the bell. | Give every island a reachable return lever. Rising water waits for a clear tile. A wrong diversion safely drains. A maintenance walk opens above the pools. No timed deaths. |
| **The Old Muster**, under the gatehouse, two rooms and a drill yard | Raise the banners in the order shown on a shield to summon the Black Knight. A side door offers a separate formation exercise against a shielded front and a distant shooter. | The exit stays open. The duel and the drill each restore entry resources on either outcome and grant their prizes once. Use a short walk back to the exit. |
| **Shorelight Gallery**, mainland overlooking Venlor, four compact spaces | Shutters admit light to a painted coastline. A reflected landmark shifts as the viewpoint changes. Align two windows on the same headland, then deliberately block one to signal the ship. A final optional route crosses a warned spray gallery with dry recesses. | Each shutter reverses in place. A wash returns Alden to the last dry recess. An upper walkway bypasses the spray after the first crossing. Leave the island bridge as the sole entrance to Venlor. |
| **Fish screens**, riverbank | A visible ripple follows the open screen. Turn one to reverse the next, then open the outlet to expose the serpent. | Always let the player turn back before confirmation. The puzzle changes scenery away from the crossing. |
| **Orchard gate**, east meadow | Turn two carved stones toward the golden stag. Each correct turn makes a thorn vine retreat. | A third stone already faces the stag. Allow turns in either direction. The alternate exit is visible from the start. |

Keep the essential clue and its first effect within roughly eight by four tiles. Use different silhouettes for a closed gate, a choice, and a reset. Keep followers away from the clue tiles. The player alone activates plates. Offer one optional find before the hardest room, and a way out before spending more supplies. For each new puzzle interior, use a dedicated map, an area exit, a debug start, and the existing no-save policy. Keep local configurations in the 64 visit bits. Outdoor work that survives a save needs explicit world facts or a reset with a clear explanation.

## 5. Where every remaining implemented item belongs

The [catalog](game_logic.md#41-equipment-item-catalog) and [idea list](ideas_for_items_perks_abilities.md) serve different purposes. The broad midgame statement about no sources is stale. [Ulf actually gives Iron Fang](../src/quests/cold_iron.cpp) for Cold Iron. Excluding debug grants, the 12 sourced IDs are 0, 1, 5, 10–13, 17, 18, 24, 31, and 34. Keep their current homes. The remaining pieces comprise **23 early and 29 midgame items**, or 17 weapons, 18 armor pieces, and 17 relics.

Use the table as a placement backlog. The number is the existing item ID. Each entry is a separate find, purchase, or one-time gift. Offers survive refusal, a full party, and the ending. Commission prices are starting points. The release letters are defined in §10. The stage of an item in the original catalog need not dictate the first moment it can be found.

| ID | Item | Proposed source and purpose | Release |
|---:|---|---|:---:|
| 2 | Needle Spear | Barn tool rack behind a loose sack. An early option for striking fresh enemies. | A |
| 3 | Cracked Saber | Discarded pack at the old camp. Show the maximum HP loss before equipping. | A |
| 4 | Brass Knuckle | Watchtower locker after Garrick's report. Try it against a crowd. | A |
| 6 | Wolf Fang | Lowen's grateful gift after opening the stag’s meadow path. | C |
| 7 | Thorn Pike | Abandoned in the thorns beside the first carved stone. | C |
| 8 | Pathfinder's Knife | Isolde’s gift after the caravan rescue. Moving out of cover becomes an attack opportunity. | B |
| 9 | Woodcut Axe | Chopping block at the far edge of the orchard, reached by circling the fence. | C |
| 14 | Oak Shield | Hollow trunk along the south road, with a visible shield strap. | A |
| 15 | Reed Armor | Fisher's bench after draining the shallows. | C |
| 16 | River Cloak | Hamlin's bank, downstream of the opened fish screen. | C |
| 19 | Soft Bandages | Maren's one-off 18 G dressing kit after the rat report. | A |
| 20 | Padded Shawl | Isolde's spare blanket after the watchman comes home. | B |
| 21 | Lead Boots | Weigh House ballast locker, beside a short route and a long one. | A |
| 22 | Turnshoe | Iven's unclaimed left boot after raising the banners. | D |
| 23 | Hopper Vest | Orchard loft reached by a ladder beside the orchard gate. | C |
| 25 | Survivor's Ribbon | Fenn's thanks when the caravan returns. | B |
| 26 | Ferry Bead | Hamlin gives it after the ferryman returns. | C |
| 27 | Thorn Ring | Follow the outward-facing thorns to the queen’s lair. | C |
| 28 | Grave Token | Ambrose's grave index points to an offering niche after either bell ending. | C |
| 29 | Sluice Tally | Match the two chain marks at the quarry's loading terrace. | A |
| 30 | Shared Cup | Take the spare place at Gilbert's table after meeting the cooks. | B |
| 32 | Tessa's Rosette | Tessa gives it for freeing the stag, even if she stays behind. | C |
| 33 | Split Button | Investigate Corwin's box of repairs in the inn hall. | B |
| 35 | Duelist's Rapier | Win the optional gatehouse drill. Voss's original duel remains unpaid. | D |
| 36 | Jagged Halberd | Retired crew's rack on the upper Weigh House platform. | A |
| 37 | Vanguard Lance | Raise the three banners in the Old Muster. | D |
| 38 | Mercy Blade | Infirmary cabinet released by Cuthbert's substitute after training. | C |
| 39 | Cleaver Axe | Hesper's 36 G surplus-tool offer after time resumes. | D |
| 40 | Siege Hammer | Clear the Weigh House side bay with blocked cells. | A |
| 41 | Crag Bow | Lookout above the shore shutters. An opening shot rewards a clear lane. | D |
| 42 | Sparring Mace | A two-person formation exercise at the gatehouse, with loaned practice partners. | D |
| 43 | Winch Hook | The working hoist after balancing both scales. | A |
| 44 | Rage Axe | Optional foreman's niche behind the Hollow Mountain shortcut. | D |
| 45 | Traveler's Boots | Carriers' hall, 48 G after the caravan returns. | B |
| 46 | Guardian Crest | Maud's thanks for defeating the knight, independent of enlistment. | D |
| 47 | Iron Mail | Ulf's 54 G commission after Cold Iron. | B |
| 48 | Hare Boots | Dry ledge between the second and third spring pools. | C |
| 49 | Thornmail | Tessa's old equipment, 48 G from the orchard shed after the rescue. | C |
| 50 | Moonweave Robe | Odile's final reading of the mirror frame in the scholar's study. | B |
| 51 | Wallguard Armor | A recess behind a balanced cage. Its cover bonus suits the next fight. | A |
| 52 | Tether Belt | Optional tool hook on the lift return. | A |
| 53 | Field Robe | Recover a dry parcel from the spring's maintenance walk. | C |
| 54 | Riveted Apron | Hale's gift for rescuing his sister. | A |
| 55 | Dawn Pendant | Catch the imp by either method, then inspect Corin's chime case. | D |
| 56 | Vital Pendant | 60 G commission at the apothecary after the infirmary has help. | C |
| 57 | Balanced Hourglass | Optional calibration puzzle in Corin's shop. | D |
| 58 | Lunar Dial | Align the reflected window at Shorelight. | D |
| 59 | Siphon Tooth | Defeat the optional ghost and slime in the spring's side basin. | C |
| 60 | Ram Horn | Lowen points to a discarded horn by the upper meadow gate. | C |
| 61 | Pack Totem | Reassemble the carriers' three shared route signs on their hall board. | B |
| 62 | Hermit's Coin | A lone ferryman's berth beyond the gallery's spray route. | D |
| 63 | Hearth Ember | Restore the shore shelter or light, then inspect its old stove. | D |

Several destinations offer multiple pieces. Stagger the second and third finds through optional rooms, later commissions, and return interactions. In particular, the quarry should yield one headline reward on the direct puzzle route. The other rewards require looking, fighting, spending, or returning. If players routinely receive multiple items before trying one, move a secondary find elsewhere.

**Preserve scarcity where it matters.** The item picker scans the catalog by slot. With all existing gear available it could list 23 weapons, 22 armor pieces, or 19 relics. Start on the current item, show its wearer and effect, and try page jumps with left and right where free. Measure scrolling at full ownership. Offer a comparison before equipping a piece that reduces HP. Let each unique item's ownership bit stand for its one-time claim when there is no other consequence.

### What still needs new effects

There are **36 late and 36 endgame proposals** in the [ideas document](ideas_for_items_perks_abilities.md), plus 12 supply or key-item candidates. They are unapproved design options. Some names and locations in that file predate the current world. Do not introduce another village or mine to preserve those labels.

Prototype the following six only after measuring the 64-item economy. Use existing locations for extra challenges. Put the rewards before activities where they matter.

| Candidate | Trial rule | Where and what to watch |
|---|---|---|
| Counterweight | A normal hit that legally retreats beside a conscious ally gains 2 damage. | Advanced hoist puzzle. Check Voss's two-cell retreat and a blocked landing. |
| Gate Maul | A normal push into solid terrain gains 3 damage. | Optional gatehouse course. Distinguish walls from occupied cells and edges. Give Brenna a good matchup. |
| Ruin Cuirass | +6 maximum HP and −1 maximum AP, minimum 1. | A dry locker beyond the spring. Check stacking with Vital Pendant and AP drinks. |
| Banner Fragment | Another hero's first normal hit against an enemy beside the wearer gains 3 damage once per fight. | Raise the fallen banners. Test with Flank and Pack Totem on separate wearers. |
| Silver Fork | Opposite-side support grants 3 extra damage on a normal hit. | Bakery challenge. Check the dragon's footprint and avoid paying twice for the same ally. |
| Stoneweave Coat | Reduce primary hits by 2 in cover and take 1 extra away from it. | Shore lookout. Show why changing boards changes its value. |

Defer items requiring map-wide tracking, altered targeting, new actions, per-enemy history, or resets on resting. Defer pure upgrades to victory healing until the resource tests in §8 show room for them. Treat handles, wedges, inscriptions, and bell parts as quest or room facts.

## 6. Companions who change how the party plays

Keep Alden and at most three followers. More party slots would change every formation, the existing enemy search, and the value of every supply. Each recruit should offer a way of approaching a fight, a relationship, and a fresh reading of at least one old place.

| Proposed recruit | Availability and home | Movement and attack | Personality and useful pairing |
|---|---|---|---|
| Isolde | The Moon Hunt and the watchman report. Returns to her reserved inn room. | Charge / Flank | Plans exits before entrances. Runs to join an ally already in contact. Garrick can support from a second direction. Finds the unmarked stop at the carriers' hall. |
| Tessa | The Briar Queen. Returns to the orchard shed. | Leap / Rend | Knows the difference between cutting away damage and killing a tree. Jory wounds a distant target, Tessa lands behind its cover. Recognizes grafts in the abbey garden. |
| Cuthbert | Either ending of The Bell of the Dead. A substitute takes over the infirmary. Returns to the infirmary. | Glide / Drain | A practical healer troubled by where the recovered life comes from. Life Channel becomes a reason to preserve 3 AP. His substitute covers the dispensary. |
| Maud | The Black Knight. Returns to the gatehouse. | Step / Strike | The newest guard keeps an immaculate list of things that never arrived. Easy to position beside Brenna. Interprets the Keep's empty racks and argues gently with Voss. |

**Recruitment economy.** First hires currently start at level 1. Dismissal returns equipment and keeps level and perk ranks, but loses XP within the level. A level-8 recruit can lose up to 44 XP. Rehiring also refills HP and AP. More recruits make both the penalty and the free refill more important.

- Trial a first-hire level of `max(1, min(5, Alden level − 2))`, with earned perk choices unspent. Keep the current record on return. Never scale up merely because someone was dismissed. Give a full-party player directions to the recruit's home and preserve the offer.
- Preserve partial XP on dismissal. Six bits cover 0–49. A 16-bit record could store four level bits, six rank bits, and six XP bits. Ten such records cost 20 bytes against nine today for six 12-bit records. Audit save compatibility and test roster rotation as a healing exploit before expanding the layout.
- Give each existing companion two reactions outside their recruitment story. Garrick now recognizes the boot prints. Let Brenna recognize the lift knot, Jory the reversed coastline, Voss the knight’s heraldry, Matthias the bell’s inscription, and Tamsin a bad pulley. A roster check can select one extra exchange per scene. Never require a particular recruit, a living companion, or a dismissal to solve a puzzle.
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

## 7. Discoveries beyond the quest log

**A good small discovery can end where the player finds it.** Give someone who stops for ten seconds a complete moment. If they decide to follow a clue, give them another perspective or a larger place to explore. The inn, camp, and quarry scenes are implemented. The other nine scenes are proposals. None needs a new quest, a collection counter, or a completion notice.

### First pass through the world

| Place | What catches the eye | What the player can do | What turns up elsewhere |
|---|---|---|---|
| Village inn **(done)** | A cuff sticks out of Corwin's mending box. | Look inside. Three names are sewn over the same initials on one cuff. | Talk to Fenn during the same visit for the story of the shared coat and advice about resting in a leather jerkin. The Split Button becomes a separate optional find in release B. |
| Eliza's garden | Two sets of teeth marks on a fence rail, one absurdly high. | Compare them. Someone has penciled a date beside the upper pair. | After the rat report, Eliza puts the line to use measuring a climbing bean. |
| Old camp **(done)** | Small bare footprints run beside the watchman's boot prints, then vanish. | Follow the larger, suddenly deeper prints a few paces to a stump with a child's carved horse. | Garrick remembers carrying a sleeping child home. He tells it on the next visit to his home or when examining the horse with him in the party. The horse stays where it was left. |
| Roadside pond | A fishing float keeps circling an empty patch of water. | Watch it disappear into reeds. Inspect the far bank to find the line tied to a turtle's shell. Untie it or leave it alone. | If freed, the turtle basks below Hamlin's favorite spot. The fish-screen puzzle works either way. |
| Quarry **(done)** | A cart sits crooked on level track. | Inspect its two different-sized wheels. One bears a faint stamp from a mill. | Speak to Hale before leaving the outdoor area. He explains that the borrowed wheel has outlasted the mill. Behind the cart, a worn groove points toward the hoist. |
| East meadow | Several trees lean the same way, except for one. | Stand in the gap. The line of branches frames the remains of an orchard gate. | From the opposite side, the old fence looks like a row of trees again. This is enough to find the orchard without a marker. |
| Abbey garden | A small wooden spoon stands in a row of leeks. | Turn it over. Hugh has scratched a crooked line showing how deep to plant them. | Colm identifies it as the spoon that once settled their argument about salt. They now disagree about leeks. |
| Abbey guest house | The nearest bed is neatly made except for a muddy pillow. | Lift it to reveal a clean pair of boots wrapped in a pillowcase. | Fabian explains that a traveler took the instruction to keep muddy boots off the floor very seriously. |
| Stonehaven cooperage | Light shines through tiny holes in a barrel on its side. | Look through the bung. The holes make a recognizable outline of the river bridges. | Nim uses the ruined barrel as a model when giving directions to visitors. |
| Stonehaven market | A loaf is suspended from a hook well above the stalls. | Read the card beneath it. It is the official measure of a loaf. The birds have made several revisions. | Hesper keeps the original weight under the counter. Keep the time thief’s frozen loaf inside the bakery, away from this one. |
| Venlor approach | Three worn steps on the mainland end at open water. | Read the high-water cuts. The lowest marks are labeled with people's names. | Pell remembers a swimming lesson. Tamsin remembers rescuing the instructor. Either account works alone. |
| Journey home | A small practice target by the watchtower is covered in new dents. | Look behind it after the defense. Someone has drawn the giant on the reverse, considerably taller than the board. | Rook insists the proportions are accurate. A player who never helped any optional character still gets the joke. |

### How to place the clues

- **Give the player control of the pace.** Let a passing player see the cart or the cuff without stopping. Use A to investigate. Reserve automatic dialog for the existing story beats. Let a second press reveal an extra detail only where there is one.
- **Mix discoveries of different lengths.** On the same walk, someone can read a joke, spend a minute following footprints, or disappear into a cave. Leave stretches of open ground between them. Avoid a repeating pattern of sign, fight, chest.
- **Support both directions.** In The Chains Below, a person may hear about the missing miner before finding the lift. Someone else may solve the lift before visiting town. Write both responses and let a player show what they already know.
- **Keep most scenes inexpensive.** The barrel, spoon, and loaf need only scenery and text. Derive the garden and watchtower changes from existing story facts. Save a new fact only for a lasting decision such as freeing the turtle. Keep clues legible in a single viewport and usable without audio or a companion.
- **Let a mystery stay small.** The scene has done its job if a player remembers the borrowed coat. Resist turning every distinctive object into a key, trade, or set of collectibles.

### Rewards that preserve the direct route

Keep the existing [story conditions at Venlor](../src/logic/area_venlor.h) and [main Journal objectives](../src/quests/madness.h). A player can decline all extra jobs, leave every new cave unexplored, and choose their own party, equipment, and supplies. Keep the existing benefits of optional help during The Last Crossing. A harder defense without that help is a legitimate challenge.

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
- **Keep the dragon at 32 HP for the first expansion.** A full party earns a safer finish. If stronger groups consistently skip the breath decision, test an earlier telegraph or an optional difficult encounter in Shorelight. Retain the one-action warning, visible row, and existing half-health scene. Avoid tuning every fight around four optimized members.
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

## 9. Shops, supplies, and temporary bonuses above maximum

**Keep basic recovery dependable. Make the unusual stock worth traveling for.** Maren currently sells all four supplies in the village. There are no equipment purchases in the [shop rules](../src/shop.cpp). The following changes would make a trip to the abbey, market, or quarry useful before a dangerous descent.

### A shopping route

| Seller | Stock and initial price | Why visit |
|---|---|---|
| Maren, village | Potion 12 G, Elixir 22 G, Revive 30 G, Ether 18 G. One Soft Bandages purchase for 18 G. | Retain every existing basic purchase at home. Introduce the difference between equipment and consumables. |
| Alys, Stonehaven apothecary | Potion 12 G, Revive 30 G, Splint Roll 22 G. Add Fortifying Draught 14 G after The Chains Below **or** The Black Knight. | Recovery and endurance specialist. No Ether or group healing. Recognizes the watch's work orders. |
| Abbey workshop | Ether 18 G and Peppermint Cordial 16 G. Add Clearbell Tea 12 G after The Bell of the Dead **or** The Hungry Mirror. | Support for special attacks. Either the writing on the mirror or the knight’s blessing explains the recipe. Keep a dispenser present when Cuthbert leaves. |
| Hesper's bakery | Trail Lunch 10 G. Add Elixir 22 G and a one-off sample after The Stolen Hour. | Group food. A cheaper choice for two travelers between encounters. |
| Quarry crew | Splint Roll 22 G and Potion 12 G after Clear the Mine. A free one-time field cache after The Chains Below. | Helps the player finish a local expedition. Hale covers the counter when Brenna is away. |
| Ulf, the orchard shed, and the carriers' hall | Only their named one-time commissions from §5. | No repeat-sale gear. Let the player read the short effect and identify who could use it before buying. |

Put first samples in exploration rewards before opening repeat sales. For the draught, put one in the Weigh House service locker. For tea, put one in the abandoned house or the spring rest alcove. A player who chooses other paths can finish with ordinary supplies. Keep the base shop available during the alarm. Use separate supply caches so a full inventory cannot block a unique reward or quest progress.

### Supply candidates in priority order

| Supply | Exact trial effect | Limit and tradeoff |
|---|---|---|
| **Fortifying Draught** | One deployed hero gains 3 current HP for this battle, up to 3 above the equipped maximum. A hero at 14/14 enters at 17/14. | Carry 2. One preparation for the entire party per battle. Good for an exposed front liner. |
| **Clearbell Tea** | One deployed hero gains 1 current AP for this battle, up to 1 above the equipped maximum. A hero at 4/4 enters at 5/4, enough for a starter and a signature. | Carry 2. Shares the preparation choice with the draught. Test 5→6 for two signatures and 6→7 with both capacity items. |
| **Trail Lunch** | Outside combat, heal the two living members missing the most HP by up to 3 each. Resolve ties by party order. | Carry 4. Use only if at least one hero benefits. A Potion remains better for one badly hurt traveler. |
| **Splint Roll** | Revive one fallen member at 3 HP and restore up to 1 AP. | Carry 3. A frailer return than a Revive. Tessa's Rosette stays specific to Revive. |
| **Peppermint Cordial** | One conscious hero recovers up to 4 HP and 1 AP outside battle. | Carry 3. Require at least one missing resource. Check whether the mixture makes single-purpose supplies unattractive. |
| **Bitter Tonic**, reserve candidate | Trade 2 HP for up to 4 missing AP, outside battle. Require at least 3 HP and missing AP. | Trial as a rare find only. Test deliberate 1 HP setups with Grave Token before deciding whether to sell it. |

Introduce the two preparations first. Add lunch and splints only after comparing actual shops and travel times. Keep the last two in reserve if the six-button interface gets crowded. New ordinary items obey the equipped maximum. Only the two preparations can exceed it.

### How above-maximum resources should work

1. In Formation, offer an optional **Prepare** action from the confirmation panel when a usable dose exists. Pick one living deployed member. Show ordinary maximum, resulting current value, and “This battle.” Do not add a mandatory screen to every fight. Keep item use out of the normal battle turn loop.
2. Commit one dose only when starting combat. Cancel, move a hero, change the selection, or back out without paying. Bind the selection to the hero, not the cell. No drinks in Voss's duel or refundable practice fights. No stacking, trading the bonus, or preloading several battles.
3. Spend surplus first. A 14/14 hero who drinks, then takes 2 damage, ends combat at 14/14 after the surplus expires. If that hero takes 5 instead, they end at 12/14. The dose expires even if unused. A normal heal at 15/14 must leave 15 intact. It can never refill lost surplus. Treat current HP at or above maximum as full for full-health bonuses. Keep half-health and injury thresholds based on the equipped maximum.
4. AP follows the same rule. At 5/4, spending 3 leaves 2 and ordinary victory recovery takes that to 3. Unused surplus is removed before lasting recovery. Determine zero-AP and exactly-1-HP triggers from the actual end state. Apply normal recovery once. A dose cannot revive or keep a defeated hero alive by expiring.
5. Keep the temporary selection and excess local to combat. The current game stores party AP on saved members, while enemy AP and equipment activation bits share battle storage. Do not overload those bits. Keep saved maxima valid on every exit, including load, new game, and defeat. Test AI simulations, previews, and refunds. Guard the subtraction in healing and the equality checks in [battle.cpp](../src/battle.cpp). The current healing clamp could otherwise erase excess HP.
6. Show the bonus with a plus sign and amount on the hover panel. Verify the longest HP/AP pair, names, and choice prompts at 128×64. A player without a dose should see the existing flow.

**Why limit the draught?** In a rough sensitivity test with the standard pack and quest trio, adding 3 HP to Alden before each of Malrec and the dragon changed clears from **84 to 136 of 300**. Adding 1 AP instead yielded **86**. For the expanded trio those figures were **151, 190, and 156**. These are approximations using extra starting resources and a clamp at victory. Existing effects still used their original caps and equality checks, and the simulator spent the doses automatically at no gold cost. A player can aim tea at a particular signature user. Measure that before strengthening it. The carry limit controls repeated use against bosses.

**Price the boosts for specific moments.** At an initial trial price of 28 G per draught, the same 56 G buys one Potion and two Elixirs. Adding those ordinary supplies to the standard pack yielded **247/300** quest-trio clears, versus the estimated **136** with two draughts. At 24 G per tea, the same 48 G buys four Potions, which yielded **263/300** against **86** for two teas. The simulation prioritizes HP and never uses the tea to set up a planned combo. These results argue against a high price for rarity alone. Start playtests at **14 G and 12 G**, respectively, and ask whether a hero already at full resources would take one before a dangerous fight. At the revised prices, the 24–28 G budget also buys two Potions. Those yielded **193/300** clears for the quest trio. Even a single extra Potion gave **145/300**. Keep the drinks as ways to exceed a cap before one dangerous encounter. Test them with players who can deliberately choose the hero and timing before treating the prices as settled.

### Make recovery matter between fights

- Moon Shard raises capacity. Dawn Pendant adds one recovery per victory. A hero with 4 AP who spends 2 every fight can repeat that indefinitely with Dawn Pendant if each fight ends in victory. An ordinary hero starts successive fights at 4, 3, 2, then 1 AP. Check how early the pendant can be found and whether it makes every other relic feel redundant. Test it before considering an even stronger recovery relic.
- Hearth Ember plus Field Robe can return up to 4 HP to a wounded wearer and 1 to someone else after a qualifying win. Add Ferry Bead and Survivor's Ribbon on different members and successful formation can replace a Potion's 8 HP across the party. Preserve those positional rewards. Separate their acquisition and count actual healing lost to caps.
- Check whether one Ether at 18 G still has a purpose once late battles and AP recovery are common. A specific difference worth preserving is that Ether restores a depleted member while tea can exceed a full reserve.
- Avoid universal price inflation. Gold already comes from repeated battles, and a resting trip can be free. Specialty recipes, first samples, one-off purchases, and preparation choices give gold a purpose without punishing a player who needs another attempt.

## 10. Deliver and balance the same content together

Each release should add things worth noticing even for a player who never accepts a side quest. Keep the existing story route as the comparison for each release. Start with the [prioritized steps](#prioritized-implementation-order) and use these questions to decide what needs another pass.

| Release | Playable changes | What to look for on a walk through the world | Balance check |
|---|---|---|---|
| **A. Watch and quarry** | Inn, camp, and cart discoveries, The Chains Below, the Weigh House, carriers' hall, and 13 item sources. | Does someone following the road notice the unusual wheel? Can they understand the story of the prints without a conversation? | Compare gear, gold, and remaining HP at the tower and after the quarry. Keep the original route and rewards intact. |
| **B. People on the road** | Stonehaven trades, The Hungry Mirror, The Moon Hunt, Isolde, and nine item sources. | Can the player identify a changed room or route on the way back? Can they decline a job and still talk to the resident? | Compare a party that recruits Isolde with one that declines. Test dismissal, saved XP, and access to existing services. |
| **C. Water and orchard** | The Serpent of the Ford, The Briar Queen, The Bell of the Dead, two recruits, two outdoor puzzles, Knocking Spring, specialty drinks, and 17 item sources. | Can someone find the orchard from the meadow and the spring from the fountain? Can they recognize the result of their choice without opening the Journal? | Compare equal spending at ordinary and specialty shops. Measure healing across fights and check early access by the landslide bypass. |
| **D. Stonehaven and the coast** | The last four side quests, Maud, Old Muster, Shorelight, both custody follow-ups, and 13 item sources. | Does walking home reveal familiar places in a new light, even for someone who skipped all optional jobs? | Compare the direct route with the strongest gear combinations. Keep advanced combat trials off the main path. |

### Playtest routes and proposed acceptance targets

Start the discovery tests without markers or an explanation of where to go. Ask what the player noticed, what they chose to investigate, and what they remember afterward. Passing something by is fine. If everyone misses it, inspect the sightline from both directions before adding a prompt.

| Route | What the tester does | What success looks like |
|---|---|---|
| Story only | Follow the main objectives, decline every side quest, and ignore all new interiors, items, and services. | The original story reaches Venlor and the pie. No extra objective, shopping trip, dialog interruption, or grind is needed. |
| Challenge runs | Try solo, no equipment, no purchases, and no consumables as separate runs. Compare the same restrictions in the current build. | No new rule invalidates a run. Distinguish a difficult fight from a forced recruitment, purchase, item use, or progression block. Record existing difficulty separately. |
| Curious passerby | Examine the cart, listen to Hale, read a notice, and walk away. Keep a main quest tracked. | Each stop makes sense alone. The player can leave at once, keep the tracked objective, and come back later. |
| Wanderer | Follow scenery and rumors across several regions. Find a puzzle before meeting its associated resident. | The player can solve it, learn something in town, and receive the outcome once without repeating work. |
| Puzzle specialist | Visit the clocks, fish screens, spring, and early caves. Decline optional combat and recruitment. | Clues make sense without the relevant companion. Optional trials can be skipped, and every puzzle has a safe exit. |
| Completionist | Seek all 64 pieces, rotate party members, and try healing and AP combinations. | Equipment offers distinct choices, each unique item has a working source, and an optional advanced encounter still rewards positioning. |
| Return visit | Finish the story first. Revisit the roads with the bridge unfinished, a recruit away, or either custody outcome. | Delayed offers, shortcuts, local reactions, and one-time rewards work after saving, loading, and The World Remembers. |

Record any unrequested interruptions, lost objectives, repeated trips, or clues obscured by followers. For combat comparisons, record levels, gear, spending, supplies, rests, and retries. Test identical boards and levels first, then use the resources actually earned along each route. Check the weakest of Alden's 50 class pairs individually. A challenge run need not be as easy as a fully equipped run.

## 11. Implementation constraints and verification

- **Saved state.** The [flag ledger](game_logic.md#14-persistent-flag-ledger) uses all 304 bits in 38 bytes. The camp uses the last bit. Fenn and Hale use local visit state. The existing 52 ownership bits are already allocated. Extra world facts, recruit records, and stacked supplies still cost space. As an order-of-magnitude example, 40 extra quest facts, 16 puzzle facts, and eight more defeat bits add eight bytes. Ten enlarged recruitment records add 11 net bytes. Five new byte quantities add five. That example moves the 333-byte save toward 357 bytes before any other changes. Inventory sizes are asserted in [supplies.h](../src/supplies.h).
- **Identity and save compatibility.** Version 50 uses the saved byte count and a version check. The contiguous equipment region precedes defeat bits, and [enemy IDs](../src/npc_ids.h) start immediately after the resident range. The current [defeat capacity](../src/flags.h) is 55 and spawn 54 is the dragon. Reserve an appended defeat range and preserve previous mappings. Review the NPC boundary before adding Tessa, Maud, Nim, or Alys. An appended item ID alone can shift later flags. Decide migration or an explicit development reset before changing the layout. Test old records and previously open keeps.
- **Quest and dialog integration.** Append stable quest IDs, register their headers, and derive status, markers, and consistency checks from facts using the [quest guide](quest_programming.md). Preserve Edda, Odile, Pell, Iven, Sella, and Bram's existing story dialog priority. Offer secondary topics after critical lines. Put player-facing words in the dialog scripts and add final accepted rules to [game logic](game_logic.md) and history to the [world bible](world_bible.md). Reconcile the midgame source sentence and the incomplete aggregate reward table then.
- **People and places.** The eight live actor slots also serve enemies and movable objects. Spread work between interiors and street corners. Check peak occupancy with three followers, full NPC activity, and a puzzle in view. Use the [authoring guide](content_authoring.md), [map conventions](../assets/maps/AUTHORING.md), and local puzzle debug starts. Test entering backwards, abandoning every configuration, resetting, taking rewards twice, full inventory, and returning with different companions.
- **Performance.** The inspected local release artifact reports 822 static bytes including 333 saved, and a complete 254-byte stack bound. QA has 830 static and a 256-byte bound. The project limits are 1,024 static and 256 stack. A previous local device verification recorded 319,739 of 320,000 cycles in the rubbing scene and 306,035 on the Stonehaven gate road with followers. Those are existing artifacts, not new device measurements. Avoid global work per frame, deep dialog call chains, and new scratch arrays on the stack. Measure after linking each batch.
- **Regression checks.** The original baseline passed all 34 CTests. The Tiled pipeline took 10.70 seconds in the parallel run and 8.51 seconds alone against a 10-second target. Keep game rules and exhaustive puzzle checks native. Reserve device time for the busiest new sequence, maximum inventory, hot actor sites, and save behavior on both interpreters. Preserve the integration target's 30-second limit. For A1 and A2 the rebuilt game retains a 333-byte save and a complete 254-byte stack bound. The story suite checks walking past, deliberate inspection, local responses, loading, and recruitment. The proposed adventures still need playtesting.

## Recommended first playable review

Ask a player to find the watchtower. Watch what they stop for. If they inspect the footprints, let them decide whether to ask Garrick about them. When they reach the quarry, see whether the crooked cart leads them to the hoist. Someone who spends a minute with Hale and moves on should come away with a story of their own.

Once A3 is playable, follow the lift rescue to the reunion and return through the carriers' hall. Check what changed in town and what the player now recognizes on the road. Finally, walk the direct route without touching any of it. The quickest trip should still be quick.
