#ifndef BATTLE_H
#define BATTLE_H

#include "rpg.h"

// A battle takes place on a fixed board of 8x4 cells that fills the display. Cells are row-major:
// cell = y * BATTLE_COLUMNS + x. Rules compare columns and rows, so a row wrap is never adjacency.
inline constexpr uint8_t BATTLE_COLUMNS = 8, BATTLE_ROWS = 4;
inline constexpr uint8_t BATTLE_CELLS = BATTLE_COLUMNS * BATTLE_ROWS;

// Up to four units on each side, in eight unit slots. A slot's team is stored on its unit, so the
// slots of the two sides may come in any order. The rules and the search accept any split of the
// slots; an encounter has at most BATTLE_SIDE_CAPACITY units per side.
inline constexpr uint8_t BATTLE_SIDE_CAPACITY = 4;
inline constexpr uint8_t BATTLE_UNIT_CAPACITY = 2 * BATTLE_SIDE_CAPACITY;
inline constexpr uint8_t BATTLE_NO_UNIT = BATTLE_UNIT_CAPACITY;

// The most HP a unit can hold.
inline constexpr uint8_t BATTLE_MAX_HP = 255;

// A voluntary move normally costs this much HP after engagement. A pass costs every living member
// of the passing team the same.
inline constexpr uint8_t BATTLE_MOVE_COST = 1;
// Engagement damage: a unit that moves deals this much to every enemy orthogonally adjacent to its
// destination.
inline constexpr uint8_t BATTLE_ENGAGEMENT_DAMAGE = 1;

constexpr uint8_t battle_max_engagement_damage() {
    uint8_t bonus = VAULT_FORCE_BONUS + VAULT_STRIKE_BONUS;
    constexpr uint8_t other_bonuses[] = {
        SPEARHEAD_BONUS + MOMENTUM_BONUS,
        LANDING_STRIKE_BONUS + SKYFALL_BONUS,
        WIDE_LANDING_BONUS + SKYFALL_BONUS,
        CUTBACK_BONUS,
        SLIPSTREAM_BONUS,
    };
    for(uint8_t other : other_bonuses)
        if(other > bonus)
            bonus = other;
    return (uint8_t)(BATTLE_ENGAGEMENT_DAMAGE + bonus);
}

enum BATTLE_TEAM : uint8_t { BATTLE_PARTY, BATTLE_ENEMY };

// Valid once a battle has ended through team elimination.
enum BATTLE_RESULT : uint8_t { BATTLE_VICTORY, BATTLE_DEFEAT };

// Marker values used only by the instrumented device-QA guest.
enum BATTLE_QA_PHASE : uint8_t {
    BATTLE_QA_BUSY, BATTLE_QA_INPUT, BATTLE_QA_RESULT, BATTLE_QA_FORMATION
};

struct BattleRect {
    uint8_t x, y, width, height;

    constexpr bool contains(uint8_t column, uint8_t row) const {
        return column >= x && column < x + width && row >= y && row < y + height;
    }
};

// Its tile IDs belong to one tileset, which need not be the overworld area's.
// A cell whose tile has collision in its tileset blocks: no unit stands on it or moves through it,
// no shot or thrust passes it, and no knockback pushes a unit onto it. A rogue's leap still passes
// over it, as it passes over units, but cannot land on it. `blocked` holds the same information as
// the tiles' collision, one bit per cell (bit x of blocked[y]), so the rules read four bytes
// instead of the collision table; the tests check that the two agree. Vault also jumps over
// intervening terrain and units. `screened` says, for every
// pair of cells, whether blocking terrain stands strictly between them on one row or column: for
// cells a and b, bit b % 8 of screened[a][b / 8]. Terrain never moves, so it is computed once at
// compile time, and a shot checks it with one load.
struct Battlefield {
    uint8_t tileset;
    uint8_t const PROGMEM* tiles; // BATTLE_CELLS row-major tile IDs.
    uint8_t blocked[4];           // One mask per row; BATTLE_ROWS is 4.
    uint8_t screened[32][4];      // BATTLE_CELLS by BATTLE_CELLS bits.
    BattleRect party_area, enemy_area;
};

// Cells are row-major, so one index gives both the column and the row.
constexpr uint8_t battle_column(uint8_t cell) {
    return cell % BATTLE_COLUMNS;
}

constexpr uint8_t battle_row(uint8_t cell) {
    return cell / BATTLE_COLUMNS;
}

constexpr uint8_t battle_cell(uint8_t column, uint8_t row) {
    return (uint8_t)(row * BATTLE_COLUMNS + column);
}

