#include "battle_ai.h"
#include "battle_dragon.h"
#include "runtime_workspace.h"

// Enemy utility weights, in whole points. The enemy values the damage it deals above the damage it
// takes, and it values eliminations above ordinary HP. Gap and strike terms steer it toward the
// party. The utility counts living units and HP as differences, so constant offsets never matter.
static constexpr int16_t UTILITY_ENEMY_UNIT = 550;
static constexpr int16_t UTILITY_PARTY_UNIT = 600;
static constexpr int16_t UTILITY_PARTY_HP = 180;
static constexpr int16_t UTILITY_ENEMY_HP = 150;
static constexpr int16_t UTILITY_HP_SCALE = 30;
// A survivor near defeat has fewer useful moves left, even before its side loses the unit.
static constexpr uint8_t LOW_HP_THRESHOLD = 4;
static constexpr int16_t UTILITY_LOW_HP = 90;
// Per half move each enemy still needs before it can attack its nearest party member, and again for
// the enemy closest to attacking. A unit that covers two cells in one move needs one half move per
// cell, and any other unit needs two, so a cell is worth 20 to a stepping unit.
static constexpr int16_t UTILITY_GAP = 10;
static constexpr int16_t UTILITY_NEAREST = 10;
// Each side can take one action per turn. Give the best available strike more weight for the
// side that acts next. Damage and lethality use the class's base damage.
static constexpr uint8_t UTILITY_TEMPO = 3;
static constexpr uint8_t UTILITY_STRIKE = 30;
static constexpr uint8_t UTILITY_STRIKE_DAMAGE = 10;
static constexpr uint8_t UTILITY_STRIKE_KILL = 45;
static constexpr uint8_t UTILITY_FORMATION = 25;
static constexpr uint8_t UTILITY_CLEAR_SHOT = 20;
static constexpr int16_t STRIKE_BOUND = [] {
    uint8_t max_damage = 0;
    for(auto const& attack : ATTACK_INFO)
        if(attack.damage > max_damage)
            max_damage = attack.damage;
    return UTILITY_STRIKE + max_damage * UTILITY_STRIKE_DAMAGE + UTILITY_STRIKE_KILL +
           UTILITY_FORMATION + UTILITY_CLEAR_SHOT;
}();
static_assert(STRIKE_BOUND <= UINT8_MAX);

// Windows start beyond every score the search produces.
static constexpr int16_t SCORE_INFINITE = 32000;
static constexpr int16_t POSITION_SCORE_LIMIT = 19999;
static constexpr int16_t RETREAT_PENALTY = 60;
static_assert(BATTLE_SCORE_PARTY_WIN + BATTLE_UNIT_CAPACITY * BATTLE_MAX_HP <
              BATTLE_SCORE_WIN - BATTLE_AI_DEPTH);

// Greedy values: a win above everything and a losing sacrifice below everything; otherwise a net
// exchange of units and HP, from which a move then subtracts its attack gap to the nearest opponent
// (at most about ten cells, under one HP's worth).
static constexpr int16_t GREEDY_WIN = 10000, GREEDY_LOSS = -10000;
static constexpr int16_t GREEDY_KILL = 100, GREEDY_HP = 10;

// Nodes reserved per root action before attempting depth three or four. A move that stays best
// across two depths is a better fallback, so require more budget before searching it again.
static constexpr uint8_t SAME_MOVE_RESERVE = 20;
static constexpr uint8_t CHANGED_MOVE_RESERVE = 5;

static constexpr BattleAction PASS_ACTION{BATTLE_NO_UNIT, 0};

// The explicit search stack is `plies`, with its positions in `ply_state` and its killers in
// `killers`, all in the runtime workspace. A ply's beta is always its parent's alpha negated: the
// parent's alpha changes only after the child returns, so it is read from the parent rather than
// stored. The search fails hard: a node's value is its alpha, clamped to its window, which picks
// the same root action and score as an exact search and needs no separate best score. Positions are
// kept separately, so the root reads the caller's state and never copies it.
// Board-wide bounds for a class pair. Ground moves and attacks that share an orthogonal ray
// compete for cells. Other geometries are bounded independently, with at most one orthogonal
// target per ray or one diagonal target per adjacent corner.
struct UnitLimit {
    uint8_t actions, moves;
};

static constexpr uint8_t ray_limit(BattleUnitRules const& rules, uint8_t room, uint8_t range) {
    uint8_t best = room < range ? room : range;
    for(uint8_t first = 1; first <= room; ++first) {
        uint8_t moves = first - 1 < range ? (uint8_t)(first - 1) : range;
        uint8_t attack = battle_in_attack_range(rules, first) ? 1 : 0;
        if(moves + attack > best)
            best = (uint8_t)(moves + attack);
    }
    return best;
}

struct UnitLimits {
    UnitLimit classes[BATTLE_RULE_COUNT];
    uint8_t most_actions;
};

static constexpr UnitLimits make_unit_limits() {
    UnitLimits limits{};
    for(uint8_t m = 0; m < MOVEMENT_CLASS_COUNT; ++m) {
        auto const& move = MOVEMENT_INFO[m];
        for(uint8_t y = 0; y < BATTLE_ROWS; ++y)
            for(uint8_t x = 0; x < BATTLE_COLUMNS; ++x) {
                uint8_t moves = battle_moves_on_empty_board(move, x, y);
                uint8_t rooms[] = {y, (uint8_t)(BATTLE_COLUMNS - 1 - x),
                                   (uint8_t)(BATTLE_ROWS - 1 - y), x};
                for(uint8_t a = 0; a < ATTACK_CLASS_COUNT; ++a) {
                    uint8_t index = (uint8_t)(m * ATTACK_CLASS_COUNT + a);
                    auto const& rules = BATTLE_RULES.classes[index];
                    auto& limit = limits.classes[index];
                    uint8_t actions = moves;
                    if(rules.geometry == BATTLE_ATTACK_DIAGONAL) {
                        actions += (1 + (x > 0 && x + 1 < BATTLE_COLUMNS)) *
                                   (1 + (y > 0 && y + 1 < BATTLE_ROWS));
                    } else {
                        bool shared = move.movement_type == BATTLE_MOVEMENT_ORTHOGONAL;
                        if(shared)
                            actions = 0;
                        for(uint8_t room : rooms)
                            actions += ray_limit(rules, room, shared ? move.move_range : 0);
                    }
                    if(moves > limit.moves)
                        limit.moves = moves;
                    if(actions > limit.actions)
                        limit.actions = actions;
                    if(actions > limits.most_actions)
                        limits.most_actions = actions;
                }
            }
    }
    return limits;
}

// Constant, so on the AVM it sits in program memory and costs no RAM.
static constexpr UnitLimits UNIT_LIMITS = make_unit_limits();
static_assert([] {
    for(auto const& limit : UNIT_LIMITS.classes)
        if(limit.moves > BATTLE_MOVE_LIMIT || limit.actions < limit.moves)
            return false;
    return true;
}());
static_assert(
    UNIT_LIMITS.classes[(uint8_t)MOVEMENT_LEAP * ATTACK_CLASS_COUNT + ATTACK_SHOOT].moves == 6,
    "leap movement is independent of attack class");

static bool has_extended_attack(BattleUnit const& unit, uint8_t attack) {
    if(attack == OPEN_ANGLE_CLASS)
        return battle_attack_rank(unit) >= OPEN_ANGLE_RANK;
    return (attack == THROUGHSHOT_CLASS || attack == BLOOD_HUNT_CLASS ||
            attack == BLIND_SIDE_CLASS) &&
           battle_attack_rank(unit) >= PERK_TRACK_RANKS;
}

