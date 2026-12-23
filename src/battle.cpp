#include "battle.h"
#include "battle_dragon.h"
#include "npc.h"
#include "runtime_workspace.h"
#include "tile_ids.h"

// The guest inlines the marked rules helpers into the evaluation, so they add no frame at the
// search's deepest point. Host compilers decide for themselves.
#if defined(__clang__)
#define BATTLE_ALWAYS_INLINE __attribute__((always_inline))
#else
#define BATTLE_ALWAYS_INLINE
#endif

bool battle_blocked(uint8_t field, uint8_t cell) {
    return (BATTLEFIELDS[field].blocked[battle_row(cell)] >> battle_column(cell)) & 1;
}

static ITEM_ID battle_equipment(BattleUnit const& unit, EQUIPMENT_SLOT slot) {
    if(unit.id & BATTLE_PARTY_SOURCE)
        return equipment_get(game.party.members[unit.id & ~BATTLE_PARTY_SOURCE], slot);
    return ITEM_NONE;
}

static constexpr uint8_t slot_bit(EQUIPMENT_SLOT slot) {
    return (uint8_t)(1 << slot);
}

// Check every independent class combination, including those not used by an enemy preset.
constexpr bool battle_classes_fit() {
    for(auto const& rules : BATTLE_RULES.classes) {
        if(!rules.attack_min || rules.attack_min > rules.attack_max ||
           (rules.geometry == BATTLE_ATTACK_DIAGONAL && rules.attack_max != 1) ||
           rules.damage > 15 || rules.injured_damage > 15)
            return false;
    }
    return true;
}

static_assert(battle_classes_fit());

RPG_NOINLINE bool battle_encounter_valid(BattleEncounter const PROGMEM* encounter) {
    if(!encounter || !encounter->fields || (encounter->fields & ~BATTLEFIELDS_ALL) ||
       !encounter->enemy_count || encounter->enemy_count > BATTLE_SIDE_CAPACITY)
        return false;

    for(uint8_t i = 0; i < encounter->enemy_count; ++i)
        if(encounter->enemies[i] >= ENEMY_COUNT ||
           ((encounter->enemies[i] == ENEMY_KING_SLIME || encounter->enemies[i] == ENEMY_MALREC ||
             encounter->enemies[i] == ENEMY_DRAGON) &&
            encounter->enemy_count != 1))
            return false;
    return true;
}

// The nonzero xorshift has 65,535 outputs. Reject the incomplete final bucket
// so every eligible field or cell has the same chance of being selected.
static uint8_t random_choice(uint8_t count) {
    uint16_t limit = UINT16_MAX - UINT16_MAX % count;
    uint16_t roll;
    do {
        roll = (uint16_t)(rng_next() - 1);
    } while(roll >= limit);
    return (uint8_t)(roll % count);
}

static uint8_t select_battlefield(BattlefieldSelection selection) {
    uint8_t count = 0;
    for(auto bits = selection; bits; bits >>= 1)
        count += bits & 1;
    uint8_t pick = random_choice(count);
    for(uint8_t field = 0; ; ++field, selection >>= 1)
        if((selection & 1) && pick-- == 0)
            return field;
}

RPG_NOINLINE static void deploy(BattleState& state, BattleEncounter const PROGMEM* encounter,
                                BattleRect area, BATTLE_TEAM team) {
    uint8_t cells[BATTLE_CELLS];
    uint8_t available = 0;
    for(uint8_t y = area.y; y < area.y + area.height; ++y)
        for(uint8_t x = area.x; x < area.x + area.width; ++x) {
            uint8_t cell = battle_cell(x, y);
            if(!battle_blocked(state.field, cell) && battle_unit_at(state, cell) == BATTLE_NO_UNIT)
                cells[available++] = cell;
        }

    // A duel leaves the traveler to fight alone.
    uint8_t count = team == BATTLE_ENEMY                   ? encounter->enemy_count
                    : encounter->duel == BATTLE_DUEL_ALONE ? 1
                                                           : game.party.count;
    for(uint8_t i = 0; i < count; ++i) {
        uint8_t id = team == BATTLE_PARTY ? battle_party_id(i) : encounter->enemies[i];
        uint8_t hp = team == BATTLE_PARTY ? game.party.members[i].hp : ENEMY_INFO[id].max_hp;
        if(!hp)
            continue;
        uint8_t pick = random_choice(available);
        uint8_t ap = team == BATTLE_ENEMY ? ENEMY_INFO[id].starting_ap : 0;
        state.units[state.unit_count++] = {cells[pick], hp, id, team, ap};
        cells[pick] = cells[--available];
    }
}

void battle_begin(BattleState& state, BattleEncounter const PROGMEM* encounter) {
    state = {};
    state.result = BATTLE_DEFEAT;
    if(!battle_encounter_valid(encounter)) {
        state.ended = true;
        return;
    }

    // New and loaded games already provide a nonzero seed.
    if(!game.rng)
        game.rng = 0xbabe;
    state.field = encounter->enemies[0] == ENEMY_DRAGON ? (uint8_t)BATTLEFIELD_RITUAL
                                                       : select_battlefield(encounter->fields);
    auto const& field = BATTLEFIELDS[state.field];
    auto const& party = field.party_area;
    auto const& enemy = field.enemy_area;
    deploy(state, encounter, {party.x, party.y, party.width, party.height}, BATTLE_PARTY);
    if(encounter->enemies[0] == ENEMY_DRAGON)
        dragon::deploy(state);
    else if(encounter->ambush)
        deploy(state, encounter, {0, 0, BATTLE_COLUMNS, BATTLE_ROWS}, BATTLE_ENEMY);
    else
        deploy(state, encounter, {enemy.x, enemy.y, enemy.width, enemy.height}, BATTLE_ENEMY);
    if(!battle_living(state, BATTLE_PARTY))
        state.ended = true;
}

bool battle_deploy_legal(BattleState const& state, uint8_t unit_index, uint8_t cell) {
    if(unit_index >= state.unit_count || cell >= BATTLE_CELLS)
        return false;
    auto const& unit = state.units[unit_index];
    if(!unit.hp || unit.team != BATTLE_PARTY || unit.cell == cell)
        return false;
    auto const& party = BATTLEFIELDS[state.field].party_area;
    BattleRect const area{party.x, party.y, party.width, party.height};
    auto stands = [&](BattleUnit const& who, uint8_t at) {
        return !battle_blocked(state.field, at) &&
               (area.contains(battle_column(at), battle_row(at)) || battle_starts_anywhere(who));
    };
    if(!stands(unit, cell))
        return false;
    uint8_t const other = battle_unit_at(state, cell);
    return other == BATTLE_NO_UNIT ||
           (state.units[other].team == BATTLE_PARTY && stands(state.units[other], unit.cell));
}

void battle_deploy(BattleState& state, uint8_t unit_index, uint8_t cell) {
    if(!battle_deploy_legal(state, unit_index, cell))
        return;
    uint8_t const other = battle_unit_at(state, cell);
    if(other != BATTLE_NO_UNIT)
        state.units[other].cell = state.units[unit_index].cell;
    state.units[unit_index].cell = cell;
}

static void victory_heal(PartyMember& member, uint8_t amount) {
    member.hp = recover(member.hp, party_max_hp(member), amount);
}

RPG_NOINLINE static void victory_heal_ally(BattleState const& state, BattleUnit const& wearer,
                                          bool adjacent) {
    uint8_t target = PARTY_CAPACITY;
    uint8_t missing = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& ally = state.units[i];
        if(&ally == &wearer || !ally.hp || ally.team != wearer.team ||
           !(ally.id & BATTLE_PARTY_SOURCE) ||
           (adjacent && !battle_cells_adjacent(ally.cell, wearer.cell)))
            continue;
        uint8_t slot = ally.id & ~BATTLE_PARTY_SOURCE;
        uint8_t maximum = party_max_hp(game.party.members[slot]);
        uint8_t deficit = ally.hp < maximum ? maximum - ally.hp : 0;
        if(deficit > missing || (deficit && deficit == missing && slot < target)) {
            missing = deficit;
            target = slot;
        }
    }
    if(target < PARTY_CAPACITY)
        victory_heal(game.party.members[target], adjacent ? 2 : 1);
}

static bool whole_party_survived(BattleState const& state) {
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(state.units[i].team == BATTLE_PARTY && !state.units[i].hp)
            return false;
    return true;
}

BattleRewards battle_finish(BattleState const& state) {
    BattleRewards rewards;
    static_assert(BATTLE_UNIT_CAPACITY * 3 <= UINT8_MAX);
    uint8_t gold = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(unit.team == BATTLE_PARTY && (unit.id & BATTLE_PARTY_SOURCE))
            game.party.members[unit.id & ~BATTLE_PARTY_SOURCE].hp = unit.hp;
        // Defeated units stay in the roster, so this counts every enemy deployed.
        if(unit.team == BATTLE_ENEMY)
            gold += 3;
    }
    if(!state.ended || state.result != BATTLE_VICTORY)
        return rewards;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(!unit.hp || unit.team != BATTLE_PARTY || !(unit.id & BATTLE_PARTY_SOURCE))
            continue;
        auto& member = game.party.members[unit.id & ~BATTLE_PARTY_SOURCE];
        switch(equipment_get(member, SLOT_RELIC)) {
            case ITEM_SURVIVORS_RIBBON:
                victory_heal(member, 1);
                break;
            case ITEM_FERRY_BEAD:
                victory_heal_ally(state, unit, true);
                break;
            case ITEM_SPLIT_BUTTON:
                if(unit.hp == 1)
                    victory_heal(member, 4);
                break;
            case ITEM_LUNAR_DIAL:
                if(!member.ap)
                    victory_heal(member, 2);
                break;
            case ITEM_HEARTH_EMBER:
                if(whole_party_survived(state)) {
                    victory_heal(member, 2);
                    victory_heal_ally(state, unit, false);
                }
                break;
            default:
                break;
        }
        if(equipment_get(member, SLOT_ARMOR) == ITEM_FIELD_ROBE &&
           unit.hp <= party_max_hp(member) / 2)
            victory_heal(member, 2);
    }
    for(uint8_t i = 0; i < game.party.count; ++i)
        gold += equipment_get(game.party.members[i], SLOT_RELIC) == ITEM_SLUICE_TALLY;
    uint16_t wallet_room = UINT16_MAX - game.gold;
    rewards.gold_gained = gold < wallet_room ? gold : (uint8_t)wallet_room;
    game.gold += rewards.gold_gained;
    // Every member recovers and earns experience, including one that fell or did not deploy.
    for(uint8_t i = 0; i < game.party.count; ++i) {
        PartyMember& member = game.party.members[i];
        member.ap =
            recover(member.ap, party_max_ap(member),
                    PARTY_VICTORY_AP + (equipment_get(member, SLOT_RELIC) == ITEM_DAWN_PENDANT));
        rewards.levels.award(game.party, i, party_victory_experience(member));
    }
    // The traveler leads the party, and comes round from a fall once the battle is won.
    if(!game.party.members[0].hp)
        game.party.members[0].hp = 1;
    return rewards;
}

void battle_finish_duel(uint8_t ap_before) {
    PartyMember& traveler = game.party.members[0];
    // The duel fights on a copy, so the traveler's HP is still what it was when it began: restored
    // to the maximum, and a surplus that they entered with is not taken away.
    traveler.hp = recover(traveler.hp, party_max_hp(traveler), party_max_hp(traveler));
    traveler.ap = ap_before;
}

void battle_finish_bout(uint8_t const* ap_before) {
    // The bout fights on copies, so only the AP that specials spend has changed.
    for(uint8_t i = 0; i < game.party.count; ++i)
        game.party.members[i].ap = ap_before[i];
}

uint8_t battle_max_hp(BattleUnit const& unit) {
    return unit.id & BATTLE_PARTY_SOURCE
               ? party_max_hp(game.party.members[unit.id & ~BATTLE_PARTY_SOURCE])
               : ENEMY_INFO[unit.id].max_hp;
}

uint8_t battle_ap(BattleUnit const& unit) {
    if(unit.large)
        return unit.ap & dragon::AP_MASK;
    return unit.id & BATTLE_PARTY_SOURCE ? game.party.members[unit.id & ~BATTLE_PARTY_SOURCE].ap
                                         : unit.ap;
}

static uint8_t single_cell_unit_at(BattleState const& state, uint8_t cell) {
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(state.units[i].cell == cell && state.units[i].hp)
            return i;
    return BATTLE_NO_UNIT;
}

RPG_NOINLINE uint8_t battle_unit_at(BattleState const& state, uint8_t cell) {
    if(dragon::present(state) && dragon::boss(state).hp && dragon::covers(dragon::boss(state).cell, cell))
        return state.unit_count - 1;
    return single_cell_unit_at(state, cell);
}

bool battle_neighbor(uint8_t cell, DIRECTION dir, uint8_t& neighbor) {
    uint8_t x = cell % BATTLE_COLUMNS, y = cell / BATTLE_COLUMNS;
    switch(dir) {
        case NORTH:
            if(!y)
                return false;
            neighbor = (uint8_t)(cell - BATTLE_COLUMNS);
            return true;
        case EAST:
            if(x + 1 == BATTLE_COLUMNS)
                return false;
            neighbor = (uint8_t)(cell + 1);
            return true;
        case SOUTH:
            if(y + 1 == BATTLE_ROWS)
                return false;
            neighbor = (uint8_t)(cell + BATTLE_COLUMNS);
            return true;
        case WEST:
            if(!x)
                return false;
            neighbor = (uint8_t)(cell - 1);
            return true;
        default:
            return false;
    }
}

DIRECTION battle_direction(uint8_t from, uint8_t to) {
    int8_t dx = (int8_t)(battle_column(to) - battle_column(from));
    int8_t dy = (int8_t)(battle_row(to) - battle_row(from));
    int8_t ax = dx < 0 ? (int8_t)-dx : dx, ay = dy < 0 ? (int8_t)-dy : dy;
    if(ax >= ay && ax)
        return dx > 0 ? EAST : WEST;
    return dy > 0 ? SOUTH : NORTH;
}

static bool at_range(uint8_t from, uint8_t to, uint8_t distance) {
    uint8_t delta = from < to ? to - from : from - to;
    return (delta == distance && battle_row(from) == battle_row(to)) ||
           delta == distance * BATTLE_COLUMNS;
}

static uint8_t difference(uint8_t a, uint8_t b) {
    return a > b ? (uint8_t)(a - b) : (uint8_t)(b - a);
}

static bool long_move(uint8_t from, uint8_t to) {
    return difference(battle_column(from), battle_column(to)) >= 2 ||
           difference(battle_row(from), battle_row(to)) >= 2;
}

