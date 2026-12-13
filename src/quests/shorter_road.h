#pragma once

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

namespace bridge {

inline constexpr FLAG BEETLES = enemy_defeated_flag_at(TIMBER_BEETLES_SPAWN);

inline uint8_t pushes(bool north) {
    return game.flags.read_bits(north ? FLAG_NORTH_RUNNER : FLAG_SOUTH_RUNNER, 2);
}

inline bool aligned() {
    return pushes(true) == 2 && pushes(false) == 2;
}

inline uint8_t length() {
    return game.flags.read_bits(FLAG_DECK_LENGTH, 2);
}

inline bool open() {
    return game.get_flag(FLAG_BRIDGE_BUILT);
}

inline bool working() {
    return game.get_flag(FLAG_SEAL_MAP_READ) && !open();
}

void tamsin();
void bell();
void roll(bool north);
void reset();
void loop();
void haul();

} // namespace bridge

template <> struct Quest<QUEST_SHORTER_ROAD> {
    static QUEST_STATUS status() {
        if(bridge::open())
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_SEAL_MAP_READ) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::shorter_road::title();
    }

    static auto summary() {
        if(bridge::open())
            return dialog::shorter_road::done();
        if(bridge::length() == 3)
            return dialog::shorter_road::across();
        if(game.get_flag(FLAG_LINE_LOOPED))
            return dialog::shorter_road::hauling();
        if(game.get_flag(FLAG_HAULING_LINE))
            return dialog::shorter_road::line();
        if(bridge::aligned())
            return dialog::shorter_road::ready();
        if(!game.get_flag(FLAG_BRIDGE_ACCEPTED))
            return dialog::shorter_road::offer();
        return game.get_flag(bridge::BEETLES) ? dialog::shorter_road::yard()
                                              : dialog::shorter_road::timber();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(bridge::length() == 3)
            return dialog::shorter_road::finish();
        if(game.get_flag(FLAG_LINE_LOOPED))
            return dialog::shorter_road::pull();
        if(game.get_flag(FLAG_HAULING_LINE))
            return dialog::shorter_road::post();
        if(bridge::aligned())
            return dialog::shorter_road::boat();
        if(!game.get_flag(FLAG_BRIDGE_ACCEPTED))
            return dialog::shorter_road::find();
        return game.get_flag(bridge::BEETLES) ? dialog::shorter_road::push()
                                              : dialog::shorter_road::clear();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(status() != QUEST_ACTIVE || area != AREA_OUTDOOR)
            return false;
        if(bridge::length() == 3)
            return quest_actor_marker<TamsinWest>(NPC_TAMSIN, area, out);
        bool const west =
            game.area == AREA_OUTDOOR && game.player.x < BridgeDeckRegion.origin.x * TILE;
        if(west && !game.get_flag(FLAG_HAULING_LINE))
            return quest_fixed_marker<WorkBell>(area, out);
        if(west)
            return game.get_flag(FLAG_LINE_LOOPED) ? quest_fixed_marker<Windlass>(area, out)
                                                   : quest_fixed_marker<LinePost>(area, out);
        if(!game.get_flag(FLAG_BRIDGE_ACCEPTED) || bridge::aligned())
            return quest_actor_marker<TamsinYard>(NPC_TAMSIN, area, out);
        if(!game.get_flag(bridge::BEETLES))
            return quest_fixed_marker<TimberBeetles>(area, out);
        bool const north = bridge::pushes(true) != 2;
        out = north ? NorthRunnerRegion.origin : SouthRunnerRegion.origin;
        out.y += north ? bridge::pushes(true) : 2 - bridge::pushes(false);
        return true;
    }

    static bool consistent() {
        if(bridge::pushes(true) > 2 || bridge::pushes(false) > 2)
            return false;
        if((bridge::pushes(true) || bridge::pushes(false)) &&
           (!game.get_flag(FLAG_BRIDGE_ACCEPTED) || !game.get_flag(bridge::BEETLES)))
            return false;
        return quest_follows(FLAG_BRIDGE_ACCEPTED, FLAG_SEAL_MAP_READ) &&
               quest_follows(bridge::BEETLES, FLAG_SEAL_MAP_READ) &&
               quest_follows(FLAG_PUNT_RETURN, FLAG_BRIDGE_ACCEPTED) &&
               (!bridge::open() || !game.get_flag(FLAG_PUNT_RETURN)) &&
               (!game.get_flag(FLAG_HAULING_LINE) || bridge::aligned()) &&
               quest_follows(FLAG_LINE_LOOPED, FLAG_HAULING_LINE) &&
               (!bridge::length() || game.get_flag(FLAG_LINE_LOOPED)) &&
               (!bridge::open() || bridge::length() == 3) &&
               (bridge::open() ||
                (!party_contains(NPC_TAMSIN) &&
                 !game.flags.read_bits(FLAG_TAMSIN_RECORD_FIRST, COMPANION_RECORD_BITS)));
    }
};