// The most actions one side can list: each living unit's limit, with its attacks capped by the
// opponents it faces, plus the always-available pass.
static uint8_t side_actions(BattleState const& state, BATTLE_TEAM team, uint8_t opponents) {
    uint8_t total = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(!unit.hp || unit.team != team)
            continue;
        UnitLimit const& limit = UNIT_LIMITS.classes[battle_rule_index(unit.id)];
        uint8_t most = (uint8_t)(limit.moves + opponents);
        uint8_t actions = limit.actions;
        if((unit.id & BATTLE_PARTY_SOURCE) &&
           !(unit.equipment_used() & (1 << SLOT_ARMOR)) &&
           battle_rules(unit.id).movement_type == BATTLE_MOVEMENT_ORTHOGONAL &&
           equipment_get(game.party.members[unit.id & ~BATTLE_PARTY_SOURCE], SLOT_ARMOR) ==
               ITEM_HARE_BOOTS) {
            total += BATTLE_MOVE_LIMIT + opponents;
            continue;
        }
        // Extended attacks and Trample can share a ray with moves past their usual limits.
        if(has_extended_attack(unit, battle_attack_class(unit.id)) ||
           (battle_movement_class(unit.id) == TRAMPLE_CLASS &&
            battle_movement_rank(unit) >= TRAMPLE_RANK))
            actions = most;
        total = (uint8_t)(total + (actions < most ? actions : most));
    }
    return (uint8_t)(total + 1);
}

// The plies' lists share scratch. The root fits for every class combination and team split.
// Positions with lower bounds can search deeper without growing the workspace.
static constexpr uint16_t ACTION_STACK_CAPACITY = BATTLE_ACTION_SCRATCH_CAPACITY;

static_assert(ACTION_STACK_CAPACITY >= BATTLE_ACTION_CAPACITY + 1 &&
                  ACTION_STACK_CAPACITY >= BATTLE_SIDE_CAPACITY * UNIT_LIMITS.most_actions + 1 &&
                  ACTION_STACK_CAPACITY <= 255,
              "a full ply and its pass fit, and the stack indices are bytes");

uint8_t battle_search_depth_limit(BattleState const& state) {
    // Include the king's remaining splits in both the move and target bounds.
    uint8_t mine = 0, theirs = 0, splits = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(unit.hp) {
            ++(unit.team == state.turn ? mine : theirs);
            if((unit.id == ENEMY_KING_SLIME || unit.id == ENEMY_MALREC) && state.unit_count - i < BATTLE_SIDE_CAPACITY)
                splits = BATTLE_SIDE_CAPACITY - (state.unit_count - i);
        }
    }
    BATTLE_TEAM other_team = state.turn == BATTLE_PARTY ? BATTLE_ENEMY : BATTLE_PARTY;
    (state.turn == BATTLE_ENEMY ? mine : theirs) += splits;
    uint8_t own = side_actions(state, state.turn, theirs);
    uint8_t other = side_actions(state, other_team, mine);
    (state.turn == BATTLE_ENEMY ? own : other) += splits * UNIT_LIMITS.most_actions;
    uint16_t total = 0;
    uint8_t depth = 0;
    while(depth < BATTLE_AI_DEPTH) {
        total = (uint16_t)(total + ((depth & 1) ? other : own));
        if(total > ACTION_STACK_CAPACITY)
            break;
        ++depth;
    }
    // A single root list always fits, even with a nonstandard team split.
    return depth ? depth : 1;
}

// Each ply's killer is the last move that cut a node off at that ply, tried first among that ply's
// moves in the next node there. Killers are reset at the start of every search, so results stay
// deterministic.

// Work counters, kept on the host and in the battle probe guest. Shipping guests compile every
// update out, so the counters take no RAM there.
#if !defined(RPG_AVM) || defined(RPG_BATTLE_STATS)
static constexpr bool COUNT_STATS = true;
#else
static constexpr bool COUNT_STATS = false;
#endif
static BattleSearchStats stats;

static BATTLE_TEAM opponent(BATTLE_TEAM team) {
    return team == BATTLE_PARTY ? BATTLE_ENEMY : BATTLE_PARTY;
}

// The team to act at a ply. Sides alternate strictly, because every child is one activation.
static BATTLE_TEAM side_at(BATTLE_TEAM root, uint8_t ply) {
    return (ply & 1) ? opponent(root) : root;
}

static uint8_t difference(uint8_t a, uint8_t b) {
    return (uint8_t)(a > b ? a - b : b - a);
}

// How far a distance lies outside an attack range.
static constexpr uint8_t outside(uint8_t distance, uint8_t lo, uint8_t hi) {
    if(distance < lo)
        return (uint8_t)(lo - distance);
    return distance > hi ? (uint8_t)(distance - hi) : 0;
}

// The shortest empty-board distance to a firing position, by attack and coordinate difference.
struct AttackGaps {
    uint8_t cells[ATTACK_CLASS_COUNT][BATTLE_CELLS];
    uint8_t slow[MOVEMENT_CLASS_COUNT];
};

static constexpr AttackGaps make_attack_gaps() {
    AttackGaps table{};
    for(uint8_t a = 0; a < ATTACK_CLASS_COUNT; ++a) {
        auto const& attack = ATTACK_INFO[a];
        for(uint8_t dy = 0; dy < BATTLE_ROWS; ++dy)
            for(uint8_t dx = 0; dx < BATTLE_COLUMNS; ++dx) {
                uint8_t gap;
                if(attack.geometry == BATTLE_ATTACK_DIAGONAL) {
                    gap = (uint8_t)((dx ? dx - 1 : 1) + (dy ? dy - 1 : 1));
                } else {
                    uint8_t row = (uint8_t)(dy + outside(dx, attack.attack_min, attack.attack_max));
                    uint8_t col = (uint8_t)(dx + outside(dy, attack.attack_min, attack.attack_max));
                    gap = row < col ? row : col;
                }
                table.cells[a][battle_cell(dx, dy)] = gap;
            }
    }
    for(uint8_t m = 0; m < MOVEMENT_CLASS_COUNT; ++m) {
        auto const& move = MOVEMENT_INFO[m];
        table.slow[m] = move.movement_type == BATTLE_MOVEMENT_LEAP || move.move_range > 1 ? 0 : 1;
    }
    return table;
}

static constexpr AttackGaps ATTACK_GAPS = make_attack_gaps();

// Classes and perk ranks cannot change during search. Each slot's attack class and two evaluation
// flags fit in a byte. The mask lets the evaluator skip extended threats when none are alive.
struct ScoreRules {
    uint8_t units[BATTLE_UNIT_CAPACITY];
    uint8_t extended;
    int16_t gap_bound;
};

static constexpr uint8_t SCORE_ATTACK_MASK = 0x0F, SCORE_SLOW = 0x10, SCORE_EXTENDED = 0x20;
static_assert(ATTACK_CLASS_COUNT <= SCORE_ATTACK_MASK + 1);

static constexpr uint8_t MAX_ATTACK_GAP = [] {
    uint8_t largest = 0;
    for(auto const& attack : ATTACK_GAPS.cells)
        for(uint8_t gap : attack)
            if(gap > largest)
                largest = gap;
    return largest;
}();
// The root's adjusted window must keep positional scores and terminal scores disjoint.
static_assert(POSITION_SCORE_LIMIT + UTILITY_TEMPO * STRIKE_BOUND +
                  2 * MAX_ATTACK_GAP * (BATTLE_SIDE_CAPACITY * UTILITY_GAP + UTILITY_NEAREST) +
                  RETREAT_PENALTY <
              BATTLE_SCORE_PARTY_WIN);