// Battlefields that encounters can name. Encounters and battles refer to one by its index.
enum BATTLEFIELD_ID : uint8_t {
    BATTLEFIELD_GROVE, BATTLEFIELD_MEADOW, BATTLEFIELD_RIVERBANK,
    BATTLEFIELD_MINE_GALLERY, BATTLEFIELD_MINE_CROSSING, BATTLEFIELD_MINE_CHAMBER,
    BATTLEFIELD_VAULT_HALL, BATTLEFIELD_VAULT_CRYPT, BATTLEFIELD_VAULT_COURT,
    BATTLEFIELD_HOUSE_TAVERN, BATTLEFIELD_HOUSE_STORE, BATTLEFIELD_HOUSE_HALL,
    BATTLEFIELD_WOODLAND_PATH, BATTLEFIELD_QUARRY, BATTLEFIELD_RUINED_WALL,
    BATTLEFIELD_CAVE_ROCKFALL, BATTLEFIELD_MINE_TRACKS, BATTLEFIELD_CRYSTAL_POOL,
    BATTLEFIELD_VAULT_PASSAGE, BATTLEFIELD_VAULT_SHRINE, BATTLEFIELD_VAULT_TOMBS,
    BATTLEFIELD_HOUSE_DINING_ROOM, BATTLEFIELD_HOUSE_KITCHEN, BATTLEFIELD_HOUSE_LIBRARY,
    BATTLEFIELD_VILLAGE_BRIDGE, BATTLEFIELD_RITUAL,
    BATTLEFIELD_COUNT
};

using BattlefieldSelection = uint32_t;
inline constexpr uint8_t BATTLEFIELD_SELECTION_BITS = sizeof(BattlefieldSelection) * 8;
static_assert(BATTLEFIELD_COUNT <= BATTLEFIELD_SELECTION_BITS);

constexpr BattlefieldSelection battlefield_bit(uint8_t field) {
    return field < BATTLEFIELD_SELECTION_BITS ? BattlefieldSelection(1) << field : 0;
}

template <typename... Fields>
constexpr BattlefieldSelection battlefields(Fields... fields) {
    return (BattlefieldSelection(0) | ... | battlefield_bit(fields));
}

inline constexpr BattlefieldSelection BATTLEFIELDS_WORLD =
    battlefields(BATTLEFIELD_GROVE, BATTLEFIELD_MEADOW, BATTLEFIELD_RIVERBANK,
                 BATTLEFIELD_WOODLAND_PATH, BATTLEFIELD_QUARRY, BATTLEFIELD_RUINED_WALL);
inline constexpr BattlefieldSelection BATTLEFIELDS_CAVE =
    battlefields(BATTLEFIELD_MINE_GALLERY, BATTLEFIELD_MINE_CROSSING, BATTLEFIELD_MINE_CHAMBER,
                 BATTLEFIELD_CAVE_ROCKFALL, BATTLEFIELD_MINE_TRACKS, BATTLEFIELD_CRYSTAL_POOL);
inline constexpr BattlefieldSelection BATTLEFIELDS_DUNGEON =
    battlefields(BATTLEFIELD_VAULT_HALL, BATTLEFIELD_VAULT_CRYPT, BATTLEFIELD_VAULT_COURT,
                 BATTLEFIELD_VAULT_PASSAGE, BATTLEFIELD_VAULT_SHRINE, BATTLEFIELD_VAULT_TOMBS);
inline constexpr BattlefieldSelection BATTLEFIELDS_HOUSE =
    battlefields(BATTLEFIELD_HOUSE_TAVERN, BATTLEFIELD_HOUSE_STORE, BATTLEFIELD_HOUSE_HALL,
                 BATTLEFIELD_HOUSE_DINING_ROOM, BATTLEFIELD_HOUSE_KITCHEN, BATTLEFIELD_HOUSE_LIBRARY);
inline constexpr BattlefieldSelection BATTLEFIELDS_BRIDGE = battlefield_bit(BATTLEFIELD_VILLAGE_BRIDGE);
inline constexpr BattlefieldSelection BATTLEFIELDS_RITUAL = battlefield_bit(BATTLEFIELD_RITUAL);
inline constexpr BattlefieldSelection BATTLEFIELDS_ALL =
    BATTLEFIELDS_WORLD | BATTLEFIELDS_CAVE | BATTLEFIELDS_DUNGEON | BATTLEFIELDS_HOUSE | BATTLEFIELDS_BRIDGE | BATTLEFIELDS_RITUAL;

constexpr BattlefieldSelection battlefields_for_tileset(uint8_t tileset) {
    switch(tileset) {
        case TILESET_WORLD: return BATTLEFIELDS_WORLD;
        case TILESET_CAVE: return BATTLEFIELDS_CAVE;
        case TILESET_DUNGEON: return BATTLEFIELDS_DUNGEON;
        case TILESET_HOUSE: return BATTLEFIELDS_HOUSE;
        default: return 0;
    }
}

constexpr BattlefieldSelection battlefields_for_area(uint8_t area) {
    return battlefields_for_tileset(area_tileset(area));
}

extern Battlefield const PROGMEM BATTLEFIELDS[BATTLEFIELD_COUNT];

// Whether a battlefield's cell is blocked by its terrain.
bool battle_blocked(uint8_t field, uint8_t cell);

enum BATTLE_MOVEMENT_TYPE : uint8_t {
    BATTLE_MOVEMENT_ORTHOGONAL,
    BATTLE_MOVEMENT_LEAP,
    BATTLE_MOVEMENT_VAULT,
    BATTLE_MOVEMENT_GLIDE,
};

enum BATTLE_ATTACK_GEOMETRY : uint8_t { BATTLE_ATTACK_LINE, BATTLE_ATTACK_DIAGONAL };

enum BATTLE_ATTACK_EFFECT : uint8_t {
    BATTLE_EFFECT_NONE,
    BATTLE_EFFECT_KNOCKBACK,
    BATTLE_EFFECT_DRAIN,
    BATTLE_EFFECT_RECOIL,
    BATTLE_EFFECT_FLANK,
    BATTLE_EFFECT_SPLASH,
};