static uint8_t diagonal_distance(uint8_t a, uint8_t b) {
    uint8_t dx = difference(battle_column(a), battle_column(b));
    uint8_t dy = difference(battle_row(a), battle_row(b));
    return dx == dy ? dx : 0;
}

RPG_NOINLINE static uint8_t adjacent_allies(BattleState const& state, uint8_t ally, uint8_t cell,
                                            bool first_only) {
    BATTLE_TEAM team = state.units[ally].team;
    uint8_t count = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(i != ally && unit.hp && unit.team == team && battle_cells_adjacent(unit.cell, cell)) {
            if(first_only)
                return 1;
            ++count;
        }
    }
    return count;
}

RPG_NOINLINE bool battle_flank_supported(BattleState const& state, uint8_t attacker,
                                         uint8_t victim) {
    return adjacent_allies(state, attacker, state.units[victim].cell, true);
}

BATTLE_ALWAYS_INLINE static inline bool battle_open_cell(BattleState const& state, uint8_t cell) {
    return !battle_blocked(state.field, cell) && battle_unit_at(state, cell) == BATTLE_NO_UNIT;
}

static uint8_t displacement_cell(BattleState const& state, uint8_t from, DIRECTION away) {
    uint8_t cell;
    if(battle_neighbor(from, away, cell) && battle_open_cell(state, cell))
        return cell;
    return BATTLE_CELLS;
}

static constexpr uint8_t ARC_GLANCING_DAMAGE = 2;

static uint8_t arc_perk_bonus(BattleState const& state, uint8_t attacker, uint8_t victim,
                              uint8_t rank) {
    auto const& from = state.units[attacker];
    auto const& to = state.units[victim];
    uint8_t bonus = rank >= CROSSCUT_RANK ? CROSSCUT_BONUS : 0;
    uint8_t distance = diagonal_distance(from.cell, to.cell);
    if(distance != 1)
        return distance ? bonus : 0;
    uint8_t a = battle_cell(battle_column(from.cell), battle_row(to.cell));
    uint8_t b = battle_cell(battle_column(to.cell), battle_row(from.cell));
    uint8_t first = battle_unit_at(state, a), second = battle_unit_at(state, b);
    if(first == BATTLE_NO_UNIT && second == BATTLE_NO_UNIT && !battle_blocked(state.field, a) &&
       !battle_blocked(state.field, b))
        bonus += OPEN_ANGLE_BONUS;
    if(rank >= INSIDE_ANGLE_RANK &&
       ((first < BATTLE_NO_UNIT && state.units[first].team != from.team) ||
        (second < BATTLE_NO_UNIT && state.units[second].team != from.team)))
        bonus += INSIDE_ANGLE_BONUS;
    return bonus;
}

BATTLE_ALWAYS_INLINE static inline uint8_t recoil_landing(BattleState const& state,
                                                           BattleUnit const& actor,
                                                           uint8_t target) {
    DIRECTION away = battle_direction(target, actor.cell);
    uint8_t landing = displacement_cell(state, actor.cell, away);
    if(landing < BATTLE_CELLS && battle_attack_rank(actor) >= SPRINGBACK_RANK) {
        uint8_t farther = displacement_cell(state, landing, away);
        if(farther < BATTLE_CELLS)
            return farther;
    }
    return landing;
}

// The retreat cell, the unit behind the victim, or the Arc damage bonus.
RPG_NOINLINE static uint8_t strike_geometry(BattleState const& state, uint8_t attacker,
                                            uint8_t victim, uint8_t attack) {
    auto const& actor = state.units[attacker];
    uint8_t to = state.units[victim].cell;
    if(attack == ATTACK_ARC) {
        uint8_t rank = battle_attack_rank(actor);
        return rank ? arc_perk_bonus(state, attacker, victim, rank) : 0;
    }
    if(attack == ATTACK_RECOIL)
        return recoil_landing(state, actor, to);
    if(state.units[victim].large)
        return BATTLE_NO_UNIT;
    if((attack == ATTACK_IMPACT && battle_attack_rank(actor) >= BODY_CHECK_RANK) ||
       (attack == ATTACK_SHOOT && battle_attack_rank(actor) >= PIERCING_SHOT_RANK)) {
        uint8_t behind;
        if(battle_neighbor(to, battle_direction(actor.cell, to), behind))
            return battle_unit_at(state, behind);
    }
    return BATTLE_NO_UNIT;
}

// Results encode class-specific geometry and formation checks in one byte.
BATTLE_ALWAYS_INLINE static inline uint8_t
attack_position(BattleState const& state, uint8_t attacker, uint8_t victim, uint8_t attack) {
    if(attack == ATTACK_BLAST)
        return battle_splash_targets(state, attacker, victim);
    if(attack == ATTACK_FLANK)
        return adjacent_allies(state, attacker, state.units[victim].cell,
                               battle_attack_rank(state.units[attacker]) < CONVERGING_BLADES_RANK);
    if(attack == ATTACK_STRIKE)
        return battle_attack_rank(state.units[attacker]) >= DUELIST_RANK &&
               adjacent_allies(state, victim, state.units[victim].cell, true);
    return strike_geometry(state, attacker, victim, attack);
}

RPG_NOINLINE static uint8_t primary_damage(BattleState const& state, uint8_t attacker_index,
                                           uint8_t victim_index, uint8_t attack, uint8_t position) {
    BattleUnit const& attacker = state.units[attacker_index];
    BattleUnit const& victim = state.units[victim_index];
    uint8_t rank = battle_attack_rank(attacker);
    AttackInfo const& rules = ATTACK_INFO[attack];
    uint8_t damage = rules.damage;
    if(attack == ATTACK_ARC && rank >= OPEN_ANGLE_RANK &&
       battle_cells_adjacent(attacker.cell, victim.cell))
        damage = ARC_GLANCING_DAMAGE;
    if(rules.injured_damage != rules.damage) {
        uint8_t maximum = battle_max_hp(victim);
        // Round the fractional threshold up so an integer HP must be strictly below it.
        uint8_t threshold =
            (uint8_t)(maximum - (rank >= BLOODLETTING_RANK ? maximum / 4 : maximum / 2));
        if(victim.hp < threshold)
            damage = rules.injured_damage;
    }
    if(attack == ATTACK_FLANK && position)
        damage += 2;
    if(attacker.id & BATTLE_PARTY_SOURCE)
        damage += party_attack_bonus(game.party.members[attacker.id & ~BATTLE_PARTY_SOURCE]);
    if(rank) {
        switch(attack) {
            case ATTACK_STRIKE:
                if(victim.hp >= battle_max_hp(victim))
                    damage += KEEN_EDGE_BONUS;
                if(rank >= SWORD_MASTERY_RANK)
                    damage += SWORD_MASTERY_BONUS;
                if(rank >= DUELIST_RANK && !position)
                    damage += DUELIST_BONUS;
                break;
            case ATTACK_SHOOT:
                if(at_range(attacker.cell, victim.cell, LONGSHOT_RANGE))
                    damage += LONGSHOT_BONUS;
                if(rank >= SHARPSHOOTER_RANK)
                    damage += SHARPSHOOTER_BONUS;
                break;
            case ATTACK_REACH:
                if(at_range(attacker.cell, victim.cell, LUNGE_RANGE))
                    damage += LUNGE_BONUS;
                if(rank >= SHORT_GRIP_RANK &&
                   at_range(attacker.cell, victim.cell, SHORT_GRIP_RANGE))
                    damage += SHORT_GRIP_BONUS;
                break;
            case ATTACK_IMPACT:
                if(position < BATTLE_NO_UNIT)
                    damage += BODY_CHECK_BONUS;
                if(rank >= HEAVY_BLOW_RANK)
                    damage += HEAVY_BLOW_BONUS;
                break;
            case ATTACK_REND:
                if(rank >= BLOOD_SENSE_RANK && victim.hp < battle_max_hp(victim))
                    damage += BLOOD_SENSE_BONUS;
                if(rank >= BLOOD_RUSH_RANK && attacker.hp <= battle_max_hp(attacker) / 2)
                    damage += BLOOD_RUSH_BONUS;
                break;
            case ATTACK_ARC:
                damage += position;
                break;
            case ATTACK_DRAIN:
                if(rank >= DEEP_CUT_RANK)
                    damage += DEEP_CUT_BONUS;
                break;
            case ATTACK_RECOIL:
                if(position < BATTLE_CELLS)
                    damage += PARTING_BLOW_BONUS;
                if(rank >= COUNTERFORCE_RANK)
                    damage += COUNTERFORCE_BONUS;
                break;
            case ATTACK_FLANK:
                if(position)
                    damage += ENCIRCLE_BONUS;
                if(rank >= TACTICAL_EDGE_RANK)
                    damage += TACTICAL_EDGE_BONUS;
                if(rank >= CONVERGING_BLADES_RANK)
                    damage += position * CONVERGING_BLADES_BONUS;
                break;
            case ATTACK_BLAST:
                if(position & (position - 1))
                    damage += CLUSTER_BURST_BONUS;
                break;
        }
    }
    return damage;
}

static uint8_t special_damage_bonus(uint8_t attack, BattleUnit const& victim) {
    SpecialInfo const& info = SPECIAL_INFO[attack];
    if(info.bonus_full == info.bonus_injured || victim.hp >= battle_max_hp(victim))
        return info.bonus_full;
    return info.bonus_injured;
}

BATTLE_ALWAYS_INLINE static inline uint8_t raw_attack_damage(BattleState const& state,
                                                             uint8_t attacker, uint8_t victim,
                                                             uint8_t attack, uint8_t position,
                                                             bool special) {
    uint8_t damage = primary_damage(state, attacker, victim, attack, position);
    if(special)
        damage += special_damage_bonus(attack, state.units[victim]);
    return damage;
}

// Keep the defender's formation scan off the primary damage calculation's frame.
RPG_NOINLINE static uint8_t guarded_damage(BattleState const& state, uint8_t victim_index,
                                           uint8_t damage, uint8_t& reflected) {
    BattleUnit const& victim = state.units[victim_index];
    if(damage > HOLD_TOGETHER_BONUS) {
        uint8_t rank = battle_movement_rank(victim);
        if(rank && battle_movement_class(victim.id) == HOLD_TOGETHER_CLASS &&
           adjacent_allies(state, victim_index, victim.cell, true)) {
            uint8_t reduction = HOLD_TOGETHER_BONUS;
            if(rank >= SHIELD_WALL_RANK)
                reduction += SHIELD_WALL_BONUS;
            if(rank >= SHIELD_REBOUND_RANK) {
                reflected = (uint8_t)(damage / 2);
                damage -= reflected;
            }
            return damage > reduction ? (uint8_t)(damage - reduction) : 1;
        }
    }
    return damage;
}

static bool board_edge(uint8_t cell) {
    uint8_t x = battle_column(cell), y = battle_row(cell);
    return !x || x == BATTLE_COLUMNS - 1 || !y || y == BATTLE_ROWS - 1;
}

static uint8_t cell_distance(uint8_t from, uint8_t to) {
    uint8_t ax = battle_column(from), ay = battle_row(from);
    uint8_t bx = battle_column(to), by = battle_row(to);
    return (ax > bx ? ax - bx : bx - ax) + (ay > by ? ay - by : by - ay);
}

RPG_NOINLINE static bool beside_cover(uint8_t field, uint8_t cell) {
    // Read adjacent bits straight from the row masks on the deepest search path.
    auto const* rows = BATTLEFIELDS[field].blocked;
    uint8_t y = battle_row(cell);
    uint8_t bit = (uint8_t)(1u << battle_column(cell));
    return (rows[y] & ((bit << 1) | (bit >> 1))) ||
           (y && (rows[y - 1] & bit)) ||
           (y + 1 < BATTLE_ROWS && (rows[y + 1] & bit));
}

static bool at_half_hp(BattleUnit const& unit) {
    return unit.hp <= battle_max_hp(unit) / 2;
}

struct WeaponHit {
    uint8_t bonus = 0;
    bool spend = false;
};

RPG_NOINLINE static WeaponHit weapon_hit(BattleState const& state, uint8_t attacker,
                                        uint8_t victim, bool normal = true) {
    auto const& actor = state.units[attacker];
    ITEM_ID weapon = battle_equipment(actor, SLOT_WEAPON);
    if(!normal)
        return {(uint8_t)(weapon == ITEM_IRON_FANG)};
    auto const& target = state.units[victim];
    bool ready = !(actor.equipment_used() & slot_bit(SLOT_WEAPON));
    switch(weapon) {
        case ITEM_FIRSTSTRIKE_SWORD:
            return ready ? WeaponHit{2, true} : WeaponHit{};
        case ITEM_HUNTERS_BLADE:
            return ready && target.hp < battle_max_hp(target) ? WeaponHit{3, true} : WeaponHit{};
        case ITEM_NEEDLE_SPEAR:
            return {(uint8_t)(target.hp >= battle_max_hp(target))};
        case ITEM_CRACKED_SABER:
            return ready && at_half_hp(actor) ? WeaponHit{3, true} : WeaponHit{1};
        case ITEM_BRASS_KNUCKLE:
            return {(uint8_t)(adjacent_allies(state, victim, actor.cell, false) +
                                  battle_cells_adjacent(actor.cell, target.cell) >=
                              2)};
        case ITEM_STONEBREAKER:
            return {(uint8_t)beside_cover(state.field, target.cell)};
        case ITEM_WOLF_FANG:
            return {(uint8_t)adjacent_allies(state, attacker, target.cell, true)};
        case ITEM_WOODCUT_AXE:
            return {(uint8_t)board_edge(target.cell)};
        case ITEM_MUD_SLING:
            return {(uint8_t)(cell_distance(actor.cell, target.cell) >= 3 &&
                                      beside_cover(state.field, actor.cell)
                                  ? 2
                                  : 0)};
        case ITEM_BARN_FORK:
            return {(uint8_t)(actor.hp >= battle_max_hp(actor))};
        case ITEM_IRON_FANG:
        case ITEM_MERCY_BLADE:
            return {1};
        case ITEM_DUELISTS_RAPIER:
            return {adjacent_allies(state, victim, target.cell, true) ? uint8_t{0} : uint8_t{2}};
        case ITEM_SIEGE_HAMMER:
            return {beside_cover(state.field, target.cell) ? uint8_t{2} : uint8_t{0}};
        case ITEM_CRAG_BOW:
            return ready && cell_distance(actor.cell, target.cell) >= 3
                       ? WeaponHit{3, true}
                       : WeaponHit{};
        case ITEM_SPARRING_MACE:
            return {adjacent_allies(state, attacker, actor.cell, true) ? uint8_t{2} : uint8_t{0}};
        case ITEM_RAGE_AXE:
            return {at_half_hp(actor) ? uint8_t{2} : uint8_t{0}};
        default:
            return {};
    }
}

