#include "logic/debug_start.h"

#include "encounter.h"
#include "equipment.h"
#include "handlers.h"

#include <string.h>

// A new game with the story told as far as the village needs: Alden home, the rat gone and every
// menu unlocked, so that nothing interrupts what is under test.
static void start_after_story() {
    game_start();
    for(FLAG flag : {FLAG_INTRO_SHOWN, FLAG_HOME_STARTED, FLAG_BOULDERS_NOTICED, FLAG_LEFT_CLEARING,
                     FLAG_HOME_REACHED, FLAG_ELIZA_GREETED, FLAG_RAT_ACCEPTED, FLAG_RAT_SIGHTED,
                     FLAG_CLASSES_CHOSEN, FLAG_RAT_DEFEATED, FLAG_RAT_REPORTED, FLAG_MENU_JOURNAL,
                     FLAG_MENU_PARTY, FLAG_MENU_SUPPLIES})
        game.set_flag(flag);
}

// Places the player where the passage with the outside end `ENTRANCE` brings them in.
template <TilePos ENTRANCE> static void arrive() {
    constexpr TilePos at = handler_impl::passage_arrival<ENTRANCE>();
    world_place(at.area, at.x * TILE, at.y * TILE, handler_impl::passage_facing<ENTRANCE>());
}

void debug_start_lights_out_cave() {
    start_after_story();
    // The boulder has been pushed off the hole, so the way back out is open.
    game.set_flag(FLAG_LIGHTS_OUT_CAVE_OPENED);
    arrive<positions::LightsOutCaveEntrance>();
}

void debug_start_laser_vault() {
    start_after_story();
    arrive<positions::LaserVaultEntrance>();
}

void debug_start_inscription_shrine() {
    start_after_story();
    // The way back out climbs past the abandoned house's dresser, which the ladder moves aside.
    arrive<positions::AbandonedHouseTrapdoor>();
}

void debug_start_crystal_cave() {
    start_after_story();
    arrive<positions::CrystalCaveEntrance>();
}

static void debug_start_crystal_cave_party() {
    start_after_story();
    // Preload the roster before placing the scene, without running recruitment dialog.
    game.party.members[1] = party_new_member(NPC_GARRICK, MOVEMENT_CHARGE, ATTACK_REACH);
    game.party.members[2] = party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT);
    game.party.members[3] = party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT);
    game.party.count = PARTY_CAPACITY;

    constexpr TilePos at = handler_impl::passage_arrival<positions::CrystalCaveExit>();
    world_place(at.area, at.x * TILE, at.y * TILE, NORTH);
}

void debug_start_runic_cave() {
    start_after_story();
    arrive<positions::RunicCaveEntrance>();
}

void debug_start_barn() {
    start_after_story();
    constexpr TilePos at = handler_impl::house_inside(positions::BarnDoor);
    world_place(at.area, at.x * TILE, at.y * TILE, NORTH);
}

void debug_start_barn_cellar() {
    start_after_story();
    game.set_flag(FLAG_BARN_HATCH_REVEALED);
    arrive<positions::BarnHatch>();
}

static void earn(uint8_t experience) {
    for(uint8_t i = 0; i < game.party.count; ++i)
        party_gain_experience(game.party.members[i], experience);
}

// The story from the end of Eliza's Giant Rat to the quest start `point`: its facts, and what the
// traveler earned on the way. The traveler keeps the first classes, Step and Strike, and has every
// perk still to choose.
static void start_in_quests(DEBUG_START_POINT point) {
    start_after_story();
    // Go Home, the rat's battle and Eliza's Giant Rat, whose potion and gold come with them.
    earn(3 + PARTY_VICTORY_EXPERIENCE + 5);
    game.gold = 10;
    supplies_add(game.supplies, SUPPLY_POTION, 1);
    if(point >= DEBUG_START_TROUBLE_CLEARING)
        game.set_flag(FLAG_TROUBLE_STARTED);
    if(point >= DEBUG_START_TROUBLE_REPORT) {
        for(FLAG flag : {FLAG_CLEARING_DEFEATED, enemy_defeated_flag_at(CLEARING_RAT_SPAWN),
                         FLAG_MINE_MARKING_SEEN})
            game.set_flag(flag);
        earn(PARTY_VICTORY_EXPERIENCE);
    }
    if(point >= DEBUG_START_WATCHMAN_BRIDGE) {
        game.set_flag(FLAG_TROUBLE_REPORTED);
        game.set_flag(FLAG_WATCHMAN_STARTED);
        earn(15);
        game.gold += 20;
        // The countryside is fought in armor: the lights-out cave has been solved and its jerkin
        // put on. The Party screen takes it off again.
        for(FLAG flag :
            {FLAG_LIGHTS_OUT_CAVE_OPENED, FLAG_LIGHTS_OUT_CAVE_SOLVED, FLAG_LIGHTS_OUT_CAVE_LOOTED})
            game.set_flag(flag);
        equipment_acquire(ITEM_LEATHER_JERKIN);
        equipment_equip(0, ITEM_LEATHER_JERKIN);
        game.gold += 20;
    }
    if(point >= DEBUG_START_WATCHMAN_ESCORT) {
        for(FLAG flag : {FLAG_TOWER_DEFEATED, enemy_defeated_flag_at(TOWER_BAT_SPAWN),
                         FLAG_GARRICK_FOUND, FLAG_GARRICK_LEADING})
            game.set_flag(flag);
        earn(PARTY_VICTORY_EXPERIENCE);
    }
    if(point >= DEBUG_START_WATCHMAN_REPORT) {
        game.set_flag(FLAG_GARRICK_AT_RUINS);
        game.set_flag(FLAG_RUINS_SEEN);
        game.set_flag(enemy_defeated_flag_at(RUIN_SLIME_SPAWN));
        earn(PARTY_VICTORY_EXPERIENCE);
    }
    if(point >= DEBUG_START_GARRICK_HOME) {
        game.set_flag(FLAG_WATCHMAN_REPORTED);
        earn(15);
        game.gold += 30;
    }
    party_rest(game.party);
    // The arrow follows whichever of the two quests is under way.
    quest_select(QUEST_TROUBLE_CLOSE_TO_HOME);
    quest_select(QUEST_MISSING_WATCHMAN);
}

// A party for a start where the fights matter: the traveler's classes, level and perk ranks, what
// they wear, and Garrick's level and clothes if they came along.
struct DebugParty {
    uint8_t level;
    MOVEMENT_CLASS movement;
    ATTACK_CLASS attack;
    uint8_t movement_rank, attack_rank;
    ITEM_ID items[SLOT_COUNT];
    uint8_t companion_level; // zero leaves Garrick at home
    ITEM_ID companion_items[SLOT_COUNT];
};

// In the order of the guardian's starts. The perks are the better way of spending them in the
// balance simulator (tools/simulate_balance.py).
static constexpr DebugParty PROGMEM GUARDIAN_PARTIES[] = {
    {3, MOVEMENT_STEP, ATTACK_STRIKE, 0, 1, {ITEM_NONE, ITEM_NONE, ITEM_NONE}, 0, {}},
    {3, MOVEMENT_LEAP, ATTACK_REND, 0, 1, {ITEM_NONE, ITEM_LEATHER_JERKIN, ITEM_NONE}, 0, {}},
    {4,
     MOVEMENT_CHARGE,
     ATTACK_STRIKE,
     1,
     1,
     {ITEM_HUNTERS_BLADE, ITEM_LEATHER_JERKIN, ITEM_NONE},
     0,
     {}},
    {4,
     MOVEMENT_CHARGE,
     ATTACK_REACH,
     0,
     2,
     {ITEM_HUNTERS_BLADE, ITEM_LEATHER_JERKIN, ITEM_MOON_SHARD},
     0,
     {}},
    {3, MOVEMENT_GLIDE, ATTACK_ARC, 1, 0, {ITEM_NONE, ITEM_NONE, ITEM_NONE}, 1, {}},
};
static_assert(sizeof(GUARDIAN_PARTIES) / sizeof(*GUARDIAN_PARTIES) ==
                  DEBUG_START_GUARDIAN_COMPANION - DEBUG_START_GUARDIAN_UNPREPARED + 1,
              "a party for every start at the guardian");

// Set while a start builds a party of its own: Garrick is placed without the join panel that would
// otherwise wait for a press over the title.
static bool quiet_join;

