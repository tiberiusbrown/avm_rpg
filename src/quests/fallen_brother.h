#pragma once

#include "dialog.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

void fallen_oswin();
void fallen_matthias();
void fallen_anselm();

template <> struct Quest<QUEST_FALLEN_BROTHER> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_FALLEN_REPORTED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_RUBBINGS_REPORTED) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::fallen_brother::title();
    }

    static auto summary() {
        if(!game.get_flag(FLAG_FALLEN_OSWIN))
            return dialog::fallen_brother::summary_request();
        if(game.get_flag(FLAG_FALLEN_REPORTED))
            return dialog::fallen_brother::summary_done();
        if(game.get_flag(FLAG_FALLEN_NOTEBOOK))
            return dialog::fallen_brother::summary_book();
        if(game.get_flag(FLAG_FALLEN_STAIR))
            return dialog::fallen_brother::summary_cellar();
        return game.get_flag(FLAG_FALLEN_CLUE) ? dialog::fallen_brother::summary_stair()
                                               : dialog::fallen_brother::summary_start();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(!game.get_flag(FLAG_FALLEN_OSWIN))
            return dialog::fallen_brother::request();
        if(!game.get_flag(FLAG_FALLEN_CLUE))
            return dialog::fallen_brother::pews();
        if(!game.get_flag(FLAG_FALLEN_STAIR))
            return dialog::fallen_brother::scratches();
        if(game.get_flag(FLAG_FALLEN_NOTEBOOK))
            return dialog::fallen_brother::report();
        return game.get_flag(FLAG_FALLEN_LIT) ? dialog::fallen_brother::desk()
                                              : dialog::fallen_brother::mirrors();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(status() != QUEST_ACTIVE)
            return false;
        if(!game.get_flag(FLAG_FALLEN_OSWIN))
            return quest_actor_marker<OswinChurchDoor>(NPC_OSWIN, area, out);
        if(!game.get_flag(FLAG_FALLEN_CLUE))
            return quest_fixed_marker<ChurchDoor>(area, out) ||
                   quest_actor_marker<MatthiasPews>(NPC_MATTHIAS, area, out);
        if(game.get_flag(FLAG_FALLEN_NOTEBOOK))
            return quest_fixed_marker<ScriptoriumDoor>(area, out) ||
                   quest_actor_marker<AnselmDesk>(NPC_ANSELM, area, out);
        if(game.get_flag(FLAG_FALLEN_STAIR) && area == MalrecCellarDesk.area)
            return quest_fixed_marker<MalrecCellarDesk>(area, out);
        return quest_fixed_marker<DormitoryDoor>(area, out) ||
               quest_fixed_marker<DormitoryStair>(area, out);
    }

    static bool consistent() {
        return quest_follows(FLAG_FALLEN_OSWIN, FLAG_RUBBINGS_REPORTED) &&
               quest_follows(FLAG_FALLEN_CLUE, FLAG_FALLEN_OSWIN) &&
               quest_follows(FLAG_FALLEN_STAIR, FLAG_FALLEN_CLUE) &&
               quest_follows(FLAG_FALLEN_LIT, FLAG_FALLEN_STAIR) &&
               quest_follows(FLAG_FALLEN_NOTEBOOK, FLAG_FALLEN_LIT) &&
               quest_follows(FLAG_FALLEN_REPORTED, FLAG_FALLEN_NOTEBOOK) &&
               (game.get_flag(FLAG_FALLEN_NOTEBOOK) ||
                (!party_contains(NPC_MATTHIAS) &&
                 !game.flags.read_bits(FLAG_MATTHIAS_RECORD_FIRST, COMPANION_RECORD_BITS)));
    }
};
