#ifndef LOGIC_AREA_ABBEY_H
#define LOGIC_AREA_ABBEY_H

#include "area_village.h" // The Resident content.
#include "container_rewards.h"
#include "dialog.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "story.h"

// The abbey in the southwest of the outdoor map, and the brothers who live there. The insides of
// its buildings share one map, whose doors are among the house links in area_village.h. The
// brothers hold their ground, as the village's residents do, so none of them may be able to close a
// way.

// Wilfrid, from the abbey that was sent a knight's funeral invitation, has the infirmary once the
// traveler has quieted the bell (quests/bell_of_the_dead.h).
inline bool bell_reported() {
    return game.get_flag(FLAG_BELL_REPORTED);
}

#ifndef RPG_NPC_POLICY_HEADER
template <> struct NpcPolicy<NPC_OSWIN> : AtOneOf<positions::OswinChurchDoor> {};

template <> struct NpcPolicy<NPC_PERRIN> : AtOneOf<positions::PerrinCourt> {};

template <> struct NpcPolicy<NPC_HOLLIS> : AtOneOf<positions::HollisGarden> {};

template <> struct NpcPolicy<NPC_WENDEL> : AtOneOf<positions::WendelHives> {};

template <> struct NpcPolicy<NPC_COLM> : AtOneOf<positions::ColmKitchen> {};

template <> struct NpcPolicy<NPC_AMBROSE> : AtOneOf<positions::AmbroseGraves> {};

// Linus walks the road north of the court by turns: this many frames at one end, then the other.
inline constexpr uint16_t LINUS_TURN = 2048;

inline bool linus_at_east_end() {
    return game.ticks & LINUS_TURN;
}

template <>
struct NpcPolicy<NPC_LINUS>
    : AtOneOf<positions::LinusWestWalk, When<positions::LinusEastWalk, linus_at_east_end>> {};

template <> struct NpcPolicy<NPC_BENET> : AtOneOf<positions::BenetHomes> {};

template <> struct NpcPolicy<NPC_SIMEON> : AtOneOf<positions::SimeonAltar> {};

template <> struct NpcPolicy<NPC_MATTHIAS> : AtOneOf<positions::MatthiasPews> {};

template <> struct NpcPolicy<NPC_ODO> : AtOneOf<positions::OdoBellRope> {};

template <> struct NpcPolicy<NPC_GILBERT> : AtOneOf<positions::GilbertTable> {};

template <> struct NpcPolicy<NPC_HUGH> : AtOneOf<positions::HughKitchen> {};

template <> struct NpcPolicy<NPC_FABIAN> : AtOneOf<positions::FabianDormitory> {};

template <> struct NpcPolicy<NPC_ANSELM> : AtOneOf<positions::AnselmDesk> {};

template <> struct NpcPolicy<NPC_BEDE> : AtOneOf<positions::BedeShelves> {};

template <> struct NpcPolicy<NPC_CUTHBERT> : AtOneOf<positions::CuthbertInfirmary> {};

template <> struct NpcPolicy<NPC_JEROME> : AtOneOf<positions::JeromeWorkshop> {};

template <>
struct NpcPolicy<NPC_WILFRID>
    : AtOneOf<NO_LOCATION, When<positions::WilfridCabinet, bell_reported>> {};
#endif

// A brother who stands facing what he attends to.
template <NPC_ID ID, uint8_t ROW, DIRECTION FACING> struct Watcher {
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, FACING, 2, 0, 0, 0, 0, 3, 0, ROW, true, NPC_BODY_FIXED};

    static void talk() {
        village_talk(ID);
    }
};

template <> struct NpcContent<NPC_OSWIN> : Resident<NPC_OSWIN, 36> {
    static constexpr auto name = F("Abbot Oswin");
};

// Perrin watches the fountain.
template <> struct NpcContent<NPC_PERRIN> : Watcher<NPC_PERRIN, 34, WEST> {
    static constexpr auto name = F("Brother Perrin");
};

// Hollis paces the grass between two beds.
template <> struct NpcContent<NPC_HOLLIS> : Resident<NPC_HOLLIS, 35, NPC_WANDER, 32, 0> {
    static constexpr auto name = F("Brother Hollis");
};

template <> struct NpcContent<NPC_WENDEL> : Resident<NPC_WENDEL, 37, NPC_WANDER, 16, 16> {
    static constexpr auto name = F("Brother Wendel");
};

template <> struct NpcContent<NPC_COLM> : Resident<NPC_COLM, 34> {
    static constexpr auto name = F("Brother Colm");
};