RPG_NOINLINE static WeaponHit relic_hit(BattleState const& state, uint8_t attacker,
                                        uint8_t victim) {
    auto const& actor = state.units[attacker];
    switch(battle_equipment(actor, SLOT_RELIC)) {
        case ITEM_BALANCED_HOURGLASS:
            if(!(actor.equipment_used() & slot_bit(SLOT_RELIC)))
                return {1, true};
            break;
        case ITEM_PACK_TOTEM:
            if(adjacent_allies(state, attacker, state.units[victim].cell, false) >= 2)
                return {4};
            break;
        case ITEM_HERMITS_COIN:
            if(battle_living(state, actor.team) == 1)
                return {2};
            break;
        default:
            break;
    }
    return {};
}

static uint8_t grave_token_bonus(BattleUnit const& actor) {
    return actor.hp == 1 && battle_equipment(actor, SLOT_RELIC) == ITEM_GRAVE_TOKEN ? 3 : 0;
}

struct ArmorGuard {
    int8_t reduction = 0;
    bool spend = false;
};

BATTLE_ALWAYS_INLINE static inline ArmorGuard
armor_guard(BattleState const& state, uint8_t from, uint8_t victim, uint8_t damage) {
    auto const& target = state.units[victim];
    ITEM_ID armor = battle_equipment(target, SLOT_ARMOR);
    if(armor == ITEM_LEAD_BOOTS || armor == ITEM_IRON_MAIL ||
       (armor == ITEM_OAK_SHIELD && at_half_hp(target)) ||
       (armor == ITEM_WALLGUARD_ARMOR && beside_cover(state.field, target.cell)))
        return {1};
    if(armor == ITEM_RIVETED_APRON) {
        if(!battle_cells_adjacent(from, target.cell))
            return {-1};
        return target.equipment_used() & slot_bit(SLOT_ARMOR) ? ArmorGuard{} : ArmorGuard{2, true};
    }
    if(target.equipment_used() & slot_bit(SLOT_ARMOR))
        return {};
    switch(armor) {
        case ITEM_GUARD_VEST:
            return {2, true};
        case ITEM_GUARDIAN_CREST:
            return {3, true};
        case ITEM_REED_ARMOR:
            if(damage >= 3 && !adjacent_allies(state, victim, target.cell, true))
                return {2, true};
            break;
        case ITEM_RIVER_CLOAK:
            if(cell_distance(from, target.cell) >= 3)
                return {3, true};
            break;
        case ITEM_PADDED_SHAWL:
            if(adjacent_allies(state, victim, target.cell, true))
                return {3, true};
            break;
        case ITEM_TURNSHOE:
            if(board_edge(target.cell))
                return {3, true};
            break;
        default:
            break;
    }
    return {};
}

struct HitGuard {
    uint8_t damage;
    uint8_t reflected = 0;
    uint8_t wick : 4 = BATTLE_NO_UNIT;
    bool spend_armor : 1 = false;
};

RPG_NOINLINE static uint8_t lantern_wick(BattleState const& state, BattleUnit const& target) {
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& ally = state.units[i];
        if(ally.hp && ally.team == target.team && battle_cells_adjacent(ally.cell, target.cell) &&
           !(ally.equipment_used() & slot_bit(SLOT_RELIC)) &&
           battle_equipment(ally, SLOT_RELIC) == ITEM_LANTERN_WICK)
            return i;
    }
    return BATTLE_NO_UNIT;
}

RPG_NOINLINE static HitGuard equipment_guard(BattleState const& state, uint8_t attacker,
                                             uint8_t victim, uint8_t damage) {
    HitGuard guard{damage};
    auto const& source = state.units[attacker];
    uint8_t from = source.large ? dragon::nearest(source.cell, state.units[victim].cell) : source.cell;
    ArmorGuard armor = armor_guard(state, from, victim, damage);
    guard.spend_armor = armor.spend;
    int8_t reduction = armor.reduction;
    if(game.get_flag(equipment_flag(ITEM_LANTERN_WICK))) {
        guard.wick = lantern_wick(state, state.units[victim]);
        if(guard.wick < BATTLE_NO_UNIT)
            reduction += 2;
    }
    guard.damage = guard.damage > reduction ? (uint8_t)(guard.damage - reduction) : 1;
    auto const& target = state.units[victim];
    if(target.hp > guard.damage && !(target.equipment_used() & slot_bit(SLOT_ARMOR)) &&
       battle_equipment(target, SLOT_ARMOR) == ITEM_THORNMAIL &&
       battle_cells_adjacent(from, target.cell)) {
        guard.reflected = 3;
        guard.spend_armor = true;
    }
    return guard;
}

BATTLE_ALWAYS_INLINE static inline HitGuard defend_hit(BattleState const& state, uint8_t attacker,
                                                       uint8_t victim, uint8_t damage) {
    uint8_t reflected = 0;
    damage = guarded_damage(state, victim, damage, reflected);
    HitGuard guard = state.units[victim].id & BATTLE_PARTY_SOURCE && damage
                         ? equipment_guard(state, attacker, victim, damage)
                         : HitGuard{damage};
    guard.reflected += reflected;
    return guard;
}

uint8_t battle_attack_damage(BattleState const& state, uint8_t attacker, uint8_t victim,
                             bool special) {
    uint8_t attack = battle_attack_class(state.units[attacker].id);
    uint8_t damage = raw_attack_damage(state, attacker, victim, attack,
                                       attack_position(state, attacker, victim, attack), special);
    if(state.units[attacker].id & BATTLE_PARTY_SOURCE) {
        damage += weapon_hit(state, attacker, victim, !special).bonus;
        if(!special)
            damage += relic_hit(state, attacker, victim).bonus;
    }
    damage += grave_token_bonus(state.units[attacker]);
    return defend_hit(state, attacker, victim, damage).damage;
}

RPG_NOINLINE uint8_t battle_splash_targets(BattleState const& state, uint8_t attacker,
                                           uint8_t victim) {
    BattleUnit const& primary = state.units[victim];
    bool diagonal = battle_attack_rank(state.units[attacker]) >= SHOCKWAVE_RANK;
    uint8_t targets = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(unit.hp && unit.team == primary.team &&
           (battle_cells_adjacent(unit.cell, primary.cell) ||
            (diagonal && diagonal_distance(unit.cell, primary.cell) == 1)))
            targets |= (uint8_t)(1 << i);
    }
    return targets;
}

enum SECONDARY_KIND : uint8_t { SECONDARY_FLAT, SECONDARY_SPLASH, SECONDARY_SHOT, SECONDARY_OPENING };

struct SecondaryDamage {
    uint8_t targets, damage;
    SECONDARY_KIND kind = SECONDARY_FLAT;
    uint8_t line_end = BATTLE_CELLS;
};

// Throughshot continues across open cells. Wrecking Line takes only the contiguous enemy run,
// with each survivor shifted by the same amount into the space that was open before the attack.
BATTLE_ALWAYS_INLINE static inline SecondaryDamage attack_line(BattleState const& state,
                                                               uint8_t attacker, uint8_t victim,
                                                               bool throughshot) {
    auto const& actor = state.units[attacker];
    uint8_t cell = state.units[victim].cell, next;
    DIRECTION direction = battle_direction(actor.cell, cell);
    SecondaryDamage splash{0, COLLISION_BONUS};
    while(battle_neighbor(cell, direction, next) && !battle_blocked(state.field, next)) {
        uint8_t occupant = battle_unit_at(state, next);
        if(occupant == BATTLE_NO_UNIT) {
            if(!throughshot)
                break;
        } else if(state.units[occupant].team != actor.team) {
            splash.targets |= (uint8_t)(1 << occupant);
        } else {
            break;
        }
        cell = next;
    }
    splash.line_end = cell;
    return splash;
}

BATTLE_ALWAYS_INLINE static inline uint8_t corner_targets(BattleState const& state, uint8_t attacker,
                                                          uint8_t victim) {
    auto const& actor = state.units[attacker];
    uint8_t to = state.units[victim].cell;
    uint8_t first = battle_unit_at(state, battle_cell(battle_column(actor.cell), battle_row(to)));
    uint8_t targets = 0;
    if(first < BATTLE_NO_UNIT && state.units[first].team != actor.team)
        targets |= (uint8_t)(1 << first);
    uint8_t second = battle_unit_at(state, battle_cell(battle_column(to), battle_row(actor.cell)));
    if(second < BATTLE_NO_UNIT && state.units[second].team != actor.team)
        targets |= (uint8_t)(1 << second);
    return targets;
}

RPG_NOINLINE static SecondaryDamage attack_splash(BattleState const& state, uint8_t attacker,
                                                   uint8_t victim, uint8_t position,
                                                   uint8_t raw, bool special) {
    auto const& actor = state.units[attacker];
    uint8_t attack = battle_attack_class(actor.id);
    if(attack == ATTACK_BLAST) {
        uint8_t damage = battle_attack_rank(actor) >= SHRAPNEL_RANK ? 1 + SHRAPNEL_BONUS : 1;
        return {position, damage, SECONDARY_SPLASH};
    }
    uint8_t rank = battle_attack_rank(actor);
    if(rank >= PERK_TRACK_RANKS) {
        if(attack == ATTACK_SHOOT) {
            SecondaryDamage shot = attack_line(state, attacker, victim, true);
            auto const& target = state.units[victim];
            uint8_t bonus = at_range(actor.cell, target.cell, LONGSHOT_RANGE) ? LONGSHOT_BONUS : 0;
            if(special)
                bonus += special_damage_bonus(attack, target);
            shot.damage = (uint8_t)(raw - bonus);
            shot.kind = special ? SECONDARY_OPENING : SECONDARY_SHOT;
            return shot;
        }
        if(attack == ATTACK_IMPACT)
            return attack_line(state, attacker, victim, false);
        if(attack == ATTACK_ARC &&
           diagonal_distance(actor.cell, state.units[victim].cell) == 1)
            return {corner_targets(state, attacker, victim), raw};
    }
    if((attack == ATTACK_SHOOT || attack == ATTACK_IMPACT) && position < BATTLE_NO_UNIT &&
       state.units[position].team != actor.team) {
        if(attack == ATTACK_SHOOT)
            return {(uint8_t)(1 << position), PIERCING_SHOT_BONUS};
        if(rank >= COLLISION_RANK)
            return {(uint8_t)(1 << position), COLLISION_BONUS};
    }
    return {};
}

static uint8_t splash_damage(BattleState const& state, SecondaryDamage const& splash,
                             uint8_t origin, uint8_t center, uint8_t target) {
    auto const& unit = state.units[target];
    if(splash.kind == SECONDARY_SPLASH && !battle_cells_adjacent(center, unit.cell))
        return SHOCKWAVE_BONUS;
    uint8_t damage = splash.damage;
    if(splash.kind >= SECONDARY_SHOT) {
        if(at_range(origin, unit.cell, LONGSHOT_RANGE))
            damage += LONGSHOT_BONUS;
        if(splash.kind == SECONDARY_OPENING)
            damage += special_damage_bonus(ATTACK_SHOOT, unit);
    }
    return damage;
}

RPG_NOINLINE static uint8_t cleaver_targets(BattleState const& state, uint8_t victim) {
    auto const& primary = state.units[victim];
    uint8_t mask = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(unit.hp && unit.team == primary.team && battle_cells_adjacent(primary.cell, unit.cell))
            mask |= (uint8_t)(1 << i);
    }
    return mask;
}

RPG_NOINLINE BattleAttackImpact battle_attack_impact(BattleState const& state, uint8_t attacker,
                                                     uint8_t victim) {
    uint8_t attack = battle_attack_class(state.units[attacker].id);
    uint8_t secondary = attack_position(state, attacker, victim, attack);
    uint8_t raw = primary_damage(state, attacker, victim, attack, secondary);
    SecondaryDamage splash = attack_splash(state, attacker, victim, secondary, raw, false);
    auto const& actor = state.units[attacker];
    uint8_t relic = grave_token_bonus(actor);
    uint8_t cleave = 0;
    if(actor.id & BATTLE_PARTY_SOURCE) {
        raw += weapon_hit(state, attacker, victim).bonus + relic_hit(state, attacker, victim).bonus;
        if(battle_equipment(actor, SLOT_WEAPON) == ITEM_CLEAVER_AXE)
            cleave = cleaver_targets(state, victim);
    }
    HitGuard guard = defend_hit(state, attacker, victim, raw + relic);
    uint8_t damage = guard.damage;
    uint8_t hp = state.units[victim].hp;
    BattleAttackImpact impact{(uint8_t)(hp <= damage), hp < damage ? hp : damage, guard.reflected};
    for(uint8_t i = 0; splash.targets | cleave; ++i, splash.targets >>= 1, cleave >>= 1) {
        if((splash.targets | cleave) & 1) {
            hp = state.units[i].hp;
            damage = (cleave & 1) ? 1 + relic : 0;
            if(splash.targets & 1)
                damage += splash_damage(state, splash, actor.cell, state.units[victim].cell, i) +
                          relic;
            impact.kills += hp <= damage;
            impact.damage += hp < damage ? hp : damage;
        }
    }
    return impact;
}

uint8_t battle_sprite_row(BattleUnit const& unit) {
    if(unit.id & BATTLE_PARTY_SOURCE) {
        NPC_ID id = game.party.members[unit.id & ~BATTLE_PARTY_SOURCE].id;
        auto definition = npc_definition(id);
        return definition ? definition->sprite_row : 0;
    }
    return ENEMY_INFO[unit.id].sprite_row;
}

// The distance from `a` to `b` when they share a row or column, or zero when they share neither
// (or are the same cell).
static uint8_t battle_line_distance(uint8_t a, uint8_t b) {
    uint8_t ax = battle_column(a), ay = battle_row(a), bx = battle_column(b), by = battle_row(b);
    if(ay == by)
        return (uint8_t)(ax > bx ? ax - bx : bx - ax);
    if(ax == bx)
        return (uint8_t)(ay > by ? ay - by : by - ay);
    return 0;
}

static uint8_t attack_distance(BATTLE_ATTACK_GEOMETRY geometry, uint8_t a, uint8_t b) {
    return geometry == BATTLE_ATTACK_DIAGONAL ? diagonal_distance(a, b)
                                              : battle_line_distance(a, b);
}

