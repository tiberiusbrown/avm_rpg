#ifndef SAVE_AREAS_H
#define SAVE_AREAS_H

#include "area_ids.h"
#include "rpg.h"

// Where the game can be saved: outdoors, in friendly interiors, and between ritual battles. The pause menu offers no Save
// anywhere else, so an attempt at a puzzle dungeon always starts from a save made outside it. A new
// area has no saving until it is listed here.
constexpr bool area_allows_saving(uint8_t area) {
    return area == AREA_OUTDOOR || area == AREA_VILLAGE_INTERIORS || area == AREA_WATCHTOWER ||
           area == AREA_BARN || area == AREA_ABBEY_INTERIORS || area == AREA_STONEHAVEN_INTERIORS ||
           area == AREA_STONEHAVEN_FORTRESS || area == AREA_RITUAL;
}

// Manual actors exist only in live scenes. The save writes the live pool directly.
inline bool scene_allows_saving() {
    if(!area_allows_saving(game.area))
        return false;
    for(auto const& actor : game.npcs.actors) {
        if(!actor.id)
            break;
        if(actor.id >= NPC_MANUAL_FIRST)
            return false;
    }
    return true;
}

// Hide story-locked items and Save when the scene cannot be saved.
inline uint16_t hidden_menu_items() {
    uint16_t const save = scene_allows_saving() ? 0 : 1u << PAUSE_SAVE;
    return (uint16_t)(story_locked_menu_items() | save);
}

#endif