RPG_NOINLINE static void score_rules(BattleState const& state, ScoreRules& rules) {
    rules.extended = 0;
    uint8_t enemies = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(!unit.hp)
            continue;
        enemies += unit.team == BATTLE_ENEMY;
        uint8_t attack = battle_attack_class(unit.id);
        uint8_t flags = ATTACK_GAPS.slow[battle_movement_class(unit.id)] ? SCORE_SLOW : 0;
        if(has_extended_attack(unit, attack)) {
            flags |= SCORE_EXTENDED;
            rules.extended |= (uint8_t)(1 << i);
        }
        rules.units[i] = (uint8_t)(attack | flags);
        if(unit.id == ENEMY_KING_SLIME || unit.id == ENEMY_MALREC) {
            // Descendants can append ordinary slimes in the vacant slots.
            for(uint8_t j = state.unit_count;
                j < i + BATTLE_SIDE_CAPACITY && j < BATTLE_UNIT_CAPACITY; ++j) {
                rules.units[j] = ATTACK_DRAIN | (ATTACK_GAPS.slow[MOVEMENT_STEP] ? SCORE_SLOW : 0);
                ++enemies;
            }
        }
    }
    // Each gap can be doubled for a slow mover.
    rules.gap_bound = (int16_t)(2 * MAX_ATTACK_GAP * (enemies * UTILITY_GAP + UTILITY_NEAREST));
}

static uint8_t table_gap(uint8_t const* gaps, uint8_t dx, uint8_t dy) {
    return gaps[battle_cell(dx, dy)];
}

uint8_t battle_attack_gap(uint8_t id, uint8_t dx, uint8_t dy) {
    return table_gap(ATTACK_GAPS.cells[battle_attack_class(id)], dx, dy);
}

static uint8_t strike_value(BattleState const& state, uint8_t attack, uint8_t actor, uint8_t target) {
    uint8_t damage = ATTACK_INFO[attack].damage;
    uint8_t value = (uint8_t)(UTILITY_STRIKE + damage * UTILITY_STRIKE_DAMAGE);
    if(state.units[target].hp <= damage)
        value += UTILITY_STRIKE_KILL;
    if((attack == ATTACK_FLANK && battle_flank_supported(state, actor, target)) ||
       (attack == ATTACK_BLAST && battle_splash_targets(state, actor, target)))
        value += UTILITY_FORMATION;
    return value;
}

struct StrikeThreats {
    uint8_t enemy = 0, party = 0;
};

static void record_threat(uint8_t& best, uint8_t value) {
    if(value > best)
        best = value;
}

// Full-byte HP can exceed the search's signed score range. Accumulate material separately and
// saturate below terminal scores, keeping the hot positional evaluation in 16-bit arithmetic.
RPG_NOINLINE static int16_t material_utility(BattleState const& state, uint8_t& party_mask,
                                             uint8_t& enemy_mask) {
    int16_t health = 0, material = 0;
    for(uint8_t i = 0, bit = 1; i < state.unit_count; ++i, bit <<= 1) {
        BattleUnit const& unit = state.units[i];
        if(!unit.hp)
            continue;
        // An unused Scarecrow's Coat is health that its wearer still has to lose. Without this the
        // blow that knocks them down would look like one that healed them.
        uint16_t hp = unit.hp;
        if(battle_scarecrow_ready(unit))
            hp += SCARECROW_HP;
        int16_t low_hp =
            hp < LOW_HP_THRESHOLD ? (int16_t)(LOW_HP_THRESHOLD - hp) * UTILITY_LOW_HP : 0;
        if(unit.team == BATTLE_PARTY) {
            party_mask |= bit;
            health -= (int16_t)((UTILITY_PARTY_HP / UTILITY_HP_SCALE) * hp);
            material -= UTILITY_PARTY_UNIT - low_hp;
        } else {
            enemy_mask |= bit;
            health += (int16_t)((UTILITY_ENEMY_HP / UTILITY_HP_SCALE) * hp);
            material += UTILITY_ENEMY_UNIT - low_hp;
        }
    }
    // Beyond 27,000 utility from health, the living-unit bonuses cannot bring the final value
    // below saturation. Clamp before multiplication to keep every intermediate 16-bit.
    constexpr int16_t health_limit = 27000 / UTILITY_HP_SCALE;
    health = health < -health_limit ? -health_limit : health > health_limit ? health_limit : health;
    material += health * UTILITY_HP_SCALE;
    return material < -POSITION_SCORE_LIMIT ? -POSITION_SCORE_LIMIT
           : material > POSITION_SCORE_LIMIT ? POSITION_SCORE_LIMIT
                                             : material;
}

RPG_NOINLINE static int16_t position_utility(BattleState const& state, ScoreRules const& rules,
                                             uint8_t party_mask, uint8_t enemy_mask,
                                             int16_t utility, StrikeThreats& best) {
    uint8_t nearest = 0xFF;
    for(uint8_t e = 0; enemy_mask; ++e, enemy_mask >>= 1) {
        if(!(enemy_mask & 1))
            continue;
        BattleUnit const& enemy = state.units[e];
        uint8_t enemy_rule = rules.units[e];
        uint8_t attack = (uint8_t)(enemy_rule & SCORE_ATTACK_MASK);
        uint8_t const* out = ATTACK_GAPS.cells[attack];
        uint8_t ex = battle_column(enemy.cell), ey = battle_row(enemy.cell);
        uint8_t reach = 0xFF;
        uint8_t heroes = party_mask;
        for(uint8_t k = 0; heroes; ++k, heroes = (uint8_t)(heroes >> 1)) {
            if(!(heroes & 1))
                continue;
            BattleUnit const& hero = state.units[k];
            uint8_t dx = difference(ex, battle_column(hero.cell));
            uint8_t dy = difference(ey, battle_row(hero.cell));
            uint8_t gap = table_gap(out, dx, dy);
            if(gap && gap < reach)
                reach = gap;
            // An off-axis pair can threaten only from adjacent diagonals.
            if(dx && dy && (dx != 1 || dy != 1))
                continue;
            uint8_t hero_rule = rules.units[k];
            uint8_t hero_attack = (uint8_t)(hero_rule & SCORE_ATTACK_MASK);
            bool enemy_hits = !(enemy_rule & SCORE_EXTENDED) && !gap;
            bool hero_hits =
                !(hero_rule & SCORE_EXTENDED) && !table_gap(ATTACK_GAPS.cells[hero_attack], dx, dy);
            if(!enemy_hits && !hero_hits) {
                // Ranked targeting is scored separately. Keep the geometric gap here.
                if(!gap)
                    reach = 0;
                continue;
            }
            uint8_t distance = (uint8_t)(dx | dy);
            if(distance > 1 && battle_line_blocked(state, enemy.cell, hero.cell)) {
                enemy_hits = enemy_hits && distance == THROUGH_THE_RANKS_RANGE &&
                             battle_reach_through_ally(state, enemy, hero.cell);
                hero_hits = hero_hits && distance == THROUGH_THE_RANKS_RANGE &&
                            battle_reach_through_ally(state, hero, enemy.cell);
            }
            if(!gap) {
                // A unit in range still needs to move if the line is screened.
                uint8_t lane_gap = enemy_hits || (enemy_rule & SCORE_EXTENDED) ? 0 : 1;
                if(lane_gap < reach)
                    reach = lane_gap;
            }
            // A clear ranged attack is more useful from outside the target's ordinary reach.
            if(enemy_hits) {
                uint8_t value = strike_value(state, attack, e, k);
                if(!hero_hits && distance > 1)
                    value += UTILITY_CLEAR_SHOT;
                record_threat(best.enemy, value);
            }
            if(hero_hits) {
                uint8_t value = strike_value(state, hero_attack, k, e);
                if(!enemy_hits && distance > 1)
                    value += UTILITY_CLEAR_SHOT;
                record_threat(best.party, value);
            }
        }
        // Half moves: a fast unit covers two cells a move, and any other unit one.
        if(enemy_rule & SCORE_SLOW)
            reach = (uint8_t)(reach * 2);
        utility = (int16_t)(utility - UTILITY_GAP * reach);
        if(reach < nearest)
            nearest = reach;
    }
    utility -= UTILITY_NEAREST * nearest;
    return utility;
}