RPG_NOINLINE static uint8_t capstone_attack_range(BattleState const& state, uint8_t attacker,
                                                  uint8_t victim, uint8_t distance, uint8_t cell) {
    auto const& actor = state.units[attacker];
    auto const& target = state.units[victim];
    switch(battle_attack_class(actor.id)) {
        case ATTACK_SHOOT:
            return distance >= ATTACK_INFO[ATTACK_SHOOT].attack_min ? distance : 0;
        case ATTACK_REND:
            return distance == BLOOD_HUNT_RANGE &&
                           target.hp < (battle_max_hp(target) + 1) / 2
                       ? distance : 0;
        case ATTACK_FLANK:
            if(distance == 2 || diagonal_distance(actor.cell, cell) == 1) {
                for(uint8_t i = 0; i < state.unit_count; ++i) {
                    auto const& ally = state.units[i];
                    if(ally.hp && ally.team == actor.team &&
                       battle_cells_adjacent(ally.cell, actor.cell) &&
                       battle_cells_adjacent(ally.cell, cell))
                        return 1; // The supporting ally opens the attack, including through its cell.
                }
            }
            break;
        default:
            break;
    }
    return 0;
}

// Whether blocking terrain lies strictly between two cells on one row or column: one lookup in the
// battlefield's compile-time screening bits. Inlined, so it adds no frame below the evaluation.
static inline __attribute__((always_inline)) bool battle_terrain_between(uint8_t field, uint8_t a,
                                                                         uint8_t b) {
    return (BATTLEFIELDS[field].screened[a][b >> 3] >> (b & 7)) & 1;
}

// Terrain first, from the battlefield's masks; then the units, so the cost does not grow with the
// distance.
RPG_NOINLINE bool battle_line_blocked(BattleState const& state, uint8_t a, uint8_t b) {
    if(battle_terrain_between(state.field, a, b))
        return true;
    uint8_t lo = a < b ? a : b, hi = a < b ? b : a;
    bool same_row = battle_row(a) == battle_row(b);
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        uint8_t c = unit.large ? dragon::nearest(unit.cell, a) : unit.cell;
        if(c <= lo || c >= hi)
            continue;
        // Between two cells of a row lies every cell with a larger index and a smaller one; on a
        // column only the cells of the same column count.
        if((same_row || battle_column(c) == battle_column(a)) && unit.hp)
            return true;
    }
    return false;
}

// A mask is enough to reuse the living guards for a whole list.
RPG_NOINLINE static uint8_t movement_guards(BattleState const& state, BATTLE_TEAM team) {
    uint8_t guards = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(!unit.hp || unit.team == team || battle_attack_rank(unit) < PERK_TRACK_RANKS)
            continue;
        uint8_t attack = battle_attack_class(unit.id);
        if(attack == BLADE_LOCK_CLASS || attack == PIKE_FENCE_CLASS)
            guards |= (uint8_t)(1 << i);
    }
    return guards;
}

static bool reach_covers(BattleState const& state, BattleUnit const& guard, uint8_t mover,
                         uint8_t cell) {
    if(battle_cells_adjacent(guard.cell, cell))
        return true;
    if(!at_range(guard.cell, cell, THROUGH_THE_RANKS_RANGE))
        return false;
    uint8_t middle = (uint8_t)((guard.cell + cell) / 2);
    if(battle_blocked(state.field, middle))
        return false;
    uint8_t blocker = battle_unit_at(state, middle);
    return blocker == BATTLE_NO_UNIT || blocker == mover || state.units[blocker].team == guard.team;
}

RPG_NOINLINE static uint8_t active_pike_fences(BattleState const& state, uint8_t mover,
                                             uint8_t guards) {
    uint8_t fences = 0;
    auto const& actor = state.units[mover];
    for(uint8_t i = 0; guards; ++i, guards >>= 1) {
        if(!(guards & 1))
            continue;
        auto const& guard = state.units[i];
        if(battle_attack_class(guard.id) == PIKE_FENCE_CLASS) {
            if(!reach_covers(state, guard, mover, actor.cell))
                fences |= (uint8_t)(1 << i);
        } else if(battle_cells_adjacent(actor.cell, guard.cell) &&
                  !adjacent_allies(state, mover, actor.cell, true)) {
            return 0xFF; // Blade Lock bars every voluntary move.
        }
    }
    return fences;
}

RPG_NOINLINE static bool crosses_pike_fence(BattleState const& state, uint8_t mover,
                                           uint8_t destination, uint8_t fences) {
    for(uint8_t i = 0; fences; ++i, fences >>= 1)
        if((fences & 1) && reach_covers(state, state.units[i], mover, destination))
            return true;
    return false;
}

static bool trample_enemy(BattleState const& state, BattleUnit const& actor, uint8_t cell) {
    uint8_t crossed = battle_unit_at(state, cell);
    return crossed != BATTLE_NO_UNIT && state.units[crossed].team != actor.team &&
           !battle_blocked(state.field, cell);
}

static bool hare_boots_ready(BattleUnit const& actor) {
    return !(actor.equipment_used() & slot_bit(SLOT_ARMOR)) &&
           battle_equipment(actor, SLOT_ARMOR) == ITEM_HARE_BOOTS;
}

bool battle_can_move_to(BattleState const& state, uint8_t unit_index, uint8_t destination) {
    if(unit_index >= state.unit_count || destination >= BATTLE_CELLS)
        return false;
    BattleUnit const& actor = state.units[unit_index];
    if(actor.hp && actor.large)
        return dragon::can_fly(state, destination);
    if(!actor.hp || !battle_open_cell(state, destination))
        return false;
    uint8_t guards = movement_guards(state, actor.team);
    if(guards) {
        uint8_t fences = active_pike_fences(state, unit_index, guards);
        if(fences == 0xFF || (fences && crosses_pike_fence(state, unit_index, destination, fences)))
            return false;
    }
    BattleUnitRules const& rules = battle_rules(actor.id);
    if(rules.movement_type != BATTLE_MOVEMENT_ORTHOGONAL) {
        uint8_t dx = difference(battle_column(actor.cell), battle_column(destination));
        uint8_t dy = difference(battle_row(actor.cell), battle_row(destination));
        if(rules.movement_type == BATTLE_MOVEMENT_VAULT && !(dx && dy) &&
           dx + dy == HIGH_VAULT_RANGE && battle_movement_rank(actor) >= HIGH_VAULT_RANK) {
            uint8_t usual;
            return battle_neighbor(destination, battle_direction(destination, actor.cell), usual) &&
                   !battle_open_cell(state, usual);
        }
        if(!battle_move_reaches(rules.movement_type, rules.move_range, dx, dy))
            return false;
        if(rules.movement_type != BATTLE_MOVEMENT_GLIDE || dx == 1)
            return true;
        uint8_t middle = (uint8_t)((actor.cell + destination) / 2);
        return !battle_blocked(state.field, middle) &&
               battle_unit_at(state, middle) == BATTLE_NO_UNIT;
    }
    uint8_t distance = battle_line_distance(actor.cell, destination);
    if(!distance)
        return false;
    if(distance > rules.move_range)
        return distance == rules.move_range + 1 && hare_boots_ready(actor) &&
               !battle_line_blocked(state, actor.cell, destination);
    if(distance == TRAMPLE_RANGE && battle_movement_rank(actor) >= TRAMPLE_RANK) {
        uint8_t middle = (uint8_t)((actor.cell + destination) / 2);
        if(trample_enemy(state, actor, middle))
            return true;
    }
    return !battle_line_blocked(state, actor.cell, destination);
}

RPG_NOINLINE bool battle_reach_through_ally(BattleState const& state, BattleUnit const& attacker,
                                            uint8_t destination) {
    if(battle_attack_class(attacker.id) != THROUGH_THE_RANKS_CLASS ||
       battle_attack_rank(attacker) < THROUGH_THE_RANKS_RANK)
        return false;
    uint8_t middle = (uint8_t)((attacker.cell + destination) / 2);
    if(battle_blocked(state.field, middle))
        return false;
    uint8_t blocker = battle_unit_at(state, middle);
    return blocker != BATTLE_NO_UNIT && state.units[blocker].team == attacker.team;
}

static bool can_hit_cell(BattleState const& state, uint8_t attacker, uint8_t victim, uint8_t cell) {
    if(attacker >= state.unit_count || victim >= state.unit_count)
        return false;
    BattleUnit const& actor = state.units[attacker];
    BattleUnit const& target = state.units[victim];
    if(!actor.hp || !target.hp || actor.team == target.team)
        return false;
    if(actor.large)
        return dragon::distance(actor.cell, cell) <= 4;
    auto const& attack = ATTACK_INFO[battle_attack_class(actor.id)];
    uint8_t distance = attack_distance(attack.geometry, actor.cell, cell);
    if(attack.geometry == BATTLE_ATTACK_DIAGONAL) {
        if(!distance)
            return battle_attack_rank(actor) >= OPEN_ANGLE_RANK &&
                   battle_cells_adjacent(actor.cell, cell);
        if(distance == CROSSCUT_RANGE)
            return battle_attack_rank(actor) >= CROSSCUT_RANK &&
                   battle_open_cell(state, (uint8_t)((actor.cell + cell) / 2));
    }
    if(distance < attack.attack_min || distance > attack.attack_max) {
        if(battle_attack_rank(actor) < PERK_TRACK_RANKS)
            return false;
        distance = capstone_attack_range(state, attacker, victim, distance, cell);
        if(!distance)
            return false;
    }
    return distance == 1 || !battle_line_blocked(state, actor.cell, cell) ||
           (distance == THROUGH_THE_RANKS_RANGE &&
            battle_reach_through_ally(state, actor, cell));
}

bool battle_can_attack(BattleState const& state, uint8_t attacker, uint8_t victim) {
    if(victim >= state.unit_count)
        return false;
    auto const& target = state.units[victim];
    if(target.large)
        for(uint8_t part = 1; part < 4; ++part)
            if(can_hit_cell(state, attacker, victim, dragon::part(target.cell, part)))
                return true;
    return can_hit_cell(state, attacker, victim, target.cell);
}

// Keep the final legality check off the enemy turn's search frame.
RPG_NOINLINE bool battle_legal(BattleState const& state, BattleAction action) {
    if(state.ended || action.unit_index >= state.unit_count || action.destination >= BATTLE_CELLS)
        return false;
    BattleUnit const& actor = state.units[action.unit_index];
    if(!actor.hp || actor.team != state.turn)
        return false;
    if(actor.large)
        return action.destination == dragon::choose(state).destination;
    uint8_t occupant = battle_unit_at(state, action.destination);
    if(occupant == BATTLE_NO_UNIT)
        return battle_can_move_to(state, action.unit_index, action.destination);
    return can_hit_cell(state, action.unit_index, occupant, action.destination);
}

// Whether a cell holds a living unit, from one occupancy mask per row: bit x of rows[y].
static bool battle_occupied(uint8_t const* rows, uint8_t cell) {
    return (rows[battle_row(cell)] >> battle_column(cell)) & 1;
}

// Appends the empty cells a ground move reaches, nearest first, stopping at the first occupied
// cell.
static inline __attribute__((always_inline)) uint8_t battle_ray(uint8_t const* rows, uint8_t* out,
                                                                uint8_t count, uint8_t unit_bits,
                                                                uint8_t cell, int8_t delta,
                                                                uint8_t steps) {
    while(steps--) {
        cell = (uint8_t)(cell + delta);
        if(battle_occupied(rows, cell))
            break;
        out[count++] = (uint8_t)(unit_bits | cell);
    }
    return count;
}

// Appends one jump of (dx, dy) when it lands on the board on an empty cell.
static inline __attribute__((always_inline)) uint8_t battle_jump(uint8_t const* rows, uint8_t* out,
                                                                 uint8_t count, uint8_t unit_bits,
                                                                 uint8_t x, uint8_t y, int8_t dx,
                                                                 int8_t dy) {
    // Unsigned wrap turns a step off the left or top edge into a large value.
    uint8_t nx = (uint8_t)(x + dx), ny = (uint8_t)(y + dy);
    if(nx >= BATTLE_COLUMNS || ny >= BATTLE_ROWS)
        return count;
    uint8_t cell = battle_cell(nx, ny);
    if(!battle_occupied(rows, cell))
        out[count++] = (uint8_t)(unit_bits | cell);
    return count;
}

static uint8_t smaller(uint8_t a, uint8_t b) {
    return a < b ? a : b;
}

RPG_NOINLINE static uint8_t battle_vault_or_glide(MovementInfo const& move, uint8_t const* rows,
                                                  uint8_t* out, uint8_t count, uint8_t unit_bits,
                                                  uint8_t cell) {
    uint8_t x = battle_column(cell), y = battle_row(cell);
    if(move.movement_type == BATTLE_MOVEMENT_VAULT) {
        int8_t range = (int8_t)move.move_range;
        count = battle_jump(rows, out, count, unit_bits, x, y, 0, (int8_t)-range);
        count = battle_jump(rows, out, count, unit_bits, x, y, range, 0);
        count = battle_jump(rows, out, count, unit_bits, x, y, 0, range);
        return battle_jump(rows, out, count, unit_bits, x, y, (int8_t)-range, 0);
    }

    uint8_t range = move.move_range;
    uint8_t north = smaller(y, range);
    uint8_t east = smaller((uint8_t)(BATTLE_COLUMNS - 1 - x), range);
    uint8_t south = smaller((uint8_t)(BATTLE_ROWS - 1 - y), range);
    uint8_t west = smaller(x, range);
    count = battle_ray(rows, out, count, unit_bits, cell, 1 - BATTLE_COLUMNS, smaller(north, east));
    count = battle_ray(rows, out, count, unit_bits, cell, 1 + BATTLE_COLUMNS, smaller(south, east));
    count =
        battle_ray(rows, out, count, unit_bits, cell, -1 + BATTLE_COLUMNS, smaller(south, west));
    return battle_ray(rows, out, count, unit_bits, cell, -1 - BATTLE_COLUMNS, smaller(north, west));
}

RPG_NOINLINE static uint8_t capstone_ground_moves(BattleState const& state, uint8_t actor,
                                                  uint8_t const* rows, uint8_t* out, bool vault,
                                                  bool extended) {
    uint8_t count = 0;
    constexpr DIRECTION directions[] = {NORTH, EAST, SOUTH, WEST};
    for(DIRECTION dir : directions) {
        auto const& unit = state.units[actor];
        uint8_t first, landing;
        if(!battle_neighbor(unit.cell, dir, first))
            continue;
        bool first_open = !battle_occupied(rows, first);
        if(!vault) {
            if(first_open)
                out[count++] = battle_pack({actor, first});
            else if(!trample_enemy(state, unit, first))
                continue;
        }
        if(!battle_neighbor(first, dir, landing))
            continue;
        if(battle_occupied(rows, landing) && (!vault || !battle_neighbor(landing, dir, landing)))
            continue;
        if(!battle_occupied(rows, landing)) {
            out[count++] = battle_pack({actor, landing});
            if(extended && first_open && battle_neighbor(landing, dir, landing) &&
               !battle_occupied(rows, landing))
                out[count++] = battle_pack({actor, landing});
        }
    }
    return count;
}

