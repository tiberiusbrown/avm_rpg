#ifndef LOGIC_AREA_VILLAGE_H
#define LOGIC_AREA_VILLAGE_H

#include "dialog.h"
#include "encounter.h"
#include "enemy_spawn.h"
#include "inscription_shrine.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "story.h"
#include "tile_ids.h"
#include "mechanisms.h"
#include "area_ids.h"
#include "npc_routes.h"
#include "village_services.h"
#include "madness.h"
#include "overlay.h"

// The outdoor area and the village houses: the village, the forest clearing west of it, and the
// houses, with the shop, the inn and the abandoned house among them. The outdoor map goes on south
// of the river; Garrick, and the creatures there, are in south_road.h.

// The giant rat in Eliza's bedroom is the first enemy of the catalog.
inline constexpr BattleEncounter PROGMEM BATTLE_GIANT_RAT =
    battle_encounter(BATTLEFIELDS_HOUSE, ENEMY_GIANT_RAT);
inline constexpr NPC_ID NPC_GIANT_RAT = (NPC_ID)NPC_ENEMY_FIRST;
// The giant bat by the old mine and the giant rat that came with it fight as one group.
inline constexpr BattleEncounter PROGMEM BATTLE_MINE_CLEARING =
    battle_encounter(ENEMY_GIANT_BAT, ENEMY_GIANT_RAT);

#ifndef RPG_NPC_POLICY_HEADER
inline bool eliza_in_village() {
    return game.get_flag(FLAG_RAT_REPORTED) && !game.get_flag(FLAG_CIRCLE_BROKEN);
}

template <>
struct NpcPolicy<NPC_ELIZA>
    : AtOneOf<positions::ElizaAtAlden, When<positions::ElizaGarden, eliza_in_village>> {};

inline bool bram_beside_bridge() {
    return game.get_flag(FLAG_TROUBLE_REPORTED);
}

// Bram holds the bridge until the traveler has dealt with the creatures by the mine, and then
// keeps the road open for preparations until the bridge defense scene starts.
template <>
struct NpcPolicy<NPC_BRAM>
    : AtOneOf<positions::BramPost, When<positions::BramBesideBridge, bram_beside_bridge>> {};
template <> struct NpcPolicy<NPC_ALDEN> : AtOneOf<NO_LOCATION> {};

// Hale's sister speaks in the cutscenes of The Chains Below (quests/chains_below.h) and stands in
// no place of the world.
template <> struct NpcPolicy<NPC_MARIT> : AtOneOf<NO_LOCATION> {};

template <> struct NpcPolicy<NPC_BOULDER_A> : AtOneOf<positions::BoulderA> {};

template <> struct NpcPolicy<NPC_BOULDER_B> : AtOneOf<positions::BoulderB> {};

template <> struct NpcPolicy<NPC_BOULDER_C> : AtOneOf<positions::BoulderC> {};

template <> struct NpcPolicy<NPC_BOULDER_D> : AtOneOf<positions::BoulderD> {};

template <> struct NpcPolicy<NPC_MAREN> : AtOneOf<positions::ShopkeeperPost> {};

template <> struct NpcPolicy<NPC_CORWIN> : AtOneOf<positions::InnkeeperPost> {};

template <> struct NpcPolicy<NPC_ISOLDE> : AtOneOf<positions::InnGuestStanding> {};

template <> struct NpcPolicy<NPC_FENN> : AtOneOf<positions::InnGuestWandering> {};

template <> struct NpcPolicy<NPC_ODILE> : AtOneOf<positions::InnGuestPacing> {};

template <> struct NpcPolicy<NPC_TILDA> : AtOneOf<positions::TildaSquare> {};

inline bool rook_hiding() {
    return game.get_flag(FLAG_BRAM_WARNED) && !game.get_flag(FLAG_ROOK_SAFE);
}

inline bool rook_sheltering() {
    return game.get_flag(FLAG_ROOK_SAFE) && !game.get_flag(FLAG_GIANT_DEFEATED);
}

template <> struct NpcPolicy<NPC_ROOK>
    : AtOneOf<positions::RookCorner, When<positions::RookCrates, rook_hiding>,
              When<positions::RookInn, rook_sheltering>> {};

template <> struct NpcPolicy<NPC_WILLA> : AtOneOf<positions::WillaPath> {};

template <> struct NpcPolicy<NPC_HAMLIN> : AtOneOf<positions::HamlinBank> {};

template <> struct NpcPolicy<NPC_PETRA> : AtOneOf<positions::PetraLane> {};

// The crew of the southern mine: the foreman in the dwelling, and two miners outside it.
template <> struct NpcPolicy<NPC_BRENNA> : AtOneOf<positions::BrennaPost> {};

template <> struct NpcPolicy<NPC_TOBIN> : AtOneOf<positions::MinerTobinPost> {};

template <> struct NpcPolicy<NPC_HALE> : AtOneOf<positions::MinerHalePost> {};

