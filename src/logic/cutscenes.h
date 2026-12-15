#ifndef LOGIC_CUTSCENES_H
#define LOGIC_CUTSCENES_H

// The scripts of the cutscenes, one function and one file each. cutscene_play runs them, and
// story_cutscene_due says when. cutscene.h documents the calls that a script makes.

// The opening of a new game, before the first exploration: a hooded figure calls creatures into
// the world.
bool cutscene_opening();
// The map has been read. Malrec makes another attempt at a dragon.
bool cutscene_crossing();
bool cutscene_giant();
bool cutscene_madness();
bool cutscene_king_slime();
bool cutscene_breakout();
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

// The Serpent of the Ford (quests/serpent_ford.h): the ferryman waves from his rock while his boat
// turns in the reeds, a coil slips off the stones and under the boat, and a snake and a slime come
// ashore on either side of the traveler. Their fight follows the scene.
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

#endif