RPG_NOINLINE static uint8_t append_moves(MovementInfo const& move, uint8_t cell, uint8_t a,
                                         uint8_t const* rows, uint8_t* out, bool extended) {
    uint8_t count = 0;
    uint8_t x = battle_column(cell), y = battle_row(cell);
    uint8_t unit_bits = (uint8_t)(a << 5);
    if(move.movement_type == BATTLE_MOVEMENT_LEAP) {
        // Clockwise from north-north-east.
        count = battle_jump(rows, out, count, unit_bits, x, y, 1, -2);
        count = battle_jump(rows, out, count, unit_bits, x, y, 2, -1);
        count = battle_jump(rows, out, count, unit_bits, x, y, 2, 1);
        count = battle_jump(rows, out, count, unit_bits, x, y, 1, 2);
        count = battle_jump(rows, out, count, unit_bits, x, y, -1, 2);
        count = battle_jump(rows, out, count, unit_bits, x, y, -2, 1);
        count = battle_jump(rows, out, count, unit_bits, x, y, -2, -1);
        count = battle_jump(rows, out, count, unit_bits, x, y, -1, -2);
    } else if(move.movement_type != BATTLE_MOVEMENT_ORTHOGONAL) {
        count = battle_vault_or_glide(move, rows, out, count, unit_bits, cell);
    } else {
        // North, east, south, and west, as far as range and the board edge allow.
        uint8_t range = move.move_range + extended;
        count = battle_ray(rows, out, count, unit_bits, cell, -(int8_t)BATTLE_COLUMNS,
                           smaller(y, range));
        count = battle_ray(rows, out, count, unit_bits, cell, 1,
                           smaller((uint8_t)(BATTLE_COLUMNS - 1 - x), range));
        count = battle_ray(rows, out, count, unit_bits, cell, BATTLE_COLUMNS,
                           smaller((uint8_t)(BATTLE_ROWS - 1 - y), range));
        count = battle_ray(rows, out, count, unit_bits, cell, -1, smaller(x, range));
    }
    return count;
}

// The row occupancy masks are four bytes on the stack, built once per call.
template <bool moves_only = false>
RPG_NOINLINE static uint8_t battle_enumerate(BattleState const& state, uint8_t first, uint8_t end, uint8_t* out,
                                uint8_t& attacks, bool defer_moves = false) {
    uint8_t count = 0;
    attacks = 0;
    if(state.ended)
        return 0;
    // Blocking terrain starts the occupancy, so moves, shots, and leap landings treat it as
    // occupied.
    uint8_t rows[BATTLE_ROWS];
    uint8_t const PROGMEM* blocked = BATTLEFIELDS[state.field].blocked;
    for(uint8_t row = 0; row < BATTLE_ROWS; ++row)
        rows[row] = blocked[row];
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(unit.hp)
            rows[battle_row(unit.cell)] =
                (uint8_t)(rows[battle_row(unit.cell)] | (1 << battle_column(unit.cell)));
    }

    if(dragon::present(state)) {
        uint8_t cell = dragon::boss(state).cell;
        uint8_t mask = (uint8_t)(3 << battle_column(cell));
        rows[battle_row(cell)] |= mask;
        rows[battle_row(cell) + 1] |= mask;
    }

    if constexpr(!moves_only) {
        // Each acting unit checks the opponents in slot order. A shot longer than one cell
        // usually needs every cell between to be empty.
        for(uint8_t a = first; a < end; ++a) {
            BattleUnit const& actor = state.units[a];
            if(!actor.hp || actor.team != state.turn)
                continue;
            auto const& attack = ATTACK_INFO[battle_attack_class(actor.id)];
            uint8_t lo = attack.attack_min, hi = attack.attack_max;
            auto geometry = attack.geometry;
            uint8_t rank = battle_attack_rank(actor);
            for(uint8_t v = 0; v < state.unit_count; ++v) {
                BattleUnit const& target = state.units[v];
                if(!target.hp || target.team == actor.team)
                    continue;
                if(target.large) {
                    for(uint8_t part = 0; part < 4; ++part) {
                        uint8_t cell = dragon::part(target.cell, part);
                        if(can_hit_cell(state, a, v, cell))
                            out[count++] = battle_pack({a, cell});
                    }
                    continue;
                }
                uint8_t distance = attack_distance(geometry, actor.cell, target.cell);
                if(distance < lo || distance > hi) {
                    if(geometry == BATTLE_ATTACK_DIAGONAL && !distance) {
                        if(rank >= OPEN_ANGLE_RANK && battle_cells_adjacent(actor.cell, target.cell))
                            out[count++] = (uint8_t)(a << 5 | target.cell);
                        continue;
                    }
                    if(geometry == BATTLE_ATTACK_DIAGONAL && distance == CROSSCUT_RANGE) {
                        uint8_t middle = (uint8_t)((actor.cell + target.cell) / 2);
                        if(rank >= CROSSCUT_RANK && !battle_occupied(rows, middle))
                            out[count++] = (uint8_t)(a << 5 | target.cell);
                        continue;
                    }
                    if(rank < PERK_TRACK_RANKS)
                        continue;
                    distance = capstone_attack_range(state, a, v, distance, target.cell);
                    if(!distance)
                        continue;
                }
                if(distance > 1) {
                    int8_t delta = (int8_t)(battle_row(actor.cell) == battle_row(target.cell)
                                                ? 1
                                                : BATTLE_COLUMNS);
                    if(target.cell < actor.cell)
                        delta = (int8_t)-delta;
                    uint8_t c = (uint8_t)(actor.cell + delta);
                    while(c != target.cell && !battle_occupied(rows, c))
                        c = (uint8_t)(c + delta);
                    if(c != target.cell && (distance != THROUGH_THE_RANKS_RANGE ||
                                            !battle_reach_through_ally(state, actor, target.cell)))
                        continue;
                }
                out[count++] = (uint8_t)(a << 5 | target.cell);
            }
        }
        attacks = count;
        if(defer_moves && attacks)
            return attacks;
    }

    uint8_t guards = movement_guards(state, state.turn);
    for(uint8_t a = first; a < end; ++a) {
        BattleUnit const& actor = state.units[a];
        if(!actor.hp || actor.team != state.turn)
            continue;
        uint8_t fences = guards ? active_pike_fences(state, a, guards) : 0;
        if(fences == 0xFF)
            continue;
        // The ordering scratch is idle until enumeration completes. Stage only fenced moves.
        static_assert(sizeof(runtime_workspace.battle.order_rows) >= BATTLE_MOVE_LIMIT);
        uint8_t* moves = fences ? runtime_workspace.battle.order_rows : out + count;
        auto const& move = MOVEMENT_INFO[battle_movement_class(actor.id)];
        bool vault = move.movement_type == BATTLE_MOVEMENT_VAULT;
        bool ground_perk = move.move_range == 2 &&
                           (vault || move.movement_type == BATTLE_MOVEMENT_ORTHOGONAL) &&
                           battle_movement_rank(actor) >= PERK_TRACK_RANKS;
        bool hare = move.movement_type == BATTLE_MOVEMENT_ORTHOGONAL && hare_boots_ready(actor);
        uint8_t size = ground_perk ? capstone_ground_moves(state, a, rows, moves, vault, hare)
                                   : append_moves(move, actor.cell, a, rows, moves, hare);
        if(!fences) {
            count += size;
            continue;
        }
        for(uint8_t i = 0; i < size; ++i)
            if(!crosses_pike_fence(state, a, battle_unpack(moves[i]).destination, fences))
                out[count++] = moves[i];
    }
    return count;
}

// The dragon follows a committed plan. Keep it outside ordinary enumeration
// so generic search never puts its movement logic below the occupancy masks.
RPG_NOINLINE static uint8_t dragon_action(BattleState const& state, uint8_t* out,
                                           uint8_t& attacks) {
    BattleAction action = dragon::choose(state);
    attacks = dragon::kind(state, action.destination) != dragon::FLY;
    out[0] = battle_pack(action);
    return 1;
}

RPG_NOINLINE uint8_t battle_actions(BattleState const& state, uint8_t* out, uint8_t& attacks,
                                   bool defer_moves) {
    if(!state.ended && state.turn == BATTLE_ENEMY && dragon::present(state))
        return dragon_action(state, out, attacks);
    return battle_enumerate(state, 0, state.unit_count, out, attacks, defer_moves);
}

RPG_NOINLINE uint8_t battle_moves(BattleState const& state, uint8_t* out) {
    uint8_t attacks;
    if(!state.ended && state.turn == BATTLE_ENEMY && dragon::present(state)) {
        dragon_action(state, out, attacks);
        return attacks ? 0 : 1;
    }
    return battle_enumerate<true>(state, 0, state.unit_count, out, attacks);
}

uint8_t battle_unit_actions(BattleState const& state, uint8_t unit_index, uint8_t* out,
                            uint8_t& attacks) {
    if(!state.ended && state.turn == BATTLE_ENEMY && dragon::present(state) &&
       unit_index == state.unit_count - 1)
        return dragon_action(state, out, attacks);
    if(unit_index >= state.unit_count) {
        attacks = 0;
        return 0;
    }
    return battle_enumerate(state, unit_index, (uint8_t)(unit_index + 1), out, attacks);
}

// One unit at a time, stopping at the first unit that can act. Kept out of line, so its loop stays
// off the battle screen's frames.
RPG_NOINLINE bool battle_can_act(BattleState const& state) {
    if(!state.ended && state.turn == BATTLE_ENEMY && dragon::present(state))
        return true;
    uint8_t attacks = 0;
    for(uint8_t u = 0; u < state.unit_count; ++u)
        if(state.units[u].team == state.turn &&
           battle_unit_actions(state, u, battle_action_scratch, attacks))
            return true;
    return false;
}

struct EngagementDamage {
    uint8_t adjacent = BATTLE_ENGAGEMENT_DAMAGE;
    uint8_t bonus_cell = BATTLE_CELLS;
    uint8_t crossed_cell = BATTLE_CELLS;
    uint8_t extra = PASSING_CUT_BONUS;
    uint8_t item_cell = BATTLE_CELLS;
    uint8_t item_bonus = 0;
    uint8_t injured_targets = 0;
    uint8_t spend = 0;

    uint8_t at(uint8_t cell, bool beside_landing, uint8_t index) const {
        static_assert(SPEARHEAD_BONUS == VAULT_STRIKE_BONUS);
        static_assert(SHOCK_LANDING_BONUS == PASSING_CUT_BONUS &&
                      VAULT_STRIKE_BONUS == SHOCK_LANDING_BONUS);
        if(!beside_landing)
            return extra;
        return (uint8_t)(adjacent +
                         ((cell == bonus_cell || cell == crossed_cell) ? VAULT_STRIKE_BONUS : 0) +
                         (cell == item_cell ? item_bonus : 0) +
                         ((injured_targets >> index) & 1));
    }
};

static EngagementDamage base_engagement_damage(BattleUnit const& actor, uint8_t destination,
                                               uint8_t engaged) {
    EngagementDamage damage;
    uint8_t rank = battle_movement_rank(actor);
    if(!rank)
        return damage;
    switch(battle_movement_class(actor.id)) {
        case MOVEMENT_LEAP: {
            uint8_t rest = (uint8_t)(engaged & (engaged - 1));
            if(!rest)
                damage.adjacent += LANDING_STRIKE_BONUS;
            else if(rank >= WIDE_LANDING_RANK && !(rest & (rest - 1)))
                damage.adjacent += WIDE_LANDING_BONUS;
            if(rest && rank >= SKYFALL_RANK)
                damage.adjacent += SKYFALL_BONUS;
            break;
        }
        case MOVEMENT_CHARGE:
            battle_neighbor(destination, battle_direction(actor.cell, destination),
                            damage.bonus_cell);
            if(rank >= MOMENTUM_RANK && at_range(actor.cell, destination, MOMENTUM_RANGE)) {
                damage.adjacent += MOMENTUM_BONUS;
                if(rank >= TRAMPLE_RANK)
                    damage.crossed_cell = (uint8_t)((actor.cell + destination) / 2);
            }
            break;
        case MOVEMENT_VAULT:
            battle_neighbor(destination, battle_direction(destination, actor.cell),
                            damage.bonus_cell);
            if(rank >= VAULT_FORCE_RANK)
                damage.adjacent += VAULT_FORCE_BONUS;
            break;
        case MOVEMENT_GLIDE: {
            uint8_t distance = diagonal_distance(actor.cell, destination);
            if(distance == CUTBACK_RANGE && engaged && !(engaged & (engaged - 1)))
                damage.adjacent += CUTBACK_BONUS;
            if(distance == SLIPSTREAM_RANGE && rank >= SLIPSTREAM_RANK) {
                damage.adjacent += SLIPSTREAM_BONUS;
                if(rank >= DIAMOND_WAKE_RANK)
                    damage.extra = damage.adjacent;
            }
            break;
        }
    }
    return damage;
}

RPG_NOINLINE static void engagement_equipment(EngagementDamage& damage, BattleState const& state,
                                              BattleUnit const& actor, uint8_t destination,
                                              uint8_t engaged) {
    uint8_t relic_bonus = grave_token_bonus(actor);
    damage.adjacent += relic_bonus;
    damage.extra += relic_bonus;
    if(!engaged)
        return;
    if((engaged & (engaged - 1)) && !(actor.equipment_used() & slot_bit(SLOT_RELIC)) &&
       battle_equipment(actor, SLOT_RELIC) == ITEM_THORN_RING) {
        ++damage.adjacent;
        damage.spend |= slot_bit(SLOT_RELIC);
    }

    ITEM_ID weapon = battle_equipment(actor, SLOT_WEAPON);
    if(weapon == ITEM_JAGGED_HALBERD) {
        for(uint8_t i = 0, targets = engaged; targets; ++i, targets >>= 1)
            if((targets & 1) && state.units[i].hp < battle_max_hp(state.units[i]))
                damage.injured_targets |= (uint8_t)(1 << i);
        return;
    }
    if(weapon == ITEM_THORN_PIKE) {
        damage.item_bonus = 1;
    } else if(weapon == ITEM_PATHFINDERS_KNIFE && !(actor.equipment_used() & slot_bit(SLOT_WEAPON)) &&
              beside_cover(state.field, actor.cell) && !beside_cover(state.field, destination)) {
        damage.item_bonus = 2;
        damage.spend |= slot_bit(SLOT_WEAPON);
    } else if(weapon == ITEM_VANGUARD_LANCE && !(actor.equipment_used() & slot_bit(SLOT_WEAPON))) {
        damage.item_bonus = 3;
        damage.spend |= slot_bit(SLOT_WEAPON);
    } else {
        return;
    }
    uint8_t lowest_hp = 0;
    for(uint8_t i = 0; engaged; ++i, engaged >>= 1) {
        auto const& target = state.units[i];
        if((engaged & 1) && (!lowest_hp || target.hp < lowest_hp)) {
            lowest_hp = target.hp;
            damage.item_cell = target.cell;
        }
    }
}