// Nessa paces outside the barn. Between the traveler's return from the south and Nessa's request,
// they wait just inside the village by the bridge instead (quests/lost_explorer.h).
template <>
struct NpcPolicy<NPC_NESSA>
    : AtOneOf<positions::NessaPost, When<positions::NessaByRoad, nessa_waiting_by_road>> {};

// The dresser stands over the trapdoor until the traveler pushes it. It stays aside for the rest
// of that visit and for the climb back up, and for good once the shrine below is solved.
inline bool abandoned_house_dresser_aside() {
    return shrine_solved() || game.transient_bits.get_flag(ABANDONED_HOUSE_BIT_DRESSER_ASIDE);
}

template <>
struct NpcPolicy<NPC_ABANDONED_HOUSE_DRESSER>
    : AtOneOf<positions::AbandonedHouseTrapdoor,
              When<positions::AbandonedHouseDresserAside, abandoned_house_dresser_aside>> {};
#endif

// The player is a named speaker without a map actor or conversation. The definition's sprite row
// draws the traveler in battle.
template <> struct NpcContent<NPC_ALDEN> {
    static constexpr auto name = F("Alden");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 0, 0, 0, false};

    static void talk() {}
};

// Hale's sister is a named speaker without a map actor or conversation. The definition's sprite row
// draws her in the cutscenes.
template <> struct NpcContent<NPC_MARIT> {
    static constexpr auto name = F("Marit");
    static constexpr NpcDefinition PROGMEM definition{NPC_STAND, SOUTH, 1, 0, 0,    0,
                                                      0,         0,     0, 9, false};

    static void talk() {}
};

// Eliza paces a small patch of whichever place she is in.
template <> struct NpcContent<NPC_ELIZA> {
    static constexpr auto name = F("Eliza");
    static constexpr NpcDefinition PROGMEM definition{NPC_WANDER, SOUTH, 2, 64, 32,  24,
                                                      16,         4,     0, 8,  true};

    static void talk() {
        if(game.get_flag(FLAG_CIRCLE_BROKEN))
            madness::home();
        else
            story_talk(NPC_ELIZA);
    }
};

void warn_bram();

// Bram holds the only way out of the village, until they stand aside for the traveler. Bram turns
// to whoever speaks to them.
template <> struct NpcContent<NPC_BRAM> {
    static constexpr auto name = F("Bram");
    static constexpr NpcDefinition PROGMEM definition{NPC_STAND, WEST, 1, 0, 0,    0,
                                                      0,         4,    0, 7, true, NPC_BODY_FIXED};

    static void talk() {
        if(game.get_flag(FLAG_BRAM_WARNED))
            crossing::bram();
        else if(game.get_flag(FLAG_VENLOR_KEY))
            warn_bram();
        else if(game.get_flag(FLAG_SEAL_MAP_READ) && !game.get_flag(FLAG_MINE_STAIR) &&
                (!game.get_flag(FLAG_RAT_REPORTED) || game.get_flag(FLAG_TROUBLE_REPORTED)) &&
                (!game.get_flag(FLAG_WATCHMAN_STARTED) || game.get_flag(FLAG_WATCHMAN_REPORTED)))
            dialog::fifth_seal::bram_mine();
        else {
            story_talk(NPC_BRAM);
            bertram_rumor(NPC_BRAM);
        }
    }
};

// A resident with a few words for whoever speaks to them: its sprite row, and how it moves about
// its site. A wanderer keeps within its leash in pixels, and a pacer walks its route. Residents
// hold their ground, because the search for a way around a character that yields to a pushing
// traveler costs more than a frame on rough ground. So none may be able to close a way through.
template <NPC_ID ID, uint8_t ROW, NPC_BEHAVIOR BEHAVIOR = NPC_STAND, uint8_t LEASH_X = 0,
          uint8_t LEASH_Y = 0, uint8_t ROUTE = 0>
struct Resident {
    static constexpr NpcDefinition PROGMEM definition{
        BEHAVIOR, SOUTH, 2, 64, 32, LEASH_X, LEASH_Y, 3, ROUTE, ROW, true, NPC_BODY_FIXED};

    static void talk() {
        village_talk(ID);
    }
};

// A keeper stands behind a counter, holds that ground and turns to whoever speaks.
template <uint8_t ROW> struct Keeper {
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 4, 0, ROW, true, NPC_BODY_FIXED};
};

template <> struct NpcContent<NPC_MAREN> : Keeper<14> {
    static constexpr auto name = F("Maren");

    static void talk() {
        shop_serve();
    }
};

template <> struct NpcContent<NPC_CORWIN> : Keeper<2> {
    static constexpr auto name = F("Corwin");

    static void talk() {
        inn_serve();
    }
};

// The inn's guests: one stands, one wanders and one paces its room.
template <> struct NpcContent<NPC_ISOLDE> : Resident<NPC_ISOLDE, 12> {
    static constexpr auto name = F("Isolde");

    static void talk() {
        moon_hunt_isolde_talk();
    }
};

