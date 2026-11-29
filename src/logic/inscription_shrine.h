#ifndef LOGIC_INSCRIPTION_SHRINE_H
#define LOGIC_INSCRIPTION_SHRINE_H

#include "map_positions.h"
#include "overlay.h"
#include "rpg.h"

// The Forgotten Inscription: a shrine to the study of old magic under the abandoned house, which a
// dresser over a trapdoor hides.
//
// Its markings show only by the light of its lantern, within SHRINE_LANTERN_REACH tiles of the
// player, and only on the overlay. A trail of them leads from the lantern's pedestal to a wall that
// opens. Across a cursed floor, they mark the one safe path; a step onto any other tile of it puts
// the player back where the floor begins. In the last chamber four seals light in the order that
// hidden inscriptions give, which opens a sealed chamber with a chest and a way back to the first.
//
// A visit keeps the lantern, the open wall and the lit seals in game.transient_bits, so leaving
// the shrine puts them back as they were. Lighting every seal sets FLAG_INSCRIPTION_SHRINE_SOLVED,
// from which the lantern, the wall, the seals and both gates follow for good.

// The transient bits of a visit to the shrine.
inline constexpr uint8_t SHRINE_BIT_LANTERN = 0; // The lantern is in hand.
inline constexpr uint8_t SHRINE_BIT_PASSAGE = 1; // The hidden wall is open.
inline constexpr uint8_t SHRINE_BIT_SEALS = 2;   // The first of the bits that count the lit seals.
inline constexpr uint8_t SHRINE_SEAL_BITS = 3;
static_assert(SHRINE_BIT_SEALS + SHRINE_SEAL_BITS <= 8, "a visit fits one byte of transient bits");

// The transient bit of a visit to the abandoned house: the dresser stands aside. The way up from
// the shrine sets it, so the traveler climbs out past the dresser that they pushed. It lies past
// the shrine's byte, so that neither place can read the other's bits as its own.
inline constexpr uint8_t ABANDONED_HOUSE_BIT_DRESSER_ASIDE = 8;

enum SHRINE_SEAL : uint8_t { SEAL_DIAMOND, SEAL_CIRCLE, SEAL_TRIANGLE, SEAL_SQUARE, SEAL_COUNT };

static_assert(SEAL_COUNT < 1 << SHRINE_SEAL_BITS, "the count of lit seals fits its bits");

// The order in which the seals light. A seal's number, which the inscriptions give, is its place
// here, counted from one.
inline constexpr SHRINE_SEAL SHRINE_ORDER[SEAL_COUNT] = {SEAL_CIRCLE, SEAL_SQUARE, SEAL_DIAMOND,
                                                         SEAL_TRIANGLE};

static_assert((uint8_t)OVERLAY_RUNE_SQUARE ==
                      (uint8_t)OVERLAY_RUNE_DIAMOND + (uint8_t)SEAL_SQUARE &&
                  (uint8_t)OVERLAY_RUNE_FOUR == (uint8_t)OVERLAY_RUNE_ONE + SEAL_COUNT - 1,
              "symbol frames follow the seals, and number frames count up");

// The place of a seal in the order, from zero.
constexpr uint8_t shrine_seal_place(SHRINE_SEAL seal) {
    uint8_t place = 0;
    while(place < SEAL_COUNT && SHRINE_ORDER[place] != seal)
        ++place;
    return place;
}

static_assert(shrine_seal_place(SEAL_DIAMOND) < SEAL_COUNT &&
                  shrine_seal_place(SEAL_CIRCLE) < SEAL_COUNT &&
                  shrine_seal_place(SEAL_TRIANGLE) < SEAL_COUNT &&
                  shrine_seal_place(SEAL_SQUARE) < SEAL_COUNT,
              "every seal has a place in the order");

// How far the lantern reveals, in tiles along both axes together.
inline constexpr uint8_t SHRINE_LANTERN_REACH = 2;

