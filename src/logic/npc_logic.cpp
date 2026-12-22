#include "npc_logic.h"

#include "handlers.h"
#include "npc_content.h"
#include "story.h"
// Test fixtures add characters of their own.
#ifdef RPG_NPC_CONTENT_HEADER
#include RPG_NPC_CONTENT_HEADER
#endif

using EssentialContent = NpcContentCatalog<std::make_index_sequence<NPC_ID_LIMIT - 1>>;

// A rat that is cast again after the traveler has chosen how to fight resumes the chase, Garrick,
// cast on the way to the ruin, sets out for it again, and Nessa, cast by the bridge, stands there.
void npc_on_activate(Npc& npc) {
    if(npc.id == NPC_GIANT_RAT && game.get_flag(FLAG_MENU_PARTY))
        npc_start_pursuit(npc.id);
    if(npc.id == NPC_GARRICK && game.get_flag(FLAG_GARRICK_LEADING) &&
       !game.get_flag(FLAG_GARRICK_AT_RUINS))
        npc_follow_route(npc.id, routes::GarrickToRuins);
    if(npc.id == NPC_NESSA && nessa_waiting_by_road()) {
        npc.behavior = NPC_STAND;
        npc.actor.facing = WEST;
    }
}

// At the end of a walk Bram turns to the road and Garrick, back from the ruin, to Bram. Garrick's
// arrival at the ruin goes to the story. Nessa turns to the road by the bridge, and back at the
// barn takes up pacing again. Linus potters about whichever end of the path they have reached.
void npc_on_event(Npc& npc, NPC_EVENT event) {
    if(npc.id == NPC_NESSA && event == NPC_EVENT_TARGET_REACHED) {
        if(nessa_waiting_by_road())
            npc.actor.facing = WEST;
        else
            npc.behavior = NPC_WANDER;
    }
    if(npc.id == NPC_LINUS && event == NPC_EVENT_TARGET_REACHED)
        npc.behavior = NPC_WANDER;
    if((npc.id == NPC_MOON_WOLF_NORTH || npc.id == NPC_MOON_WOLF_SOUTH) &&
       event == NPC_EVENT_BUMPED)
        story_moon_wolf_run_into();
    if(event != NPC_EVENT_ROUTE_COMPLETED)
        return;
    if(npc.route == routes::BramStepsAside)
        npc.actor.facing = WEST;
    else if(npc.route == routes::GarrickToBridge)
        npc.actor.facing = EAST;
    else if(npc.route == routes::GarrickToRuins)
        story_garrick_arrived();
}

void npc_on_retire(Npc const&, NPC_RETIRE_REASON) {}

static NPC_ID pending_talk = NPC_NONE;

void npc_logic_restore() {
    pending_talk = NPC_NONE;
}

// Talking only records the request. Blocking dialog runs later in npc_dialog().

void npc_talk(NPC_ID id) {
    pending_talk = id;
}

void npc_dialog() {
    NPC_ID id = pending_talk;
    pending_talk = NPC_NONE;
    EssentialContent::talk(id);
}