template <> struct NpcContent<NPC_FENN> : Resident<NPC_FENN, 4, NPC_WANDER, 16, 16> {
    static constexpr auto name = F("Fenn");

    static void talk() {
        moon_hunt_fenn_talk();
    }
};

// Odile paces her room, and names the Archive to a traveler who asks about the marks
// (quests/reader_of_marks.h).
template <>
struct NpcContent<NPC_ODILE> : Resident<NPC_ODILE, 15, NPC_ROUTE, 0, 0, routes::InnGuestPace> {
    static constexpr auto name = F("Odile");

    static void talk() {
        if(!reader_of_marks_talk(NPC_ODILE))
            village_talk(NPC_ODILE);
    }
};

template <> struct NpcContent<NPC_TILDA> : Resident<NPC_TILDA, 10, NPC_WANDER, 16, 8> {
    static constexpr auto name = F("Tilda");
};

template <> struct NpcContent<NPC_ROOK> : Resident<NPC_ROOK, 6, NPC_WANDER, 24, 8> {
    static constexpr auto name = F("Rook");
};

template <> struct NpcContent<NPC_WILLA> : Resident<NPC_WILLA, 11, NPC_WANDER, 16, 16> {
    static constexpr auto name = F("Willa");
};

// Hamlin watches the river, and a man who waves from a rock in it (quests/serpent_ford.h).
template <> struct NpcContent<NPC_HAMLIN> : Resident<NPC_HAMLIN, 1> {
    static constexpr auto name = F("Hamlin");

    static void talk() {
        ford_hamlin_talk();
    }
};

// Petra lost a sandwich to the mirror in the abandoned house (quests/hungry_mirror.h).
template <> struct NpcContent<NPC_PETRA> : Resident<NPC_PETRA, 13> {
    static constexpr auto name = F("Petra");

    static void talk() {
        hungry_mirror_petra_talk();
    }
};

// Brenna holds her post at the table, and turns to whoever speaks.
template <> struct NpcContent<NPC_BRENNA> {
    static constexpr auto name = F("Brenna");
    static constexpr NpcDefinition PROGMEM definition{NPC_STAND, SOUTH, 1, 0, 0,    0,
                                                      0,         4,     0, 9, true, NPC_BODY_FIXED};

    static void talk() {
        story_talk(NPC_BRENNA);
    }
};

// Tobin keeps the miners' ore sacks, which a traveler on Cold Iron (quests/cold_iron.h) asks for.
template <> struct NpcContent<NPC_TOBIN> : Resident<NPC_TOBIN, 3> {
    static constexpr auto name = F("Tobin");

    static void talk() {
        story_talk(NPC_TOBIN);
    }
};

// Hale asks the traveler to go down the lift for his sister (quests/chains_below.h).
template <> struct NpcContent<NPC_HALE> : Resident<NPC_HALE, 6> {
    static constexpr auto name = F("Hale");

    static void talk() {
        chains_hale_talk();
    }
};

// Nessa paces up and down outside the barn, holding their ground. They wander along one axis rather
// than walk a route, which would keep them in the scene wherever the traveler went, and pause and
// walk for as long as the villagers do.
template <> struct NpcContent<NPC_NESSA> {
    static constexpr auto name = F("Nessa");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_WANDER, SOUTH, 2, 64, 32, 0, TILE, 5, 0, 32, true, NPC_BODY_FIXED};

    static void talk() {
        story_talk(NPC_NESSA);
    }
};

// The dresser over the abandoned house's trapdoor, which one push from the west moves aside.
template <> struct NpcContent<NPC_ABANDONED_HOUSE_DRESSER> {
    static constexpr char const PROGMEM* name = nullptr;
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 3, 0, NPC_STATIC_DRESSER, true, NPC_BODY_STATIC};

    static void talk() {
        abandoned_house_push_dresser();
    }
};

// A boulder rolls one tile away from the traveler who pushes it.
template <NPC_ID ID, uint8_t IMAGE> struct Boulder {
    static constexpr char const PROGMEM* name = nullptr;
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 1, 0, 0, 0, 0, 3, 0, IMAGE, true, NPC_BODY_STATIC};

    static void talk() {
        story_push_boulder(ID);
    }
};

template <> struct NpcContent<NPC_BOULDER_A> : Boulder<NPC_BOULDER_A, NPC_STATIC_BOULDER> {};

template <> struct NpcContent<NPC_BOULDER_B> : Boulder<NPC_BOULDER_B, NPC_STATIC_BOULDER_SPLIT> {};

template <> struct NpcContent<NPC_BOULDER_C> : Boulder<NPC_BOULDER_C, NPC_STATIC_BOULDER_SPLIT> {};

template <> struct NpcContent<NPC_BOULDER_D> : Boulder<NPC_BOULDER_D, NPC_STATIC_BOULDER> {};

// The rat appears once the traveler agrees to help. It holds still until the traveler has chosen
// how to fight, then it chases.
struct RatHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_RAT_ACCEPTED);
    }
};

