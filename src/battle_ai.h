#ifndef BATTLE_AI_H
#define BATTLE_AI_H

#include "battle.h"

// The deepest search, in plies. Each ply is one activation, and a pass is one too. The search's
// share of the runtime workspace is sized for this depth.
inline constexpr uint8_t BATTLE_AI_DEPTH = 4;

// Positions the enemy may visit while it chooses an action, summed over every iteration of the
// deepening search, for a battle of four living units. A position costs more to search the more
// units live, so a battle with more units gets proportionally fewer (battle_ai_budget). The value
// was chosen from AVM measurements (docs/performance.md) so that a spent budget stays under two
// seconds: a position costs about 3.7 ms with four living units and 7.9 ms with eight. The cost of
// a position varies, so it bounds the work rather than the seconds.
inline constexpr uint16_t BATTLE_AI_NODE_BUDGET = 480;

// Progress steps over a spent budget. A budgeted search reports progress every budget / this many
// positions, about five times a second on the AVM, through battle_think_progress.
inline constexpr uint8_t BATTLE_AI_PROGRESS_STEPS = 10;

// Enemy wins score BATTLE_SCORE_WIN less the plies they take. Party wins score
// BATTLE_SCORE_PARTY_WIN plus the party's remaining HP. Both magnitudes exceed any static utility.
inline constexpr int16_t BATTLE_SCORE_WIN = 30000;
inline constexpr int16_t BATTLE_SCORE_PARTY_WIN = 25000;

// Move-ordering priorities, searched from the lowest value up. A win is a kill of the last living
// opponent, so wins and other kills never occur together. An approach move brings its unit closer
// to attacking its nearest opponent. Ordering never removes an action from the search.
enum BATTLE_SEARCH_PRIORITY : uint8_t {
    BATTLE_PRIORITY_WIN,
    BATTLE_PRIORITY_KILL,
    BATTLE_PRIORITY_ATTACK,
    BATTLE_PRIORITY_APPROACH,
    BATTLE_PRIORITY_OTHER,
    BATTLE_PRIORITY_COUNT,
};

// The chosen action and its score from the side to act's perspective, and the depth of the
// completed search that chose it. BattleAction{BATTLE_NO_UNIT, 0} is a pass, available to both
// sides even when unit moves or attacks are legal. It is also the no-result sentinel when a
// bounded search completes no iteration, distinguished by depth zero.
struct BattleSearchResult {
    BattleAction action;
    int16_t score;
    uint8_t depth;
};

// Work counters for the most recent search, kept on the host and in guests built with
// RPG_BATTLE_STATS. Other guests compile them out and report zeros. The node counters saturate
// instead of wrapping.
struct BattleSearchStats {
    uint16_t nodes;    // Positions reached by one action or pass, in every iteration.
    uint16_t leaves;   // Positions scored without expanding: terminal ones and depth-limit ones.
    uint8_t deepest;   // Greatest ply reached.
    uint8_t completed; // Deepest iteration searched to the end. Its result is the one returned.
    bool exhausted;    // An iteration ran out of budget, and its partial result was discarded.
    uint16_t iteration_nodes[BATTLE_AI_DEPTH]; // Nodes of each iteration, partial ones included.
    uint8_t progress;                          // Calls to battle_think_progress.
};

// The deepest search the shared action stack holds from this position, using the class and living
// opponent counts to bound each side's list. Defeated units do not return during search.
uint8_t battle_search_depth_limit(BattleState const& state);

// Negamax with alpha-beta pruning, searched completely to `depth` plies (clamped to 1 through
// BATTLE_AI_DEPTH, then to battle_search_depth_limit) on an explicit stack. The state is not
// modified. Production code never recurses. The result is deterministic. Ties go to the first
// action in search order. Every ply includes Pass after unit actions; a previous iteration
// may promote Pass to the front just like its other choices.
BattleSearchResult battle_search(BattleState const& state, uint8_t depth);