// Ambrose watches over the graves.
template <> struct NpcContent<NPC_AMBROSE> : Watcher<NPC_AMBROSE, 36, NORTH> {
    static constexpr auto name = F("Brother Ambrose");
};

template <> struct NpcContent<NPC_LINUS> : Resident<NPC_LINUS, 35, NPC_WANDER, 16, 0> {
    static constexpr auto name = F("Brother Linus");
};

template <> struct NpcContent<NPC_BENET> : Resident<NPC_BENET, 37, NPC_WANDER, 24, 8> {
    static constexpr auto name = F("Brother Benet");
};

// Simeon faces the altar.
template <> struct NpcContent<NPC_SIMEON> : Watcher<NPC_SIMEON, 36, NORTH> {
    static constexpr auto name = F("Brother Simeon");
};

template <> struct NpcContent<NPC_MATTHIAS> : Watcher<NPC_MATTHIAS, 37, NORTH> {
    static constexpr auto name = F("Brother Matthias");
};

// Odo stands under the bell rope.
template <> struct NpcContent<NPC_ODO> : Watcher<NPC_ODO, 34, NORTH> {
    static constexpr auto name = F("Brother Odo");
};

// Gilbert stands at the end of the table, out of the way.
template <> struct NpcContent<NPC_GILBERT> : Watcher<NPC_GILBERT, 37, WEST> {
    static constexpr auto name = F("Brother Gilbert");
};

template <> struct NpcContent<NPC_HUGH> : Resident<NPC_HUGH, 34, NPC_WANDER, 16, 0> {
    static constexpr auto name = F("Brother Hugh");
};

template <> struct NpcContent<NPC_FABIAN> : Resident<NPC_FABIAN, 35, NPC_WANDER, 16, 0> {
    static constexpr auto name = F("Brother Fabian");
};

// Anselm reads the copies that a traveler on Rubbings (quests/rubbings.h) brings from Stonehaven.
template <> struct NpcContent<NPC_ANSELM> : Watcher<NPC_ANSELM, 36, NORTH> {
    static constexpr auto name = F("Brother Anselm");

    static void talk() {
        story_talk(NPC_ANSELM);
    }
};

template <> struct NpcContent<NPC_BEDE> : Resident<NPC_BEDE, 35, NPC_WANDER, 16, 0> {
    static constexpr auto name = F("Brother Bede");
};

// Cuthbert stands at the foot of a sickbed. He has a row of his own, because he may join the party
// (quests/bell_of_the_dead.cpp).
template <> struct NpcContent<NPC_CUTHBERT> : Watcher<NPC_CUTHBERT, CUTHBERT_ROW, NORTH> {
    static constexpr auto name = F("Brother Cuthbert");
};

// Jerome stirs the cauldron behind the workshop's table, and serves from it.
template <> struct NpcContent<NPC_JEROME> : Keeper<35> {
    static constexpr auto name = F("Brother Jerome");

    static void talk() {
        workshop_serve();
    }
};

// Wilfrid stands in the nook beside the infirmary's cabinet.
template <> struct NpcContent<NPC_WILFRID> : Watcher<NPC_WILFRID, 34, SOUTH> {
    static constexpr auto name = F("Brother Wilfrid");
};

namespace handler_impl {

// Facing the workshop's table and pressing A asks its keeper to serve.
template <TilePos POS> void workshop_counter(Dialog<POS>) {
    if(player_just_interacted<POS>())
        workshop_serve();
}

// The nearest bed of the guest house has a muddy pillow on it, and a pair of boots under it. Fabian
// remarks on them, for as long as the traveler stays in the abbey's buildings.
template <TilePos POS> void guest_pillow(Dialog<POS>) {
    if(!player_just_interacted<POS>())
        return;
    if(dialog::bell_of_the_dead::pillow()) {
        game.transient_bits.set_flag(ABBEY_BIT_PILLOW);
        dialog::bell_of_the_dead::pillow_lifted();
    } else {
        dialog::bell_of_the_dead::pillow_left();
    }
}

// The other bed of the guest house is made up for travelers.
template <TilePos POS> void guest_bed(Dialog<POS>) {
    if(player_just_interacted<POS>())
        guest_sleep();
}

// A parcel lies on the workshop bench, left for the next dry traveler.
template <> struct FindReward<positions::WorkshopBench> : ItemFind<ITEM_FIELD_ROBE> {
    static constexpr auto MESSAGE = dialog::finds::field_robe_found();
    static constexpr auto EMPTY = dialog::finds::field_robe_empty();
};

} // namespace handler_impl

#endif