// Every quest done, with `wanted` for the party. The quests leave a jerkin; each party brings only
// its own things, and the chests that held them are open.
static void start_with_party(DebugParty const& wanted) {
    start_in_quests(DEBUG_START_GARRICK_HOME);
    equipment_unequip(0, SLOT_ARMOR);
    for(FLAG flag : {FLAG_LASER_VAULT_SOLVED, FLAG_LASER_VAULT_LOOTED,
                     FLAG_SOUTH_ROAD_CHEST_LOOTED})
        game.set_flag(flag);
    PartyMember& traveler = game.party.members[0];
    traveler.movement_class = wanted.movement;
    traveler.attack_class = wanted.attack;
    traveler.level = wanted.level;
    traveler.experience = 0;
    traveler.perk_ranks = (uint8_t)(wanted.movement_rank | wanted.attack_rank << 3);
    for(ITEM_ID item : wanted.items)
        if(item != ITEM_NONE) {
            equipment_acquire(item);
            equipment_equip(0, item);
        }
    if(wanted.companion_level) {
        PartyMember garrick = party_new_member(NPC_GARRICK, MOVEMENT_CHARGE, ATTACK_REACH);
        garrick.level = wanted.companion_level;
        garrick.perk_ranks = (uint8_t)(garrick.level / 2 << 3);
        if(quiet_join)
            game.party.members[game.party.count++] = garrick;
        else
            party_add(garrick);
        for(ITEM_ID item : wanted.companion_items)
            if(item != ITEM_NONE) {
                equipment_acquire(item);
                equipment_equip(1, item);
            }
    }
    party_rest(game.party);
}

static void start_at_guardian(DEBUG_START_POINT point) {
    DebugParty wanted;
    memcpy_P(&wanted, &GUARDIAN_PARTIES[point - DEBUG_START_GUARDIAN_UNPREPARED], sizeof(wanted));
    start_with_party(wanted);
}

// The party of every start past the stone guardian, built so that a player who is only testing the
// story wins its fights easily. The traveler is the level 5 veteran of the road: Charge and Reach,
// the Hunter's Blade, Leather Jerkin and Moon Shard. Garrick is along at level 5 with the best
// things that no quest hands out (Cleaver Axe, Guardian Crest, Balanced Hourglass). The balance
// simulator (tools/simulate_balance.py, 30,000 positions, 20 games, Charge and Reach) has this
// pair win every time against the honor guard, the golem, the veteran, a stone giant, Malrec, the
// king slime, and three manticores, and 15 times in 20 against two stone giants. The veteran
// alone wins the honor guard 8 times in 20.
static constexpr DebugParty PROGMEM VETERAN_PARTY = {
    5,
    MOVEMENT_CHARGE,
    ATTACK_REACH,
    0,
    2,
    {ITEM_HUNTERS_BLADE, ITEM_LEATHER_JERKIN, ITEM_MOON_SHARD},
    5,
    {ITEM_CLEAVER_AXE, ITEM_GUARDIAN_CREST, ITEM_BALANCED_HOURGLASS}};

// The southern mine lies past the guardian, and its three fights come one after another with no
// place to rest, so the party has supplies to heal between them.
void debug_start_southern_mine() {
    DebugParty wanted;
    memcpy_P(&wanted, &VETERAN_PARTY, sizeof(wanted));
    start_with_party(wanted);
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    supplies_add(game.supplies, SUPPLY_POTION, 5);
    supplies_add(game.supplies, SUPPLY_ELIXIR, 2);
    supplies_add(game.supplies, SUPPLY_REVIVE, 1);
    supplies_add(game.supplies, SUPPLY_ETHER, 2);
    arrive<positions::MineEntrance>();
}

// Nessa has asked the traveler to look for Jory, as early as the bridge allows. This is the
// traveler that the sunken hall's spiders are set against.
static void start_with_explorer_quest() {
    start_in_quests(DEBUG_START_WATCHMAN_BRIDGE);
    game.set_flag(FLAG_EXPLORER_STARTED);
    quest_select(QUEST_LOST_EXPLORER);
}

void debug_start_sunken_hall() {
    start_with_explorer_quest();
    arrive<positions::SunkenHallEntrance>();
}

// Places the player `dx` and `dy` tiles from a map position.
static void stand_by(TilePos at, int8_t dx, int8_t dy, DIRECTION facing) {
    world_place(at.area, (at.x + dx) * TILE, (at.y + dy) * TILE, facing);
}

// A start in Eliza's Giant Rat: Alden is home, the journal is open and Go Home has paid, and the
// story goes on from `point` with nothing after it told. The traveler is at the level that the
// quest's earlier steps give, with the first classes.
static void start_in_rat_quest(DEBUG_START_POINT point) {
    game_start();
    for(FLAG flag : {FLAG_INTRO_SHOWN, FLAG_HOME_STARTED, FLAG_BOULDERS_NOTICED, FLAG_LEFT_CLEARING,
                     FLAG_HOME_REACHED, FLAG_MENU_JOURNAL})
        game.set_flag(flag);
    earn(3);
    if(point >= DEBUG_START_RAT_PLEA) {
        game.set_flag(FLAG_ELIZA_GREETED);
        quest_select(QUEST_GIANT_RAT);
    }
    if(point >= DEBUG_START_RAT_BEDROOM)
        game.set_flag(FLAG_RAT_ACCEPTED);
    if(point >= DEBUG_START_RAT_CLASSES)
        game.set_flag(FLAG_RAT_SIGHTED);
    if(point == DEBUG_START_RAT_REPORT) {
        for(FLAG flag : {FLAG_CLASSES_CHOSEN, FLAG_MENU_PARTY, FLAG_RAT_DEFEATED})
            game.set_flag(flag);
        earn(PARTY_VICTORY_EXPERIENCE);
    }
    party_rest(game.party);
    switch(point) {
        case DEBUG_START_RAT_GREETING:
            stand_by(positions::ElizaAtAlden, -3, 0, EAST);
            break;
        case DEBUG_START_RAT_PLEA:
        case DEBUG_START_RAT_REPORT:
            stand_by(positions::ElizaAtAlden, 0, 1, NORTH);
            break;
        case DEBUG_START_RAT_BEDROOM:
            stand_by(positions::RatHall, -2, 0, EAST);
            break;
        default:
            stand_by(positions::RatNest, -2, 0, EAST);
            break;
    }
}

// The abbey lies past the guardian too, among the lowland creatures, so its visitor is the
// veteran party.
static void debug_start_abbey() {
    DebugParty wanted;
    memcpy_P(&wanted, &VETERAN_PARTY, sizeof(wanted));
    start_with_party(wanted);
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    stand_by(positions::AbbeyCourt, 0, 0, WEST);
}

// The traveler of the starts for the places the south road leads to: Stonehaven, the lowland marks
// and the abbey. The stone guardian has fallen. Garrick is along, as in every start past the
// guardian.
static void start_past_the_guardian() {
    DebugParty wanted;
    memcpy_P(&wanted, &VETERAN_PARTY, sizeof(wanted));
    start_with_party(wanted);
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
}

// The traveler has been sent to Stonehaven to ask who can read the marks. `lead` is what they have
// learned since: nothing, or the flag of the person named.
static void debug_start_reader(FLAG lead) {
    start_past_the_guardian();
    game.set_flag(FLAG_READER_STARTED);
    if(lead != FLAG_COUNT)
        game.set_flag(lead);
    quest_select(QUEST_READER_OF_MARKS);
}

// Ulf waits in the smithy for a traveler who has taken his errand and brought the ore.
static void debug_start_cold_iron(bool with_ore) {
    start_past_the_guardian();
    if(with_ore) {
        game.set_flag(FLAG_COLD_IRON_STARTED);
        game.set_flag(FLAG_COLD_IRON_ORE);
        quest_select(QUEST_COLD_IRON);
    }
    // West of the smith, who stands before his bench; the traveler faces him.
    stand_by(positions::UlfForge, -1, 0, EAST);
}

// Hale works the quarry's winch beside the miners' dwelling, and the hoist stands east of the work
// yard. The party has supplies for the fight, since the quarry has nowhere to rest.
static void debug_start_chains(DEBUG_START_POINT point) {
    DebugParty wanted;
    memcpy_P(&wanted, &VETERAN_PARTY, sizeof(wanted));
    start_with_party(wanted);
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    supplies_add(game.supplies, SUPPLY_POTION, 5);
    supplies_add(game.supplies, SUPPLY_ELIXIR, 2);
    supplies_add(game.supplies, SUPPLY_REVIVE, 1);
    if(point >= DEBUG_START_CHAINS_HOIST) {
        game.set_flag(FLAG_CHAINS_STARTED);
        quest_select(QUEST_CHAINS_BELOW);
    }
    if(point == DEBUG_START_CHAINS_REPORT)
        game.set_flag(FLAG_CHAINS_CLEAR);
    if(point == DEBUG_START_CHAINS_HOIST)
        stand_by(positions::QuarryHoist, 0, 1, NORTH);
    else
        stand_by(positions::MinerHalePost, 1, 0, WEST);
}

// The room of mirrors is entered through the glass of the abandoned house once Petra has asked,
// and the traveler comes in at its arch, with nothing solved and no saving to fall back on.
static void debug_start_mirror_room() {
    start_after_story();
    game.set_flag(FLAG_MIRROR_STARTED);
    quest_select(QUEST_HUNGRY_MIRROR);
    arrive<positions::AbandonedHouseMirror>();
}

