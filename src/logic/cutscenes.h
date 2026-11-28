#ifndef LOGIC_CUTSCENES_H
#define LOGIC_CUTSCENES_H

// The scripts of the cutscenes, one function and one file each. cutscene_play runs them, and
// story_cutscene_due says when. cutscene.h documents the calls that a script makes.

// The opening of a new game, before the first exploration: a hooded figure calls creatures into
// the world.
void cutscene_opening();

#endif