// Whether the lantern's light shows a tile to a traveler who stands on (x, y).
constexpr bool shrine_lantern_reaches(TilePos pos, uint8_t x, uint8_t y) {
    uint8_t across = (uint8_t)(pos.x - x + SHRINE_LANTERN_REACH);
    uint8_t down = (uint8_t)(pos.y - y + SHRINE_LANTERN_REACH);
    if(across > 2 * SHRINE_LANTERN_REACH || down > 2 * SHRINE_LANTERN_REACH)
        return false;
    int8_t dx = (int8_t)(across - SHRINE_LANTERN_REACH), dy = (int8_t)(down - SHRINE_LANTERN_REACH);
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) <= SHRINE_LANTERN_REACH;
}

// The safe way across the cursed floor, one tile after another from the south side to the north.
inline constexpr TilePos SHRINE_PATH[] = {
    positions::InscriptionShrinePathA, positions::InscriptionShrinePathB,
    positions::InscriptionShrinePathC, positions::InscriptionShrinePathD,
    positions::InscriptionShrinePathE, positions::InscriptionShrinePathF,
    positions::InscriptionShrinePathG, positions::InscriptionShrinePathH,
    positions::InscriptionShrinePathI, positions::InscriptionShrinePathJ,
};

inline constexpr TileRegion SHRINE_CURSED_FLOOR = positions::InscriptionShrineCursedFloorRegion;

// Whether the path crosses the whole floor in steps between tiles that share a side.
constexpr bool shrine_path_crosses() {
    constexpr TileRegion floor = SHRINE_CURSED_FLOOR;
    unsigned const count = sizeof(SHRINE_PATH) / sizeof(SHRINE_PATH[0]);
    for(unsigned i = 0; i < count; ++i) {
        if(!floor.contains(SHRINE_PATH[i]))
            return false;
        if(i) {
            int dx = SHRINE_PATH[i].x - SHRINE_PATH[i - 1].x;
            int dy = SHRINE_PATH[i].y - SHRINE_PATH[i - 1].y;
            if(dx * dx + dy * dy != 1)
                return false;
        }
    }
    return SHRINE_PATH[0].y == floor.origin.y + floor.height - 1 &&
           SHRINE_PATH[count - 1].y == floor.origin.y;
}

static_assert(shrine_path_crosses(), "the safe path leads across the cursed floor");

constexpr bool shrine_floor_safe(TilePos pos) {
    for(TilePos step : SHRINE_PATH)
        if(step == pos)
            return true;
    return false;
}

inline bool shrine_solved() {
    return game.get_flag(FLAG_INSCRIPTION_SHRINE_SOLVED);
}

inline bool shrine_lantern_held() {
    return shrine_solved() || game.transient_bits.get_flag(SHRINE_BIT_LANTERN);
}

inline bool shrine_passage_open() {
    return shrine_solved() || game.transient_bits.get_flag(SHRINE_BIT_PASSAGE);
}

// Whether the seal at `place` in the order is lit.
inline bool shrine_seal_lit(uint8_t place) {
    return shrine_solved() ||
           place < game.transient_bits.read_bits(SHRINE_BIT_SEALS, SHRINE_SEAL_BITS);
}

// Takes the lantern from its pedestal, for the rest of the visit.
void shrine_take_lantern();
// Opens the hidden wall, for the rest of the visit.
void shrine_open_passage();
// A touch on the unlit seal at `place` in the order: the next one lights, and any other puts them
// all out. The last one solves the shrine.
void shrine_touch_seal(uint8_t place);
// One frame of the cursed floor, for the part of it that `part` covers. A step onto a tile of the
// part that the path does not cross flashes and puts the traveler back.
void shrine_floor_step(TileRegion part);
// The traveler climbed out of the shrine: the dresser upstairs stands aside for this visit.
void shrine_left();
// Pushes the dresser off the abandoned house's trapdoor, which only a push from its west can do.
void abandoned_house_push_dresser();

#endif
