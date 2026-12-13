#pragma once

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

inline bool storeroom_clear() {
    return game.get_flag(enemy_defeated_flag_at(UNDERCROFT_RAT_SPAWN)) &&
           game.get_flag(enemy_defeated_flag_at(UNDERCROFT_GHOST_SPAWN));
}

template <> struct Quest<QUEST_BENEATH_STONEHAVEN> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_SEAL_MAP_READ))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_FALLEN_REPORTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::beneath_stonehaven::title();
    }

    static auto summary() {
        if(!game.get_flag(FLAG_ARCHIVE_OPEN))
            return dialog::beneath_stonehaven::summary_request();
        if(game.get_flag(FLAG_SEAL_MAP_READ))
            return dialog::beneath_stonehaven::done();
        if(game.get_flag(FLAG_SEAL_MAP))
            return dialog::beneath_stonehaven::carrying();
        if(game.get_flag(FLAG_UNDERCROFT_KEY))
            return dialog::beneath_stonehaven::below();
        if(game.get_flag(FLAG_ARCHIVE_RECEIPT))
            return dialog::beneath_stonehaven::missing();
        return dialog::beneath_stonehaven::start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(!game.get_flag(FLAG_ARCHIVE_OPEN))
            return dialog::beneath_stonehaven::ask_edda();
        if(!game.get_flag(FLAG_ARCHIVE_RECEIPT))
            return dialog::beneath_stonehaven::vault();
        if(!game.get_flag(FLAG_UNDERCROFT_KEY))
            return dialog::beneath_stonehaven::office();
        if(game.get_flag(FLAG_SEAL_MAP))
            return dialog::beneath_stonehaven::return_map();
        if(game.area != positions::UndercroftExit.area)
            return dialog::beneath_stonehaven::armory();
        if(!game.get_flag(FLAG_NORTH_GATE_WEDGED))
            return dialog::beneath_stonehaven::gates();
        return storeroom_clear() ? dialog::beneath_stonehaven::recover()
                                 : dialog::beneath_stonehaven::creatures();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(status() != QUEST_ACTIVE)
            return false;
        if(!game.get_flag(FLAG_ARCHIVE_OPEN) || game.get_flag(FLAG_SEAL_MAP))
            return quest_fixed_marker<ArchiveDoor>(area, out) ||
                   quest_actor_marker<EddaTable>(NPC_EDDA, area, out);
        // The vault door itself lies on the wall, outside the Archive's floor region.
        constexpr TilePos approach{ArchiveVaultDoor.area, ArchiveVaultDoor.x,
                                   ArchiveVaultDoor.y + 1};
        if(!game.get_flag(FLAG_ARCHIVE_RECEIPT))
            return quest_fixed_marker<ArchiveDoor>(area, out) ||
                   quest_fixed_marker<approach>(area, out) ||
                   quest_fixed_marker<ArchiveVaultCase>(area, out);
        if(!game.get_flag(FLAG_UNDERCROFT_KEY))
            return quest_fixed_marker<TollkeeperDoor>(area, out) ||
                   quest_actor_marker<IvenOffice>(NPC_IVEN, area, out);
        if(area != UndercroftExit.area)
            return quest_fixed_marker<KeepDoor>(area, out) ||
                   quest_fixed_marker<UndercroftDoor>(area, out);
        if(!game.get_flag(FLAG_SOUTH_GATE_WEDGED))
            return quest_fixed_marker<UndercroftSouthStone>(area, out);
        if(!game.get_flag(FLAG_NORTH_GATE_WEDGED))
            return quest_fixed_marker<UndercroftNorthStone>(area, out);
        if(!game.get_flag(enemy_defeated_flag_at(UNDERCROFT_RAT_SPAWN)))
            return quest_fixed_marker<UndercroftRat>(area, out);
        if(!storeroom_clear())
            return quest_fixed_marker<UndercroftGhost>(area, out);
        return quest_fixed_marker<UndercroftCase>(area, out);
    }

    static bool consistent() {
        return quest_follows(FLAG_ARCHIVE_OPEN, FLAG_FALLEN_REPORTED) &&
               quest_follows(FLAG_ARCHIVE_RECEIPT, FLAG_ARCHIVE_OPEN) &&
               quest_follows(FLAG_UNDERCROFT_KEY, FLAG_ARCHIVE_RECEIPT) &&
               quest_follows(FLAG_SOUTH_GATE_WEDGED, FLAG_UNDERCROFT_KEY) &&
               quest_follows(FLAG_NORTH_GATE_WEDGED, FLAG_SOUTH_GATE_WEDGED) &&
               quest_follows(enemy_defeated_flag_at(UNDERCROFT_RAT_SPAWN),
                             FLAG_NORTH_GATE_WEDGED) &&
               quest_follows(enemy_defeated_flag_at(UNDERCROFT_GHOST_SPAWN),
                             FLAG_NORTH_GATE_WEDGED) &&
               (!game.get_flag(FLAG_SEAL_MAP) || storeroom_clear()) &&
               quest_follows(FLAG_SEAL_MAP_READ, FLAG_SEAL_MAP);
    }
};