// Extended targeting uses the canonical legality check outside the base geometry scoring frame.
RPG_NOINLINE static void extended_threats(BattleState const& state, uint8_t extended,
                                          StrikeThreats& best) {
    for(uint8_t i = 0; extended; ++i, extended >>= 1) {
        if(!(extended & 1))
            continue;
        auto const& unit = state.units[i];
        uint8_t attack = battle_attack_class(unit.id);
        for(uint8_t victim = 0; victim < state.unit_count; ++victim) {
            if(!battle_can_attack(state, i, victim))
                continue;
            uint8_t value = strike_value(state, attack, i, victim);
            record_threat(unit.team == BATTLE_ENEMY ? best.enemy : best.party, value);
        }
    }
}

// The enemy prefers to leave the party with less HP when it cannot prevent their victory.
RPG_NOINLINE static int16_t party_win_score(BattleState const& state) {
    int16_t score = BATTLE_SCORE_PARTY_WIN;
    for(uint8_t i = 0; i < state.unit_count; ++i)
        if(state.units[i].team == BATTLE_PARTY)
            score += state.units[i].hp;
    return score;
}

template <bool bounded = false>
RPG_NOINLINE static int16_t score_position(BattleState const& state, BATTLE_TEAM side,
                                           ScoreRules const& rules, int16_t alpha = -SCORE_INFINITE,
                                           int16_t beta = SCORE_INFINITE) {
    uint8_t party_mask = 0, enemy_mask = 0;
    int16_t utility = material_utility(state, party_mask, enemy_mask);
    if constexpr(bounded) {
        // The other side acts next in a nonterminal leaf and gets the extra strike weight.
        // Gap penalties favor the party and hurt the enemy.
        int16_t material = side == BATTLE_ENEMY ? utility : (int16_t)-utility;
        int16_t gap = rules.gap_bound;
        if(party_mask && enemy_mask) {
            int16_t upper = (int16_t)(material + STRIKE_BOUND + (side == BATTLE_PARTY ? gap : 0));
            // Keep the fail-low value in the positional range even if alpha is a win score.
            if(upper <= alpha)
                return upper;
            if(material - UTILITY_TEMPO * STRIKE_BOUND - (side == BATTLE_ENEMY ? gap : 0) >= beta)
                return beta;
        }
    }
    uint8_t extended = (uint8_t)(rules.extended & (party_mask | enemy_mask));
    StrikeThreats best;
    if(party_mask)
        utility = position_utility(state, rules, party_mask, enemy_mask, utility, best);
    if(extended)
        extended_threats(state, extended, best);
    if(state.turn == BATTLE_ENEMY)
        utility += UTILITY_TEMPO * best.enemy - best.party;
    else
        utility += best.enemy - UTILITY_TEMPO * best.party;
    utility = utility < -POSITION_SCORE_LIMIT ? -POSITION_SCORE_LIMIT
              : utility > POSITION_SCORE_LIMIT ? POSITION_SCORE_LIMIT
                                               : utility;
    return side == BATTLE_ENEMY ? utility : (int16_t)-utility;
}

static int16_t terminal_score(BattleState const& state, BATTLE_TEAM side, uint8_t ply) {
    // The result names the winner. state.turn is not used, because a battle-ending action leaves it
    // where it was.
    BATTLE_TEAM winner = state.result == BATTLE_VICTORY ? BATTLE_PARTY : BATTLE_ENEMY;
    int16_t magnitude = winner == BATTLE_PARTY ? party_win_score(state)
                                              : (int16_t)(BATTLE_SCORE_WIN - ply);
    return winner == side ? magnitude : (int16_t)-magnitude;
}

int16_t battle_score(BattleState const& state, BATTLE_TEAM side, uint8_t ply) {
    if(state.ended)
        return terminal_score(state, side, ply);
    ScoreRules rules;
    score_rules(state, rules);
    return score_position(state, side, rules);
}

struct Approach {
    uint8_t target, gap, attack;
};

// Ties keep the first opponent in slot order. Each move only needs its new gap to that opponent.
static Approach find_approach(BattleState const& state, BATTLE_TEAM team, uint8_t attack,
                              uint8_t cell) {
    Approach approach{cell, 0xFF, attack};
    uint8_t const* out = ATTACK_GAPS.cells[attack];
    uint8_t x = battle_column(cell), y = battle_row(cell);
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& foe = state.units[i];
        if(!foe.hp || foe.team == team)
            continue;
        uint8_t gap = table_gap(out, difference(x, battle_column(foe.cell)),
                                difference(y, battle_row(foe.cell)));
        if(gap >= approach.gap)
            continue;
        approach.target = foe.cell;
        approach.gap = gap;
        if(!gap)
            break;
    }
    return approach;
}

static bool approaches(Approach const& approach, uint8_t destination) {
    if(!approach.gap || approach.gap == 0xFF)
        return false;
    uint8_t dx = difference(battle_column(destination), battle_column(approach.target));
    uint8_t dy = difference(battle_row(destination), battle_row(approach.target));
    return table_gap(ATTACK_GAPS.cells[approach.attack], dx, dy) < approach.gap;
}

// Only actions already known to defeat at least one opponent are checked for a win.
static bool wins(BattleState const& state, uint8_t packed, uint8_t opponents) {
    BattleAction action = battle_unpack(packed);
    uint8_t victim = battle_unit_at(state, action.destination);
    if(victim != BATTLE_NO_UNIT) {
        uint8_t attack = battle_attack_class(state.units[action.unit_index].id);
        return (attack == ATTACK_BLAST || attack == ATTACK_SHOOT || attack == ATTACK_IMPACT ||
                attack == ATTACK_ARC) &&
               battle_attack_impact(state, action.unit_index, victim).kills == opponents;
    }
    return battle_engagement(state, action.unit_index, action.destination).kills == opponents;
}

// Whether a packed action's destination has its bit set in a set of row masks, bit x of rows[y].
static bool in_rows(uint8_t const* rows, uint8_t packed) {
    uint8_t cell = (uint8_t)(packed & (BATTLE_CELLS - 1));
    return (rows[battle_row(cell)] >> battle_column(cell)) & 1;
}

// Marks the four cells orthogonally adjacent to `cell` in row masks.
static void mark_neighbors(uint8_t* rows, uint8_t cell) {
    uint8_t x = battle_column(cell), y = battle_row(cell);
    uint8_t bit = (uint8_t)(1 << x);
    rows[y] = (uint8_t)(rows[y] | (bit << 1) | (bit >> 1));
    // Bits shifted past column 7 drop out of the byte; a shift below column 0 drops out too.
    if(y)
        rows[y - 1] = (uint8_t)(rows[y - 1] | bit);
    if(y + 1 < BATTLE_ROWS)
        rows[y + 1] = (uint8_t)(rows[y + 1] | bit);
}

// Reverses actions[begin, end).
static void reverse(uint8_t* actions, uint8_t begin, uint8_t end) {
    while(begin + 1 < end) {
        --end;
        uint8_t swap = actions[begin];
        actions[begin] = actions[end];
        actions[end] = swap;
        ++begin;
    }
}

