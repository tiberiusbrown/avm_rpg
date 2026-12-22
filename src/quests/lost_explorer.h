#ifndef QUEST_LOST_EXPLORER_H
#define QUEST_LOST_EXPLORER_H

#include "dialog.h"
#include "logic/area_sunken_hall.h"
#include "logic/story.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

// Nessa, pacing outside the barn, asks the traveler to find their friend Jory, who went exploring
// south of the river, and hands over Jory's spare key to the gate of the sunken hall. A traveler
// who finds the hall first reads Jory's note beside that gate, which starts the quest and sends
// them to Nessa for the key. Once the traveler has been south and back with Garrick, Nessa waits
// just inside the village by the bridge and calls out to ask. Jory is shut in a cell of the sunken
// hall (logic/area_sunken_hall.h). Once the traveler opens it, Jory walks out, thanks them, and
// offers to join; declined, Jory goes home and can be recruited there. The quest completes when
// Nessa hears of it. lost_explorer.cpp plays the story, and assets/dialog/lost_explorer.md holds
// the words. The two scenes that need no conversation to start run from map handlers
// (logic/story.h), so exploration does nothing for them anywhere else.

// A conversation with `id`. Returns whether the quest had something to say.
bool lost_explorer_talk(NPC_ID id);

template <> struct Quest<QUEST_LOST_EXPLORER> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_EXPLORER_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_EXPLORER_STARTED) || game.get_flag(FLAG_EXPLORER_NOTE)
                   ? QUEST_ACTIVE
                   : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::lost_explorer::title();
    }

    static auto summary() {
        if(game.get_flag(FLAG_EXPLORER_REPORTED))
            return dialog::lost_explorer::summary_done();
        if(game.get_flag(FLAG_EXPLORER_THANKED))
            return dialog::lost_explorer::summary_found();
        if(game.get_flag(FLAG_EXPLORER_FREED))
            return dialog::lost_explorer::summary_freed();
        if(game.get_flag(FLAG_EXPLORER_STARTED))
            return dialog::lost_explorer::summary_start();
        return dialog::lost_explorer::summary_note();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_EXPLORER_THANKED))
            return dialog::lost_explorer::objective_report();
        if(!game.get_flag(FLAG_EXPLORER_STARTED))
            return dialog::lost_explorer::objective_key();
        return game.get_flag(FLAG_EXPLORER_FREED) ? dialog::lost_explorer::objective_speak()
                                                  : dialog::lost_explorer::objective_find();
    }

    // Outdoors the marker names Nessa while the key or the news is hers to have, and otherwise the
    // way down. In the hall it names what stands between the traveler and Jory: the gate, the
    // seals, the spiders, the light, the plates, and then Jory.
    static bool marker(uint8_t area, TilePos& out) {
        if(game.get_flag(FLAG_EXPLORER_THANKED) || !game.get_flag(FLAG_EXPLORER_STARTED))
            return nessa_waiting_by_road()
                       ? quest_actor_marker<positions::NessaByRoad>(NPC_NESSA, area, out)
                       : quest_actor_marker<positions::NessaPost>(NPC_NESSA, area, out);
        if(area != positions::JoryCell.area)
            return quest_fixed_marker<positions::SunkenHallEntrance>(area, out);
        if(game.get_flag(FLAG_EXPLORER_FREED))
            return quest_actor_marker<positions::JoryCell>(NPC_JORY, area, out);
        if(!game.get_flag(FLAG_EXPLORER_GATE) && !game.get_flag(FLAG_SUNKEN_BLOCKS_SOLVED))
            return quest_fixed_marker<positions::SunkenKeyGate>(area, out);
        if(!game.get_flag(FLAG_SUNKEN_BLOCKS_SOLVED))
            return quest_fixed_marker<positions::SunkenSealsRegion.origin>(area, out);
        if(!sunken_spiders_beaten())
            return quest_actor_marker<positions::SunkenSpiderWest>(
                (NPC_ID)(NPC_ENEMY_FIRST + SUNKEN_SPIDER_WEST_SPAWN), area, out);
        if(!game.get_flag(FLAG_SUNKEN_LIGHT_SOLVED))
            return quest_fixed_marker<positions::SunkenLightSource>(area, out);
        return quest_fixed_marker<positions::SunkenInscription>(area, out);
    }

    static void start() {
        game.set_flag(FLAG_EXPLORER_STARTED);
    }

    static bool consistent() {
        return quest_follows(FLAG_EXPLORER_GATE, FLAG_EXPLORER_STARTED) &&
               quest_follows(FLAG_SUNKEN_BLOCKS_SOLVED, FLAG_EXPLORER_STARTED) &&
               quest_follows(FLAG_SUNKEN_LIGHT_SOLVED, FLAG_SUNKEN_BLOCKS_SOLVED) &&
               quest_follows(FLAG_EXPLORER_FREED, FLAG_SUNKEN_LIGHT_SOLVED) &&
               quest_follows(FLAG_EXPLORER_THANKED, FLAG_EXPLORER_FREED) &&
               quest_follows(FLAG_EXPLORER_REPORTED, FLAG_EXPLORER_THANKED) &&
               quest_follows(FLAG_SUNKEN_CHEST_LOOTED, FLAG_EXPLORER_FREED);
    }
};

#endif
