#include "battle_dragon.h"

#ifdef RPG_ENABLE_DEBUG_START
#include "logic/debug_start.h"
#endif

namespace dragon {

void deploy(BattleState& state) {
    if(!state.unit_count)
        return;
    auto const& info = ENEMY_INFO[ENEMY_DRAGON];
    auto& unit = state.units[state.unit_count++];
    unit = BattleUnit{battle_cell(6, 1), info.max_hp, ENEMY_DRAGON, BATTLE_ENEMY, info.starting_ap};
    unit.large = true;
#ifdef RPG_ENABLE_DEBUG_START
    if constexpr(DEBUG_START == DEBUG_START_DRAGON_ENRAGED)
        unit.hp = info.max_hp / 2;
    if constexpr(DEBUG_START == DEBUG_START_DRAGON_BREATH) {
        set_phase(unit, aim(state) + 1);
        unit.ap -= 2;
    }
#endif
}

static uint8_t difference(uint8_t a, uint8_t b) {
    return a > b ? a - b : b - a;
}

uint8_t distance(uint8_t anchor, uint8_t cell) {
    uint8_t near = nearest(anchor, cell);
    uint8_t x = difference(battle_column(near), battle_column(cell));
    uint8_t y = difference(battle_row(near), battle_row(cell));
    return x > y ? x : y;
}

bool can_fly(BattleState const& state, uint8_t destination) {
    auto const& unit = boss(state);
    if(destination == unit.cell || battle_column(destination) >= BATTLE_COLUMNS - 1 ||
       battle_row(destination) >= BATTLE_ROWS - 1 ||
       difference(battle_row(unit.cell), battle_row(destination)) > 1 ||
       difference(battle_column(unit.cell), battle_column(destination)) > 1 ||
       fire_row(unit) < BATTLE_ROWS)
        return false;
    for(uint8_t i = 0; i + 1 < state.unit_count; ++i)
        if(state.units[i].hp && covers(destination, state.units[i].cell))
            return false;
    return true;
}

uint8_t aim(BattleState const& state) {
    uint8_t rows[BATTLE_ROWS]{};
    for(uint8_t i = 0; i + 1 < state.unit_count; ++i)
        if(state.units[i].hp)
            ++rows[battle_row(state.units[i].cell)];
    uint8_t best = 0;
    for(uint8_t y = 1; y < BATTLE_ROWS; ++y)
        if(rows[y] > rows[best])
            best = y;
    return best;
}

// Targeting the anchor means the breath cycle. Other cells name a hero or
// the new upper-left corner, which may overlap the old footprint.
Action kind(BattleState const& state, uint8_t destination) {
    auto const& unit = boss(state);
    if(destination == unit.cell)
        return fire_row(unit) < BATTLE_ROWS ? BREATHE : INHALE;
    uint8_t target = battle_unit_at(state, destination);
    if(target == BATTLE_NO_UNIT || target == state.unit_count - 1)
        return FLY;
    if(distance(unit.cell, destination) > 1)
        return FIREBALL;
    for(uint8_t i = 0; i + 1 < state.unit_count; ++i)
        if(i != target && state.units[i].hp && distance(unit.cell, state.units[i].cell) == 1)
            return SWEEP;
    return BITE;
}

RPG_NOINLINE static uint8_t approach(BattleState const& state, uint8_t target) {
    uint8_t from = boss(state).cell, best = from, score = 0;
    for(int8_t dy = -1; dy <= 1; ++dy)
        for(int8_t dx = -1; dx <= 1; ++dx) {
            uint8_t cell = (uint8_t)(from + dy * BATTLE_COLUMNS + dx);
            if(!can_fly(state, cell))
                continue;
            uint8_t value = (8 - distance(cell, target)) * 8;
            for(uint8_t i = 0; i + 1 < state.unit_count; ++i) {
                auto const& hero = state.units[i];
                if(hero.hp && battle_cells_adjacent(nearest(cell, hero.cell), hero.cell))
                    ++value;
            }
            if(value > score) {
                score = value;
                best = cell;
            }
        }
    return best;
}

BattleAction choose(BattleState const& state) {
    uint8_t index = state.unit_count - 1;
    auto const& unit = boss(state);
    if(fire_row(unit) < BATTLE_ROWS)
        return {index, unit.cell};
    uint8_t closest = BATTLE_COLUMNS, target = 0, hp = 255;
    for(uint8_t i = 0; i < index; ++i) {
        auto const& hero = state.units[i];
        if(!hero.hp)
            continue;
        uint8_t gap = distance(unit.cell, hero.cell);
        if(gap < closest || (gap == closest && hero.hp < hp)) {
            closest = gap;
            target = hero.cell;
            hp = hero.hp;
        }
    }
    // Only pursue inside firing range on the recovery turn. Once out of
    // breath, keep shooting instead of following a retreating hero forever.
    if(closest > 4 || (closest == 2 && phase(unit) == REST && unit.hp > 1)) {
        uint8_t landing = approach(state, target);
        if(landing != unit.cell)
            return {index, landing};
    }
    if(phase(unit) == 0 && battle_ap(unit) >= 2)
        return {index, unit.cell};
    return {index, target};
}
} // namespace dragon