// Moves every action that satisfies `first` ahead of the rest, swapping from both ends. Each action
// is tested once, and the result depends only on the input order, so it is deterministic.
// Returns the index of the first action that does not satisfy `first`.
template <typename PREDICATE>
static uint8_t partition(uint8_t* actions, uint8_t begin, uint8_t end, PREDICATE first) {
    while(begin < end) {
        if(first(actions[begin])) {
            ++begin;
            continue;
        }
        --end;
        uint8_t swap = actions[begin];
        actions[begin] = actions[end];
        actions[end] = swap;
    }
    return begin;
}

RPG_NOINLINE static void order_approaches(BattleState const& state, uint8_t* actions, uint8_t quiet,
                                          uint8_t count) {
    Approach targets[BATTLE_UNIT_CAPACITY];
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(unit.hp && unit.team == state.turn)
            targets[i] = find_approach(state, unit.team, battle_attack_class(unit.id), unit.cell);
    }
    partition(actions, quiet, count, [&](uint8_t packed) {
        BattleAction action = battle_unpack(packed);
        return approaches(targets[action.unit_index], action.destination);
    });
}

RPG_NOINLINE static uint8_t order_attack_kills(BattleState const& state, uint8_t* actions,
                                               uint8_t attacks) {
    return partition(actions, 0, attacks, [&](uint8_t packed) {
        BattleAction action = battle_unpack(packed);
        uint8_t victim = battle_unit_at(state, action.destination);
        return battle_attack_impact(state, action.unit_index, victim).kills != 0;
    });
}

struct MovementOrder {
    uint8_t kills, quiet;
};

// Movement ordering and attack damage prediction use separate frames on the AVM stack.
RPG_NOINLINE static MovementOrder order_movement(BattleState const& state, uint8_t* actions,
                                                 uint8_t count, uint8_t attacks,
                                                 uint8_t attack_kills, bool approach) {
    if(attacks == count)
        return {attack_kills, count};
    // These masks share the battle workspace with the action lists.
    uint8_t* rows = runtime_workspace.battle.order_rows;
    for(uint8_t i = 0; i < 3 * BATTLE_ROWS; ++i)
        rows[i] = 0;
    uint8_t gear_bonus = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& actor = state.units[i];
        if(actor.hp && actor.team == state.turn && (actor.id & BATTLE_PARTY_SOURCE)) {
            uint8_t bonus = battle_engagement_equipment_bonus(actor);
            if(bonus > gear_bonus)
                gear_bonus = bonus;
        }
    }
    bool fragile = false, boosted_target = false;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        BattleUnit const& unit = state.units[i];
        if(!unit.hp || unit.team == state.turn)
            continue;
        if(approach)
            mark_neighbors(rows, unit.cell);
        if(unit.hp <= BATTLE_ENGAGEMENT_DAMAGE) {
            mark_neighbors(rows + BATTLE_ROWS, unit.cell);
            fragile = true;
        } else if(unit.hp <= battle_max_engagement_damage() + gear_bonus) {
            mark_neighbors(rows + 2 * BATTLE_ROWS, unit.cell);
            boosted_target = true;
        }
    }

    uint8_t* const killing = rows + BATTLE_ROWS;
    uint8_t move_kills = 0;
    if(fragile || boosted_target) {
        move_kills =
            (uint8_t)(partition(actions, attacks, count,
                                [&](uint8_t packed) {
                                    if(in_rows(killing, packed))
                                        return true;
                                    BattleAction action = battle_unpack(packed);
                                    BattleUnit const& actor = state.units[action.unit_index];
                                    uint8_t rank = battle_movement_rank(actor);
                                    bool boosted = boosted_target &&
                                                   in_rows(rows + 2 * BATTLE_ROWS, packed);
                                    if(!rank && !(boosted && gear_bonus &&
                                                  battle_engagement_equipment_bonus(actor)))
                                        return false;
                                    bool diamond = rank >= DIAMOND_WAKE_RANK &&
                                                   battle_movement_class(actor.id) == DIAMOND_WAKE_CLASS;
                                    if(!boosted && !fragile && !diamond)
                                        return false;
                                    uint8_t extra = battle_extra_engagement(state, actor,
                                                                             action.destination);
                                    return (boosted || extra) &&
                                           battle_engagement(state, action.unit_index,
                                                             action.destination, extra).kills;
                                }) -
                      attacks);
    }
    if(move_kills) {
        // Rotate the move kills ahead of the other attacks, so every kill leads.
        reverse(actions, attack_kills, attacks);
        reverse(actions, attacks, (uint8_t)(attacks + move_kills));
        reverse(actions, attack_kills, (uint8_t)(attacks + move_kills));
    }
    uint8_t kills = (uint8_t)(attack_kills + move_kills);
    uint8_t quiet = (uint8_t)(attacks + move_kills);
    if(!approach)
        return {kills, quiet};
    quiet = partition(actions, quiet, count, [&](uint8_t packed) {
        if(in_rows(rows, packed))
            return true;
        BattleAction action = battle_unpack(packed);
        return battle_extra_engagement(state, state.units[action.unit_index], action.destination) !=
               0;
    });
    if(quiet != count)
        order_approaches(state, actions, quiet, count);
    return {kills, quiet};
}

RPG_NOINLINE static void order_wins(BattleState const& state, uint8_t* actions, uint8_t kills) {
    uint8_t opponents = battle_living(state, opponent(state.turn));
    if(opponents == 1)
        return;
    partition(actions, 0, kills, [&](uint8_t packed) { return wins(state, packed, opponents); });
}

// Keep the three passes alongside each other in the search's frame.
static inline __attribute__((always_inline)) uint8_t order_actions(
    BattleState const& state, uint8_t* actions, uint8_t count, uint8_t attacks, bool approach) {
    uint8_t attack_kills = attacks ? order_attack_kills(state, actions, attacks) : 0;
    MovementOrder order = order_movement(state, actions, count, attacks, attack_kills, approach);
    if(order.kills > 1)
        order_wins(state, actions, order.kills);
    return order.quiet;
}

uint8_t battle_order_actions(BattleState const& state, uint8_t* actions, uint8_t count,
                             uint8_t attacks, bool approach) {
    return order_actions(state, actions, count, attacks, approach);
}

BATTLE_SEARCH_PRIORITY battle_search_priority(BattleState const& state, BattleAction action) {
    if(action.unit_index == BATTLE_NO_UNIT)
        return BATTLE_PRIORITY_OTHER;
    switch(battle_action_kind(state, action)) {
        case BATTLE_ACTION_WIN:
            return BATTLE_PRIORITY_WIN;
        case BATTLE_ACTION_KILL:
            return BATTLE_PRIORITY_KILL;
        case BATTLE_ACTION_ATTACK:
            return BATTLE_PRIORITY_ATTACK;
        default:
            break;
    }
    auto const& unit = state.units[action.unit_index];
    Approach approach = find_approach(state, unit.team, battle_attack_class(unit.id), unit.cell);
    return approaches(approach, action.destination) ? BATTLE_PRIORITY_APPROACH
                                                    : BATTLE_PRIORITY_OTHER;
}

// Moves `wanted` to index `to` when it appears at or after `to + 1` in the list, keeping the order
// of the actions it passes.
static void promote(uint8_t* actions, uint8_t to, uint8_t count, uint8_t wanted) {
    for(uint8_t i = (uint8_t)(to + 1); i < count; ++i) {
        if(actions[i] != wanted)
            continue;
        // Rotate the span up by one, carrying the displaced action forward. Written as a plain
        // shifting loop it becomes a memmove call, whose operands raise the search frame past
        // the guest stack limit.
        uint8_t carried = wanted;
        for(uint8_t j = to; j <= i; ++j) {
            uint8_t displaced = actions[j];
            actions[j] = carried;
            carried = displaced;
        }
        return;
    }
}

