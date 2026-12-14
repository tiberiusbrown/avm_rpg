#pragma once

#include "battle.h"

namespace dragon {
// The exclusive encounter deploys the dragon last, after the living heroes.
inline bool present(BattleState const& state) {
    return state.field == BATTLEFIELD_RITUAL && state.unit_count &&
           state.units[state.unit_count - 1].large;
}

inline BattleUnit const& boss(BattleState const& state) {
    return state.units[state.unit_count - 1];
}

// The low three bits hold AP. Store the breath phase above them so
// battle copies need no additional RAM.
inline constexpr uint8_t AP_MASK = 7, REST = 5;
inline uint8_t phase(BattleUnit const& unit) {
    return unit.ap >> 3;
}

inline uint8_t fire_row(BattleUnit const& unit) {
    return (uint8_t)(phase(unit) - 1); // outside the board when idle or recovering
}

inline void set_phase(BattleUnit& unit, uint8_t value) {
    unit.ap = (uint8_t)((unit.ap & AP_MASK) | (value << 3));
}

inline bool enraged(BattleUnit const& unit) {
    return unit.hp <= ENEMY_INFO[ENEMY_DRAGON].max_hp / 2;
}

inline uint8_t part(uint8_t anchor, uint8_t index) {
    return anchor + (index & 1) + (index >> 1) * BATTLE_COLUMNS;
}

inline bool covers(uint8_t anchor, uint8_t cell) {
    return (uint8_t)(battle_column(cell) - battle_column(anchor)) < 2 &&
           (uint8_t)(battle_row(cell) - battle_row(anchor)) < 2;
}

inline uint8_t nearest(uint8_t anchor, uint8_t cell) {
    return anchor + (battle_column(cell) > battle_column(anchor)) +
           (battle_row(cell) > battle_row(anchor) ? BATTLE_COLUMNS : 0);
}

enum Action : uint8_t { FLY, BITE, SWEEP, FIREBALL, INHALE, BREATHE };
void deploy(BattleState& state);
bool can_fly(BattleState const& state, uint8_t destination);
uint8_t distance(uint8_t anchor, uint8_t cell);
BattleAction choose(BattleState const& state);
Action kind(BattleState const& state, uint8_t destination);
uint8_t aim(BattleState const& state);
} // namespace dragon