inline constexpr EnemySettings RAT_SETTINGS{.facing = WEST,
                                            .wander_x = 0,
                                            .wander_y = 0,
                                            .detect = 10 * TILE,
                                            .disengage = 12 * TILE,
                                            .leash = 12 * TILE};

// The creatures by the old mine come once Bram has asked the traveler to look. Fighting either
// brings both into the battle, and winning it clears the clearing.
struct ClearingHooks : EnemyHooks {
    static bool available() {
        return game.get_flag(FLAG_TROUBLE_STARTED);
    }

    static void victory() {
        defeat_enemy_group<CLEARING_BAT_SPAWN, CLEARING_RAT_SPAWN>();
    }
};

inline constexpr EnemySettings CLEARING_SETTINGS{.wander_x = TILE, .wander_y = TILE / 2};

using VillageEnemies =
    TypeList<EnemySpawn<positions::RatNest, &BATTLE_GIANT_RAT, 16, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, RatHooks, RAT_SETTINGS>,
             EnemySpawn<positions::MineBat, &BATTLE_MINE_CLEARING, 18, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, ClearingHooks, CLEARING_SETTINGS>,
             EnemySpawn<positions::MineRat, &BATTLE_MINE_CLEARING, 16, ENEMY_WANDER, SPEED_NORMAL,
                        0, RESPAWN_NEVER, ClearingHooks, CLEARING_SETTINGS>>;

// Malrec's familiar and the two giant rats that it calls: three giant rats on a house board. They
// never stand in the world: the bedroom's scene starts their fight. Their defeat bit is
// FLAG_FAMILIAR_CLEAR, and the catalog place of the spawn is the hall at the bedroom's door.
inline constexpr BattleEncounter PROGMEM BATTLE_FAMILIAR =
    battle_encounter(BATTLEFIELDS_HOUSE, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT, ENEMY_GIANT_RAT);

struct FamiliarHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The aftermath plays from the black of the battle.
    static void victory() {
        familiar_victory();
    }
};

using FamiliarEnemies = TypeList<EnemySpawn<positions::RatHall, &BATTLE_FAMILIAR, 16, ENEMY_WANDER,
                                            SPEED_NORMAL, 0, RESPAWN_NEVER, FamiliarHooks>>;

namespace handler_impl {

template <> struct AreaMessages<AREA_OUTDOOR> {
    static constexpr Message TABLE[] = {
        {positions::AldenSign, dialog::signs::alden_home()},
        {positions::ElizaSign, dialog::signs::eliza_home()},
        {positions::VenlorForkSign, dialog::signs::venlor_fork()},
        {positions::BramSign, dialog::signs::bram_home()},
        {positions::ShopSign, dialog::signs::shop()},
        {positions::InnSign, dialog::signs::inn()},
        {positions::GarrickSign, dialog::signs::garrick_home()},
        {positions::JorySign, dialog::signs::jory_home()},
        {positions::AbandonedHouseSign, dialog::signs::abandoned_house()},
        {positions::BarnSign, dialog::signs::storehouse()},
        {positions::BramDoor, dialog::signs::locked_door()},
        // South of the river.
        {positions::SouthRoadForkSign, dialog::signs::south_road_fork()},
        {positions::WatchtowerSign, dialog::signs::watchtower()},
        {positions::CampRemains, dialog::signs::camp_remains()},
        {positions::CampFootprints, dialog::signs::camp_footprints()},
        {positions::CampBootprints, dialog::signs::camp_bootprints()},
        {positions::CampHorse, dialog::signs::camp_horse()},
        {positions::RuinPillar, dialog::signs::ruin_pillar()},
        // Beyond the stone guardian.
        {positions::SouthmostRoadForkSign, dialog::signs::southmost_road_fork()},
        // Stonehaven: the signs of the buildings that open, and the doors that stay locked.
        {positions::StonehavenGateSign, dialog::signs::stonehaven_gate()},
        {positions::ArchiveSign, dialog::signs::archive()},
        {positions::TownHallSign, dialog::signs::town_hall()},
        {positions::SmithySign, dialog::signs::smithy()},
        {positions::ApothecarySign, dialog::signs::apothecary()},
        {positions::StonehavenDirectorySign, dialog::signs::stonehaven_directory()},
        {positions::StonehavenInnSign, dialog::signs::stonehaven_inn()},
        {positions::CooperSign, dialog::signs::cooper()},
        {positions::ScholarSign, dialog::signs::scholar()},
        {positions::VeteranSign, dialog::signs::veteran()},
        {positions::TollkeeperSign, dialog::signs::tollkeeper()},
        {positions::CarriersHallSign, dialog::signs::carriers_hall()},
        {positions::GatehouseSign, dialog::signs::gatehouse()},
        {positions::OldFoldPoster, dialog::vanishing_act::poster_faded()},
        {positions::FairGreenSign, dialog::vanishing_act::green_sign()},
        {positions::MillStone, dialog::backward_burglar::millstone()},
        {positions::MillWheel, dialog::backward_burglar::mill_wheel()},
        // The abbey: the board where the road comes in, and the buildings that serve the traveler.
        {positions::AbbeySign, dialog::signs::abbey()},
        {positions::GuestHouseSign, dialog::signs::guest_house()},
        {positions::ScriptoriumSign, dialog::signs::scriptorium()},
        {positions::WorkshopSign, dialog::signs::workshop()},
        {positions::InfirmarySign, dialog::signs::infirmary()},
        {positions::CarterDoor, dialog::signs::locked_door()},
        {positions::ChandlerDoor, dialog::signs::locked_door()},
        {positions::ShepherdDoor, dialog::signs::locked_door()},
        {positions::BoatwrightDoor, dialog::signs::locked_door()},
        {positions::FerrymanDoor, dialog::signs::ferryman_closed()},
        {positions::UndertakerDoor, dialog::signs::locked_door()},
    };
};

// The chests of the countryside and the quarry. The chest south of the river and the crew's chest
// at the quarry shed have a flag of their own. The others hold one item each, and the ownership bit
// of that item says that they are empty (finds.h).
template <> struct AreaMechanisms<AREA_OUTDOOR> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_CHEST, one_cell(positions::SouthRoadChest), FLAG_SOUTH_ROAD_CHEST_LOOTED,
         TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::LakeshoreChest), equipment_flag(ITEM_SLUICE_TALLY),
         TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::PlateauChest), equipment_flag(ITEM_LEAD_BOOTS),
         TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::QuarryFarChest), equipment_flag(ITEM_SIEGE_HAMMER),
         TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::RiverChest), equipment_flag(ITEM_RIVER_CLOAK),
         TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::QuarryShedChest), FLAG_DRAUGHT_SAMPLE_TAKEN,
         TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::LookoutChest), equipment_flag(ITEM_CRAG_BOW),
         TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::FarChest), equipment_flag(ITEM_HERMITS_COIN),
         TILE_CHEST_OPEN},
    };
};

