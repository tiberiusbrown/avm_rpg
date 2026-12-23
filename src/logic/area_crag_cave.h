#ifndef LOGIC_AREA_CRAG_CAVE_H
#define LOGIC_AREA_CRAG_CAVE_H

#include "area_ids.h"
#include "dialog.h"
#include "mechanisms.h"
#include "unbeatable.h"

// The web cave in the Crag, another of Sir Bertram's victories (quests/unbeatable.h). He breaks the
// webs on its board (march_board.h) by marching into them, and giant spiders keep his sword.
// The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_CRAG_CAVE> {
    static constexpr Passage TABLE[] = {
        {positions::CragCaveEntrance, positions::CragCaveExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_CRAG_CAVE> = positions::CragCaveExit;

template <> struct AreaMessages<AREA_CRAG_CAVE> {
    static constexpr Message TABLE[] = {
        {positions::CragCaveNote, dialog::unbeatable::note_crag()},
    };
};

} // namespace handler_impl

#endif