struct MoveCost {
    uint8_t hp;
    bool spend_armor = false;
};

static MoveCost move_cost(BattleUnit const& actor, bool engages, uint8_t destination) {
    uint8_t cost = engages && battle_movement_class(actor.id) == FOOTWORK_CLASS &&
                           battle_movement_rank(actor) >= FOOTWORK_RANK
                       ? FOOTWORK_BONUS
                       : BATTLE_MOVE_COST;
    ITEM_ID armor = battle_equipment(actor, SLOT_ARMOR);
    if(armor == ITEM_LEAD_BOOTS ||
       (armor == ITEM_IRON_MAIL && long_move(actor.cell, destination)))
        return {(uint8_t)(cost + 1)};
    if(armor == ITEM_HARE_BOOTS && hare_boots_ready(actor) &&
       battle_rules(actor.id).movement_type == BATTLE_MOVEMENT_ORTHOGONAL)
        return {cost, true};
    if(cost && !(actor.equipment_used() & slot_bit(SLOT_ARMOR)) &&
       armor == (engages ? ITEM_SCOUT_SANDALS : ITEM_ASH_CLOAK))
        return {(uint8_t)(cost - 1), true};
    return {cost};
}

uint8_t battle_move_cost(BattleUnit const& actor, bool engages, uint8_t destination) {
    return move_cost(actor, engages, destination == BATTLE_CELLS ? actor.cell : destination).hp;
}

uint8_t battle_engagement_equipment_bonus(BattleUnit const& actor) {
    uint8_t bonus = grave_token_bonus(actor);
    if(!(actor.equipment_used() & slot_bit(SLOT_RELIC)) &&
       battle_equipment(actor, SLOT_RELIC) == ITEM_THORN_RING)
        ++bonus;
    ITEM_ID weapon = battle_equipment(actor, SLOT_WEAPON);
    if(weapon == ITEM_THORN_PIKE || weapon == ITEM_JAGGED_HALBERD)
        ++bonus;
    else if(weapon == ITEM_PATHFINDERS_KNIFE && !(actor.equipment_used() & slot_bit(SLOT_WEAPON)))
        bonus += 2;
    else if(weapon == ITEM_VANGUARD_LANCE && !(actor.equipment_used() & slot_bit(SLOT_WEAPON)))
        bonus += 3;
    return bonus;
}

// Damage away from the orthogonal landing neighbors stays separate from the landing bonuses.
RPG_NOINLINE uint8_t battle_extra_engagement(BattleState const& state, BattleUnit const& actor,
                                             uint8_t destination) {
    uint8_t rank = battle_movement_rank(actor);
    if(rank < SHOCK_LANDING_RANK && rank < PASSING_CUT_RANK)
        return 0;
    uint8_t movement = battle_movement_class(actor.id);
    bool vault = movement == SHOCK_LANDING_CLASS && rank >= SHOCK_LANDING_RANK;
    bool glide = movement == PASSING_CUT_CLASS && rank >= PASSING_CUT_RANK;
    if(!(vault || glide))
        return 0;
    bool long_glide = glide && diagonal_distance(actor.cell, destination) == SLIPSTREAM_RANGE;
    uint8_t middle = long_glide ? (uint8_t)((actor.cell + destination) / 2) : actor.cell;
    bool diamond = long_glide && rank >= DIAMOND_WAKE_RANK;
    bool high_vault = vault && rank >= HIGH_VAULT_RANK &&
                      at_range(actor.cell, destination, HIGH_VAULT_RANGE);
    uint8_t extra = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(!unit.hp || unit.team == actor.team)
            continue;
        const bool large = unit.large;
        if(battle_cells_adjacent(large ? dragon::nearest(unit.cell, destination) : unit.cell,
                                 destination))
            continue;
        for(uint8_t part = 0; part < (large ? 4 : 1); ++part) {
            uint8_t cell = dragon::part(unit.cell, part);
            if(vault ? diagonal_distance(cell, destination) == 1 ||
                           (high_vault && battle_cells_adjacent(cell, actor.cell) &&
                            at_range(cell, destination, 2))
                     : battle_cells_adjacent(cell, actor.cell) ||
                           battle_cells_adjacent(cell, middle) ||
                           (diamond && (diagonal_distance(cell, actor.cell) == 1 ||
                                        diagonal_distance(cell, middle) == 1)))
                extra |= (uint8_t)(1 << i);
        }
    }
    return extra;
}

static uint8_t contact_cell(BattleUnit const& target, uint8_t destination) {
    return target.large ? dragon::nearest(target.cell, destination) : target.cell;
}

static uint8_t landing_targets(BattleState const& state, BattleUnit const& actor,
                               uint8_t destination) {
    uint8_t engaged = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(unit.hp && unit.team != actor.team &&
           battle_cells_adjacent(contact_cell(unit, destination), destination))
            engaged |= (uint8_t)(1 << i);
    }
    return engaged;
}

RPG_NOINLINE BattleEngagement battle_engagement(BattleState const& state, uint8_t unit_index,
                                                uint8_t destination, uint8_t extra) {
    BattleEngagement engagement{};
    BattleUnit const& actor = state.units[unit_index];
    uint8_t engaged = landing_targets(state, actor, destination);
    if(!(engaged | extra))
        return engagement;
    EngagementDamage damage = base_engagement_damage(actor, destination, engaged);
    if(actor.id & BATTLE_PARTY_SOURCE)
        engagement_equipment(damage, state, actor, destination, engaged);
    for(uint8_t i = 0; engaged | extra; ++i, engaged >>= 1, extra >>= 1) {
        if(!((engaged | extra) & 1))
            continue;
        BattleUnit const& unit = state.units[i];
        uint8_t amount = damage.at(contact_cell(unit, destination), engaged & 1, i);
        ++engagement.hits;
        engagement.damage += unit.hp < amount ? unit.hp : amount;
        engagement.kills += unit.hp <= amount;
    }
    return engagement;
}

BattleEngagement battle_engagement(BattleState const& state, uint8_t unit_index,
                                   uint8_t destination) {
    uint8_t extra = battle_extra_engagement(state, state.units[unit_index], destination);
    return battle_engagement(state, unit_index, destination, extra);
}

BATTLE_ACTION_KIND battle_action_kind(BattleState const& state, BattleAction action) {
    BattleUnit const& actor = state.units[action.unit_index];
    uint8_t opponents =
        battle_living(state, actor.team == BATTLE_PARTY ? BATTLE_ENEMY : BATTLE_PARTY);
    uint8_t occupant = battle_unit_at(state, action.destination);
    uint8_t kills;
    if(occupant == BATTLE_NO_UNIT) {
        BattleEngagement engagement =
            battle_engagement(state, action.unit_index, action.destination);
        if(!engagement.hits)
            return BATTLE_ACTION_MOVE;
        kills = engagement.kills;
    } else {
        kills = battle_attack_impact(state, action.unit_index, occupant).kills;
    }
    if(!kills)
        return BATTLE_ACTION_ATTACK;
    return kills == opponents ? BATTLE_ACTION_WIN : BATTLE_ACTION_KILL;
}

uint8_t battle_living(BattleState const& state, BATTLE_TEAM team) {
    uint8_t count = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(state.units[i].hp && state.units[i].team == team)
            ++count;
    return count;
}

// Ends the battle once a side has no living units, after `acting` has resolved an action or part of
// one. The acting side wins when no opponent lives; otherwise its opponent wins when the acting
// side has none left. Returns whether the battle has ended.
static bool battle_check(BattleState& state, BATTLE_TEAM acting) {
    uint8_t living[2] = {};
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(state.units[i].hp)
            ++living[state.units[i].team];
    BATTLE_TEAM opposing = acting == BATTLE_PARTY ? BATTLE_ENEMY : BATTLE_PARTY;
    BATTLE_TEAM winner;
    if(!living[opposing])
        winner = acting;
    else if(!living[acting])
        winner = opposing;
    else
        return false;
    state.ended = true;
    state.result = winner == BATTLE_PARTY ? BATTLE_VICTORY : BATTLE_DEFEAT;
    return true;
}

static void battle_next_turn(BattleState& state) {
    state.turn = state.turn == BATTLE_PARTY ? BATTLE_ENEMY : BATTLE_PARTY;
}

// A wearer of the Hero's Coat gets back up, once in a battle, the moment they fall, so that
// nothing ever finds them down. Out of line, because the damage paths are at the stack limit.
RPG_NOINLINE static bool heros_coat_saves(BattleUnit& unit) {
    if(!battle_heros_coat_ready(unit))
        return false;
    unit.spend_equipment(slot_bit(SLOT_ARMOR));
    unit.hp = HEROS_COAT_HP;
    return true;
}

// Removes HP from a unit, stopping at zero. Returns whether the unit fell and stayed down.
static bool battle_damage(BattleUnit& unit, uint8_t amount) {
    unit.hp = unit.hp > amount ? (uint8_t)(unit.hp - amount) : 0;
    return !unit.hp && !heros_coat_saves(unit);
}

static bool tether_resists(BattleUnit& unit, BATTLE_TEAM attacking_team) {
    if(unit.large)
        return true;
    if(unit.team == attacking_team || !(unit.id & BATTLE_PARTY_SOURCE) ||
       (unit.equipment_used() & slot_bit(SLOT_ARMOR)) ||
       battle_equipment(unit, SLOT_ARMOR) != ITEM_TETHER_BELT)
        return false;
    unit.spend_equipment(slot_bit(SLOT_ARMOR));
    return true;
}

static uint8_t concussion_landing(uint8_t center, uint8_t cell) {
    uint8_t x = (uint8_t)(2 * battle_column(cell) - battle_column(center));
    uint8_t y = (uint8_t)(2 * battle_row(cell) - battle_row(center));
    return x < BATTLE_COLUMNS && y < BATTLE_ROWS ? battle_cell(x, y) : BATTLE_CELLS;
}

RPG_NOINLINE static uint8_t concussion_targets(BattleState const& state, uint8_t center,
                                               uint8_t targets) {
    uint8_t push = 0;
    for(uint8_t i = 0; targets; ++i, targets >>= 1) {
        if(targets & 1) {
            uint8_t landing = concussion_landing(center, state.units[i].cell);
            if(landing < BATTLE_CELLS && battle_open_cell(state, landing))
                push |= (uint8_t)(1 << i);
        }
    }
    return push;
}

RPG_NOINLINE static bool apply_secondary_damage(BattleState& state, uint8_t attacker,
                                                SecondaryDamage const& splash, uint8_t center,
                                                uint8_t push, uint8_t cleave) {
    bool fell = false;
    auto const& actor = state.units[attacker];
    uint8_t relic = grave_token_bonus(actor);
    for(uint8_t i = 0, targets = splash.targets; targets | cleave;
        ++i, targets >>= 1, push >>= 1, cleave >>= 1) {
        if(!((targets | cleave) & 1))
            continue;
        auto& unit = state.units[i];
        uint8_t damage = (cleave & 1) ? 1 + relic : 0;
        if(targets & 1)
            damage += splash_damage(state, splash, actor.cell, center, i) + relic;
        if(battle_damage(unit, damage))
            fell = true;
        else if((push & 1) && !tether_resists(unit, actor.team))
            unit.cell = concussion_landing(center, unit.cell);
    }
    return fell;
}

RPG_NOINLINE static void wrecking_push(BattleState& state, uint8_t origin, uint8_t end,
                                       uint8_t targets, BATTLE_TEAM attacking_team) {
    // Wrecking Line only displaces single-cell opponents.
    // Damage affected only units inside the original line, whose end has already been recorded.
    DIRECTION direction = battle_direction(origin, end);
    uint8_t far = end, next;
    while(battle_neighbor(far, direction, next) && battle_open_cell(state, next))
        far = next;
    if(far == end)
        return;
    int8_t shift = (int8_t)(far - end);
    if(attacking_team == BATTLE_PARTY) {
        for(uint8_t i = 0; targets; ++i, targets >>= 1)
            if((targets & 1) && state.units[i].hp)
                state.units[i].cell = (uint8_t)(state.units[i].cell + shift);
        return;
    }

    // Work back toward the attacker so a unit that holds its ground blocks those behind it.
    DIRECTION back = battle_direction(end, origin);
    uint8_t distance = difference(battle_column(far), battle_column(end)) +
                       difference(battle_row(far), battle_row(end));
    for(uint8_t cell = end; cell != origin; battle_neighbor(cell, back, cell)) {
        uint8_t i = single_cell_unit_at(state, cell);
        if(i == BATTLE_NO_UNIT || !(targets & (1 << i)))
            continue;
        auto& unit = state.units[i];
        if(displacement_cell(state, cell, direction) == BATTLE_CELLS ||
           tether_resists(unit, attacking_team))
            continue;
        for(uint8_t n = 0; n < distance; ++n) {
            uint8_t landing = displacement_cell(state, unit.cell, direction);
            if(landing == BATTLE_CELLS)
                break;
            unit.cell = landing;
        }
    }
}

static void battle_heal(BattleUnit& unit, uint8_t amount) {
    unit.hp = recover(unit.hp, battle_max_hp(unit), amount);
}

RPG_NOINLINE static void normal_kill_healing(BattleUnit& actor, uint8_t victim_hp) {
    uint8_t used = actor.equipment_used();
    if(!(used & slot_bit(SLOT_WEAPON)) && battle_equipment(actor, SLOT_WEAPON) == ITEM_MERCY_BLADE) {
        battle_heal(actor, 2);
        actor.spend_equipment(slot_bit(SLOT_WEAPON));
    }
    if(victim_hp >= 3 && !(used & slot_bit(SLOT_RELIC)) &&
       battle_equipment(actor, SLOT_RELIC) == ITEM_SIPHON_TOOTH) {
        battle_heal(actor, 3);
        actor.spend_equipment(slot_bit(SLOT_RELIC));
    }
}