// The bridge is open, and the traveler stands on the road two tiles above the first pennant.
// Walking south starts the scene at the wagon, and its two wolves. The party is the veteran
// party, which has the supplies of the southern road.
// Isolde stands in the inn's first guest room for a traveler who has seen the wagon home and
// Garrick home, and who has the knife and the blanket already, so that her first word is the offer.
// The party is the veteran party, with Garrick along. A full party adds Eliza and Brenna.
static void debug_start_isolde(bool full) {
    DebugParty wanted;
    memcpy_P(&wanted, &VETERAN_PARTY, sizeof(wanted));
    start_with_party(wanted);
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    for(FLAG flag : {FLAG_MOON_STARTED, FLAG_MOON_CLEAR, FLAG_MOON_REPORTED})
        game.set_flag(flag);
    equipment_acquire(ITEM_PATHFINDERS_KNIFE);
    equipment_acquire(ITEM_PADDED_SHAWL);
    if(full) {
        party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT));
        party_add(party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT));
    }
    stand_by(positions::InnGuestStanding, 0, 1, NORTH);
}

// Hamlin fishes on the village bank, Piers sits on the bench upstream of the bridge, and the rod
// stands in the water by the causeway's rock. The party is the veteran party, with the supplies of
// a fight that has nowhere to rest.
static void debug_start_ford(DEBUG_START_POINT point) {
    start_past_the_guardian();
    game.set_flag(FLAG_TROUBLE_REPORTED);
    supplies_add(game.supplies, SUPPLY_POTION, 3);
    if(point != DEBUG_START_FORD_OFFER) {
        game.set_flag(FLAG_FORD_STARTED);
        quest_select(QUEST_SERPENT_FORD);
    }
    if(point == DEBUG_START_FORD_REPORT)
        game.set_flag(FLAG_FORD_CLEAR);
    else if(point == DEBUG_START_FORD_ROCK)
        game.set_flag(FLAG_FORD_LOCATED);
    if(point == DEBUG_START_FORD_ROCK)
        stand_by(positions::FordRock, 0, 0, NORTH);
    else
        stand_by(positions::HamlinBank, 1, 0, WEST);
}

// Tessa keeps the orchard's gate, east of the fence, with the road at her back. The report start
// has the quest taken and the fight won, so her first word is the thanks and the offer to travel.
static void debug_start_briar(bool report) {
    start_past_the_guardian();
    game.set_flag(FLAG_TROUBLE_REPORTED);
    supplies_add(game.supplies, SUPPLY_POTION, 3);
    if(report) {
        game.set_flag(FLAG_BRIAR_STARTED);
        game.set_flag(FLAG_BRIAR_CLEAR);
        quest_select(QUEST_BRIAR_QUEEN);
    }
    stand_by(positions::TessaPost, 1, 0, WEST);
}

// Cuthbert stands at the foot of a sickbed in the infirmary, and the oldest grave is in the
// graveyard in the west of the abbey. The report start has the quest taken and the fight won, so
// his first word is the thanks, and his offer to travel follows it.
static void debug_start_bell(DEBUG_START_POINT point) {
    start_past_the_guardian();
    supplies_add(game.supplies, SUPPLY_POTION, 3);
    if(point == DEBUG_START_BELL_REPORT) {
        game.set_flag(FLAG_BELL_STARTED);
        game.set_flag(FLAG_BELL_CLEAR);
        quest_select(QUEST_BELL_DEAD);
    }
    if(point == DEBUG_START_BELL_GRAVE)
        stand_by(positions::OldestGrave, 0, 1, NORTH);
    else
        stand_by(positions::CuthbertInfirmary, 0, 1, NORTH);
}

static void debug_start_moon_road() {
    DebugParty wanted;
    memcpy_P(&wanted, &VETERAN_PARTY, sizeof(wanted));
    start_with_party(wanted);
    game.set_flag(FLAG_STONE_GUARDIAN_DEFEATED);
    game.set_flag(FLAG_TROUBLE_REPORTED);
    supplies_add(game.supplies, SUPPLY_POTION, 3);
    stand_by(positions::MoonRoadNorth, -1, -2, SOUTH);
}

// The traveler has the paper and charcoal, and has copied the first `copied` marks in the order
// of the quest's markers: east, oak, quarry, ruins.
static void debug_start_rubbings_marks(uint8_t site) {
    start_past_the_guardian();
    game.set_flag(FLAG_RUBBINGS_STARTED);
    for(uint8_t earlier = 0; earlier < site; ++earlier)
        game.set_flag((FLAG)(FLAG_RUBBED_EAST + earlier));
    quest_select(QUEST_RUBBINGS);
    // Each approach is from the side that the mark's guards are not on.
    switch(site) {
        case RUBBING_EAST:
            stand_by(positions::EastMark, 0, -3, SOUTH);
            break;
        case RUBBING_OAK:
            stand_by(positions::OakMark, 0, 3, NORTH);
            break;
        case RUBBING_QUARRY:
            stand_by(positions::QuarryMark, 4, 0, WEST);
            break;
        default:
            stand_by(positions::RuinsMark, 4, 0, WEST);
    }
}

static void debug_start_rubbings_anselm() {
    start_past_the_guardian();
    for(FLAG flag : {FLAG_RUBBINGS_STARTED, FLAG_RUBBED_EAST, FLAG_RUBBED_OAK, FLAG_RUBBED_QUARRY,
                     FLAG_RUBBED_RUINS, FLAG_RUBBINGS_SHOWN})
        game.set_flag(flag);
    quest_select(QUEST_RUBBINGS);
    stand_by(positions::AnselmDesk, 0, 1, NORTH);
}

static void start_fallen(DEBUG_START_POINT point) {
    start_past_the_guardian();
    for(FLAG flag : {FLAG_READER_STARTED, FLAG_READER_EDDA, FLAG_READER_REPORTED,
                     FLAG_RUBBINGS_STARTED, FLAG_RUBBED_EAST, FLAG_RUBBED_OAK, FLAG_RUBBED_QUARRY,
                     FLAG_RUBBED_RUINS, FLAG_RUBBINGS_SHOWN, FLAG_RUBBINGS_REPORTED})
        game.set_flag(flag);
    if(point != DEBUG_START_FALLEN_OSWIN)
        game.set_flag(FLAG_FALLEN_OSWIN);
    if(point >= DEBUG_START_FALLEN_SEARCH)
        game.set_flag(FLAG_FALLEN_CLUE);
    if(point >= DEBUG_START_FALLEN_STAIR)
        game.set_flag(FLAG_FALLEN_STAIR);
    if(point >= DEBUG_START_FALLEN_MIRRORS) {
        game.set_flag(enemy_defeated_flag_at(CELLAR_SLIME_SPAWN));
        game.set_flag(enemy_defeated_flag_at(CELLAR_EYE_SPAWN));
    }
    if(point >= DEBUG_START_FALLEN_DESK)
        game.set_flag(FLAG_FALLEN_LIT);
    if(point >= DEBUG_START_FALLEN_RECRUIT)
        game.set_flag(FLAG_FALLEN_NOTEBOOK);
    if(point == DEBUG_START_FALLEN_EDDA) {
        game.set_flag(FLAG_FALLEN_REPORTED);
        quest_select(QUEST_BENEATH_STONEHAVEN);
    } else {
        quest_select(QUEST_FALLEN_BROTHER);
    }
}

void debug_start_malrec_cellar() {
    start_fallen(DEBUG_START_MALREC_CELLAR);
    arrive<positions::DormitoryStair>();
}

static void start_beneath(DEBUG_START_POINT point) {
    start_fallen(DEBUG_START_FALLEN_EDDA);
    if(point == DEBUG_START_BENEATH_EDDA)
        return;
    game.set_flag(FLAG_ARCHIVE_OPEN);
    if(point >= DEBUG_START_BENEATH_IVEN)
        game.set_flag(FLAG_ARCHIVE_RECEIPT);
    if(point == DEBUG_START_BENEATH_BOOTS) {
        game.set_flag(FLAG_VOSS_MET);
        game.set_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN));
        party_add(party_new_member(NPC_VOSS, MOVEMENT_GLIDE, ATTACK_RECOIL));
    }
    if(point >= DEBUG_START_BENEATH_ARMORY)
        game.set_flag(FLAG_UNDERCROFT_KEY);
    if(point >= DEBUG_START_BENEATH_SPIKES)
        game.set_flag(FLAG_SOUTH_GATE_WEDGED);
    if(point >= DEBUG_START_BENEATH_STORES)
        game.set_flag(FLAG_NORTH_GATE_WEDGED);
    if(point >= DEBUG_START_BENEATH_CASE) {
        game.set_flag(enemy_defeated_flag_at(UNDERCROFT_RAT_SPAWN));
        game.set_flag(enemy_defeated_flag_at(UNDERCROFT_GHOST_SPAWN));
    }
    if(point == DEBUG_START_BENEATH_REPORT)
        game.set_flag(FLAG_SEAL_MAP);
    if(point >= DEBUG_START_BENEATH_ARMORY)
        supplies_add(game.supplies, SUPPLY_POTION, 4);
}

