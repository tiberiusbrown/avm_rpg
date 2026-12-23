#pragma once

#include "npc_policy.h"

// The game's characters have no place in a fixture cast.
template <> struct NpcPolicy<NPC_ELIZA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BRAM> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ALDEN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BOULDER_A> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BOULDER_B> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BOULDER_C> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BOULDER_D> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_HOODED_FIGURE> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_LIGHTS_OUT_CAVE_BOULDER> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_MAREN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_CORWIN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ISOLDE> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_FENN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ODILE> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_TILDA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ROOK> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_WILLA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_HAMLIN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_PETRA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ABANDONED_HOUSE_DRESSER> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_GARRICK> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BRENNA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_TOBIN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_HALE> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_NESSA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_JORY> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_OSWIN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_PERRIN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_HOLLIS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_WENDEL> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_COLM> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_AMBROSE> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_LINUS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BENET> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_SIMEON> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_MATTHIAS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ODO> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_GILBERT> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_HUGH> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_FABIAN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ANSELM> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BEDE> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_CUTHBERT> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ULF> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_VOSS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_EDDA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_JOSS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_HESPER> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_LOWEN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_PELL> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_DARA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_CORIN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_TAMSIN> : AtOneOf<NO_LOCATION> {};
template <> struct NpcPolicy<NPC_SELLA> : AtOneOf<NO_LOCATION> {};
template <> struct NpcPolicy<NPC_IVEN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_MARIT> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_NIM> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ALYS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_ORRIN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_MIRRA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_DUNN> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_PIERS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_TESSA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_JEROME> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_WILFRID> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_MAUD> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_GRETA> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_MOON_WOLF_NORTH> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_MOON_WOLF_SOUTH> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_AGNES> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_PETTIFER> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BERTRAM> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_LINNET> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BESS> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_OSBERT> : AtOneOf<NO_LOCATION> {};