RPG_NOINLINE static void drain_healing(BattleState& state, BattleUnit& actor, bool finished,
                                       uint8_t hp_lost, uint8_t rank) {
    if(finished && rank >= SOUL_DIVIDEND_RANK) {
        for(uint8_t i = 0; i < state.unit_count; ++i) {
            auto& unit = state.units[i];
            if(unit.hp && unit.team == actor.team)
                battle_heal(unit, SOUL_DIVIDEND_BONUS);
        }
        return;
    }
    uint8_t recovery = rank >= LIFE_TAP_RANK ? 1 + LIFE_TAP_BONUS : 1;
    if(rank >= DEEP_SIPHON_RANK)
        recovery += DEEP_SIPHON_BONUS;
    if(!finished && recovery >= hp_lost)
        recovery = (uint8_t)(hp_lost - 1);
    battle_heal(actor, recovery);
}

RPG_NOINLINE static void channel_healing(BattleState& state, BattleUnit const& actor,
                                         bool finished, uint8_t hp_lost, uint8_t rank) {
    uint8_t recovery = finished ? hp_lost : (uint8_t)(hp_lost - 1);
    if(finished && rank >= SOUL_DIVIDEND_RANK)
        recovery = SOUL_DIVIDEND_BONUS;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto& ally = state.units[i];
        if(&ally != &actor && ally.hp && ally.team == actor.team)
            battle_heal(ally, recovery);
    }
}

template<bool signature = false>
RPG_NOINLINE static bool battle_resolve_attack(BattleState& state, uint8_t attacker, uint8_t victim,
                                               bool special, uint8_t bonus = 0) {
    BattleUnit& actor = state.units[attacker];
    BattleUnit& target = state.units[victim];
    uint8_t attack = battle_attack_class(actor.id);
    uint8_t rank = battle_attack_rank(actor);
    uint8_t position = attack_position(state, attacker, victim, attack);
    uint8_t raw = raw_attack_damage(state, attacker, victim, attack, position, special);
    if constexpr(signature)
        raw += bonus;
    uint8_t hit_bonus = 0;
    uint8_t cleave = 0;
    bool normal_gear = !signature && !special && (actor.id & BATTLE_PARTY_SOURCE);
    if(actor.id & BATTLE_PARTY_SOURCE) {
        WeaponHit weapon = weapon_hit(state, attacker, victim, normal_gear);
        hit_bonus = weapon.bonus;
        if(weapon.spend)
            actor.spend_equipment(slot_bit(SLOT_WEAPON));
    }
    if constexpr(!signature) {
        if(normal_gear) {
            WeaponHit relic = relic_hit(state, attacker, victim);
            hit_bonus += relic.bonus;
            if(relic.spend)
                actor.spend_equipment(slot_bit(SLOT_RELIC));
            if(battle_equipment(actor, SLOT_WEAPON) == ITEM_CLEAVER_AXE)
                cleave = cleaver_targets(state, victim);
        }
    }
    HitGuard guard =
        defend_hit(state, attacker, victim, raw + hit_bonus + grave_token_bonus(actor));
    if(guard.spend_armor)
        target.spend_equipment(slot_bit(SLOT_ARMOR));
    if(guard.wick < BATTLE_NO_UNIT)
        state.units[guard.wick].spend_equipment(slot_bit(SLOT_RELIC));
    uint8_t primary = guard.damage;
    SecondaryDamage splash = target.large ? SecondaryDamage{}
        : attack_splash(state, attacker, victim, position, raw, special);
    uint8_t push = attack == ATTACK_BLAST && rank >= CONCUSSION_RANK
                       ? concussion_targets(state, target.cell, splash.targets) : 0;
    uint8_t victim_hp = target.hp;
    uint8_t hp_lost = victim_hp < primary ? victim_hp : primary;
    bool fell = battle_damage(target, primary);
    if(splash.targets | cleave)
        fell = apply_secondary_damage(state, attacker, splash, target.cell, push, cleave) || fell;
    if(guard.reflected)
        fell = battle_damage(actor, guard.reflected) || fell;

    BATTLE_ATTACK_EFFECT effect = ATTACK_INFO[attack].effect;
    if(effect == BATTLE_EFFECT_DRAIN && hp_lost) {
        if constexpr(signature)
            channel_healing(state, actor, !target.hp, hp_lost, rank);
        else
            drain_healing(state, actor, !target.hp, hp_lost, rank);
    }
    if(normal_gear && actor.hp && !target.hp)
        normal_kill_healing(actor, victim_hp);
    if(effect == BATTLE_EFFECT_RECOIL) {
        if(position < BATTLE_CELLS) {
            if(target.hp && rank >= DRAGBACK_RANK && !tether_resists(target, actor.team))
                target.cell = actor.cell;
            actor.cell = position;
        }
    } else if(target.large) {
        return fell;
    } else if(attack == ATTACK_IMPACT && rank >= WRECKING_LINE_RANK) {
        wrecking_push(state, actor.cell, splash.line_end,
                      (uint8_t)(splash.targets | (1 << victim)), actor.team);
    } else if(target.hp && (attack != ATTACK_IMPACT || position == BATTLE_NO_UNIT) &&
              (effect == BATTLE_EFFECT_KNOCKBACK ||
               (special && SPECIAL_INFO[attack].effect == BATTLE_EFFECT_KNOCKBACK))) {
        // An enemy hit by Collision occupies the push cell for this attack, even if it falls.
        uint8_t landing =
            displacement_cell(state, target.cell, battle_direction(actor.cell, target.cell));
        if(landing < BATTLE_CELLS && !tether_resists(target, actor.team))
            target.cell = landing;
    }
    return fell;
}

struct SignaturePlan {
    uint8_t damage[BATTLE_UNIT_CAPACITY]{};
    uint8_t pull = 0;
    uint8_t bonus = 0;
};

static bool below_half_hp(BattleUnit const& unit) {
    return unit.hp < (battle_max_hp(unit) + 1) / 2;
}

RPG_NOINLINE static uint8_t signature_targets(BattleState const& state, uint8_t attacker,
                                               uint8_t victim, uint8_t attack) {
    auto const& actor = state.units[attacker];
    uint8_t center = state.units[victim].cell;
    bool horizontal = battle_row(actor.cell) == battle_row(center);
    uint8_t retreat = BATTLE_CELLS, middle = BATTLE_CELLS;
    if(attack == ATTACK_RECOIL) {
        retreat = recoil_landing(state, actor, center);
        if(retreat == BATTLE_CELLS)
            return 0;
        if(at_range(actor.cell, retreat, 2))
            middle = (uint8_t)((actor.cell + retreat) / 2);
    }

    uint8_t targets = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(i == victim || !unit.hp || unit.team == actor.team)
            continue;
        uint8_t cell = unit.cell;
        bool hit = false;
        switch(attack) {
            case ATTACK_SHOOT:
            case ATTACK_IMPACT:
                hit = battle_cells_adjacent(center, cell) &&
                      (horizontal ? battle_column(cell) == battle_column(center)
                                  : battle_row(cell) == battle_row(center));
                break;
            case ATTACK_REND:
                // Blood Hunt is the only extended Rend geometry, with one open middle cell.
                hit = unit.hp < battle_max_hp(unit) &&
                      (battle_cells_adjacent(actor.cell, cell) ||
                       (battle_attack_rank(actor) >= BLOOD_HUNT_RANK &&
                        below_half_hp(unit) && at_range(actor.cell, cell, BLOOD_HUNT_RANGE) &&
                        battle_open_cell(state, (uint8_t)((actor.cell + cell) / 2))));
                break;
            case ATTACK_ARC:
                hit = diagonal_distance(actor.cell, cell) == 1 ||
                      (battle_attack_rank(actor) >= OPEN_ANGLE_RANK &&
                       battle_cells_adjacent(actor.cell, cell));
                break;
            case ATTACK_RECOIL:
                hit = battle_cells_adjacent(actor.cell, cell) ||
                      battle_cells_adjacent(retreat, cell) ||
                      (middle < BATTLE_CELLS && battle_cells_adjacent(middle, cell));
                break;
            case ATTACK_BLAST:
                hit = at_range(center, cell, 2);
                break;
        }
        if(hit)
            targets |= (uint8_t)(1 << i);
    }
    return targets;
}

RPG_NOINLINE static uint8_t combined_arms_bonus(BattleState const& state, uint8_t attacker,
                                                 uint8_t victim) {
    auto const& actor = state.units[attacker];
    uint8_t center = state.units[victim].cell;
    uint8_t damage = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& ally = state.units[i];
        if(i == attacker || !ally.hp || ally.team != actor.team)
            continue;
        if(battle_can_attack(state, i, victim)) {
            uint8_t attack = battle_attack_class(ally.id);
            damage +=
                primary_damage(state, i, victim, attack, attack_position(state, i, victim, attack));
        } else if(battle_cells_adjacent(ally.cell, center)) {
            damage += 2;
        }
    }
    return damage;
}

RPG_NOINLINE static void plan_signature(BattleState const& state, uint8_t attacker,
                                         uint8_t victim, SignaturePlan& plan) {
    uint8_t attack = battle_attack_class(state.units[attacker].id);
    if(attack == ATTACK_STRIKE || attack == ATTACK_REACH || attack == ATTACK_DRAIN) {
        plan.bonus = 2;
        return;
    }
    if(attack == ATTACK_IMPACT)
        plan.bonus = 3;
    else if(attack == ATTACK_ARC || attack == ATTACK_RECOIL || attack == ATTACK_BLAST)
        plan.bonus = 2;
    else if(attack == ATTACK_REND)
        plan.bonus = 1;

    uint8_t targets = signature_targets(state, attacker, victim, attack);
    if(!targets)
        return;
    bool individual = attack == ATTACK_ARC || attack == ATTACK_REND;
    uint8_t full = individual ? 0 : primary_damage(state, attacker, victim, attack,
                                                     attack_position(state, attacker, victim, attack));
    uint8_t relic = grave_token_bonus(state.units[attacker]);
    uint8_t center = state.units[victim].cell;
    for(uint8_t i = 0; targets; ++i, targets >>= 1) {
        if(!(targets & 1))
            continue;
        plan.damage[i] = individual ? primary_damage(state, attacker, i, attack,
                                                       attack_position(state, attacker, i, attack))
                                    : full;
        plan.damage[i] += relic;
        if(attack == ATTACK_BLAST &&
           battle_open_cell(state, (uint8_t)((center + state.units[i].cell) / 2)))
            plan.pull |= (uint8_t)(1 << i);
    }
}

RPG_NOINLINE static bool apply_signature_effects(BattleState& state, uint8_t attacker,
                                                  uint8_t victim, SignaturePlan const& plan) {
    auto& actor = state.units[attacker];
    auto& target = state.units[victim];
    uint8_t attack = battle_attack_class(actor.id);
    if(attack == ATTACK_STRIKE && (!target.hp || !tether_resists(target, actor.team))) {
        uint8_t origin = actor.cell;
        actor.cell = target.cell;
        if(target.hp)
            target.cell = origin;
    } else if(attack == ATTACK_REACH && target.hp && !tether_resists(target, actor.team)) {
        uint8_t middle = (uint8_t)((actor.cell + target.cell) / 2);
        uint8_t ally = battle_unit_at(state, middle);
        if(ally != BATTLE_NO_UNIT)
            state.units[ally].cell = target.cell;
        target.cell = middle;
    }

    bool fell = false;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto& unit = state.units[i];
        if(!plan.damage[i] || !unit.hp)
            continue;
        if(battle_damage(unit, plan.damage[i]))
            fell = true;
        else if((plan.pull & (1 << i)) && !tether_resists(unit, actor.team))
            unit.cell = (uint8_t)((target.cell + unit.cell) / 2);
    }
    return fell;
}

RPG_NOINLINE static void move_equipment_push(BattleState& state, BattleUnit& actor, uint8_t origin) {
    bool winch = battle_equipment(actor, SLOT_WEAPON) == ITEM_WINCH_HOOK &&
                 long_move(origin, actor.cell);
    bool ram = !(actor.equipment_used() & slot_bit(SLOT_RELIC)) &&
               battle_equipment(actor, SLOT_RELIC) == ITEM_RAM_HORN;
    if(!winch && !ram)
        return;
    if(ram)
        actor.spend_equipment(slot_bit(SLOT_RELIC));
    uint8_t targets = landing_targets(state, actor, actor.cell);
    for(uint8_t i = 0; targets; ++i, targets >>= 1) {
        if(!(targets & 1))
            continue;
        auto& unit = state.units[i];
        uint8_t landing = displacement_cell(state, unit.cell, battle_direction(actor.cell, unit.cell));
        if(landing < BATTLE_CELLS)
            unit.cell = landing;
    }
}

RPG_NOINLINE static bool battle_resolve_move(BattleState& state, BattleUnit& actor,
                                             uint8_t destination, uint8_t extra) {
    uint8_t engaged = landing_targets(state, actor, destination);
    EngagementDamage damage;
    if(engaged | extra) {
        damage = base_engagement_damage(actor, destination, engaged);
        if(actor.id & BATTLE_PARTY_SOURCE) {
            engagement_equipment(damage, state, actor, destination, engaged);
            actor.spend_equipment(damage.spend);
        }
    }
    bool engages = (engaged | extra) != 0;
    MoveCost cost = move_cost(actor, engages, destination);
    uint8_t origin = actor.cell;
    bool skyhook = engaged && !(engaged & (engaged - 1)) &&
                   battle_movement_rank(actor) >= SKYHOOK_RANK &&
                   battle_movement_class(actor.id) == SKYHOOK_CLASS;
    actor.cell = destination;
    bool fell = false;
    for(uint8_t i = 0; engaged | extra; ++i, engaged >>= 1, extra >>= 1) {
        if((engaged | extra) & 1) {
            auto& unit = state.units[i];
            uint8_t amount = damage.at(contact_cell(unit, destination), engaged & 1, i);
            if(battle_damage(unit, amount))
                fell = true;
            else if(skyhook && (engaged & 1) && !unit.large)
                unit.cell = origin;
        }
    }

    if(damage.bonus_cell < BATTLE_CELLS && battle_movement_class(actor.id) == OVERRUN_CLASS &&
       battle_movement_rank(actor) >= OVERRUN_RANK) {
        uint8_t target = battle_unit_at(state, damage.bonus_cell);
        if(target != BATTLE_NO_UNIT && state.units[target].team != actor.team &&
           !state.units[target].large) {
            uint8_t landing =
                displacement_cell(state, damage.bonus_cell, battle_direction(origin, destination));
            if(landing < BATTLE_CELLS)
                state.units[target].cell = landing;
        }
    }

    if(engages && (actor.id & BATTLE_PARTY_SOURCE) && !dragon::present(state))
        move_equipment_push(state, actor, origin);

    // Victory from engagement takes precedence over the movement cost.
    if(fell && battle_check(state, actor.team))
        return false;
    if(cost.spend_armor)
        actor.spend_equipment(slot_bit(SLOT_ARMOR));
    return battle_damage(actor, cost.hp) || fell;
}