// Movement and attack classes are independent. Their definitions stay in program memory.
struct MovementInfo {
    BATTLE_MOVEMENT_TYPE movement_type;
    uint8_t move_range;
};

// The damage an attack deals depends on its victim: `damage` against a victim at half its maximum
// HP or more, and `injured_damage` against a victim below half. Only Rend differs between the two.
struct AttackInfo {
    uint8_t attack_min, attack_max, damage, injured_damage;
    BATTLE_ATTACK_EFFECT effect : 3;
    BATTLE_ATTACK_GEOMETRY geometry : 1 = BATTLE_ATTACK_LINE;
};

inline constexpr MovementInfo MOVEMENT_INFO[MOVEMENT_CLASS_COUNT] = {
    {BATTLE_MOVEMENT_ORTHOGONAL, 1}, {BATTLE_MOVEMENT_ORTHOGONAL, 2},
    {BATTLE_MOVEMENT_VAULT, 2},      {BATTLE_MOVEMENT_GLIDE, 2}, {BATTLE_MOVEMENT_LEAP, 0},
};
inline constexpr AttackInfo ATTACK_INFO[ATTACK_CLASS_COUNT] = {
    {1, 1, 3, 3, BATTLE_EFFECT_NONE},                        // Strike
    {1, 2, 3, 3, BATTLE_EFFECT_NONE},                        // Reach
    {1, 1, 2, 2, BATTLE_EFFECT_DRAIN},                       // Drain
    {1, 1, 2, 4, BATTLE_EFFECT_NONE},                        // Rend
    {1, 1, 2, 2, BATTLE_EFFECT_KNOCKBACK},                   // Impact
    {2, 4, 3, 3, BATTLE_EFFECT_NONE},                        // Shoot
    {1, 1, 3, 3, BATTLE_EFFECT_RECOIL},                      // Recoil
    {2, 3, 2, 2, BATTLE_EFFECT_SPLASH},                      // Blast
    {1, 1, 3, 3, BATTLE_EFFECT_NONE, BATTLE_ATTACK_DIAGONAL}, // Arc
    {1, 1, 2, 2, BATTLE_EFFECT_FLANK},                       // Flank
};

// Absolute coordinate differences are enough to test movement on an empty board.
constexpr bool battle_move_reaches(BATTLE_MOVEMENT_TYPE type, uint8_t range, int dx, int dy) {
    switch(type) {
        case BATTLE_MOVEMENT_ORTHOGONAL:
            return !(dx && dy) && dx + dy > 0 && dx + dy <= range;
        case BATTLE_MOVEMENT_LEAP:
            return (dx == 2 && dy == 1) || (dx == 1 && dy == 2);
        case BATTLE_MOVEMENT_VAULT:
            return !(dx && dy) && dx + dy == range;
        case BATTLE_MOVEMENT_GLIDE:
            return dx == dy && dx > 0 && dx <= range;
    }
    return false;
}

// Each attack class's starting special. A special is an attack on the victim its class's normal
// attack reaches, and it costs its unit AP. Its damage is the normal damage plus `bonus_full` when
// the victim is at its maximum HP, or `bonus_injured` otherwise. Its effect applies with the
// class's own effect.
struct SpecialInfo {
    uint8_t ap, bonus_full, bonus_injured;
    BATTLE_ATTACK_EFFECT effect;
};

inline constexpr SpecialInfo SPECIAL_INFO[ATTACK_CLASS_COUNT] = {
    {2, 3, 3, BATTLE_EFFECT_NONE},      // Strike: Power Strike
    {2, 1, 1, BATTLE_EFFECT_KNOCKBACK}, // Reach: Driving Thrust
    {2, 3, 3, BATTLE_EFFECT_NONE},      // Drain: Siphon
    {2, 1, 3, BATTLE_EFFECT_NONE},      // Rend: Wound Hunter
    {2, 2, 2, BATTLE_EFFECT_KNOCKBACK}, // Impact: Crushing Bash
    {2, 4, 1, BATTLE_EFFECT_NONE},      // Shoot: Opening Shot
    {2, 2, 2, BATTLE_EFFECT_NONE},      // Recoil: Spring Blow
    {2, 2, 2, BATTLE_EFFECT_NONE},      // Blast: Detonation
    {2, 4, 4, BATTLE_EFFECT_NONE},      // Arc: Crescent Cut
    {2, 1, 1, BATTLE_EFFECT_NONE},      // Flank: Pincer Strike
};

// The display names of the starting specials, indexed by attack class.
inline constexpr char PROGMEM BATTLE_SPECIAL_NAMES[ATTACK_CLASS_COUNT][15] = {
    "Power Strike", "Driving Thrust", "Siphon",     "Wound Hunter", "Crushing Bash",
    "Opening Shot", "Spring Blow",    "Detonation", "Crescent Cut", "Pincer Strike",
};

inline constexpr uint8_t BATTLE_STARTER_LEVEL = 3;
inline constexpr uint8_t BATTLE_SIGNATURE_LEVEL = 5;
inline constexpr uint8_t BATTLE_SIGNATURE_AP = 3;
inline constexpr char PROGMEM BATTLE_SIGNATURE_NAMES[ATTACK_CLASS_COUNT][15] = {
    "Breach Cut", "Hooking Thrust", "Life Channel", "Feeding Frenzy", "Wall Slam",
    "Split Shot", "Backsweep",      "Implosion",    "Whirlwind",      "Combined Arms",
};

