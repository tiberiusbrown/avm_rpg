#ifndef LOGIC_AREA_ABBEY_H
#define LOGIC_AREA_ABBEY_H

#include "area_village.h" // The Resident content.
#include "npc_content.h"
#include "npc_policy.h"

// The abbey in the southwest of the outdoor map, and the brothers who live there. The insides of
// its buildings share one map, whose doors are among the house links in area_village.h. The
// brothers hold their ground, as the village's residents do, so none of them may be able to close a
// way.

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

// Cuthbert stands at the foot of a sickbed.
template <> struct NpcContent<NPC_CUTHBERT> : Watcher<NPC_CUTHBERT, 37, NORTH> {
    static constexpr auto name = F("Brother Cuthbert");
};

#endif
