#ifndef LOGIC_VILLAGE_SERVICES_H
#define LOGIC_VILLAGE_SERVICES_H

#include "rpg.h"

// The shop and the inn of the village, and the few words of its residents and the abbey's brothers.
//
// The shop opens from its keeper or its counter. The inn lets one room at a time:
// FLAG_INN_ROOM_RESERVED is set by paying for it and cleared by sleeping in its bed, which heals
// the party.

inline constexpr uint8_t INN_ROOM_PRICE = 10;
// Once Eliza's rat is reported gone, Maren sells her soft bandages once, at this price. The
// traveler who owns them is not asked again, and one who refuses or is short is asked next time.
inline constexpr uint8_t BANDAGES_PRICE = 18;

// Dunn sells his road boots once, for about what he paid, to a traveler who has none
// (quests/moon_hunt.cpp).
inline constexpr uint8_t BOOTS_PRICE = 48;
// Tessa sells her old work coat once, for about what it cost her, to a traveler who has not bought
// it (quests/briar_queen.cpp).
inline constexpr uint8_t THORNMAIL_PRICE = 48;
// Alys makes a pendant of willow and honey-wax once Wilfrid has the infirmary, for a traveler who
// has not bought one (quests/bell_of_the_dead.cpp).
inline constexpr uint8_t PENDANT_PRICE = 60;
// Ulf sells a mail shirt of the cold iron that was left over, to a traveler who has not bought it
// (quests/cold_iron.cpp).
inline constexpr uint8_t IRON_MAIL_PRICE = 54;

// Each follow-up lasts for the visit to its own area.
inline constexpr uint8_t INN_BIT_MENDING_BOX = 0;
// Hugh has told the traveler of the spare place at Gilbert's table, in the refectory and kitchen.
inline constexpr uint8_t ABBEY_BIT_COOKS = 0;
// The traveler has lifted the muddy pillow in the guest house, and Fabian has a word to say of it.
inline constexpr uint8_t ABBEY_BIT_PILLOW = 1;
inline constexpr uint8_t OUTDOOR_BIT_CROOKED_CART = 0;
// Dunn has called out from his wagon on this visit (south_road.h).
inline constexpr uint8_t OUTDOOR_BIT_MOON_SHOUT = 1;
// The traveler walked into one of the wolves at the wagon, so the fight ends the quest too.
inline constexpr uint8_t OUTDOOR_BIT_MOON_RUN_IN = 2;
// Isolde has found the stop that the carriers' board does not name, in Stonehaven's interiors.
inline constexpr uint8_t CARRIERS_BIT_UNMARKED_STOP = 0;

namespace crossing {
void bram();
void rook();
void edda();
} // namespace crossing

// The shopkeeper greets the traveler, offers the bandages when they are due, and the shop opens.
void shop_serve();
// The apothecary of Stonehaven greets the traveler, and her shop opens with a stock of its own.
void apothecary_serve();
// The brother of the abbey's workshop greets the traveler, and his table opens with a stock of its
// own.
void workshop_serve();
// The innkeeper offers a room for INN_ROOM_PRICE, or shows the way to the one already paid for.
void inn_serve();
// The bed of the free room. A paid room is slept in: the party is healed and must pay again.
void inn_rest();
void stonehaven_inn_serve();
void stonehaven_inn_rest();
void alden_sleep();
void guest_sleep();
// The bed of a room that a guest has.
void inn_taken_bed_line();
// The pause of a night's rest, here and elsewhere: the world fades to black, holds, and fades back
// in.
void rest_overnight();
// A word from a guest of the inn, a villager or a brother of the abbey.
void village_talk(NPC_ID id);

#endif
