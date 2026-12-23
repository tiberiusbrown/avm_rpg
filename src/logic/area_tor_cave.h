#ifndef LOGIC_AREA_TOR_CAVE_H
#define LOGIC_AREA_TOR_CAVE_H

#include "area_ids.h"
#include "dialog.h"
#include "mechanisms.h"
#include "unbeatable.h"

// The wind cave in the Tor, another of Sir Bertram's victories (quests/unbeatable.h). A plate and a
// gate join the jets on its board (march_board.h), and a brute eats off his shield beyond it.
// The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_TOR_CAVE> {
    static constexpr Passage TABLE[] = {
        {positions::TorCaveEntrance, positions::TorCaveExit, -1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_TOR_CAVE> = positions::TorCaveExit;

template <> struct AreaMessages<AREA_TOR_CAVE> {
    static constexpr Message TABLE[] = {
        {positions::TorCaveNote, dialog::unbeatable::note_tor()},
    };
};

} // namespace handler_impl

#endif