enum BATTLE_ATTACK_CHOICE : uint8_t {
    BATTLE_NORMAL,
    BATTLE_STARTER,
    BATTLE_SIGNATURE,
    BATTLE_SWAP, // The Showman's Hat: trade places with the target.
};

// Enemy IDs index immutable definitions, independently of the unit's team or artwork.
enum ENEMY_ID : uint8_t {
    ENEMY_WOLF,
    ENEMY_BRUTE,
    ENEMY_GIANT_BAT,
    ENEMY_GIANT_SPIDER,
    ENEMY_SKELETON,
    ENEMY_FLOATING_EYE,
    ENEMY_GIANT_RAT,
    ENEMY_GIANT_BEETLE,
    ENEMY_SNAKE,
    ENEMY_SLIME,
    ENEMY_ZOMBIE,
    ENEMY_GOBLIN,
    ENEMY_GHOST,
    ENEMY_MUSHROOM,
    ENEMY_GOLEM,
    ENEMY_MANTICORE,
    ENEMY_VETERAN,
    ENEMY_KING_SLIME,
    ENEMY_STONE_GIANT,
    ENEMY_MALREC,
    ENEMY_DRAGON,
    ENEMY_GARGOYLE, // Summoned in the wild. ENEMY_VETERAN is Voss alone.
    // Stronger kin of the creatures above, for the ground around Venlor's castle. Each shares its
    // original's artwork, classes and base rules and differs in health, ranks and AP.
    ENEMY_DIRE_MANTICORE, // Manticore
    ENEMY_DREAD_GARGOYLE, // Gargoyle
    ENEMY_SENTINEL,       // Golem
    ENEMY_WRAITH,         // Ghost
    ENEMY_SEER,           // Floating Eye
    ENEMY_SHOWMAN,        // Pettifer, who trades places with his creatures when he is hit.
    ENEMY_OSBERT,         // The treasurer, whose cloak puts him and his rats all around the party.
    ENEMY_COUNT
};

struct EnemyInfo {
    uint8_t max_hp, movement_class, attack_class, sprite_row;
    uint8_t movement_rank : 3 = 0;
    uint8_t attack_rank : 3 = 0;
    uint8_t starting_ap = 0;
};

extern EnemyInfo const PROGMEM ENEMY_INFO[];
char const PROGMEM* battle_enemy_name(uint8_t id);

// A source ID with the high bit clear indexes EnemyInfo. With the bit set it references one of
// the saved party's four slots. Team is independent of the source.
inline constexpr uint8_t BATTLE_PARTY_SOURCE = 0x80;
static_assert(ENEMY_COUNT <= BATTLE_PARTY_SOURCE);

constexpr uint8_t battle_party_id(uint8_t slot) {
    return (uint8_t)(BATTLE_PARTY_SOURCE | slot);
}

inline uint8_t battle_movement_class(uint8_t id) {
    return id & BATTLE_PARTY_SOURCE ? game.party.members[id & ~BATTLE_PARTY_SOURCE].movement_class
                                    : ENEMY_INFO[id].movement_class;
}

inline uint8_t battle_attack_class(uint8_t id) {
    return id & BATTLE_PARTY_SOURCE ? game.party.members[id & ~BATTLE_PARTY_SOURCE].attack_class
                                    : ENEMY_INFO[id].attack_class;
}

// A ROM cross-product lets hot rule paths read both definitions through one reference. It is
// derived from the independent class tables; no combined class ID is stored on any member.
struct BattleUnitRules {
    BATTLE_MOVEMENT_TYPE movement_type;
    uint8_t move_range;
    uint8_t attack_min, attack_max, damage, injured_damage;
    BATTLE_ATTACK_EFFECT effect : 3;
    BATTLE_ATTACK_GEOMETRY geometry : 1;
};

inline constexpr uint8_t BATTLE_RULE_COUNT = (uint8_t)MOVEMENT_CLASS_COUNT * ATTACK_CLASS_COUNT;

struct BattleRuleTable {
    BattleUnitRules classes[BATTLE_RULE_COUNT];
};

inline constexpr BattleRuleTable BATTLE_RULES = [] {
    BattleRuleTable table{};
    for(uint8_t m = 0; m < MOVEMENT_CLASS_COUNT; ++m)
        for(uint8_t a = 0; a < ATTACK_CLASS_COUNT; ++a) {
            auto const& move = MOVEMENT_INFO[m];
            auto const& attack = ATTACK_INFO[a];
            table.classes[m * ATTACK_CLASS_COUNT + a] = {
                move.movement_type, move.move_range,       attack.attack_min, attack.attack_max,
                attack.damage,      attack.injured_damage, attack.effect,     attack.geometry};
        }
    return table;
}();

inline uint8_t battle_rule_index(uint8_t id) {
    return (uint8_t)(battle_movement_class(id) * ATTACK_CLASS_COUNT + battle_attack_class(id));
}

inline BattleUnitRules const& battle_rules(uint8_t id) {
    return BATTLE_RULES.classes[battle_rule_index(id)];
}