static void start_fifth(DEBUG_START_POINT point) {
    using namespace positions;
    start_beneath(DEBUG_START_BENEATH_REPORT);
    game.set_flag(FLAG_SEAL_MAP_READ);
    quest_select(point >= DEBUG_START_FIFTH_WILLA ? QUEST_FIFTH_SEAL : QUEST_SHORTER_ROAD);
    if(point == DEBUG_START_FIFTH_DIRECT) {
        stand_by(MineTorch, -1, 0, EAST);
        return;
    }
    if(point >= DEBUG_START_ROAD_BEETLES && point != DEBUG_START_ROAD_EARLY)
        game.set_flag(FLAG_BRIDGE_ACCEPTED);
    if(point >= DEBUG_START_ROAD_EARLY)
        game.set_flag(bridge::BEETLES);
    if(point >= DEBUG_START_ROAD_RESET)
        game.flags.write_bits(FLAG_NORTH_RUNNER, 2, 2);
    if(point >= DEBUG_START_ROAD_BOAT)
        game.flags.write_bits(FLAG_SOUTH_RUNNER, 2, 2);
    if(point >= DEBUG_START_ROAD_POST)
        game.set_flag(FLAG_HAULING_LINE);
    if(point >= DEBUG_START_ROAD_HAUL)
        game.set_flag(FLAG_LINE_LOOPED);
    if(point >= DEBUG_START_ROAD_LAST)
        game.flags.write_bits(FLAG_DECK_LENGTH, 2, point == DEBUG_START_ROAD_LAST ? 2 : 3);
    if(point >= DEBUG_START_ROAD_SHOP)
        game.set_flag(FLAG_BRIDGE_BUILT);

    switch(point) {
        case DEBUG_START_ROAD_SIGN:
            stand_by(RoadEndSign, 1, 0, WEST);
            break;
        case DEBUG_START_ROAD_EAST:
        case DEBUG_START_ROAD_EARLY:
        case DEBUG_START_ROAD_BOAT:
            stand_by(TamsinYard, 0, 1, NORTH);
            break;
        case DEBUG_START_ROAD_WEST:
            stand_by(WorkBell, 0, 1, NORTH);
            break;
        case DEBUG_START_ROAD_BEETLES:
            stand_by(TimberBeetles, -2, 0, EAST);
            break;
        case DEBUG_START_ROAD_LOGS:
            stand_by(NorthRunnerRegion.origin, 0, -1, SOUTH);
            break;
        case DEBUG_START_ROAD_RESET:
            stand_by(RunnerLever, 0, 1, NORTH);
            break;
        case DEBUG_START_ROAD_POST:
            stand_by(LinePost, 0, 1, NORTH);
            break;
        case DEBUG_START_ROAD_HAUL:
        case DEBUG_START_ROAD_LAST:
            stand_by(Windlass, 0, 1, NORTH);
            break;
        case DEBUG_START_ROAD_FULL:
            party_add(party_new_member(NPC_GARRICK, MOVEMENT_CHARGE, ATTACK_REACH));
            party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT));
            party_add(party_new_member(NPC_MATTHIAS, MOVEMENT_STEP, ATTACK_BLAST));
            [[fallthrough]];
        case DEBUG_START_ROAD_JOIN:
            stand_by(TamsinWest, 0, -1, SOUTH);
            break;
        case DEBUG_START_ROAD_SHOP:
            quest_select(QUEST_FIFTH_SEAL);
            stand_by(TamsinShop, 0, 1, NORTH);
            break;
        case DEBUG_START_FIFTH_WILLA:
            stand_by(WillaPath, 0, 1, NORTH);
            break;
        case DEBUG_START_FIFTH_SELLA:
            stand_by(SellaLake, 0, -1, SOUTH);
            break;
        case DEBUG_START_FIFTH_TORCH:
            game.set_flag(FLAG_SELLA_MET);
            stand_by(MineTorch, -1, 0, EAST);
            break;
        default:
            break;
    }
}

void debug_start_archive_vault() {
    start_beneath(DEBUG_START_BENEATH_VAULT);
    arrive<positions::ArchiveVaultDoor>();
}

void debug_start_undercroft() {
    start_beneath(DEBUG_START_BENEATH_UNDERCROFT);
    arrive<positions::UndercroftDoor>();
}

static void start_hollow(DEBUG_START_POINT point) {
    using namespace positions;
    start_fifth(DEBUG_START_FIFTH_TORCH);
    // Place the party together without opening a join panel over the title.
    game.party.members[1] = party_new_member(NPC_TAMSIN, MOVEMENT_VAULT, ATTACK_ARC);
    game.party.members[2] = party_new_member(NPC_MATTHIAS, MOVEMENT_STEP, ATTACK_BLAST);
    game.party.count = 3;
    game.set_flag(FLAG_MINE_STAIR);
    quest_select(QUEST_HOLLOW_MOUNTAIN);
    if(point >= DEBUG_START_HOLLOW_CART)
        game.set_flag(FLAG_MINE_POINTS);
    if(point >= DEBUG_START_HOLLOW_DRAIN)
        game.set_flag(FLAG_TIMBER_BROKEN);
    if(point >= DEBUG_START_HOLLOW_RIVER)
        game.set_flag(FLAG_MINE_DRAINED);
    if(point >= DEBUG_START_HOLLOW_TUNNEL)
        game.set_flag(FLAG_HOLLOW_SHORTCUT);
    if(point >= DEBUG_START_HOLLOW_ESCAPE)
        game.set_flag(FLAG_VENLOR_KEY);

    switch(point) {
        case DEBUG_START_HOLLOW_MOUNTAIN:
            stand_by(HollowSpawn, 0, 0, NORTH);
            break;
        case DEBUG_START_HOLLOW_CART:
            stand_by(HollowCart, 0, 1, NORTH);
            break;
        case DEBUG_START_HOLLOW_DRAIN:
            stand_by(HollowDrain, 0, 1, NORTH);
            break;
        case DEBUG_START_HOLLOW_RIVER:
            stand_by(HollowStoneA, 1, 0, WEST);
            break;
        case DEBUG_START_HOLLOW_TUNNEL:
            stand_by(HollowDoor, 0, 1, NORTH);
            break;
        case DEBUG_START_HOLLOW_ESCAPE:
            game.set_flag(FLAG_CUTSCENE_PENDING);
            [[fallthrough]];
        case DEBUG_START_SEAL_CHAMBER:
            arrive<HollowDoor>();
            break;
        case DEBUG_START_HOLLOW_BRAM:
            stand_by(BramBesideBridge, 0, 1, NORTH);
            break;
        default:
            break;
    }
}

void debug_start_hollow_mountain() {
    start_hollow(DEBUG_START_HOLLOW_MOUNTAIN);
}

void debug_start_seal_chamber() {
    start_hollow(DEBUG_START_SEAL_CHAMBER);
}

static void start_crossing(DEBUG_START_POINT point) {
    using namespace positions;
    if(point == DEBUG_START_CROSSING_ALONE || point == DEBUG_START_CROSSING_GIANT_ALONE) {
        start_fifth(DEBUG_START_FIFTH_DIRECT);
        for(FLAG flag : {FLAG_SELLA_MET, FLAG_MINE_STAIR, FLAG_MINE_POINTS, FLAG_TIMBER_BROKEN,
                         FLAG_MINE_DRAINED, FLAG_HOLLOW_SHORTCUT, FLAG_VENLOR_KEY})
            game.set_flag(flag);
    } else {
        start_hollow(DEBUG_START_HOLLOW_BRAM);
    }
    game.set_flag(FLAG_BRAM_WARNED);
    quest_select(QUEST_LAST_CROSSING);
    if(point >= DEBUG_START_CROSSING_ROOK)
        game.set_flag(FLAG_LANE_CLEAR);
    if(point >= DEBUG_START_CROSSING_INN)
        game.set_flag(FLAG_ROOK_SAFE);
    if(point >= DEBUG_START_CROSSING_WATCH) {
        for(FLAG flag :
            {FLAG_MINE_QUEST_STARTED, FLAG_MINE_QUEST_REPORTED,
             enemy_defeated_flag_at(MINE_SKELETON_SPAWN), enemy_defeated_flag_at(MINE_GOBLIN_SPAWN),
             enemy_defeated_flag_at(MINE_RATS_SPAWN), FLAG_EXPLORER_STARTED, FLAG_EXPLORER_GATE,
             FLAG_SUNKEN_BLOCKS_SOLVED, FLAG_SUNKEN_LIGHT_SOLVED, FLAG_EXPLORER_FREED,
             FLAG_EXPLORER_THANKED, FLAG_EXPLORER_REPORTED, FLAG_COLD_IRON_STARTED,
             FLAG_COLD_IRON_ORE, FLAG_COLD_IRON_FORGED, FLAG_COLD_IRON_REPORTED, FLAG_VOSS_MET,
             enemy_defeated_flag_at(VOSS_DUEL_SPAWN)})
            game.set_flag(flag);
        equipment_acquire(ITEM_IRON_FANG);
    }
    if(point == DEBUG_START_CROSSING_GIANT_ALONE || point >= DEBUG_START_CROSSING_GIANT)
        game.set_flag(FLAG_WAVE_HELD);
    if(point == DEBUG_START_CROSSING_EDDA) {
        game.set_flag(FLAG_GIANT_DEFEATED);
        stand_by(EddaBridge, 0, 1, NORTH);
    } else if(point >= DEBUG_START_CROSSING_ALONE) {
        stand_by(BramBesideBridge, -1, 0, EAST);
    } else if(point == DEBUG_START_CROSSING_INN) {
        stand_by(RookInn, -1, 0, EAST);
    } else if(point == DEBUG_START_CROSSING_LANE) {
        stand_by(BarnLaneBat, 0, 2, NORTH);
    } else {
        stand_by(RookCrates, 0, -1, SOUTH);
    }
}