// A bounded reply can try its strongest attack before generating any moves. The high bit of
// `next` marks a list of attacks only. The last slot is reserved for Pass.
static constexpr uint8_t DEFERRED_ORDER = 0x80;
static_assert(ACTION_STACK_CAPACITY < DEFERRED_ORDER);

RPG_NOINLINE static void promote_best_attack(BattleState const& state, uint8_t* actions,
                                             uint8_t attacks) {
    uint8_t best = 0;
    int16_t best_impact = INT16_MIN;
    for(uint8_t i = 0; i < attacks; ++i) {
        BattleAction action = battle_unpack(actions[i]);
        uint8_t victim = battle_unit_at(state, action.destination);
        BattleAttackImpact impact = battle_attack_impact(state, action.unit_index, victim);
        // One kill outweighs the full range of net damage.
        int16_t force = (int16_t)(512 * impact.kills + impact.damage - impact.reflected);
        if(force > best_impact) {
            best_impact = force;
            best = i;
        }
    }
    promote(actions, 0, attacks, actions[best]);
}

static inline __attribute__((always_inline)) void order_with_pass(BattleState const& state,
                                                                  uint8_t* actions, uint8_t count,
                                                                  uint8_t attacks, uint8_t ply,
                                                                  bool approach, uint16_t first) {
    uint8_t quiet = count ? order_actions(state, actions, count, attacks, approach) : 0;
    uint8_t pass = battle_pass_marker(state);
    actions[count++] = pass;
    if(ply == 0 && first < 256)
        promote(actions, 0, count, (uint8_t)first);
    else if(ply && killers[ply] != pass)
        promote(actions, quiet, count, killers[ply]);
}

// Legal actions from `base` in the action stack followed by Pass. A node whose children are all
// leaves skips approach ordering, which costs more than the leaves it saves.
static inline __attribute__((always_inline)) void start(uint8_t ply, BattleState const& state,
                                                        uint8_t base, uint8_t depth,
                                                        uint16_t first) {
    SearchPly& node = plies[ply];
    uint8_t* actions = battle_action_scratch + base;
    uint8_t attacks = 0;
    bool bounded = ply && plies[ply - 1].alpha != -SCORE_INFINITE;
    uint8_t count = battle_actions(state, actions, attacks, bounded);
    node.next = base;
    node.end = (uint8_t)(base + count + 1);
    if(bounded && attacks) {
        if(attacks > 1)
            promote_best_attack(state, actions, attacks);
        node.next |= DEFERRED_ORDER;
        return;
    }
    order_with_pass(state, actions, count, attacks, ply, ply + 1 < depth, first);
}

// Credits a child's score, already from this node's perspective. Once alpha reaches beta, or the
// child is a win on this node's own action, which nothing can beat, the node lists no more
// children. Returns whether the child cut the node off.
static bool absorb(SearchPly& node, int16_t score, uint8_t ply) {
    if(score > node.alpha)
        node.alpha = score;
    int16_t beta = ply ? (int16_t)-plies[ply - 1].alpha : SCORE_INFINITE;
    if(node.alpha >= beta) {
        node.next = node.end;
        return true;
    }
    // Only an immediate enemy win reaches this upper bound.
    if(score >= (int16_t)(BATTLE_SCORE_WIN - ply - 1))
        node.next = node.end;
    return false;
}

static uint16_t saturating_add(uint16_t a, uint16_t b) {
    uint16_t sum = (uint16_t)(a + b);
    return sum < a ? (uint16_t)0xFFFF : sum;
}

// Records a move that cut a node off at `ply` as that ply's killer. Attacks are searched first
// anyway. A killer is promoted only among the next node's quiet moves (see start), so a move that
// engages an enemy is never treated as a quiet move: it stays in its damaging group. The search
// ignores pass candidates, which are not unit moves.
static void note_cutoff(BattleState const& parent, uint8_t ply, uint8_t packed) {
    if(ply && packed != battle_pass_marker(parent) &&
       battle_unit_at(parent, (uint8_t)(packed & (BATTLE_CELLS - 1))) == BATTLE_NO_UNIT)
        killers[ply] = packed;
}

// Positions between a budgeted search's progress steps. Zero, for no budget or one below
// BATTLE_AI_PROGRESS_STEPS, reports no progress. One byte holds it for budgets below 2,560.
static uint8_t progress_interval(uint16_t budget) {
    uint16_t interval = (uint16_t)(budget / BATTLE_AI_PROGRESS_STEPS);
    return (uint8_t)(interval > 0xFF ? 0xFF : interval);
}

// Reports one progress step, numbered by the positions visited so far, and returns the countdown
// to the next. Kept out of line, so the search's frame does not grow by the call's work; it runs
// only a few times a second.
RPG_NOINLINE static uint8_t report_progress(uint16_t budget, uint16_t visited) {
    uint8_t interval = progress_interval(budget);
    if(COUNT_STATS)
        ++stats.progress;
    battle_think_progress((uint8_t)(visited / interval));
    return interval;
}

// Compare the mover's attack gap to all living opponents at their original cells. The simulated
// child already records damage from engagement and any movement perks.
RPG_NOINLINE static bool is_quiet_retreat(BattleState const& root, BattleState const& child,
                                          BattleAction action) {
    auto const& actor = root.units[action.unit_index];
    uint8_t const* gaps = ATTACK_GAPS.cells[battle_attack_class(actor.id)];
    uint8_t from_x = battle_column(actor.cell), from_y = battle_row(actor.cell);
    uint8_t to_x = battle_column(action.destination), to_y = battle_row(action.destination);
    uint8_t before = UINT8_MAX, after = UINT8_MAX;
    for(uint8_t i = 0; i < root.unit_count; ++i) {
        auto const& foe = root.units[i];
        if(!foe.hp || foe.team == actor.team)
            continue;
        if(foe.cell == action.destination || foe.hp != child.units[i].hp)
            return false;
        uint8_t x = battle_column(foe.cell), y = battle_row(foe.cell);
        uint8_t from = table_gap(gaps, difference(from_x, x), difference(from_y, y));
        uint8_t to = table_gap(gaps, difference(to_x, x), difference(to_y, y));
        if(from < before)
            before = from;
        if(to < after)
            after = to;
    }
    return after > before;
}

static int16_t shift_retreat_score(int16_t score, int16_t shift) {
    if(score <= -BATTLE_SCORE_PARTY_WIN || score >= BATTLE_SCORE_PARTY_WIN)
        return score;
    return (int16_t)(score + shift);
}

// Look for a reply against the last unit to act. A reply to a move only qualifies if that move
// opened the attack. Order by predicted normal-attack impact and simulate just the best reply.
RPG_NOINLINE static uint8_t critical_reply(BattleState const& parent, BattleState const& child,
                                           BattleAction last) {
    uint8_t victim = last.unit_index;
    if(!child.units[victim].hp)
        return BATTLE_NO_UNIT;
    bool attacked = battle_unit_at(parent, last.destination) != BATTLE_NO_UNIT;
    uint8_t reply = BATTLE_NO_UNIT;
    int16_t best = 0;
    for(uint8_t i = 0; i < child.unit_count; ++i) {
        if(!battle_can_attack(child, i, victim) ||
           (!attacked && battle_can_attack(parent, i, victim)))
            continue;
        auto impact = battle_attack_impact(child, i, victim);
        int16_t value = (int16_t)(64 * impact.kills + impact.damage - impact.reflected);
        if(value > best) {
            best = value;
            reply = i;
        }
    }
    return reply;
}

