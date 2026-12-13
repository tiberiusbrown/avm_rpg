#pragma once

#include "dialog.h"
#include "logic/madness.h"
#include "map_positions.h"
#include "quests/quest_markers.h"

template <> struct Quest<QUEST_MADNESS> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_PIE))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_EDDA_PLAN) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::madness::title();
    }

    static char const PROGMEM* summary() {
        if(game.get_flag(FLAG_PIE))
            return dialog::madness::done();
        if(game.get_flag(FLAG_CIRCLE_BROKEN))
            return dialog::madness::home();
        if(game.get_flag(FLAG_DRAGON_BEATEN))
            return dialog::madness::break_it();
        if(game.get_flag(FLAG_MALREC_BEATEN))
            return dialog::madness::last();
        if(game.get_flag(FLAG_SECOND_SUMMONS))
            return dialog::madness::duel();
        if(game.get_flag(FLAG_FIRST_SUMMONS))
            return dialog::madness::more();
        if(game.get_flag(FLAG_CELLS_CLEAR))
            return dialog::madness::chamber();
        if(game.get_flag(FLAG_BANQUET_CLEAR))
            return dialog::madness::cells();
        if(madness::open())
            return dialog::madness::dinner();
        return game.get_flag(FLAG_VENLOR_OPEN) ? dialog::madness::idols()
                                               : dialog::madness::journey();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_CIRCLE_BROKEN))
            return dialog::madness::return_home();
        if(game.area != AREA_VENLOR && game.area != AREA_RITUAL)
            return dialog::madness::enter();
        if(game.get_flag(FLAG_DRAGON_BEATEN))
            return dialog::madness::smash();
        if(game.get_flag(FLAG_MALREC_BEATEN))
            return dialog::madness::beast();
        if(game.get_flag(FLAG_SECOND_SUMMONS))
            return dialog::madness::wizard();
        if(game.get_flag(FLAG_FIRST_SUMMONS))
            return dialog::madness::second();
        if(game.get_flag(FLAG_CELLS_CLEAR))
            return dialog::madness::confront();
        if(game.get_flag(FLAG_BANQUET_CLEAR))
            return dialog::madness::escapees();
        return madness::open() ? dialog::madness::feast() : dialog::madness::turn();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(status() != QUEST_ACTIVE)
            return false;
        if(game.get_flag(FLAG_CIRCLE_BROKEN)) {
            if(area == AREA_VILLAGE_INTERIORS)
                return quest_actor_marker<ElizaAtAlden>(NPC_ELIZA, area, out);
            return quest_fixed_marker<AldenDoor>(area, out);
        }
        if(area == AREA_RITUAL)
            return quest_fixed_marker<RitualCircle>(area, out);
        if(area != AREA_VENLOR)
            return quest_fixed_marker<VenlorDoor>(area, out);
        if(!madness::aligned(FLAG_SOUTH_IDOL))
            return quest_fixed_marker<SouthIdol>(area, out);
        if(!madness::aligned(FLAG_WEST_IDOL))
            return quest_fixed_marker<WestIdol>(area, out);
        if(!madness::aligned(FLAG_EAST_IDOL))
            return quest_fixed_marker<EastIdol>(area, out);
        if(!game.get_flag(FLAG_BANQUET_CLEAR))
            return quest_actor_marker<BanquetRats>((NPC_ID)(NPC_ENEMY_FIRST + BANQUET_SPAWN), area,
                                                   out);
        if(!game.get_flag(FLAG_CELLS_CLEAR))
            return quest_actor_marker<LooseMonsters>((NPC_ID)(NPC_ENEMY_FIRST + BANQUET_SPAWN + 1),
                                                     area, out);
        return quest_fixed_marker<RitualDoor>(area, out);
    }

    static bool consistent() {
        return quest_follows(FLAG_VENLOR_OPEN, FLAG_EDDA_PLAN) &&
               (!game.flags.read_bits(FLAG_WEST_IDOL, 6) || game.get_flag(FLAG_VENLOR_OPEN)) &&
               (!game.get_flag(FLAG_BANQUET_CLEAR) || madness::open()) &&
               (!game.get_flag(FLAG_ROYAL_CHEST) || madness::open()) &&
               quest_follows(FLAG_CELLS_CLEAR, FLAG_BANQUET_CLEAR) &&
               quest_follows(FLAG_FIRST_SUMMONS, FLAG_CELLS_CLEAR) &&
               quest_follows(FLAG_SECOND_SUMMONS, FLAG_FIRST_SUMMONS) &&
               quest_follows(FLAG_MALREC_BEATEN, FLAG_SECOND_SUMMONS) &&
               quest_follows(FLAG_DRAGON_BEATEN, FLAG_MALREC_BEATEN) &&
               quest_follows(FLAG_CIRCLE_BROKEN, FLAG_DRAGON_BEATEN) &&
               quest_follows(FLAG_ABBEY_CUSTODY, FLAG_CIRCLE_BROKEN) &&
               quest_follows(FLAG_PIE, FLAG_CIRCLE_BROKEN);
    }
};