static void start_madness(DEBUG_START_POINT point) {
    using namespace positions;
    start_crossing(DEBUG_START_CROSSING_EDDA);
    game.set_flag(FLAG_EDDA_PLAN);
    quest_select(QUEST_MADNESS);
    if(point == DEBUG_START_VENLOR_DOOR)
        return stand_by(VenlorDoor, 0, 1, NORTH);
    game.set_flag(FLAG_VENLOR_OPEN);
    if(point == DEBUG_START_VENLOR)
        return arrive<VenlorDoor>();
    game.flags.write_bits(FLAG_WEST_IDOL, 2, 3);
    game.flags.write_bits(FLAG_EAST_IDOL, 2, 1);
    game.flags.write_bits(FLAG_SOUTH_IDOL, 2, 2);
    if(point == DEBUG_START_VENLOR_BANQUET)
        return stand_by(BanquetRats, 0, 2, NORTH);
    game.set_flag(FLAG_BANQUET_CLEAR);
    if(point == DEBUG_START_VENLOR_CELLS)
        return stand_by(LooseMonsters, 0, 2, NORTH);
    game.set_flag(FLAG_CELLS_CLEAR);
    if(point == DEBUG_START_VENLOR_STAIRS)
        return stand_by(RitualDoor, 0, 1, NORTH);
    if(point == DEBUG_START_DRAGON_SOLO)
        game.party.count = 1;
    if(point >= DEBUG_START_DRAGON_SOLO && point <= DEBUG_START_DRAGON_BREATH)
        point = DEBUG_START_DRAGON;
    for(uint8_t i = 0; i < 4 && point > DEBUG_START_RITUAL + i; ++i)
        game.set_flag(enemy_defeated_flag_at(FIRST_SUMMONS_SPAWN + i));
    if(point <= DEBUG_START_CIRCLE)
        return stand_by(RitualCircle, 0, 1, NORTH);
    game.set_flag(FLAG_CIRCLE_BROKEN);
    if(point == DEBUG_START_MALREC_CELL)
        return stand_by(MalrecBars, 0, 1, NORTH);
    game.set_flag(FLAG_ABBEY_CUSTODY);
    if(point == DEBUG_START_MALREC_ABBEY)
        return stand_by(MalrecAbbey, -1, 0, EAST);
    stand_by(ElizaAtAlden, -1, 0, EAST);
}

// The gatehouse, the bakery and the coast open when the giant has fallen. The traveler comes by the
// way of the Hollow Mountain with the veteran party, and Garrick is along, so Maud is the third to
// hire. The first start of each quest has not been asked, the next has, and the last has the fight
// won.
static void start_after_giant(DEBUG_START_POINT first, DEBUG_START_POINT point, QUEST_ID quest,
                              FLAG started, FLAG clear) {
    start_crossing(DEBUG_START_CROSSING_GIANT_ALONE);
    game.set_flag(FLAG_GIANT_DEFEATED);
    supplies_add(game.supplies, SUPPLY_POTION, 3);
    if(point != first) {
        game.set_flag(started);
        quest_select(quest);
    }
    if(point == (DEBUG_START_POINT)(first + 2))
        game.set_flag(clear);
}

// Maud keeps the gatehouse's post, and the armor stands against the north wall.
static void debug_start_knight(DEBUG_START_POINT point) {
    start_after_giant(DEBUG_START_KNIGHT_OFFER, point, QUEST_BLACK_KNIGHT, FLAG_KNIGHT_STARTED,
                      FLAG_KNIGHT_CLEAR);
    if(point == DEBUG_START_KNIGHT_STAND)
        stand_by(positions::ArmorStand, 0, 1, NORTH);
    else
        stand_by(positions::MaudPost, -1, 0, EAST);
}

// Hesper stands behind the bakery's oven, Corin waits on the east bank for the report, and the
// clockmaker's wall of clocks is in the next house east.
static void debug_start_hour(DEBUG_START_POINT point) {
    start_after_giant(DEBUG_START_HOUR_BAKERY, point, QUEST_STOLEN_HOUR, FLAG_HOUR_STARTED,
                      FLAG_HOUR_CLEAR);
    if(point != DEBUG_START_HOUR_BAKERY)
        game.set_flag(FLAG_HOUR_KEY);
    if(point == DEBUG_START_HOUR_BAKERY)
        stand_by(positions::HesperBakery, 0, 1, NORTH);
    else if(point == DEBUG_START_HOUR_CLOCKS)
        stand_by(positions::ClockWallRegion.origin, 1, 1, NORTH);
    else
        stand_by(positions::CorinBank, 0, 1, NORTH);
}

// Pell is on the street; the fog lies on the headland's shore, east along the path from the road.
static void debug_start_ship(DEBUG_START_POINT point) {
    start_after_giant(DEBUG_START_SHIP_OFFER, point, QUEST_GHOST_SHIP, FLAG_SHIP_STARTED,
                      FLAG_SHIP_CLEAR);
    if(point != DEBUG_START_SHIP_OFFER)
        game.set_flag(FLAG_SHIP_SIGNAL);
    if(point == DEBUG_START_SHIP_SHORE)
        stand_by(positions::ShipCompass, -1, 0, EAST);
    else
        stand_by(positions::PellStreet, 0, 1, NORTH);
}

// Each start of The Vanishing Act has one step more behind it, in the order of its flags.
static void debug_start_rose(DEBUG_START_POINT point) {
    using namespace positions;
    static constexpr FLAG PROGMEM LAST[] = {
        FLAG_ROSE_STARTED, FLAG_ROSE_HOUSE,        FLAG_ROSE_FIELD_CLEAR, FLAG_ROSE_FOLD,
        FLAG_ROSE_RIVER,   FLAG_ROSE_BRIDGE_CLEAR, FLAG_ROSE_HALL_CLEAR,  FLAG_ROSE_AGNES,
    };
    start_after_giant(DEBUG_START_ROSE_DOOR, point, QUEST_VANISHING_ACT, FLAG_ROSE_STARTED,
                      FLAG_ROSE_STARTED);
    if(point != DEBUG_START_ROSE_DOOR)
        for(uint16_t flag = FLAG_ROSE_STARTED; flag <= LAST[point - DEBUG_START_ROSE_DOOR]; ++flag)
            game.set_flag((FLAG)flag);
    switch(point) {
        case DEBUG_START_ROSE_DOOR:
            return stand_by(WeaverDoor, 0, 1, NORTH);
        case DEBUG_START_ROSE_FIELD:
            return stand_by(LoomStool, -6, 0, EAST);
        case DEBUG_START_OLD_FOLD:
            return arrive<OldFoldEntrance>();
        case DEBUG_START_ROSE_RIVER:
            return stand_by(RiverBoardRegion.origin, -2, 3, EAST);
        case DEBUG_START_ROSE_BRIDGE:
            return stand_by(RoseBridgeFigure, 0, 3, NORTH);
        case DEBUG_START_HALL_OF_CABINETS:
            return arrive<HallOfCabinetsEntrance>();
        case DEBUG_START_ROSE_HALL_TWO:
            return stand_by(HallCreature, 0, 0, NORTH);
        default:
            return stand_by(FairGreenStage, 3, -3, SOUTH);
    }
}