// Negamax with alpha-beta pruning over an explicit stack, so the search never recurses. Each ply
// expands its children in search order. A child that is terminal or at the depth limit is scored
// where it was built and does not occupy a ply. The root keeps the first action that raises its
// alpha, which is the first action in root order with the best score. Returns the positions
// visited, and stores the result in `found` once the tree is finished. Returns `budget` without
// finishing when one more position would exceed it; a budget of zero is unlimited. Inlined into its
// only caller, deepen, so the guest stack carries one frame for both.
static inline __attribute__((always_inline)) uint16_t
search_tree(BattleState const& root, uint8_t depth, uint16_t budget, uint16_t first,
            BattleSearchResult& found, uint16_t whole_budget, uint16_t used, uint8_t& until,
            ScoreRules const& rules, bool tactical) {
    bool penalize_retreats = tactical && root.turn == BATTLE_ENEMY;
    uint16_t nodes = 0;
    for(uint8_t i = 0; i < BATTLE_AI_DEPTH; ++i)
        killers[i] = 0; // No killer yet. A legal byte here only reorders, deterministically.
    SearchPly& top = plies[0];
    top.alpha = (int16_t)-SCORE_INFINITE;
    start(0, root, 0, depth, first);
    uint8_t root_best = 0;
    bool root_retreat = false;

    // `ply` is the node being expanded. Its children are built in ply_state[ply].
    uint8_t ply = 0;
    for(;;) {
        SearchPly& node = plies[ply];
        // A node finishes after all candidates, including Pass, or an alpha-beta cutoff.
        if(node.next == node.end) {
            if(ply == 0) {
                // The reserved self-target byte names a pass, never a legal unit action.
                found.action =
                    root_best == battle_pass_marker(root) ? PASS_ACTION : battle_unpack(root_best);
                found.score = node.alpha;
                found.depth = depth;
                return nodes;
            }
            // The node is finished, so the parent receives its value, negated. The parent's next is
            // one past the candidate that led here, including a pass.
            int16_t score = (int16_t)-node.alpha;
            --ply;
            SearchPly& parent_node = plies[ply];
            uint8_t taken = parent_node.next;
            if(ply == 0) {
                if(root_retreat) {
                    parent_node.alpha = shift_retreat_score(parent_node.alpha, -RETREAT_PENALTY);
                    score = shift_retreat_score(score, -RETREAT_PENALTY);
                }
                if(score > parent_node.alpha)
                    root_best = battle_action_scratch[taken - 1];
            }
            if(absorb(parent_node, score, ply) && !(taken & DEFERRED_ORDER))
                note_cutoff(ply == 0 ? root : ply_state[ply - 1], ply,
                            battle_action_scratch[taken - 1]);
            continue;
        }
        if(nodes == budget && budget) {
            found.depth = 0;
            return nodes;
        }
        ++nodes;
        if(until && !--until)
            until = used + nodes <= whole_budget
                        ? report_progress(whole_budget, (uint16_t)(used + nodes))
                        : 0;

        BattleState const& parent = ply == 0 ? root : ply_state[ply - 1];
        uint8_t index = node.next;
        if(index & DEFERRED_ORDER) {
            index ^= DEFERRED_ORDER;
            if(index != plies[ply - 1].end) {
                // The first reply has returned and its descendants' action lists are free.
                uint8_t attacks = (uint8_t)(node.end - index - 1);
                uint8_t count =
                    (uint8_t)(attacks + battle_moves(parent, battle_action_scratch + node.end - 1));
                node.next = index;
                node.end = (uint8_t)(index + count + 1);
                order_with_pass(parent, battle_action_scratch + index, count, attacks,
                                ply, ply + 1 < depth, 256);
            }
        }
        uint8_t packed = battle_action_scratch[index];
        ++node.next;
        bool pass = packed == battle_pass_marker(parent);
        if(COUNT_STATS && stats.deepest < ply + 1)
            stats.deepest = (uint8_t)(ply + 1);
        BattleState& child = ply_state[ply];
        child = parent;
        if(pass)
            battle_pass(child);
        else
            battle_simulate_action(child, battle_unpack(packed));

        if(ply == 0) {
            root_retreat = penalize_retreats && !pass && !child.ended &&
                           is_quiet_retreat(root, child, battle_unpack(packed));
            // Search this candidate against the unpenalized threshold needed to beat the best
            // root score. Undo the shift when the candidate returns, retaining terminal scores.
            if(root_retreat)
                node.alpha = shift_retreat_score(node.alpha, RETREAT_PENALTY);
        }

        if(ply + 1 < depth && !child.ended) {
            // Descend. The child's window is the parent's window negated and swapped: its alpha
            // starts at the parent's beta negated, which is the grandparent's alpha, and its beta
            // is the parent's alpha negated. Its actions follow the parent's on the action stack.
            SearchPly& next = plies[ply + 1];
            next.alpha = ply ? plies[ply - 1].alpha : (int16_t)-SCORE_INFINITE;
            uint8_t base = node.end;
            ++ply;
            start(ply, child, base, depth, 0);
        } else {
            // Score the leaf from the child's side, and credit the node with the negation.
            if(COUNT_STATS && stats.leaves != 0xFFFF)
                ++stats.leaves;
            BATTLE_TEAM side = side_at(root.turn, ply);
            int16_t score = child.ended ? terminal_score(child, side, ply + 1)
                                        : score_position<true>(child, side, rules, node.alpha,
                                                               ply ? (int16_t)-plies[ply - 1].alpha
                                                                   : SCORE_INFINITE);
            // The reply can only lower this action's score. Skip it on a fail-low, and
            // keep it inside the normal budget even while completing the depth-two search.
            if(tactical && !pass && !child.ended && score > node.alpha &&
               (!budget || nodes < budget) && used + nodes < whole_budget) {
                BattleAction last = battle_unpack(packed);
                uint8_t responder = critical_reply(parent, child, last);
                if(responder != BATTLE_NO_UNIT) {
                    ++nodes;
                    if(until && !--until)
                        until = report_progress(whole_budget, (uint16_t)(used + nodes));
                    if(COUNT_STATS && stats.deepest < ply + 2)
                        stats.deepest = (uint8_t)(ply + 2);
                    battle_simulate_action(child, {responder, child.units[last.unit_index].cell});
                    int16_t reply = child.ended ? terminal_score(child, side, ply + 2)
                                                : score_position(child, side, rules);
                    if(reply < score)
                        score = reply;
                }
            }
            if(ply == 0) {
                if(root_retreat) {
                    node.alpha = shift_retreat_score(node.alpha, -RETREAT_PENALTY);
                    score = shift_retreat_score(score, -RETREAT_PENALTY);
                }
                if(score > node.alpha)
                    root_best = packed;
            }
            bool ordered = !(node.next & DEFERRED_ORDER);
            if(absorb(node, score, ply) && ordered && !pass)
                note_cutoff(parent, ply, packed);
        }
    }
}

static uint8_t clamp_depth(uint8_t depth) {
    if(depth < 1)
        return 1;
    return depth > BATTLE_AI_DEPTH ? BATTLE_AI_DEPTH : depth;
}

// Once the fastest forced enemy win is found, deeper search cannot beat it. Keep deepening on
// party wins, where the best amount of damage can depend on longer lines.
static bool enemy_win_decided(int16_t score) {
    constexpr int16_t earliest_win_score = BATTLE_SCORE_WIN - BATTLE_AI_DEPTH;
    return score >= earliest_win_score || score <= -earliest_win_score;
}

