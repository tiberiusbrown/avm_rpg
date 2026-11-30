#ifndef SAVE_AREAS_H
#define SAVE_AREAS_H

#include "area_ids.h"
#include "rpg.h"

// Where the game can be saved: outdoors and in friendly interiors. The pause menu offers no Save
// anywhere else, so an attempt at a puzzle dungeon always starts from a save made outside it. A new
// area has no saving until it is listed here.
constexpr bool area_allows_saving(uint8_t area) {
    return area == AREA_OUTDOOR || area == AREA_VILLAGE_INTERIORS || area == AREA_WATCHTOWER;
}

// The pause items that are not offered where the player is: those that the story has yet to
// unlock, and Save in an area without saving.
inline uint16_t hidden_menu_items() {
    uint16_t const save = area_allows_saving(game.area) ? 0 : 1u << PAUSE_SAVE;
    return (uint16_t)(story_locked_menu_items() | save);
}

#endif