// A distance of zero denotes a pair outside the attack's geometry.
constexpr bool battle_in_attack_range(BattleUnitRules const& rules, uint8_t distance) {
    return distance >= rules.attack_min && distance <= rules.attack_max;
}

// Party sources use the saved member's AP, freeing the low three bits of the local AP byte
// for spent equipment slots. Battle copies carry those flags and deployment resets them.
struct BattleUnit {
    uint8_t cell : 5;
    BATTLE_TEAM team : 1;
    uint8_t large : 1 = 0; // The dragon occupies a 2x2 square anchored at cell.
    uint8_t hp;
    uint8_t id;
    uint8_t ap = 0;

    constexpr BattleUnit() : cell(0), team(BATTLE_PARTY), hp(0), id(0) {}

    constexpr BattleUnit(uint8_t cell, uint8_t hp, uint8_t id, BATTLE_TEAM team, uint8_t ap = 0)
        : cell(cell), team(team), hp(hp), id(id), ap(ap) {}

    uint8_t equipment_used() const {
        return id & BATTLE_PARTY_SOURCE ? ap : 0;
    }

    void spend_equipment(uint8_t slots) {
        ap |= slots;
    }
};

static_assert(sizeof(BattleUnit) == 4, "placement, HP, source ID and enemy AP");
static_assert(SLOT_COUNT == 3, "one use flag per equipment slot");
static_assert(sizeof(EnemyInfo) == 6, "enemy statistics and artwork stay in ROM");

// The health with which the wearer of the Hero's Coat gets back up.
inline constexpr uint8_t HEROS_COAT_HP = 3;

// Whether a unit still has its rise: it wears the coat and has not fallen in this battle.
inline bool battle_heros_coat_ready(BattleUnit const& unit) {
    return (unit.id & BATTLE_PARTY_SOURCE) && !(unit.equipment_used() & (1 << SLOT_ARMOR)) &&
           game.party.members[unit.id & ~BATTLE_PARTY_SOURCE].equipment[SLOT_ARMOR] ==
               equipment_encode(ITEM_HEROS_COAT);
}

// Whether a unit wears the Burglar's Cloak, and so may start a battle on any open cell.
inline bool battle_starts_anywhere(BattleUnit const& unit) {
    return (unit.id & BATTLE_PARTY_SOURCE) &&
           game.party.members[unit.id & ~BATTLE_PARTY_SOURCE].equipment[SLOT_ARMOR] ==
               equipment_encode(ITEM_BURGLARS_CLOAK);
}

inline uint8_t battle_movement_rank(BattleUnit const& unit) {
    return unit.id & BATTLE_PARTY_SOURCE
               ? party_movement_perk_rank(game.party.members[unit.id & ~BATTLE_PARTY_SOURCE])
               : ENEMY_INFO[unit.id].movement_rank;
}

inline uint8_t battle_attack_rank(BattleUnit const& unit) {
    return unit.id & BATTLE_PARTY_SOURCE
               ? party_attack_perk_rank(game.party.members[unit.id & ~BATTLE_PARTY_SOURCE])
               : ENEMY_INFO[unit.id].attack_rank;
}

// How an encounter is fought.
enum BATTLE_KIND : uint8_t { BATTLE_FOUGHT, BATTLE_DUEL_ALONE, BATTLE_DUEL_PARTY };

// Encounters select boards and enemy presets. The selected board supplies deployment areas.
struct BattleEncounter {
    BattlefieldSelection fields;
    uint8_t enemy_count;
    uint8_t enemies[BATTLE_SIDE_CAPACITY];
    // A duel is fought by the traveler alone. It pays no gold or experience, and a loss is no Game
    // Over: the traveler's health is restored whichever way it ends. A bout is fought by the whole
    // party and ends the same way, except that nobody's health changes: the party is as it was
    // when the bout began, with the AP that it had.
    uint8_t duel = BATTLE_FOUGHT;
    // The enemies start on any open cells around the party, and not on their own side.
    bool ambush = false;
};

template <typename... Enemies>
constexpr BattleEncounter battle_encounter(BattlefieldSelection fields, Enemies... enemies) {
    static_assert(sizeof...(enemies) > 0 && sizeof...(enemies) <= BATTLE_SIDE_CAPACITY);
    return {fields, sizeof...(enemies), {(uint8_t)enemies...}};
}

template <typename... Enemies>
constexpr BattleEncounter battle_encounter(ENEMY_ID first, Enemies... enemies) {
    return battle_encounter(BATTLEFIELDS_WORLD, first, enemies...);
}

// An encounter whose enemies start all around the party.
template <typename... Enemies>
constexpr BattleEncounter battle_ambush(BattlefieldSelection fields, Enemies... enemies) {
    auto ambush = battle_encounter(fields, enemies...);
    ambush.ambush = true;
    return ambush;
}

constexpr BattleEncounter battle_duel(BattlefieldSelection fields, ENEMY_ID opponent) {
    return {fields, 1, {(uint8_t)opponent}, BATTLE_DUEL_ALONE};
}

// A bout: the whole party against the enemies, for no reward and at no risk.
template <typename... Enemies>
constexpr BattleEncounter battle_bout(BattlefieldSelection fields, Enemies... enemies) {
    auto bout = battle_encounter(fields, enemies...);
    bout.duel = BATTLE_DUEL_PARTY;
    return bout;
}

