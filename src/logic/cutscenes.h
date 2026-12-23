#ifndef LOGIC_CUTSCENES_H
#define LOGIC_CUTSCENES_H

// The scripts of the cutscenes, one function and one file each. cutscene_play runs them, and
// story_cutscene_due says when. cutscene.h documents the calls that a script makes.

// The opening of a new game, before the first exploration: a hooded figure calls creatures into
// the world.
bool cutscene_opening();
bool cutscene_rat_rampage();
bool cutscene_seal_arrival();
bool cutscene_crossing_after();
bool cutscene_crossing();
bool cutscene_giant();
bool cutscene_madness();
bool cutscene_king_slime();
bool cutscene_breakout();
// The map has been read. Malrec makes another attempt at a dragon.
bool cutscene_slime_again();
bool cutscene_bridge();

// The first burn flashes at the mine. At the ruin a slime comes through.
bool cutscene_mark(bool ruin);

// The traveler steps onto a burned mark with the paper in hand and takes the rubbing. The same
// scene serves the four marks of Rubbings (quests/rubbings.h).
bool cutscene_rubbing();

// Ulf forges the Iron Fang of Cold Iron at the smithy's anvil.
bool cutscene_forging();

// Brother Anselm takes the copies that he has read to the abbot, at the end of Rubbings.
bool cutscene_copies_taken();

// The Chains Below (quests/chains_below.h): the cage that lowers the traveler to the goblins who
// hold Hale's sister, or, once they are beaten, frees her and takes her up to Hale.
bool cutscene_chains(bool reunion);

// The Hungry Mirror (quests/hungry_mirror.h): the girl in the glass steps out into the abandoned
// house, hands back the sandwich that she took, apologizes and fades.
bool cutscene_mirror();

// The Moon Hunt (quests/moon_hunt.h): the trader shouts prices from the roof of his wagon while
// two wolves circle it, and the traveler walks up. The wolves' fight follows the scene.
bool cutscene_moon_hunt();

// The One That Got Away (quests/serpent_ford.h). Something takes Hamlin's rod under the bridge;
// Piers shows the traveler where it stuck; and pulling it free brings up a snake and a slime,
// whose fight follows the last scene.
bool cutscene_ford_bite();
bool cutscene_ford_witness();
bool cutscene_ford();

// The Briar Queen (quests/briar_queen.h): the traveler walks into the orchard, a giant spider
// drops from the branches and two mushrooms come up beside it. Their fight follows the scene.
bool cutscene_briar();

// The Bell of the Dead (quests/bell_of_the_dead.h): the ground heaves at the oldest grave and a
// knight's ghost rises with a bell above its head, Brother Ambrose reads why from the burial book,
// and the knight's honor guard marches in late. Their fight follows the scene.
bool cutscene_bell();

// The knight's farewell, after his honor guard has fallen: a salute, and he drifts away with his
// bell.
bool cutscene_bell_farewell();

// The Black Knight (quests/black_knight.h): the armor in the gatehouse armory steps out of its
// stand, bows and draws its sword, and the bout follows the scene. After the armor falls, its visor
// lifts to a wisp of blue fire, and Maud files the matter.
bool cutscene_knight();
bool cutscene_knight_down();

// The Stolen Hour (quests/stolen_hour.h): the bakery stopped in the middle of a word, with an imp
// that runs out with the clockmaker's hourglass; the clockmaker's wall of clocks shaken, and the
// imp and its cousin fallen out; and the bakery started again.
bool cutscene_hour();
bool cutscene_hour_fight();
bool cutscene_hour_restored();

// The Ghost Ship (quests/ghost_ship.h): the fog closes in on the headland shore and a ghost
// captain's crew comes out of it; and the crew's farewell, after their fight.
bool cutscene_ship();
bool cutscene_ship_farewell();

// The Wizard's Familiar (quests/wizards_familiar.h): Malrec's rat sneezes and bolts from his place
// of custody; in Eliza's bedroom it sneezes again and two giant rats appear, and their fight
// follows; and after the fight the rat curls up on its nest.
bool cutscene_familiar_escape();
bool cutscene_familiar_nest();
bool cutscene_familiar_after();

// Malrec's practice sessions (game logic 6.4): he tries for a dragon, something else happens, and
// the rest of the spell brings the beaten creatures back around the burned marks outdoors.
bool cutscene_practice();

// The Vanishing Act (quests/vanishing_act.h): the weaver's house, with a scarecrow at the loom; the
// showman and the weaver in the western field; his old act, as it was played; the weaver found and
// lost again; the town on the fair green; and the end of the show.
bool cutscene_rose_house();
bool cutscene_rose_field();
bool cutscene_rose_act();
bool cutscene_rose_agnes();
bool cutscene_rose_finale();
bool cutscene_rose_after();

// The Unbeatable Sir Bertram (quests/unbeatable.h): his story at the inn, and the news that ends
// it; how he really fared at whichever of his three sites the traveler stands in; his sister on the
// shore; the Beast and his coat; the Beast and his plaque; and the true version, at the inn.
bool cutscene_bertram_tale();
bool cutscene_bertram_fall();
bool cutscene_bertram_lunch();
bool cutscene_bertram_verse();
bool cutscene_bertram_story();
bool cutscene_bertram_truth();
// The Backward Burglar (quests/backward_burglar.h): the night visit to Voss; the watch that sees
// nothing; the sack of meat at the handcart, and what Bess says after it; the strongroom in the
// flood winter; Osbert paying for his burglar, and caught; and his rounds with a wheelbarrow.
bool cutscene_burglar_visit();
bool cutscene_burglar_watch();
bool cutscene_burglar_dinner();
bool cutscene_burglar_cart();
bool cutscene_burglar_flood();
bool cutscene_burglar_paid();
bool cutscene_burglar_caught();
bool cutscene_burglar_rounds();

#endif
