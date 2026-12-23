#ifndef LOGIC_AREA_STONEHAVEN_H
#define LOGIC_AREA_STONEHAVEN_H

#include "area_village.h" // The Keeper content.
#include "enemy_spawn.h"
#include "gatehouse.h"
#include "stolen_hour.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "quests/reader_of_marks.h"
#include "quests/rubbings.h"
#include "veteran.h"

// Stonehaven's people: the smith behind the counter of the smithy, who asks the traveler for cold
// iron (quests/cold_iron.h), the veteran in his rooms, who fights a duel and may join the party
// (veteran.h), and the archivist in the Archive, who sends the traveler to copy
// the burned marks (quests/rubbings.h), and the townspeople of the streets, who send a traveler
// asking about the marks to Odile or to Edda (quests/reader_of_marks.h), and the cooper, the
// apothecary and the scholar, each in a room of their own. The insides of the town's buildings
// share one map, whose doors are among the house links in area_village.h.

#ifndef RPG_NPC_POLICY_HEADER
template <> struct NpcPolicy<NPC_ULF> : AtOneOf<positions::UlfForge> {};

// The two of them sit behind the barrels in the west street (quests/backward_burglar.h).
inline bool burglar_watch_kept() {
    return game.get_flag(FLAG_BURGLAR_PLAN) && !game.get_flag(FLAG_BURGLAR_WATCHED);
}

// A veteran who has joined the party is never cast, so Voss is in his rooms only while he is out of
// it.
template <>
struct NpcPolicy<NPC_VOSS>
    : AtOneOf<positions::VossQuarters, When<positions::VossWatch, burglar_watch_kept>> {};

template <>
struct NpcPolicy<NPC_IVEN>
    : AtOneOf<positions::IvenOffice, When<positions::IvenWatch, burglar_watch_kept>> {};

inline bool edda_at_bridge() {
    return game.get_flag(FLAG_GIANT_DEFEATED) && !game.get_flag(FLAG_EDDA_PLAN);
}

template <> struct NpcPolicy<NPC_EDDA>
    : AtOneOf<positions::EddaTable, When<positions::EddaBridge, edda_at_bridge>> {};

// The townspeople keep to their streets: each belongs to the start of a short stretch of road.
template <> struct NpcPolicy<NPC_JOSS> : AtOneOf<positions::JossRoad> {};

// Hesper keeps to the street until the giant is beaten, and is in her bakery after that
// (quests/stolen_hour.h).
template <>
struct NpcPolicy<NPC_HESPER>
    : AtOneOf<positions::HesperStreet, When<positions::HesperBakery, stonehaven_doors_open>> {};

template <> struct NpcPolicy<NPC_LOWEN> : AtOneOf<positions::LowenStreet> {};

template <> struct NpcPolicy<NPC_PELL> : AtOneOf<positions::PellStreet> {};

// Dara takes the gate hall from Maud once the armor is beaten (quests/black_knight.h).
template <>
struct NpcPolicy<NPC_DARA> : AtOneOf<positions::DaraBank, When<positions::DaraGate, dara_at_gate>> {
};

template <> struct NpcPolicy<NPC_CORIN> : AtOneOf<positions::CorinBank> {};

// The trades keep to their rooms: the cooper at his barrels, the apothecary behind her counter and
// the scholar beside his desk.
template <> struct NpcPolicy<NPC_NIM> : AtOneOf<positions::NimBench> {};

template <> struct NpcPolicy<NPC_ALYS> : AtOneOf<positions::AlysPost> {};

template <> struct NpcPolicy<NPC_ORRIN> : AtOneOf<positions::OrrinDesk> {};

template <> struct NpcPolicy<NPC_GRETA> : AtOneOf<positions::GretaPost> {};
#endif

// Ulf stands behind the smithy's counter, and turns to whoever speaks.
template <> struct NpcContent<NPC_ULF> : Keeper<6> {
    static constexpr auto name = F("Ulf");

    static void talk() {
        story_talk(NPC_ULF);
    }
};

// Greta stands behind the counter of the inn.
template <> struct NpcContent<NPC_GRETA> : Keeper<14> {
    static constexpr auto name = F("Greta");

    static void talk() {
        stonehaven_inn_serve();
    }
};

// Voss holds his ground, and walks with the party once he has joined.
template <> struct NpcContent<NPC_VOSS> {
    static constexpr auto name = F("Voss");
    static constexpr NpcDefinition PROGMEM definition{NPC_STAND, SOUTH, 2, 0, 0,    0,
                                                      0,         3,     0, 4, true, NPC_BODY_FIXED};

    static void talk() {
        story_talk(NPC_VOSS);
    }
};

template <> struct NpcContent<NPC_IVEN> : Resident<NPC_IVEN, 2> {
    static constexpr auto name = F("Iven");

    static void talk() {
        stonehaven_iven();
    }
};