// Live combat state. It is plain data and copies cheaply, so a search can branch from it.
#pragma pack(push, 1)

struct BattleState {
    uint8_t field; // BATTLEFIELD_ID
    BattleUnit units[BATTLE_UNIT_CAPACITY];
    uint8_t unit_count;
    BATTLE_TEAM turn;
    uint16_t activations; // Full uint8 HP can require more than 255 activations.
    bool ended;
    BATTLE_RESULT result; // Meaningful only once ended is set.
};

#pragma pack(pop)

// A unit moves or attacks by naming the cell it targets. An empty destination is a move, and a
// destination holding an enemy is an attack. BATTLE_NO_UNIT instead names a team pass.
// Every action has exactly one outcome.
struct BattleAction {
    uint8_t unit_index;
    uint8_t destination;
};

// Search scratch stores an action in one byte: bits 0 to 4 hold the destination and bits 5 to 7 the
// unit. Every byte value names some action, so a pass is written as unit 0 targeting its own
// cell, which is never legal (see battle_pass_marker).
static_assert(BATTLE_CELLS == 32 && BATTLE_UNIT_CAPACITY <= 8,
              "a packed action holds a cell and a unit");

constexpr uint8_t battle_pack(BattleAction action) {
    return (uint8_t)(action.unit_index << 5 | action.destination);
}

constexpr BattleAction battle_unpack(uint8_t packed) {
    return BattleAction{(uint8_t)(packed >> 5), (uint8_t)(packed & (BATTLE_CELLS - 1))};
}

// The packed byte that stands for a pass in a position: unit 0 targeting its own cell. A
// unit never legally targets its own cell, alive (a friendly cell) or defeated, so the byte never
// names a legal action of that position.
constexpr uint8_t battle_pass_marker(BattleState const& state) {
    return state.units[0].cell;
}

// Count each movement pattern on the empty board. Occupancy can only reduce this bound.
constexpr uint8_t battle_moves_on_empty_board(MovementInfo const& move, int x, int y) {
    uint8_t count = 0;
    for(int ty = 0; ty < BATTLE_ROWS; ++ty)
        for(int tx = 0; tx < BATTLE_COLUMNS; ++tx)
            count += battle_move_reaches(move.movement_type, move.move_range,
                                         tx > x ? tx - x : x - tx, ty > y ? ty - y : y - ty);
    return count;
}

inline constexpr uint8_t BATTLE_MOVE_LIMIT = [] {
    uint8_t most = 0;
    // Reflecting across either board midline preserves the absolute distances to destinations.
    for(auto move : MOVEMENT_INFO) {
        if(move.movement_type == BATTLE_MOVEMENT_ORTHOGONAL)
            ++move.move_range; // Hare Boots can extend a walk by one cell.
        for(int y = 0; y < (BATTLE_ROWS + 1) / 2; ++y)
            for(int x = 0; x < (BATTLE_COLUMNS + 1) / 2; ++x) {
                uint8_t count = battle_moves_on_empty_board(move, x, y);
                if(count > most)
                    most = count;
            }
    }
    return most;
}();

constexpr uint8_t battle_action_bound(uint8_t actors) {
    return (uint8_t)(actors * BATTLE_MOVE_LIMIT + actors * (BATTLE_UNIT_CAPACITY - actors));
}

constexpr uint8_t battle_action_capacity() {
    uint8_t most = 0;
    for(uint8_t actors = 0; actors <= BATTLE_UNIT_CAPACITY; ++actors)
        if(battle_action_bound(actors) > most)
            most = battle_action_bound(actors);
    return most;
}

// Every legal action of one side fits here, so no enumeration is ever truncated.
inline constexpr uint8_t BATTLE_ACTION_CAPACITY = battle_action_capacity();
// Every legal action of one unit fits here: its moves and one attack on each other unit.
inline constexpr uint8_t BATTLE_UNIT_ACTION_CAPACITY = BATTLE_MOVE_LIMIT + BATTLE_UNIT_CAPACITY - 1;

// Nocturne Grove: the saved player party against two creatures.
bool battle_encounter_valid(BattleEncounter const PROGMEM* encounter);

// Deploys the saved party and the encounter's enemies; zero-HP members do not deploy.
void battle_begin(BattleState& state, BattleEncounter const PROGMEM* encounter);

// Before the first turn, a party unit may be put on an open cell of its side's deployment
// rectangle, or on any open cell with the Burglar's Cloak. An ally there trades places with it, and
// must be able to stand where it stood. An enemy's cell is never open.
bool battle_deploy_legal(BattleState const& state, uint8_t unit_index, uint8_t cell);
// Makes a legal placement. An illegal one does nothing.
void battle_deploy(BattleState& state, uint8_t unit_index, uint8_t cell);

// Writes final ally HP back to the saved roster, without changing its classes or membership. After
// a victory, every member of the saved party, including one that fell, recovers AP up to its
// maximum, and a fallen leader, the traveler, comes round with 1 HP.
struct BattleRewards {
    LevelUpNotice levels{};
    uint8_t gold_gained{};
};