// Garrick's locker in the tower.
template <> struct AreaMechanisms<AREA_WATCHTOWER> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_CHEST, one_cell(positions::WatchtowerLocker), equipment_flag(ITEM_BRASS_KNUCKLE),
         HOUSE_TILE_CHEST_OPEN},
    };
};

// Hale's locker in the miners' dwelling, and the chest in the corner of the abandoned house, which
// holds a supply and has a flag of its own.
template <> struct AreaMechanisms<AREA_VILLAGE_INTERIORS> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_CHEST, one_cell(positions::MinerLocker), equipment_flag(ITEM_WINCH_HOOK),
         HOUSE_TILE_CHEST_OPEN},
        {MECHANISM_CHEST, one_cell(positions::AbandonedHouseChest), FLAG_TEA_SAMPLE_TAKEN,
         HOUSE_TILE_CHEST_OPEN},
    };
};

// A house pairs its outdoor door with its inside exit. Houses that share an area also name
// their floor for quest guidance.
struct HouseLink {
    TilePos door, exit;
    TileRegion rooms{};
};

template <> inline constexpr TilePos AREA_EXIT<AREA_BARN> = positions::BarnExit;
template <> inline constexpr TilePos AREA_EXIT<AREA_WATCHTOWER> = positions::WatchtowerExit;
template <> inline constexpr TilePos AREA_EXIT<AREA_STONEHAVEN_FORTRESS> = positions::KeepExit;

