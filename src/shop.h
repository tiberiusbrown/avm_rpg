#ifndef SHOP_H
#define SHOP_H

#include "supplies.h"

enum SHOP_RESULT : uint8_t {
    SHOP_SUCCESS,
    SHOP_NOT_ENOUGH_GOLD,
    SHOP_STACK_FULL,
    SHOP_INVALID_ITEM
};

// The supplies that a shop sells, one bit for each SUPPLY_ID. The general store sells the four
// ordinary supplies, and never the drinks. The apothecary of Stonehaven keeps only the supplies
// that mend and revive, and the Fortifying Draught once The Chains Below is done. The abbey's
// workshop sells the supplies that bring back a special attack, and Clearbell Tea once the
// traveler has seen the knight's bell or the mirror (docs/game_logic.md section 4.4).
inline constexpr uint8_t SHOP_STOCK_GENERAL = (1 << SUPPLY_FORTIFYING) - 1;
inline constexpr uint8_t SHOP_STOCK_APOTHECARY = 1 << SUPPLY_POTION | 1 << SUPPLY_REVIVE;
inline constexpr uint8_t SHOP_STOCK_WORKSHOP = 1 << SUPPLY_ETHER;
inline constexpr uint8_t SHOP_STOCK_FORTIFYING = 1 << SUPPLY_FORTIFYING;
inline constexpr uint8_t SHOP_STOCK_CLEARBELL = 1 << SUPPLY_CLEARBELL;
static_assert((SHOP_STOCK_GENERAL | SHOP_STOCK_FORTIFYING | SHOP_STOCK_CLEARBELL) ==
              (1 << SUPPLY_COUNT) - 1);

uint8_t shop_price(SUPPLY_ID item);
SHOP_RESULT shop_can_buy(uint16_t gold, Supplies const& supplies, SUPPLY_ID item);
SHOP_RESULT shop_buy(uint16_t& gold, Supplies& supplies, SUPPLY_ID item);

#endif
