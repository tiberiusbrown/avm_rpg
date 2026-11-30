#ifndef QUEST_MARKERS_H
#define QUEST_MARKERS_H

#include "npc.h"
#include "quest.h"

// A marker at an actor: at `POS`, its authored site, or on the tile it has walked to while it is
// present in the player's area.
template <TilePos POS> bool quest_actor_marker(NPC_ID id, uint8_t area, TilePos& out) {
    if(!quest_fixed_marker<POS>(area, out))
        return false;
    if(game.area == area)
        if(Npc const* actor = npc_find(id)) {
            out.x = (uint8_t)((actor->actor.x + FOOT_CENTER_X) >> TILE_SHIFT);
            out.y = (uint8_t)((actor->actor.y + FOOT_CENTER_Y) >> TILE_SHIFT);
        }
    return true;
}

// Each later fact of a story requires the earlier one.
inline bool quest_follows(FLAG later, FLAG earlier) {
    return !game.get_flag(later) || game.get_flag(earlier);
}

#endif