// Each start of The Unbeatable Sir Bertram has every flag before it.
static void debug_start_bertram(DEBUG_START_POINT point) {
    using namespace positions;
    static constexpr FLAG PROGMEM LAST[] = {
        FLAG_BERTRAM_STARTED,   FLAG_BERTRAM_HIRED,       FLAG_BERTRAM_TARN_CLEAR,
        FLAG_BERTRAM_TOR_CLEAR, FLAG_BERTRAM_CRAG_CLEAR,  FLAG_BERTRAM_THREAD,
        FLAG_BERTRAM_LINNET,    FLAG_BERTRAM_STRAND_OPEN, FLAG_BERTRAM_STRAND_CLEAR,
    };
    start_after_giant(DEBUG_START_BERTRAM_INN, point, QUEST_UNBEATABLE, FLAG_BERTRAM_STARTED,
                      FLAG_BERTRAM_STARTED);
    if(point != DEBUG_START_BERTRAM_INN)
        for(uint16_t flag = FLAG_BERTRAM_STARTED; flag <= LAST[point - DEBUG_START_BERTRAM_INN];
            ++flag)
            game.set_flag((FLAG)flag);
    switch(point) {
        case DEBUG_START_BERTRAM_TARN:
            return arrive<TarnCaveEntrance>();
        case DEBUG_START_BERTRAM_TOR:
            return arrive<TorCaveEntrance>();
        case DEBUG_START_BERTRAM_CRAG:
            return arrive<CragCaveEntrance>();
        case DEBUG_START_BERTRAM_ROOM:
            return stand_by(BertramBasket, 1, 3, NORTH);
        case DEBUG_START_BERTRAM_SHORE:
            return stand_by(StrandShoreRegion.origin, 2, -2, SOUTH);
        case DEBUG_START_BERTRAM_STRAND:
            return arrive<StrandCaveEntrance>();
        case DEBUG_START_BERTRAM_BEAST:
            return stand_by(StrandDenRegion.origin, 4, 7, NORTH);
        default:
            return stand_by(BertramTable, 0, -1, SOUTH);
    }
}

// Each start of The Backward Burglar has every flag before it.
static void debug_start_burglar(DEBUG_START_POINT point) {
    using namespace positions;
    static constexpr FLAG PROGMEM LAST[] = {
        FLAG_BURGLAR_STARTED,       FLAG_BURGLAR_KEY,          FLAG_BURGLAR_MILL_CLEAR,
        FLAG_BURGLAR_PLAN,          FLAG_BURGLAR_WATCHED,      FLAG_BURGLAR_ROAD_CLEAR,
        FLAG_BURGLAR_KITCHEN,       FLAG_BURGLAR_LEDGER,       FLAG_BURGLAR_SACK,
        FLAG_BURGLAR_GRANARY_FIRST, FLAG_BURGLAR_GRANARY_OPEN, FLAG_BURGLAR_OSBERT_CLEAR,
    };
    start_after_giant(DEBUG_START_BURGLAR_BOOT, point, QUEST_BACKWARD_BURGLAR, FLAG_BURGLAR_STARTED,
                      FLAG_BURGLAR_STARTED);
    game.set_flag(FLAG_VOSS_MET);
    if(point != DEBUG_START_BURGLAR_BOOT)
        for(uint16_t flag = FLAG_BURGLAR_STARTED; flag <= LAST[point - DEBUG_START_BURGLAR_BOOT];
            ++flag)
            game.set_flag((FLAG)flag);
    if(point >= DEBUG_START_BURGLAR_LAKE)
        game.set_flag(FLAG_BURGLAR_TALLY);
    if(point > DEBUG_START_BURGLAR_LAKE)
        game.set_flag(FLAG_BURGLAR_LAKE_TALLY);
    switch(point) {
        case DEBUG_START_BURGLAR_MILL:
            return arrive<MillHatch>();
        case DEBUG_START_BURGLAR_LAKE:
            return arrive<LakeStoreDoor>();
        case DEBUG_START_BURGLAR_WATCH:
            return stand_by(StakeoutSpot, 3, 1, WEST);
        case DEBUG_START_BURGLAR_CART:
            return stand_by(BessCart, 4, 0, WEST);
        case DEBUG_START_BURGLAR_KITCHEN:
            return stand_by(BessKitchen, 0, 1, NORTH);
        case DEBUG_START_BURGLAR_QUARRY:
            return arrive<QuarryStoreDoor>();
        case DEBUG_START_BURGLAR_GRANARY:
            return stand_by(BessGranary, 0, 1, NORTH);
        case DEBUG_START_BURGLAR_LOCK:
            return arrive<GranaryTrapdoor>();
        case DEBUG_START_BURGLAR_LOCK_TWO:
            return stand_by(VaultBoardRegion.origin, 0, 7, NORTH);
        case DEBUG_START_BURGLAR_OSBERT:
            return stand_by(VaultBoardRegion.origin, 9, 1, NORTH);
        case DEBUG_START_BURGLAR_ROUNDS:
            return stand_by(OsbertSquare, 0, 1, NORTH);
        default:
            return stand_by(VossQuarters, 0, 1, NORTH);
    }
}

// The pie is eaten, and Malrec is held at the abbey or in the keep's cell. The quest is taken from
// the third start on, and the rat is beaten at the last, asleep in Eliza's plant.
static void debug_start_familiar(DEBUG_START_POINT point) {
    using namespace positions;
    start_madness(DEBUG_START_PIE);
    game.set_flag(FLAG_PIE);
    game.selected_quest = QUEST_NONE;
    if(point == DEBUG_START_FAMILIAR_KEEP)
        game.clear_flag(FLAG_ABBEY_CUSTODY);
    if(point >= DEBUG_START_FAMILIAR_NEST) {
        game.set_flag(FLAG_FAMILIAR_STARTED);
        quest_select(QUEST_FAMILIAR);
    }
    if(point == DEBUG_START_FAMILIAR_HOME)
        game.set_flag(FLAG_FAMILIAR_CLEAR);
    if(point == DEBUG_START_FAMILIAR_ABBEY)
        stand_by(MalrecAbbey, 0, 1, NORTH);
    else if(point == DEBUG_START_FAMILIAR_KEEP)
        stand_by(MalrecBars, 0, 1, NORTH);
    else if(point == DEBUG_START_FAMILIAR_NEST)
        stand_by(RatHall, -2, 0, EAST);
    else
        stand_by(ElizaAtAlden, -1, 0, EAST);
}

// The party of the midway starts: the four who are with the traveler by the middle of the story, at
// the top level with every perk the level pays for (two in movement and three in attack), and the
// best that the catalog holds for each, no two wearing the same piece. Garrick is the second
// member, as he is in every start past the guardian, and the other two are hired on the spot.
struct MidwayMember {
    NPC_ID id;
    MOVEMENT_CLASS movement;
    ATTACK_CLASS attack;
    ITEM_ID items[SLOT_COUNT];
};

static constexpr MidwayMember PROGMEM MIDWAY_PARTY[PARTY_CAPACITY] = {
    {NPC_ALDEN,
     MOVEMENT_CHARGE,
     ATTACK_REACH,
     {ITEM_VANGUARD_LANCE, ITEM_TRAVELERS_BOOTS, ITEM_BALANCED_HOURGLASS}},
    {NPC_GARRICK,
     MOVEMENT_CHARGE,
     ATTACK_REACH,
     {ITEM_CLEAVER_AXE, ITEM_IRON_MAIL, ITEM_VITAL_PENDANT}},
    {NPC_MATTHIAS,
     MOVEMENT_STEP,
     ATTACK_BLAST,
     {ITEM_SPARRING_MACE, ITEM_MOONWEAVE_ROBE, ITEM_PACK_TOTEM}},
    {NPC_TAMSIN,
     MOVEMENT_VAULT,
     ATTACK_ARC,
     {ITEM_DUELISTS_RAPIER, ITEM_GUARDIAN_CREST, ITEM_DAWN_PENDANT}},
};

