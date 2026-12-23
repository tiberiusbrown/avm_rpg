#ifndef LOGIC_AREA_TARN_CAVE_H
#define LOGIC_AREA_TARN_CAVE_H

#include "area_ids.h"
#include "dialog.h"
#include "mechanisms.h"
#include "unbeatable.h"

// The cave under the reeds of the Tarn, the first of Sir Bertram's victories (quests/unbeatable.h).
// Its board (march_board.h) teaches the marching orders, and three slimes live beyond it with his
// helmet.
// The game saves nowhere in it, as in every puzzle dungeon.

namespace handler_impl {

template <> struct AreaPassages<AREA_TARN_CAVE> {
    static constexpr Passage TABLE[] = {
        {positions::TarnCaveEntrance, positions::TarnCaveExit, 1},
    };
};

template <> inline constexpr TilePos AREA_EXIT<AREA_TARN_CAVE> = positions::TarnCaveExit;

template <> struct AreaMessages<AREA_TARN_CAVE> {
    static constexpr Message TABLE[] = {
        {positions::TarnCaveNote, dialog::unbeatable::note_tarn()},
    };
};

} // namespace handler_impl

#endif
