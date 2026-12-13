#ifndef LOGIC_AREA_RITUAL_H
#define LOGIC_AREA_RITUAL_H

#include "npc_content.h"
#include "npc_policy.h"

#include "madness.h"

#ifndef RPG_NPC_POLICY_HEADER
inline bool summoning_at_venlor() {
    return game.get_flag(FLAG_CELLS_CLEAR) && !game.get_flag(FLAG_DRAGON_BEATEN);
}

inline bool serving_abbey() {
    return game.get_flag(FLAG_ABBEY_CUSTODY);
}

inline bool serving_keep() {
    return game.get_flag(FLAG_CIRCLE_BROKEN) && !serving_abbey();
}

template <>
struct NpcPolicy<NPC_HOODED_FIGURE>
    : AtOneOf<NO_LOCATION, When<positions::RitualCircle, summoning_at_venlor>,
              When<positions::MalrecAbbey, serving_abbey>,
              When<positions::MalrecCell, serving_keep>> {};
#endif

// The same hooded figure as in the opening.
template <> struct NpcContent<NPC_HOODED_FIGURE> {
    static constexpr auto name = F("Malrec");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 3, 0, 31, true, NPC_BODY_FIXED};

    static void talk() {
        if(game.area == AREA_RITUAL)
            madness::circle();
        else
            madness::visit();
    }
};

#endif