// Edda stands in the Archive beside the writing desk, clear of the aisle to the archway.
template <> struct NpcContent<NPC_EDDA> {
    static constexpr auto name = F("Edda");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 2, 0, 0, 0, 0, 3, 0, 15, true, NPC_BODY_FIXED};

    static void talk() {
        if(game.get_flag(FLAG_GIANT_DEFEATED) && !game.get_flag(FLAG_EDDA_PLAN))
            crossing::edda();
        else if(game.get_flag(FLAG_FALLEN_REPORTED))
            stonehaven_edda();
        else
            story_talk(NPC_EDDA);
    }
};

// A townsperson wanders a short stretch of road about their site, and tells a stranger who asks
// about the burned marks whom to ask (quests/reader_of_marks.h). A wanderer's leash is in pixels. A
// wanderer, unlike a looping route, leaves the pool once the traveler has gone on: a route that
// never completes pins its actor in the pool wherever the traveler is. The people are sprite rows
// and faces that the village already uses, so no new art is needed.
template <NPC_ID ID, uint8_t ROW, uint8_t LEASH_X, uint8_t LEASH_Y>
struct Townsperson : Resident<ID, ROW, NPC_WANDER, LEASH_X, LEASH_Y> {
    static void talk() {
        reader_of_marks_talk(ID);
    }
};

template <> struct NpcContent<NPC_JOSS> : Townsperson<NPC_JOSS, 7, 0, 16> {
    static constexpr auto name = F("Joss");
};

// Hesper stands where she is put, on the street and at her oven, so that she can stand caught in
// the middle of a word.
template <> struct NpcContent<NPC_HESPER> : Resident<NPC_HESPER, 12> {
    static constexpr auto name = F("Hesper");

    static void talk() {
        hour_hesper_talk();
    }
};

// Lowen has heard about Tessa's orchard in the east meadow (quests/briar_queen.h).
template <> struct NpcContent<NPC_LOWEN> : Townsperson<NPC_LOWEN, 3, 16, 0> {
    static constexpr auto name = F("Lowen");

    static void talk() {
        briar_lowen_talk();
        burglar_rumor(NPC_LOWEN);
    }
};

template <> struct NpcContent<NPC_PELL> : Townsperson<NPC_PELL, 1, 16, 0> {
    static constexpr auto name = F("Pell");

    static void talk() {
        if(game.get_flag(FLAG_GIANT_DEFEATED))
            ship_pell_talk();
        else if(game.get_flag(FLAG_SEAL_MAP_READ))
            dialog::shorter_road::pell();
        else
            reader_of_marks_talk(NPC_PELL);
        burglar_rumor(NPC_PELL);
    }
};

template <> struct NpcContent<NPC_DARA> : Townsperson<NPC_DARA, 13, 0, 16> {
    static constexpr auto name = F("Dara");

    static void talk() {
        if(!black_knight_dara_talk())
            reader_of_marks_talk(NPC_DARA);
    }
};

template <> struct NpcContent<NPC_CORIN> : Townsperson<NPC_CORIN, 10, 0, 16> {
    static constexpr auto name = F("Corin");

    static void talk() {
        hour_corin_talk();
    }
};

// The cooper, the apothecary and the scholar have a few words and no errand. Nim and Orrin hold
// their ground in their rooms (village_services.cpp), and Alys serves from behind her counter,
// whose cells ask her to (`apothecary_counter`).
template <> struct NpcContent<NPC_NIM> : Resident<NPC_NIM, 1> {
    static constexpr auto name = F("Nim");
};

template <> struct NpcContent<NPC_ALYS> : Keeper<8> {
    static constexpr auto name = F("Alys");

    static void talk() {
        apothecary_serve();
    }
};

template <> struct NpcContent<NPC_ORRIN> : Resident<NPC_ORRIN, 7> {
    static constexpr auto name = F("Orrin");
};

namespace handler_impl {

// The notice on the Town Hall's council table names the Archive to a traveler who reads it.
template <TilePos POS> void read_town_notice(Dialog<POS>) {
    if(player_just_interacted<POS>())
        reader_of_marks_read_notice();
}

} // namespace handler_impl

// The duel is fought on a house's board, and its hooks speak for Voss once the world is back. The
// veteran never stands in the world as an enemy: his talk starts the duel with encounter_contact.
inline constexpr BattleEncounter PROGMEM BATTLE_DUEL_VOSS =
    battle_duel(BATTLEFIELDS_HOUSE, ENEMY_VETERAN);

struct VossDuelHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    static void after_victory() {
        veteran_duel_won();
    }

    static void after_loss() {
        veteran_duel_lost();
    }
};

// A ghost and a skeleton come through the broken ring of the mark in the meadow north of the town
// once the traveler has taken up Rubbings, and wander about it.
inline constexpr BattleEncounter PROGMEM BATTLE_EAST_MARK =
    battle_encounter(ENEMY_GHOST, ENEMY_SKELETON);

struct MarkCreatureHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_RUBBINGS_STARTED);
    }
};

using StonehavenEnemies =
    TypeList<EnemySpawn<positions::VossQuarters, &BATTLE_DUEL_VOSS, 4, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, VossDuelHooks>,
             EnemySpawn<positions::EastMarkCreatures, &BATTLE_EAST_MARK, 27, ENEMY_WANDER,
                        SPEED_NORMAL, 0, RESPAWN_NEVER, MarkCreatureHooks>>;

#endif