// The king deploys alone after the party. Every slot appended after it, even a
// defeated slime, records a split. Keep searches deterministic and free of RNG.
RPG_NOINLINE static void split_king(BattleState& state) {
    uint8_t index = state.unit_count - 1;
    while(index && state.units[index].id == ENEMY_SLIME)
        --index;
    auto const& king = state.units[index];
    if((king.id != ENEMY_KING_SLIME && king.id != ENEMY_MALREC) || !king.hp)
        return;

    while(state.unit_count < BATTLE_UNIT_CAPACITY) {
        uint8_t split = state.unit_count - index;
        uint8_t steps = king.id == ENEMY_MALREC ? 3 : 4;
        if(split >= steps || king.hp * steps > (steps - split) * ENEMY_INFO[king.id].max_hp)
            return;
        uint8_t best = BATTLE_CELLS, nearest = BATTLE_CELLS;
        for(uint8_t cell = 0; cell < BATTLE_CELLS; ++cell) {
            uint8_t dx = battle_column(cell), dy = battle_row(cell);
            uint8_t x = battle_column(king.cell), y = battle_row(king.cell);
            uint8_t distance = (dx > x ? dx - x : x - dx) + (dy > y ? dy - y : y - dy);
            if(distance < nearest && !battle_blocked(state.field, cell) &&
               battle_unit_at(state, cell) == BATTLE_NO_UNIT) {
                best = cell;
                nearest = distance;
            }
        }
        if(best == BATTLE_CELLS)
            return;
        state.units[state.unit_count++] = {best, 5, ENEMY_SLIME, BATTLE_ENEMY, 0};
    }
}

static void check_split(BattleState& state) {
    if(!state.unit_count)
        return;
    uint8_t last = state.units[state.unit_count - 1].id;
    if(last == ENEMY_KING_SLIME || last == ENEMY_MALREC || last == ENEMY_SLIME)
        split_king(state);
}

// Only a defeat can end a running battle, so count the sides only when a unit fell.
static void battle_finish_action(BattleState& state, BATTLE_TEAM acting, bool fell) {
    check_split(state);
    if(!state.ended && !(fell && battle_check(state, acting)))
        battle_next_turn(state);
}

RPG_NOINLINE static void dragon_turn(BattleState& state, BattleAction action) {
    auto& unit = state.units[action.unit_index];
    auto kind = dragon::kind(state, action.destination);
    ++state.activations;
    if(kind == dragon::INHALE) {
        unit.ap -= 2;
        dragon::set_phase(unit, dragon::aim(state) + 1);
        battle_next_turn(state);
        return;
    }
    uint8_t row = dragon::fire_row(unit);
    dragon::set_phase(unit, kind == dragon::BREATHE ? dragon::REST : 0);
    if(kind == dragon::FLY)
        unit.cell = action.destination;
    bool angry = dragon::enraged(unit);
    for(uint8_t i = 0; i < action.unit_index; ++i) {
        auto& hero = state.units[i];
        if(!hero.hp)
            continue;
        uint8_t amount = 0;
        switch(kind) {
            case dragon::FLY:
                if(battle_cells_adjacent(dragon::nearest(unit.cell, hero.cell), hero.cell))
                    amount = 1;
                break;
            case dragon::SWEEP:
                if(dragon::distance(unit.cell, hero.cell) == 1)
                    amount = 3;
                break;
            case dragon::BREATHE:
                if(battle_row(hero.cell) == row)
                    amount = 6 + angry;
                break;
            default:
                if(hero.cell == action.destination)
                    amount = kind == dragon::BITE ? 5 + angry : 3;
                break;
        }
        if(!amount)
            continue;
        if(kind != dragon::FLY) {
            HitGuard guard = defend_hit(state, action.unit_index, i, amount);
            if(guard.spend_armor)
                hero.spend_equipment(slot_bit(SLOT_ARMOR));
            if(guard.wick < BATTLE_NO_UNIT)
                state.units[guard.wick].spend_equipment(slot_bit(SLOT_RELIC));
            amount = guard.damage;
            battle_damage(unit, guard.reflected);
        }
        battle_damage(hero, amount);
    }
    if(kind == dragon::FLY && !battle_check(state, BATTLE_ENEMY))
        battle_damage(unit, BATTLE_MOVE_COST);
    battle_finish_action(state, BATTLE_ENEMY, true);
}

// The showman's hat: hit and still standing, he trades places with whichever of his creatures is
// farthest from him, the first in unit order among equals. Alone, he has nobody to trade with.
RPG_NOINLINE static void showman_trade(BattleState& state, uint8_t index) {
    BattleUnit& showman = state.units[index];
    if(showman.id != ENEMY_SHOWMAN || !showman.hp)
        return;
    uint8_t farthest = 0, partner = BATTLE_NO_UNIT;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(!unit.hp || unit.team != showman.team || i == index)
            continue;
        uint8_t const away = cell_distance(showman.cell, unit.cell);
        if(away > farthest) {
            farthest = away;
            partner = i;
        }
    }
    if(partner == BATTLE_NO_UNIT)
        return;
    uint8_t const cell = showman.cell;
    showman.cell = state.units[partner].cell;
    state.units[partner].cell = cell;
}

// Ends an attack on `victim`, after any trade. Out of line, so that the callers keep nothing of it
// on the stack while they plan a signature.
RPG_NOINLINE static void finish_attack(BattleState& state, uint8_t victim, bool fell) {
    showman_trade(state, victim);
    battle_finish_action(state, state.turn, fell);
}

void battle_apply(BattleState& state, BattleAction action) {
    if(action.unit_index == BATTLE_NO_UNIT) {
        battle_pass(state);
        return;
    }
    BattleUnit& actor = state.units[action.unit_index];
    if(actor.large)
        return dragon_turn(state, action);
    BATTLE_TEAM acting = actor.team;
    uint8_t destination = action.destination;
    uint8_t occupant = battle_unit_at(state, destination);
    ++state.activations;
    bool fell;
    if(occupant == BATTLE_NO_UNIT) {
        uint8_t extra = battle_extra_engagement(state, actor, destination);
        fell = battle_resolve_move(state, actor, destination, extra);
    } else {
        // Resolve positional bonuses at the selected part, keeping one HP pool.
        auto& victim = state.units[occupant];
        uint8_t anchor = victim.cell;
        victim.cell = destination;
        fell = battle_resolve_attack(state, action.unit_index, occupant, false);
        if(victim.large)
            victim.cell = anchor;
        else
            showman_trade(state, occupant);
    }
    battle_finish_action(state, acting, fell);
}

// Checks the additional requirements shared by the offer and full special validation.
static bool battle_attack_choice_available(BattleState const& state, BattleUnit const& actor,
                                           uint8_t destination, BATTLE_ATTACK_CHOICE choice) {
    uint8_t attack = battle_attack_class(actor.id);
    if(attack == ATTACK_ARC && !diagonal_distance(actor.cell, destination))
        return false;
    if(actor.id & BATTLE_PARTY_SOURCE) {
        uint8_t level = game.party.members[actor.id & ~BATTLE_PARTY_SOURCE].level;
        if(level < (choice == BATTLE_SIGNATURE ? BATTLE_SIGNATURE_LEVEL : BATTLE_STARTER_LEVEL))
            return false;
    }
    if(battle_ap(actor) < (choice == BATTLE_SIGNATURE ? BATTLE_SIGNATURE_AP : SPECIAL_INFO[attack].ap))
        return false;
    if(choice == BATTLE_SIGNATURE) {
        if(attack == ATTACK_REACH && !at_range(actor.cell, destination, 2))
            return false;
        if(attack == ATTACK_IMPACT) {
            uint8_t behind;
            if(battle_neighbor(destination, battle_direction(actor.cell, destination),
                               behind) && !battle_blocked(state.field, behind)) {
                uint8_t blocker = battle_unit_at(state, behind);
                if(blocker == BATTLE_NO_UNIT || state.units[blocker].team == actor.team)
                    return false;
            }
        }
    }
    return true;
}

uint8_t battle_legal_attack_offer_rows(BattleState const& state, BattleAction action) {
    BattleUnit const& actor = state.units[action.unit_index];
    if(!battle_attack_choice_available(state, actor, action.destination, BATTLE_STARTER))
        return 0;
    return battle_attack_choice_available(state, actor, action.destination, BATTLE_SIGNATURE) ? 3 : 2;
}

static uint8_t battle_special_target(BattleState const& state, BattleAction action,
                                     BATTLE_ATTACK_CHOICE choice) {
    if(choice != BATTLE_STARTER && choice != BATTLE_SIGNATURE)
        return BATTLE_NO_UNIT;
    if(state.ended || action.unit_index >= state.unit_count || action.destination >= BATTLE_CELLS)
        return BATTLE_NO_UNIT;
    BattleUnit const& actor = state.units[action.unit_index];
    if(!actor.hp || actor.team != state.turn || actor.large)
        return BATTLE_NO_UNIT;
    if(!battle_attack_choice_available(state, actor, action.destination, choice))
        return BATTLE_NO_UNIT;
    uint8_t victim = battle_unit_at(state, action.destination);
    return victim != BATTLE_NO_UNIT && can_hit_cell(state, action.unit_index, victim, action.destination)
               ? victim
               : BATTLE_NO_UNIT;
}

bool battle_special_legal(BattleState const& state, BattleAction action,
                          BATTLE_ATTACK_CHOICE choice) {
    return battle_special_target(state, action, choice) != BATTLE_NO_UNIT;
}

RPG_NOINLINE static void battle_apply_signature(BattleState& state, uint8_t attacker,
                                                uint8_t victim) {
    SignaturePlan plan;
    uint8_t attack = battle_attack_class(state.units[attacker].id);
    if(attack == ATTACK_FLANK)
        plan.bonus = combined_arms_bonus(state, attacker, victim);
    else
        plan_signature(state, attacker, victim, plan);
    ++state.activations;
    bool fell = battle_resolve_attack<true>(state, attacker, victim, false, plan.bonus);
    if(!state.units[victim].large)
        fell = apply_signature_effects(state, attacker, victim, plan) || fell;
    finish_attack(state, victim, fell);
}

RPG_NOINLINE static void battle_apply_starter(BattleState& state, uint8_t attacker,
                                              uint8_t victim) {
    ++state.activations;
    finish_attack(state, victim, battle_resolve_attack(state, attacker, victim, true));
}

void battle_apply_special(BattleState& state, BattleAction action, BATTLE_ATTACK_CHOICE choice) {
    uint8_t victim = battle_special_target(state, action, choice);
    if(victim == BATTLE_NO_UNIT)
        return;
    auto& actor = state.units[action.unit_index];
    uint8_t cost = choice == BATTLE_SIGNATURE ? BATTLE_SIGNATURE_AP
                                              : SPECIAL_INFO[battle_attack_class(actor.id)].ap;
    if(actor.id & BATTLE_PARTY_SOURCE)
        game.party.members[actor.id & ~BATTLE_PARTY_SOURCE].ap -= cost;
    else
        actor.ap -= cost;
    auto& target = state.units[victim];
    uint8_t anchor = target.cell;
    target.cell = action.destination;
    if(choice == BATTLE_SIGNATURE) {
        battle_apply_signature(state, action.unit_index, victim);
    } else {
        battle_apply_starter(state, action.unit_index, victim);
    }
    if(target.large)
        target.cell = anchor;
}

BATTLE_ATTACK_CHOICE battle_enemy_attack_choice(BattleState const& state, BattleAction action) {
    if(action.unit_index >= state.unit_count || state.turn != BATTLE_ENEMY)
        return BATTLE_NORMAL;
    auto const& actor = state.units[action.unit_index];
    if(actor.large || actor.ap == 0 || (actor.id & BATTLE_PARTY_SOURCE))
        return BATTLE_NORMAL;
    if(battle_special_legal(state, action, BATTLE_SIGNATURE))
        return BATTLE_SIGNATURE;
    if(battle_special_legal(state, action, BATTLE_STARTER))
        return BATTLE_STARTER;
    return BATTLE_NORMAL;
}

RPG_NOINLINE uint8_t battle_swap_targets(BattleState const& state, uint8_t unit_index) {
    auto const& unit = state.units[unit_index];
    if(state.ended || !unit.hp || unit.team != state.turn ||
       (unit.equipment_used() & slot_bit(SLOT_RELIC)) ||
       battle_equipment(unit, SLOT_RELIC) != ITEM_SHOWMANS_HAT)
        return 0;
    uint8_t targets = 0;
    for(uint8_t other = 0; other < state.unit_count; ++other)
        if(other != unit_index && state.units[other].hp && !state.units[other].large)
            targets |= (uint8_t)(1 << other);
    return targets;
}

bool battle_swap_legal(BattleState const& state, BattleAction action) {
    if(action.unit_index >= state.unit_count || action.destination >= BATTLE_CELLS)
        return false;
    uint8_t const other = battle_unit_at(state, action.destination);
    return other != BATTLE_NO_UNIT &&
           ((battle_swap_targets(state, action.unit_index) >> other) & 1);
}

void battle_swap(BattleState& state, BattleAction action) {
    if(!battle_swap_legal(state, action))
        return;
    auto& actor = state.units[action.unit_index];
    auto& other = state.units[battle_unit_at(state, action.destination)];
    uint8_t const origin = actor.cell;
    actor.cell = other.cell;
    other.cell = origin;
    actor.spend_equipment(slot_bit(SLOT_RELIC));
    ++state.activations;
    battle_next_turn(state);
}

RPG_NOINLINE bool battle_can_swap(BattleState const& state) {
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(battle_swap_targets(state, i))
            return true;
    return false;
}

void battle_pass(BattleState& state) {
    if(state.ended)
        return;
    ++state.activations;
    // Apply the price to the entire team before checking defeat or handing over the turn.
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit& unit = state.units[i];
        if(unit.hp && unit.team == state.turn)
            battle_damage(unit, BATTLE_MOVE_COST);
    }
    check_split(state);
    if(battle_check(state, state.turn))
        return;
    battle_next_turn(state);
}

uint16_t battle_settle(BattleState& state) {
    uint16_t passes = 0;
    while(!state.ended && !battle_can_act(state)) {
        battle_pass(state);
        ++passes;
    }
    return passes;
}