// Iterative deepening from `shallowest` to `deepest` under a node budget, as battle_think
// describes. `deepest` is lowered to what the action stack holds for the position. battle_search is
// the single iteration at its depth. Kept out of line, so the enemy turn's frame does not carry the
// loop's values.
RPG_NOINLINE static BattleSearchResult deepen(BattleState const& state, uint8_t shallowest,
                                              uint8_t deepest, uint16_t budget,
                                              bool tactical = false) {
    if(COUNT_STATS)
        stats = BattleSearchStats{};
    BattleSearchResult result{PASS_ACTION, 0, 0};
    if(state.ended) {
        result.score = terminal_score(state, state.turn, 0);
        return result;
    }
    // Keep the result in the caller's slot. Held in registers across the loop, its fields take
    // eight more bytes of this frame, which breaks the guest stack limit.
    asm volatile("" : : "r"(&result) : "memory");
    ScoreRules rules;
    score_rules(state, rules);
    uint8_t limit = battle_search_depth_limit(state);
    if(deepest > limit)
        deepest = limit;
    if(shallowest > deepest)
        shallowest = deepest;
    // The first progress step comes after one interval, so a quick decision reports none.
    uint8_t until = progress_interval(budget);
    uint16_t used = 0, estimate = 0;
    uint16_t first = 256; // No preferred action before the first completed iteration.
    for(uint8_t depth = shallowest; depth <= deepest; ++depth) {
        uint16_t left = 0;
        // The enemy always gets a regular two-ply result, including on wide boards.
        if(budget && !(tactical && depth == 2)) {
            if(used >= budget)
                break;
            left = (uint16_t)(budget - used);
            if(estimate > left)
                break;
        }
        BattleSearchResult found{PASS_ACTION, 0, 0};
        uint16_t nodes =
            search_tree(state, depth, left, first, found, budget, used, until, rules,
                        tactical);
        used = saturating_add(used, nodes);
        if(COUNT_STATS) {
            stats.iteration_nodes[depth - 1] = nodes;
            stats.nodes = used;
            stats.exhausted = !found.depth;
            if(found.depth)
                stats.completed = depth;
        }
        if(!found.depth)
            break;
        result = found;
        if(enemy_win_decided(found.score) && (!tactical || depth >= 2))
            break;
        uint16_t preferred = found.action.unit_index == BATTLE_NO_UNIT ? battle_pass_marker(state)
                                                                     : battle_pack(found.action);
        if(budget) {
            // Start with twice the previous work. The root's list starts at zero and its end
            // includes Pass, so this also accounts for the width of the next iteration.
            estimate = saturating_add(nodes, nodes);
            if(depth >= 2) {
                uint8_t per_action = preferred == first ? SAME_MOVE_RESERVE : CHANGED_MOVE_RESERVE;
                estimate = saturating_add(estimate, (uint16_t)(plies[0].end * per_action));
            }
        }
        first = preferred;
    }
    return result;
}

BattleSearchResult battle_search(BattleState const& state, uint8_t depth) {
    depth = clamp_depth(depth);
    return deepen(state, depth, depth, 0);
}

BattleSearchResult battle_think(BattleState const& state, uint8_t max_depth, uint16_t budget) {
    return deepen(state, 1, clamp_depth(max_depth), budget);
}

#if !defined(RPG_AVM)
// Host programs draw nothing; the stats count the calls.
void battle_think_progress(uint8_t) {}
#endif

BattleSearchStats battle_search_stats() {
    return stats;
}

uint16_t battle_search_workspace_bytes() {
    return (uint16_t)(sizeof(plies) + sizeof(killers) + ACTION_STACK_CAPACITY + sizeof(ply_state));
}

int16_t battle_greedy_score(BattleState const& state, BattleAction action) {
    BattleUnit const& actor = state.units[action.unit_index];
    uint8_t opponents =
        battle_living(state, actor.team == BATTLE_PARTY ? BATTLE_ENEMY : BATTLE_PARTY);
    uint8_t target = battle_unit_at(state, action.destination);
    if(target != BATTLE_NO_UNIT) {
        BattleAttackImpact impact = battle_attack_impact(state, action.unit_index, target);
        if(impact.kills == opponents)
            return GREEDY_WIN;
        bool falls = actor.hp <= impact.reflected;
        if(falls && battle_living(state, actor.team) == 1)
            return GREEDY_LOSS;
        uint8_t reflected = falls ? actor.hp : impact.reflected;
        return (int16_t)(GREEDY_KILL * (impact.kills - falls) +
                         GREEDY_HP * (impact.damage - reflected));
    }
    BattleEngagement engagement = battle_engagement(state, action.unit_index, action.destination);
    if(engagement.kills && engagement.kills == opponents)
        return GREEDY_WIN; // A winning sacrifice still wins.
    uint8_t cost = battle_move_cost(actor, engagement.hits != 0, action.destination);
    bool falls = actor.hp <= cost;
    if(falls && battle_living(state, actor.team) == 1)
        return GREEDY_LOSS; // The side's last unit would fall without winning.
    int16_t value = (int16_t)(GREEDY_KILL * engagement.kills +
                              GREEDY_HP * (engagement.damage - cost) - (falls ? GREEDY_KILL : 0));
    Approach approach =
        find_approach(state, actor.team, battle_attack_class(actor.id), action.destination);
    return (int16_t)(value - approach.gap);
}

// Kept out of line, so the enemy turn's frame does not carry the greedy fallback's values.
RPG_NOINLINE BattleAction battle_greedy_action(BattleState const& state) {
    BattleAction best{BATTLE_NO_UNIT, 0};
    int16_t best_score = INT16_MIN;
    // The search is not running, so the shared scratch is free.
    uint8_t* actions = battle_action_scratch;
    uint8_t attacks = 0;
    uint8_t count = battle_actions(state, actions, attacks);
    for(uint8_t i = 0; i < count; ++i) {
        // A strictly greater score keeps the first candidate in fixed order on a tie.
        BattleAction action = battle_unpack(actions[i]);
        int16_t score = battle_greedy_score(state, action);
        if(score > best_score) {
            best = action;
            best_score = score;
        }
    }
    return best;
}

// Kept out of line, so its loop stays off the enemy turn's frame.
RPG_NOINLINE uint16_t battle_ai_budget(BattleState const& state) {
    uint8_t living = 0, enemies = 0;
    for(uint8_t i = 0; i < state.unit_count; ++i) {
        auto const& unit = state.units[i];
        if(unit.hp) {
            ++living;
            enemies += unit.team == BATTLE_ENEMY;
        }
    }
    // A small boost helps in duels. Shallower search is stronger when two enemies can
    // focus on the last party member.
    if(living == 2 && enemies == 1)
        return BATTLE_AI_NODE_BUDGET * 11 / 10;
    if(living == 3 && enemies == 2)
        return BATTLE_AI_NODE_BUDGET * 65 / 100;
    if(living <= 4)
        return BATTLE_AI_NODE_BUDGET;
    return (uint16_t)(BATTLE_AI_NODE_BUDGET * 4 / living);
}

BattleAction battle_enemy_action(BattleState const& state) {
    if(state.turn == BATTLE_ENEMY && dragon::present(state))
        return dragon::choose(state);
    BattleSearchResult result =
        deepen(state, 1, BATTLE_AI_DEPTH, battle_ai_budget(state), true);
    if(result.depth &&
       (result.action.unit_index == BATTLE_NO_UNIT || battle_legal(state, result.action)))
        return result.action;
    return battle_greedy_action(state);
}