inline constexpr HouseLink HOUSE_LINKS[] = {
    {positions::AldenDoor, positions::AldenExit, positions::AldenRoomsRegion},
    {positions::ElizaDoor, positions::ElizaExit, positions::ElizaRoomsRegion},
    {positions::ShopDoor, positions::ShopExit, positions::ShopRoomsRegion},
    {positions::InnDoor, positions::InnExit, positions::InnRoomsRegion},
    {positions::AbandonedHouseDoor, positions::AbandonedHouseExit,
     positions::AbandonedHouseRoomsRegion},
    {positions::GarrickDoor, positions::GarrickExit, positions::GarrickRoomsRegion},
    {positions::BarnDoor, positions::BarnExit},
    {positions::JoryDoor, positions::JoryExit, positions::JoryRoomsRegion},
    // The old watchtower beyond the river, whose interior is a map of its own.
    {positions::WatchtowerDoor, positions::WatchtowerExit},
    // The miners' dwelling by the southern mine.
    {positions::MinerDwellingDoor, positions::MinerDwellingExit,
     positions::MinerDwellingRoomsRegion},
    // The abbey's buildings, whose insides share a map of their own (area_abbey.h).
    {positions::ChurchDoor, positions::ChurchExit, positions::ChurchRoomsRegion},
    {positions::RefectoryDoor, positions::RefectoryExit, positions::RefectoryRoomsRegion},
    {positions::DormitoryDoor, positions::DormitoryExit, positions::DormitoryRoomsRegion},
    {positions::ScriptoriumDoor, positions::ScriptoriumExit, positions::ScriptoriumRoomsRegion},
    {positions::GuestHouseDoor, positions::GuestHouseExit, positions::GuestHouseRoomsRegion},
    {positions::WorkshopDoor, positions::WorkshopExit, positions::WorkshopRoomsRegion},
    {positions::InfirmaryDoor, positions::InfirmaryExit, positions::InfirmaryRoomsRegion},
    // The hut on the headland path, whose inside shares the village houses' map.
    {positions::HutDoor, positions::HutExit, positions::HutRoomsRegion},
    // Stonehaven's civic buildings, shops and houses, whose insides share a map of their own.
    {positions::ArchiveDoor, positions::ArchiveExit, positions::ArchiveRoomsRegion},
    {positions::TownHallDoor, positions::TownHallExit, positions::TownHallRoomsRegion},
    {positions::SmithyDoor, positions::SmithyExit, positions::SmithyRoomsRegion},
    {positions::ApothecaryDoor, positions::ApothecaryExit, positions::ApothecaryRoomsRegion},
    {positions::TollkeeperDoor, positions::TollkeeperExit, positions::TollkeeperRoomsRegion},
    {positions::FisherDoor, positions::FisherExit, positions::FisherRoomsRegion},
    {positions::VeteranDoor, positions::VeteranExit, positions::VeteranRoomsRegion},
    {positions::CooperDoor, positions::CooperExit, positions::CooperRoomsRegion},
    {positions::ScholarDoor, positions::ScholarExit, positions::ScholarRoomsRegion},
    {positions::CarriersHallDoor, positions::CarriersHallExit, positions::CarriersHallRoomsRegion},
    {positions::GatehouseDoor, positions::GatehouseExit, positions::GatehouseRoomsRegion},
    {positions::StonehavenInnDoor, positions::StonehavenInnExit,
     positions::StonehavenInnRoomsRegion},
    {positions::BakerDoor, positions::BakerExit, positions::BakerRoomsRegion},
    {positions::ClockmakerDoor, positions::ClockmakerExit, positions::ClockmakerRoomsRegion},
    {positions::WeaverDoor, positions::WeaverExit, positions::WeaverRoomsRegion},
    // Bess's house, and the ground floor of the granary (quests/backward_burglar.h).
    {positions::WidowDoor, positions::WidowExit, positions::WidowRoomsRegion},
    {positions::GranaryDoor, positions::GranaryExit, positions::GranaryRoomsRegion},
    // The keep at the center of Stonehaven, whose insides are a map of their own.
    {positions::KeepDoor, positions::KeepExit},
};

// Declared and never defined. A door or exit that is missing from HOUSE_LINKS reaches this
// call during constant evaluation, which fails to compile.
void house_link_missing();

// The floor cell just inside the exit that belongs to this door.
consteval TilePos house_inside(TilePos door) {
    for(auto const& link : HOUSE_LINKS)
        if(link.door == door)
            return {link.exit.area, link.exit.x, (uint8_t)(link.exit.y - 1)};
    house_link_missing();
    return door;
}

// The ground cell in front of the door that belongs to this exit.
consteval TilePos house_front(TilePos exit) {
    for(auto const& link : HOUSE_LINKS)
        if(link.exit == exit)
            return {link.door.area, link.door.x, (uint8_t)(link.door.y + 1)};
    house_link_missing();
    return exit;
}

inline constexpr uint8_t RAT_HEARD = 16, TRACKS_NOTICED = 16;

template <TilePos POS> void rat_table(Dialog<POS>) {
    if(game.get_flag(FLAG_RAT_ACCEPTED) && !game.get_flag(FLAG_RAT_DEFEATED) &&
       player_just_interacted<POS>())
        dialog_show(dialog::giant_rat::table());
}

template <TilePos POS> void rat_hall(Dialog<POS>) {
    if(frame_simulating && game.get_flag(FLAG_RAT_ACCEPTED) && !game.get_flag(FLAG_RAT_SIGHTED) &&
       !game.get_flag(FLAG_RAT_DEFEATED) && game.player_is_on_tile(POS) &&
       !game.transient_bits.get_flag(RAT_HEARD)) {
        game.transient_bits.set_flag(RAT_HEARD);
        sfx_play(SFX_SCRAPE_OPEN, SFX_SCRAPE_CLOSE);
    }
    // Malrec's rat is somewhere in the house: the squeaks lead the traveler to the bedroom.
    if(frame_simulating && game.get_flag(FLAG_FAMILIAR_STARTED) &&
       !game.get_flag(FLAG_FAMILIAR_CLEAR) && game.player_is_on_tile(POS) &&
       !game.transient_bits.get_flag(RAT_HEARD)) {
        game.transient_bits.set_flag(RAT_HEARD);
        sfx_play(SFX_BAT_SQUEAK, SFX_BAT_SQUEAK);
    }
}

