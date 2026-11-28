#ifndef LOGIC_AREA_RITUAL_H
#define LOGIC_AREA_RITUAL_H

#include "npc_content.h"
#include "npc_policy.h"

// The ritual chamber, where the opening cutscene plays. The map holds only the markers that the
// scene uses: no handler, actor or passage leads there.

#ifndef RPG_NPC_POLICY_HEADER
template <> struct NpcPolicy<NPC_HOODED_FIGURE> : AtOneOf<NO_LOCATION> {};
#endif

// A named speaker without a map actor or conversation. The definition's sprite row is the one the
// figure wears in the opening cutscene.
template <> struct NpcContent<NPC_HOODED_FIGURE> {
    static constexpr auto name = F("Hooded Figure");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 0, 0, 31, false};

    static void talk() {}
};

#endif