// Iterative deepening under a node budget: depth one, then two, and so on to `max_depth`, stopping
// once `budget` positions have been visited in all. An iteration whose budget runs out is
// discarded, and an iteration is not started when the budget left is below the growth estimate from
// the last one. Each iteration tries the previous iteration's choice first. The result is that of
// the deepest completed iteration. When none completed, its depth is zero and the action has no
// unit. A budget of zero means no limit.
// The deepest iteration is also limited by battle_search_depth_limit. With a budget, every
// budget / BATTLE_AI_PROGRESS_STEPS positions across all iterations it calls battle_think_progress.
BattleSearchResult battle_think(BattleState const& state, uint8_t max_depth, uint16_t budget);

// Called during a budgeted search, with `step` counting the progress steps reached so far from 1.
// The battle screen draws its thinking indicator here; host builds and the battle probe define
// their own. It must not touch the search's state or battle_action_scratch.
void battle_think_progress(uint8_t step);

BattleSearchStats battle_search_stats();

// Bytes of the search's share of the runtime workspace, not counting the counters, which only tests
// and probes read.
uint16_t battle_search_workspace_bytes();

// Orders one position's legal actions in place for the search, as battle_actions wrote them: wins
// first, then other kills, then the remaining attacks; then, when `approach` is set, the moves that
// engage an enemy, then quiet moves, approach moves first. Kills and wins count a move's engagement
// as well as attacks. The search leaves `approach` clear at nodes whose children are all leaves,
// where the remaining moves stay unordered: measured on the AVM, ordering them there cost more than
// the leaves it saved. Each group is partitioned in place, so the order inside a group is
// deterministic but not the enumeration order. Returns the index where the moves after the kills
// and attacks begin when `approach` is clear, and the first quiet move when it is set; the search
// promotes its killer there. The reference search uses it to match the search's root order.
uint8_t battle_order_actions(BattleState const& state, uint8_t* actions, uint8_t count,
                             uint8_t attacks, bool approach);

// The ordering priority of one legal action.
BATTLE_SEARCH_PRIORITY battle_search_priority(BattleState const& state, BattleAction action);

// The score of a position from one side's perspective. Terminal positions use the score for their
// winner, negated for the loser. Other positions use the enemy's utility, negated for the party.
// A battle-ending action leaves state.turn where it was, so `result` names the winner.
int16_t battle_score(BattleState const& state, BATTLE_TEAM side, uint8_t ply);

// Cells a unit of `type` must still travel before it can attack a unit that is dx columns and dy
// rows away: it lines up on the row or column and then reaches its attack range along it. Units
// between them are ignored, so it is an estimate.
uint8_t battle_attack_gap(uint8_t id, uint8_t dx, uint8_t dy);

// The enemy's node budget for a position: BATTLE_AI_NODE_BUDGET with up to four living units,
// scaled by four over the living units beyond that (160 with six, 120 with eight).
uint16_t battle_ai_budget(BattleState const& state);

// The enemy's choice: battle_think at BATTLE_AI_DEPTH within battle_ai_budget. When no
// iteration completes, or its non-pass action is not legal, the greedy choice is used instead.
BattleAction battle_enemy_action(BattleState const& state);

// Predict the enemy's AP spending without writing to the saved party.
inline void battle_simulate_action(BattleState& state, BattleAction action) {
    if(action.unit_index < state.unit_count && state.units[action.unit_index].ap) {
        auto choice = battle_enemy_attack_choice(state, action);
        if(choice != BATTLE_NORMAL) {
            battle_apply_special(state, action, choice);
            return;
        }
    }
    battle_apply(state, action);
}

// The greedy choice for the side to act, by battle_greedy_score. Ties go to the first action in
// enumeration order. It is a deterministic baseline and a fallback, and it is always a legal action
// when one exists.
BattleAction battle_greedy_action(BattleState const& state);

// The greedy preference of one legal action: a win (an attack or engagement that defeats every
// remaining opponent, even by a sacrifice) first, a move that loses the side's last unit without
// winning last, and otherwise the net exchange, 100 per opponent defeated and 10 per HP dealt, less
// the blood price and 100 when the mover falls, then the move's attack gap to the nearest opponent.
int16_t battle_greedy_score(BattleState const& state, BattleAction action);

#endif