// What the rat leaves of Eliza's bedroom once the traveler has seen it run wild, until she hears it
// is gone. The point is the dresser's spilled drawer; the plant and the floor beside it follow.
// CUTSCENE_RAT_RAMPAGE shows the wreckage as it happens, so the room looks the same on both sides.
template <TilePos POS> void rat_wreck(Tiles<POS>) {
    constexpr TilePos pot{POS.area, (uint8_t)(POS.x - 2), (uint8_t)(POS.y + 2)};
    constexpr TilePos soil{POS.area, (uint8_t)(POS.x - 1), (uint8_t)(POS.y + 2)};
    if(game.get_flag(FLAG_RAT_SIGHTED) && !game.get_flag(FLAG_RAT_REPORTED)) {
        set_tile<POS>(HOUSE_TILE_DEBRIS);
        set_tile<pot>(HOUSE_TILE_POT_BROKEN);
        set_tile<soil>(HOUSE_TILE_DEBRIS);
    }
}

// The traveler who comes into the bedroom while Malrec's rat is loose finds it on its nest. The
// scene plays once, and a battle that follows it leaves the traveler in the room, so the request
// waits for the fight to be over.
template <TilePos POS> void rat_wreck(Dialog<POS>) {
    if(frame_simulating && game.get_flag(FLAG_FAMILIAR_STARTED) &&
       !game.get_flag(FLAG_FAMILIAR_CLEAR) && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
       !encounter_pending() && game.player_is_in_region(positions::ElizaBedroomRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

inline bool searching_clearing() {
    return game.get_flag(FLAG_TROUBLE_STARTED) && !game.get_flag(FLAG_CLEARING_DEFEATED);
}

template <TilePos POS> void mine_spill(Dialog<POS>) {
    if(frame_simulating && searching_clearing() && !encounter_pending() &&
       player_just_interacted<POS>())
        dialog_show(dialog::trouble_close_to_home::spill());
}

template <TilePos POS> void mine_trail(Tiles<POS>) {
    if(searching_clearing()) {
        set_overlay({POS.area, POS.x + 1, POS.y}, OVERLAY_WHEEL_RUT);
        set_overlay(POS, OVERLAY_CAMP_FOOTPRINTS);
        set_overlay({POS.area, POS.x - 2, POS.y - 1}, OVERLAY_CAMP_FOOTPRINTS);
        set_overlay({POS.area, POS.x - 4, POS.y - 1}, OVERLAY_CAMP_FOOTPRINTS);
    }
}

template <TilePos POS> void mine_trail(Dialog<POS>) {
    if(!frame_simulating || !searching_clearing() || encounter_pending())
        return;
    if(player_just_interacted<POS>() ||
       (!game.transient_bits.get_flag(TRACKS_NOTICED) && !(frame_pressed & BTN_A) &&
        game.player_is_in_region(positions::MineTrailSightRegion))) {
        game.transient_bits.set_flag(TRACKS_NOTICED);
        dialog::trouble_close_to_home::tracks();
    }
}

// The mark that the creatures by the old mine came through shows once they have come. It lies on
// the overlay, as the ruin's mark does.
template <TilePos POS> void mine_mark(uint8_t frame) {
    if(game.get_flag(FLAG_TROUBLE_STARTED))
        set_overlay(POS, frame);
}

template <TilePos POS> void mine_mark_north_west(Tiles<POS>) {
    mine_mark<POS>(OVERLAY_SCORCH_NORTH_WEST);
}

template <TilePos POS> void mine_mark_north_east(Tiles<POS>) {
    mine_mark<POS>(OVERLAY_SCORCH_NORTH_EAST);
}

template <TilePos POS> void mine_mark_south_west(Tiles<POS>) {
    mine_mark<POS>(OVERLAY_SCORCH_SOUTH_WEST);
}

template <TilePos POS> void mine_mark_south_east(Tiles<POS>) {
    mine_mark<POS>(OVERLAY_SCORCH_SOUTH_EAST);
}

// A traveler who comes up from the bridge while Nessa waits there hears them call. The map puts
// this where dialog handlers already run, so that no walk elsewhere pays for it.
template <TilePos POS> void nessa_call(Dialog<POS>) {
    if(game.player_is_on_tile<POS>() && nessa_waiting_by_road())
        story_nessa_calls();
}

// Facing a door and pressing A enters the house.
template <TilePos POS> void enter_house(Gameplay<POS>) {
    if(player_just_interacted<POS>()) {
        // The door is heard while the world fades out.
        sfx_play(SFX_DOOR_OPEN);
        teleport_player<house_inside(POS)>(NORTH);
    }
}

// Garrick's door opens once Garrick is home. Until then it only answers.
template <TilePos POS> void garrick_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_WATCHMAN_REPORTED))
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void garrick_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_WATCHMAN_REPORTED) && player_just_interacted<POS>())
        dialog_show(dialog::signs::no_answer());
}