RPG_NOINLINE static void start_midway(DEBUG_START_POINT point) {
    using namespace positions;
    quiet_join = true;
    start_fifth(DEBUG_START_FIFTH_WILLA);
    quiet_join = false;
    for(uint8_t i = 0; i < PARTY_CAPACITY; ++i) {
        MidwayMember wanted;
        memcpy_P(&wanted, &MIDWAY_PARTY[i], sizeof(wanted));
        // The two hired here are placed together, without a join panel over the title.
        if(i >= game.party.count)
            game.party.members[game.party.count++] =
                party_new_member(wanted.id, wanted.movement, wanted.attack);
        PartyMember& member = game.party.members[i];
        member.movement_class = wanted.movement;
        member.attack_class = wanted.attack;
        member.level = PARTY_MAX_LEVEL;
        member.experience = 0;
        member.perk_ranks = (uint8_t)(2 | 3 << 3);
        // A trial puts its piece on Alden in place of what the start would give.
        if(!i && point >= DEBUG_START_HEROS_COAT) {
            if(point == DEBUG_START_SHOWMANS_HAT)
                wanted.items[SLOT_RELIC] = ITEM_SHOWMANS_HAT;
            else
                wanted.items[SLOT_ARMOR] =
                    point == DEBUG_START_HEROS_COAT ? ITEM_HEROS_COAT : ITEM_BURGLARS_CLOAK;
        }
        for(ITEM_ID item : wanted.items) {
            equipment_acquire(item);
            equipment_equip(i, item);
        }
    }
    // The armory start also owns every other piece, unworn, to browse and swap in the Party panel.
    if(point == DEBUG_START_MIDWAY_ARMORY)
        for(uint8_t item = 0; item < ITEM_DEFINED_COUNT; ++item)
            equipment_acquire((ITEM_ID)item);
    game.gold = 500;
    supplies_add(game.supplies, SUPPLY_POTION, 10);
    supplies_add(game.supplies, SUPPLY_ELIXIR, 5);
    supplies_add(game.supplies, SUPPLY_REVIVE, 3);
    supplies_add(game.supplies, SUPPLY_ETHER, 5);
    supplies_add(game.supplies, SUPPLY_FORTIFYING, 2);
    supplies_add(game.supplies, SUPPLY_CLEARBELL, 2);
    party_rest(game.party);
    if(point == DEBUG_START_HEROS_COAT)
        game.party.members[0].hp = 2;

    switch(point) {
        case DEBUG_START_HEROS_COAT:
        case DEBUG_START_SHOWMANS_HAT:
        case DEBUG_START_BURGLARS_CLOAK:
            stand_by(SouthBankGargoyles, -2, 0, EAST);
            // The fight waits for the first frame of the world, as a touch would.
            encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + ITEM_TRIAL_SPAWN));
            break;
        case DEBUG_START_MIDWAY_VILLAGE:
        case DEBUG_START_MIDWAY_ARMORY:
            stand_by(AldenDoor, 0, 1, SOUTH);
            break;
        case DEBUG_START_MIDWAY_NORTH_MEADOW:
            stand_by(MidwayNorthMeadow, 0, 0, SOUTH);
            break;
        case DEBUG_START_MIDWAY_WEST_MEADOW:
            stand_by(MidwayWestMeadow, 0, 0, SOUTH);
            break;
        case DEBUG_START_MIDWAY_TOWER:
            stand_by(WatchtowerDoor, 0, 1, NORTH);
            break;
        case DEBUG_START_MIDWAY_QUARRY:
            stand_by(QuarryHoist, 0, 1, NORTH);
            break;
        case DEBUG_START_MIDWAY_ABBEY:
            stand_by(AbbeyCourt, 0, 0, WEST);
            break;
        case DEBUG_START_MIDWAY_STONEHAVEN:
            stand_by(StonehavenGateSign, 0, 1, WEST);
            break;
        case DEBUG_START_MIDWAY_SOUTH_ROAD:
            stand_by(MidwaySouthRoad, 0, 0, EAST);
            break;
        case DEBUG_START_MIDWAY_RIDGE:
            stand_by(MidwayRidge, 0, 0, EAST);
            break;
        case DEBUG_START_MIDWAY_LAKE:
            stand_by(MidwayLake, 0, 0, WEST);
            break;
        case DEBUG_START_MIDWAY_PLATEAU:
            stand_by(MidwayPlateau, 0, 0, NORTH);
            break;
        case DEBUG_START_MIDWAY_VENLOR_ROAD:
            stand_by(MidwayVenlorRoad, 0, 0, EAST);
            break;
        case DEBUG_START_MIDWAY_KEEP_LAWN:
            stand_by(MidwayKeepLawn, 0, 0, EAST);
            break;
        default:
            stand_by(MidwayHeadland, 0, 0, EAST);
            break;
    }
}