BattleRewards battle_finish(BattleState const& state);
// The end of a duel, won or lost: the traveler is on their feet at full health, and their AP is
// what it was before the duel began, since specials spend it as the battle goes on.
void battle_finish_duel(uint8_t ap_before);
// The end of a bout, won or lost: everyone has the AP that they had before it began.
void battle_finish_bout(uint8_t const* ap_before);
uint8_t battle_max_hp(BattleUnit const& unit);
uint8_t battle_ap(BattleUnit const& unit);

// The living unit on a cell, or BATTLE_NO_UNIT. Defeated units occupy no cell.
uint8_t battle_unit_at(BattleState const& state, uint8_t cell);

// The cell one step from `cell` in `dir`. False when that step leaves the board.
bool battle_neighbor(uint8_t cell, DIRECTION dir, uint8_t& neighbor);

// The direction from `from` toward `to` along the axis with the larger difference, preferring the
// columns on a tie. For cells on one row or column it is the exact direction.
DIRECTION battle_direction(uint8_t from, uint8_t to);

// Primary damage before HP clamping. Positional bonuses use the current formation.
uint8_t battle_attack_damage(BattleState const& state, uint8_t attacker, uint8_t victim,
                             bool special = false);

struct BattleAttackImpact {
    uint8_t kills, damage, reflected;
};

// Damage and eliminations across all victims of a legal normal attack.
BattleAttackImpact battle_attack_impact(BattleState const& state, uint8_t attacker, uint8_t victim);
bool battle_flank_supported(BattleState const& state, uint8_t attacker, uint8_t victim);
uint8_t battle_splash_targets(BattleState const& state, uint8_t attacker, uint8_t victim);
bool battle_reach_through_ally(BattleState const& state, BattleUnit const& attacker,
                               uint8_t destination);
// The sprite row a unit is drawn with.
uint8_t battle_sprite_row(BattleUnit const& unit);

// True when the living unit's movement pattern reaches an open destination. Ground moves also
// require every cell on the path to be open.
// Ignores whose turn it is.
bool battle_can_move_to(BattleState const& state, uint8_t unit_index, uint8_t destination);

// Whether a living unit or blocking terrain stands strictly between two cells on one row or column.
// The rules use it for attacks and orthogonal moves, and the evaluation uses it for the same
// attacks.
bool battle_line_blocked(BattleState const& state, uint8_t a, uint8_t b);

// True when opposing living units satisfy the attack geometry and range, with clear line of sight
// for ranged attacks. Ignores whose turn it is, so the evaluation can ask about either side.
bool battle_can_attack(BattleState const& state, uint8_t attacker, uint8_t victim);

// An action is legal when the battle is running, the unit is alive and belongs to the side to act,
// and the destination is either an empty cell its movement reaches or an enemy it can attack. A
// friendly destination is never legal. Player input and enemy AI both use this check.
bool battle_legal(BattleState const& state, BattleAction action);

// The canonical legal-action enumeration, which player input, rendering, and the search all use. It
// writes packed actions to `out`: first every attack, by acting unit and then victim, in ascending
// index order; then every move, by unit in ascending index order, then north, east, south, and west
// (nearest cell first), the knight offsets clockwise from north-north-east, or the diagonal
// directions clockwise from northeast (nearest first). It returns the count
// and stores the number of leading attacks in `attacks`. Each legal action appears exactly once.
// `out` must hold BATTLE_ACTION_CAPACITY actions.
// When deferring moves, returns the attack prefix if present. The search can append the moves
// separately if its first attack does not cut off the node.
uint8_t battle_actions(BattleState const& state, uint8_t* out, uint8_t& attacks,
                       bool defer_moves = false);

// Writes just the movement suffix in the same order as battle_actions.
uint8_t battle_moves(BattleState const& state, uint8_t* out);

// The same enumeration for one unit, in the same order. It is empty when the unit is not in the
// battle or cannot act. `out` must hold BATTLE_UNIT_ACTION_CAPACITY actions.
uint8_t battle_unit_actions(BattleState const& state, uint8_t unit_index, uint8_t* out,
                            uint8_t& attacks);

// Scratch for action lists, so no caller keeps a list on its own frame. It is battle_action_scratch
// in the runtime workspace (runtime_workspace.h), and it holds BATTLE_ACTION_CAPACITY actions and more.
inline constexpr uint8_t BATTLE_ACTION_SCRATCH_CAPACITY = 82;
static_assert(BATTLE_ACTION_SCRATCH_CAPACITY >= BATTLE_ACTION_CAPACITY, "a whole side's list fits");

// True when the side to act has at least one legal action. It lists in battle_action_scratch.
bool battle_can_act(BattleState const& state);

// What a legal action does to the opposing side, from the most urgent kind to the least. A win
// defeats every remaining opponent, by an attack or by a move's engagement damage, and ends the
// battle at once, even when a sacrificing mover falls too. A kill defeats at least one opponent.
// Damage is any other action that hurts an opponent: every attack, and a move that engages an
// adjacent enemy. A quiet move hurts no opponent; it only costs its mover HP.
enum BATTLE_ACTION_KIND : uint8_t {
    BATTLE_ACTION_WIN,
    BATTLE_ACTION_KILL,
    BATTLE_ACTION_ATTACK, // Damage without a kill: every other attack, and engaging moves.
    BATTLE_ACTION_MOVE,   // A quiet move.
};