// The carriers' hall opens once the trader at the wagon has been heard out and sent his carrier
// to the inn (quests/moon_hunt.h). Until then it only answers.
template <TilePos POS> void carriers_hall_door(Gameplay<POS>) {
    if(moon_hall_open())
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void carriers_hall_door(Dialog<POS>) {
    if(!moon_hall_open() && player_just_interacted<POS>())
        dialog_show(dialog::signs::carriers_hall_closed());
}

// The box is a find as well, for a traveler who looks at the inn's things and takes no job from
// its guests: the cuff's split button comes away in the hand.
template <TilePos POS> void inn_mending_box(Dialog<POS>) {
    if(player_just_interacted<POS>()) {
        game.transient_bits.set_flag(INN_BIT_MENDING_BOX);
        dialog_show(dialog::signs::mending_box());
        if(equipment_acquire(ITEM_SPLIT_BUTTON)) {
            sfx_play(SFX_CHEST_OPEN);
            dialog_show(dialog::finds::split_button_found());
        }
    }
}

// The glass in the abandoned house. Once Petra has asked, and until the girl in it has her light,
// it carries the traveler into the room of mirrors. Otherwise it is a mirror, and a portrait of
// the girl hangs in its place when the sandwich is settled (quests/hungry_mirror.h).
template <TilePos POS> void abandoned_house_mirror(Dialog<POS>) {
    if(!player_just_interacted<POS>())
        return;
    if(game.get_flag(FLAG_MIRROR_STARTED) && !game.get_flag(FLAG_MIRROR_SOLVED)) {
        dialog::hungry_mirror::ripple();
        sfx_play(SFX_ORB_LIGHT);
        teleport_player<passage_arrival<POS>()>(passage_facing<POS>());
    } else {
        hungry_mirror_glass();
    }
}

template <TilePos POS> void abandoned_house_mirror(Tiles<POS>) {
    if(game.get_flag(FLAG_MIRROR_REPORTED))
        set_tile<POS>(HOUSE_TILE_PAINTING_PORTRAIT);
}

template <TilePos POS> void crooked_cart(Dialog<POS>) {
    if(player_just_interacted<POS>()) {
        game.transient_bits.set_flag(OUTDOOR_BIT_CROOKED_CART);
        dialog_show(dialog::signs::crooked_cart());
    }
}

// The quarry hoist knocks until Hale asks for help, and then takes the traveler down.
template <TilePos POS> void quarry_hoist(Dialog<POS>) {
    if(player_just_interacted<POS>())
        chains_hoist();
}

// The tracks have both a ground decoration and a remark. The whole trail works in either order.
template <TilePos POS> void camp_trail(Dialog<POS>) {
    if(!player_just_interacted<POS>())
        return;
    dialog_show(message<POS>().words);
    if(!party_contains(NPC_GARRICK))
        game.set_flag(FLAG_CAMP_TRACKS);
    else if constexpr(POS == positions::CampHorse) {
        game.clear_flag(FLAG_CAMP_TRACKS);
        dialog::missing_watchman::carried_home();
    }
}

template <TilePos POS> void decor_camp_footprints(Dialog<POS> tag) {
    camp_trail(tag);
}

template <TilePos POS> void decor_camp_bootprints(Dialog<POS> tag) {
    camp_trail(tag);
}

// Facing a counter and pressing A asks its keeper to serve.
template <TilePos POS> void shop_counter(Dialog<POS>) {
    if(player_just_interacted<POS>())
        shop_serve();
}

// Alys serves from the apothecary's counter in Stonehaven the same way.
template <TilePos POS> void apothecary_counter(Dialog<POS>) {
    if(player_just_interacted<POS>())
        apothecary_serve();
}

template <TilePos POS> void inn_counter(Dialog<POS>) {
    if(player_just_interacted<POS>())
        inn_serve();
}

// The bed of the inn's free room, and the beds that its guests have.
template <TilePos POS> void inn_bed(Dialog<POS>) {
    if(player_just_interacted<POS>())
        inn_rest();
}

template <TilePos POS> void inn_taken_bed(Dialog<POS>) {
    if(player_just_interacted<POS>())
        inn_taken_bed_line();
}

// Greta's counter in Stonehaven, the bed of the room that she lets, and the other rooms' beds.
template <TilePos POS> void stonehaven_inn_counter(Dialog<POS>) {
    if(player_just_interacted<POS>())
        stonehaven_inn_serve();
}

template <TilePos POS> void stonehaven_inn_bed(Dialog<POS>) {
    if(player_just_interacted<POS>())
        stonehaven_inn_rest();
}

template <TilePos POS> void stonehaven_inn_taken_bed(Dialog<POS>) {
    if(player_just_interacted<POS>())
        dialog::inn::greta_taken();
}

// Alden's bed at home.
template <TilePos POS> void alden_bed(Dialog<POS>) {
    if(player_just_interacted<POS>())
        alden_sleep();
}

// Walking onto the exit leaves the house. No button is needed.
template <TilePos POS> void leave_house(Gameplay<POS>) {
    if(player_is_walking_onto<POS>()) {
        sfx_play(SFX_DOOR_CLOSE);
        teleport_player<house_front(POS)>(SOUTH);
    }
}

} // namespace handler_impl

#endif