RPG_NOINLINE void debug_start(DEBUG_START_POINT point) {
    if(point >= DEBUG_START_MIDWAY_VILLAGE)
        return start_midway(point);
    if(point >= DEBUG_START_VENLOR_DOOR && point <= DEBUG_START_PIE)
        return start_madness(point);
    if(point >= DEBUG_START_CROSSING_LANE && point <= DEBUG_START_CROSSING_EDDA) {
        start_crossing(point);
        return;
    }
    if(point == DEBUG_START_HOLLOW_MOUNTAIN)
        return debug_start_hollow_mountain();
    if(point == DEBUG_START_SEAL_CHAMBER)
        return debug_start_seal_chamber();
    if(point > DEBUG_START_HOLLOW_MOUNTAIN && point <= DEBUG_START_HOLLOW_BRAM) {
        start_hollow(point);
        return;
    }
    if(point >= DEBUG_START_ROAD_SIGN && point <= DEBUG_START_FIFTH_DIRECT) {
        start_fifth(point);
        return;
    }
    if(point >= DEBUG_START_BENEATH_EDDA && point <= DEBUG_START_BENEATH_REPORT &&
       point != DEBUG_START_BENEATH_VAULT && point != DEBUG_START_BENEATH_UNDERCROFT)
        start_beneath(point);
    if(point >= DEBUG_START_FALLEN_OSWIN && point <= DEBUG_START_FALLEN_EDDA &&
       point != DEBUG_START_MALREC_CELLAR)
        start_fallen(point);
    if(point >= DEBUG_START_GUARDIAN_UNPREPARED)
        start_at_guardian(point);
    else if(point >= DEBUG_START_TROUBLE_OFFER)
        start_in_quests(point);
    switch(point) {
        case DEBUG_START_LIGHTS_OUT_CAVE:
            debug_start_lights_out_cave();
            break;
        case DEBUG_START_LASER_VAULT:
            debug_start_laser_vault();
            break;
        case DEBUG_START_INSCRIPTION_SHRINE:
            debug_start_inscription_shrine();
            break;
        case DEBUG_START_CRYSTAL_CAVE:
            debug_start_crystal_cave();
            break;
        case DEBUG_START_CRYSTAL_CAVE_PARTY:
            debug_start_crystal_cave_party();
            break;
        case DEBUG_START_RUNIC_CAVE:
            debug_start_runic_cave();
            break;
        case DEBUG_START_BARN:
            debug_start_barn();
            break;
        case DEBUG_START_SOUTHERN_MINE:
            debug_start_southern_mine();
            break;
        case DEBUG_START_SUNKEN_HALL:
            debug_start_sunken_hall();
            break;
        case DEBUG_START_ABBEY:
            debug_start_abbey();
            break;
        case DEBUG_START_RAT_GREETING:
        case DEBUG_START_RAT_PLEA:
        case DEBUG_START_RAT_BEDROOM:
        case DEBUG_START_RAT_CLASSES:
        case DEBUG_START_RAT_REPORT:
            start_in_rat_quest(point);
            break;
        case DEBUG_START_COLD_IRON_OFFER:
        case DEBUG_START_COLD_IRON_FORGE:
            debug_start_cold_iron(point == DEBUG_START_COLD_IRON_FORGE);
            break;
        case DEBUG_START_CHAINS_OFFER:
        case DEBUG_START_CHAINS_HOIST:
        case DEBUG_START_CHAINS_REPORT:
            debug_start_chains(point);
            break;
        case DEBUG_START_MIRROR_ROOM:
            debug_start_mirror_room();
            break;
        case DEBUG_START_FORD_OFFER:
        case DEBUG_START_FORD_ROCK:
        case DEBUG_START_FORD_REPORT:
            debug_start_ford(point);
            break;
        case DEBUG_START_BRIAR_OFFER:
        case DEBUG_START_BRIAR_REPORT:
            debug_start_briar(point == DEBUG_START_BRIAR_REPORT);
            break;
        case DEBUG_START_BELL_OFFER:
        case DEBUG_START_BELL_GRAVE:
        case DEBUG_START_BELL_REPORT:
            debug_start_bell(point);
            break;
        case DEBUG_START_KNIGHT_OFFER:
        case DEBUG_START_KNIGHT_STAND:
        case DEBUG_START_KNIGHT_REPORT:
            debug_start_knight(point);
            break;
        case DEBUG_START_HOUR_BAKERY:
        case DEBUG_START_HOUR_CLOCKS:
        case DEBUG_START_HOUR_REPORT:
            debug_start_hour(point);
            break;
        case DEBUG_START_SHIP_OFFER:
        case DEBUG_START_SHIP_SHORE:
        case DEBUG_START_SHIP_REPORT:
            debug_start_ship(point);
            break;
        case DEBUG_START_ROSE_DOOR:
        case DEBUG_START_ROSE_FIELD:
        case DEBUG_START_OLD_FOLD:
        case DEBUG_START_ROSE_RIVER:
        case DEBUG_START_ROSE_BRIDGE:
        case DEBUG_START_HALL_OF_CABINETS:
        case DEBUG_START_ROSE_HALL_TWO:
        case DEBUG_START_ROSE_GREEN:
            debug_start_rose(point);
            break;
        case DEBUG_START_BERTRAM_INN:
        case DEBUG_START_BERTRAM_TARN:
        case DEBUG_START_BERTRAM_TOR:
        case DEBUG_START_BERTRAM_CRAG:
        case DEBUG_START_BERTRAM_ROOM:
        case DEBUG_START_BERTRAM_SHORE:
        case DEBUG_START_BERTRAM_STRAND:
        case DEBUG_START_BERTRAM_BEAST:
        case DEBUG_START_BERTRAM_TRUTH:
            debug_start_bertram(point);
            break;
        case DEBUG_START_BURGLAR_BOOT:
        case DEBUG_START_BURGLAR_MILL:
        case DEBUG_START_BURGLAR_LAKE:
        case DEBUG_START_BURGLAR_WATCH:
        case DEBUG_START_BURGLAR_CART:
        case DEBUG_START_BURGLAR_KITCHEN:
        case DEBUG_START_BURGLAR_QUARRY:
        case DEBUG_START_BURGLAR_GRANARY:
        case DEBUG_START_BURGLAR_LOCK:
        case DEBUG_START_BURGLAR_LOCK_TWO:
        case DEBUG_START_BURGLAR_OSBERT:
        case DEBUG_START_BURGLAR_ROUNDS:
            debug_start_burglar(point);
            break;
        case DEBUG_START_FAMILIAR_ABBEY:
        case DEBUG_START_FAMILIAR_KEEP:
        case DEBUG_START_FAMILIAR_NEST:
        case DEBUG_START_FAMILIAR_HOME:
            debug_start_familiar(point);
            break;
        case DEBUG_START_MOON_ROAD:
            debug_start_moon_road();
            break;
        case DEBUG_START_ISOLDE_OFFER:
        case DEBUG_START_ISOLDE_FULL:
            debug_start_isolde(point == DEBUG_START_ISOLDE_FULL);
            break;
        case DEBUG_START_STONEHAVEN_GATE:
            // Just south of the sign where the road comes into the town from the northwest.
            debug_start_reader(FLAG_COUNT);
            stand_by(positions::StonehavenGateSign, 0, 1, WEST);
            break;
        case DEBUG_START_READER_ODILE:
            debug_start_reader(FLAG_READER_ODILE);
            stand_by(positions::InnDoor, 0, 1, NORTH);
            break;
        case DEBUG_START_RUBBINGS_OFFER:
            // Edda is the lead, so the first word with her ends the search and brings the offer.
            debug_start_reader(FLAG_READER_EDDA);
            stand_by(positions::EddaTable, 0, 1, NORTH);
            break;
        case DEBUG_START_RUBBINGS_EAST:
        case DEBUG_START_RUBBINGS_OAK:
        case DEBUG_START_RUBBINGS_QUARRY:
        case DEBUG_START_RUBBINGS_RUINS:
            debug_start_rubbings_marks((uint8_t)(point - DEBUG_START_RUBBINGS_EAST));
            break;
        case DEBUG_START_RUBBINGS_ANSELM:
            debug_start_rubbings_anselm();
            break;
        case DEBUG_START_FALLEN_OSWIN:
            stand_by(positions::OswinChurchDoor, 0, 1, NORTH);
            break;
        case DEBUG_START_FALLEN_FULL:
            game.set_flag(FLAG_MINE_QUEST_STARTED);
            game.set_flag(FLAG_MINE_QUEST_REPORTED);
            for(uint8_t spawn : {MINE_SKELETON_SPAWN, MINE_GOBLIN_SPAWN, MINE_RATS_SPAWN})
                game.set_flag(enemy_defeated_flag_at(spawn));
            party_add(party_new_member(NPC_GARRICK, MOVEMENT_CHARGE, ATTACK_REACH));
            party_add(party_new_member(NPC_ELIZA, MOVEMENT_STEP, ATTACK_SHOOT));
            party_add(party_new_member(NPC_BRENNA, MOVEMENT_VAULT, ATTACK_IMPACT));
            [[fallthrough]];
        case DEBUG_START_FALLEN_MATTHIAS:
        case DEBUG_START_FALLEN_RECRUIT:
            stand_by(positions::MatthiasPews, 1, 0, WEST);
            break;
        case DEBUG_START_FALLEN_SEARCH:
        case DEBUG_START_FALLEN_STAIR:
            stand_by(positions::DormitoryStair, 0, 1, NORTH);
            break;
        case DEBUG_START_MALREC_CELLAR:
            debug_start_malrec_cellar();
            break;
        case DEBUG_START_FALLEN_MIRRORS:
            stand_by(positions::MalrecCellarMirrorA, 0, 1, NORTH);
            break;
        case DEBUG_START_FALLEN_DESK:
            stand_by(positions::MalrecCellarDesk, 0, 1, NORTH);
            break;
        case DEBUG_START_FALLEN_ANSELM:
            stand_by(positions::AnselmDesk, 0, 1, NORTH);
            break;
        case DEBUG_START_FALLEN_EDDA:
            stand_by(positions::EddaTable, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_EDDA:
        case DEBUG_START_BENEATH_REPORT:
            stand_by(positions::EddaTable, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_VAULT_DOOR:
            stand_by(positions::ArchiveVaultDoor, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_VAULT:
            debug_start_archive_vault();
            break;
        case DEBUG_START_BENEATH_RECEIPT:
            stand_by(positions::ArchiveVaultCase, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_IVEN:
        case DEBUG_START_BENEATH_BOOTS:
            stand_by(positions::IvenOffice, -1, 0, EAST);
            break;
        case DEBUG_START_BENEATH_ARMORY:
            stand_by(positions::UndercroftDoor, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_UNDERCROFT:
            debug_start_undercroft();
            break;
        case DEBUG_START_BENEATH_SOUTH:
            stand_by(positions::UndercroftSouthStone, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_SPIKES:
            stand_by(positions::UndercroftSouthTrap, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_NORTH:
            stand_by(positions::UndercroftNorthStone, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_STORES:
            stand_by(positions::UndercroftNorthGate, 0, 1, NORTH);
            break;
        case DEBUG_START_BENEATH_CASE:
            stand_by(positions::UndercroftCase, 0, 1, NORTH);
            break;
        case DEBUG_START_EXPLORER_OFFER:
            start_in_quests(DEBUG_START_WATCHMAN_BRIDGE);
            stand_by(positions::NessaPost, 0, 3, NORTH);
            break;
        case DEBUG_START_EXPLORER_RETURN:
            // Bram has had the report. The way north over the bridge leads past Nessa.
            start_in_quests(DEBUG_START_GARRICK_HOME);
            stand_by(positions::BramPost, 0, 2, NORTH);
            break;
        case DEBUG_START_EXPLORER_ENTRANCE:
            start_with_explorer_quest();
            stand_by(positions::SunkenHallEntrance, 0, 2, NORTH);
            break;
        case DEBUG_START_BARN_CELLAR:
            debug_start_barn_cellar();
            break;
        case DEBUG_START_PRACTICE:
            start_in_quests(DEBUG_START_WATCHMAN_BRIDGE);
            game.set_flag(enemy_defeated_flag_at(CAMP_RATS_SPAWN));
            game.practice_timer = 250; // Five seconds at 50 exploration frames per second.
            // Keep the camp outside the view so the rats can return as soon as it resets.
            stand_by(positions::CampRats, 4, -3, SOUTH);
            break;
        case DEBUG_START_TROUBLE_OFFER:
        case DEBUG_START_TROUBLE_REPORT:
        case DEBUG_START_WATCHMAN_BRIDGE:
            stand_by(positions::BramPost, 0, -1, SOUTH);
            break;
        case DEBUG_START_TROUBLE_CLEARING:
            // East of the creatures, out of their reach.
            stand_by(positions::MineRat, 4, 1, WEST);
            break;
        case DEBUG_START_WATCHMAN_TOWER:
            stand_by(positions::WatchtowerDoor, 0, 1, NORTH);
            break;
        case DEBUG_START_WATCHMAN_ESCORT:
            stand_by(positions::WatchtowerDoor, 0, 1, EAST);
            break;
        case DEBUG_START_WATCHMAN_REPORT:
            stand_by(positions::BramBesideBridge, -1, 0, EAST);
            break;
        case DEBUG_START_GARRICK_HOME: {
            constexpr TilePos inside = handler_impl::house_inside(positions::GarrickDoor);
            stand_by(inside, 0, 0, NORTH);
            break;
        }
        case DEBUG_START_GUARDIAN_UNPREPARED:
        case DEBUG_START_GUARDIAN_ARMED:
        case DEBUG_START_GUARDIAN_EVEN:
        case DEBUG_START_GUARDIAN_VETERAN:
        case DEBUG_START_GUARDIAN_COMPANION:
            // Start outside the guardian's wake-up range so the party can prepare before
            // approaching.
            stand_by(positions::LandslideNorth, 0, -1, SOUTH);
            break;
        default:
            break;
    }
}
