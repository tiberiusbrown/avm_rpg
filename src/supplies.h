#ifndef SUPPLIES_H
#define SUPPLIES_H

#include <stdint.h>

enum SUPPLY_ID : uint8_t {
    SUPPLY_POTION,
    SUPPLY_ELIXIR,
    SUPPLY_REVIVE,
    SUPPLY_ETHER,
    SUPPLY_FORTIFYING, // The Fortifying Draught: current HP above the maximum.
    SUPPLY_CLEARBELL,  // Clearbell Tea: current AP above the maximum.
    SUPPLY_COUNT
};

inline constexpr uint8_t SUPPLY_LIMIT = 15;
// The two drinks are carried two at a time.
inline constexpr uint8_t DRINK_LIMIT = 2;
inline constexpr uint8_t SUPPLY_NO_TARGET = 255;

// The drinks are the supplies that can raise current HP or AP past the maximum.
constexpr bool supply_is_drink(SUPPLY_ID id) {
    return id == SUPPLY_FORTIFYING || id == SUPPLY_CLEARBELL;
}

// How many of a supply can be carried.
constexpr uint8_t supply_limit(SUPPLY_ID id) {
    return supply_is_drink(id) ? DRINK_LIMIT : SUPPLY_LIMIT;
}

struct Supplies {
    uint8_t quantity[SUPPLY_COUNT];
};

static_assert(sizeof(Supplies) == SUPPLY_COUNT);

struct Party;

constexpr bool supply_valid(SUPPLY_ID id) {
    return id < SUPPLY_COUNT;
}

uint8_t supply_count(Supplies const& supplies, SUPPLY_ID id);
bool supplies_can_add(Supplies const& supplies, SUPPLY_ID id, uint8_t amount);
bool supplies_add(Supplies& supplies, SUPPLY_ID id, uint8_t amount);
bool supply_can_use(SUPPLY_ID id, Party const& party, uint8_t target);
bool supply_use(Supplies& supplies, Party& party, SUPPLY_ID id, uint8_t target);
void party_rest(Party& party);

#endif