BATTLE_ACTION_KIND battle_action_kind(BattleState const& state, BattleAction action);

// HP cost of a voluntary move if battle continues after engagement.
uint8_t battle_move_cost(BattleUnit const& actor, bool engages, uint8_t destination = BATTLE_CELLS);
uint8_t battle_engagement_equipment_bonus(BattleUnit const& actor);

// Unit bits for engagement away from the orthogonal landing neighbors.
uint8_t battle_extra_engagement(BattleState const& state, BattleUnit const& actor,
                                uint8_t destination);

// The engagement a move to `destination` would make: how many living enemies of the unit stand
// orthogonally adjacent to it, how many are defeated, and how much HP is lost in total. The
// destination is assumed empty, as for any legal move.
struct BattleEngagement {
    uint8_t hits, kills, damage;
};

BattleEngagement battle_engagement(BattleState const& state, uint8_t unit_index,
                                   uint8_t destination);
// Reuses a mask already obtained from battle_extra_engagement for this move.
BattleEngagement battle_engagement(BattleState const& state, uint8_t unit_index,
                                   uint8_t destination, uint8_t extra);

// Whether two cells share an edge: a row apart (a difference of BATTLE_COLUMNS), or one apart on
// the same row, so a row wrap is never adjacency.
constexpr bool battle_cells_adjacent(uint8_t a, uint8_t b) {
    uint8_t difference = a > b ? (uint8_t)(a - b) : (uint8_t)(b - a);
    return difference == BATTLE_COLUMNS || (difference == 1 && battle_row(a) == battle_row(b));
}

// Resolves a legal action, all of it, before deciding whether the battle has ended.
//
// A move (an empty destination) has three effects in order: the unit stands on its destination;
// every living enemy orthogonally adjacent to the destination takes engagement damage, once
// each, then the mover pays the move cost. A unit with 1 HP may move, deal its engagement
// damage, and fall. When the engagement defeats the last opponent, the battle ends there, the
// acting side wins, and the price is never paid, so a 1 HP unit that finishes the battle this way
// survives it. Engagement damage ignores the mover's attack pattern and never triggers an attack
// effect.
//
// An attack applies primary and splash damage, then any healing and displacement, before checking
// for a winner. Forced displacement costs no HP and deals no engagement damage.
//
// A wearer of the Hero's Coat who falls for the first time in a battle gets back up at once
// with HEROS_COAT_HP, from any damage, so they are never counted as down.
//
// Then the battle ends once a side has no living unit. The acting side wins when no opponent is
// left; it wins before its mover pays, so the two sides never fall together. When an action removes
// only the acting side's last unit (a move that costs its last HP without winning), the opponent
// wins. There is no draw.
// BATTLE_NO_UNIT applies a team-wide pass instead of a unit action.
void battle_apply(BattleState& state, BattleAction action);

// After a legal attack has been established for this state, returns the offer's row count.
// Zero means the attack can proceed directly. Two adds the starter, and three adds the signature.
uint8_t battle_legal_attack_offer_rows(BattleState const& state, BattleAction action);

// The actor needs enough AP and a legal target. Party sources also need the unlock level.
bool battle_special_legal(BattleState const& state, BattleAction action,
                          BATTLE_ATTACK_CHOICE choice = BATTLE_STARTER);
// Resolves a legal special attack the way battle_apply resolves an attack, and first spends the
// actor's AP. An illegal action does nothing.
void battle_apply_special(BattleState& state, BattleAction action,
                          BATTLE_ATTACK_CHOICE choice = BATTLE_STARTER);

// Enemies use the highest available special when attacking. The search uses the same choice.
BATTLE_ATTACK_CHOICE battle_enemy_attack_choice(BattleState const& state, BattleAction action);

// The Showman's Hat: once in a battle, its wearer trades places with any other living unit,
// friend or foe, as its side's action. The action names the wearer and the cell of the other unit.
// The dragon's bulk cannot be moved. Nobody pays HP and nothing is engaged. The enemy's search does
// not offer it to the party, so it never plans for one.
bool battle_swap_legal(BattleState const& state, BattleAction action);
// Makes a legal swap. An illegal one does nothing.
void battle_swap(BattleState& state, BattleAction action);
// The units that one unit can swap with now, one bit per unit: none without an unspent hat.
uint8_t battle_swap_targets(BattleState const& state, uint8_t unit_index);
// Whether the side to act has a unit that can still swap.
bool battle_can_swap(BattleState const& state);

// Every living unit on the passing side loses BATTLE_MOVE_COST, which can defeat the whole team.
// It counts as one activation. Player and AI may pass voluntarily; settling passes automatically
// when no unit can move or attack. A move that would cost a unit its last HP is still a move.
void battle_pass(BattleState& state);

// Passes while the side to act has no legal action. Returns the number of passes. Every pass costs
// HP, so settling without actions always returns.
uint16_t battle_settle(BattleState& state);

uint8_t battle_living(BattleState const& state, BATTLE_TEAM team);

// Runs the battle until its result is acknowledged or the pause menu exits to Load or New Game.
// PLAY_CONTINUE signals a victory. PLAY_GAME_OVER signals a defeat, except in a duel or a bout,
// which end in PLAY_DUEL_LOST.
PLAY_EXIT battle_show(BattleEncounter const PROGMEM* encounter);

#endif
