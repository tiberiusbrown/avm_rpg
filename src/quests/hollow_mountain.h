#pragma once

#include "dialog.h"
#include "logic/seal.h"
#include "quests/quest_markers.h"

void venlor_key();
void warn_bram();

template <> struct Quest<QUEST_HOLLOW_MOUNTAIN> {
    static QUEST_STATUS status() {
        if(game.get_flag(FLAG_BRAM_WARNED))
            return QUEST_COMPLETED;
        return game.get_flag(FLAG_MINE_STAIR) ? QUEST_ACTIVE : QUEST_NOT_STARTED;
    }

    static auto title() {
        return dialog::hollow_mountain::title();
    }

    static char const PROGMEM* summary() {
        if(game.get_flag(FLAG_BRAM_WARNED))
            return dialog::hollow_mountain::done();
        if(game.get_flag(FLAG_VENLOR_KEY))
            return dialog::hollow_mountain::pack();
        if(game.area == AREA_SEAL_CHAMBER)
            return seal::lit_count() == 3   ? dialog::hollow_mountain::channels()
                   : seal::lit_count() == 2 ? dialog::hollow_mountain::two_left()
                                            : dialog::hollow_mountain::one_left();
        if(game.get_flag(FLAG_HOLLOW_SHORTCUT))
            return dialog::hollow_mountain::chamber();
        if(game.get_flag(FLAG_MINE_DRAINED))
            return dialog::hollow_mountain::river();
        if(game.get_flag(FLAG_TIMBER_BROKEN))
            return dialog::hollow_mountain::water();
        return game.get_flag(FLAG_MINE_POINTS) ? dialog::hollow_mountain::loaded()
                                               : dialog::hollow_mountain::rails();
    }

    static char const PROGMEM* objective() {
        if(status() != QUEST_ACTIVE)
            return nullptr;
        if(game.get_flag(FLAG_VENLOR_KEY))
            return dialog::hollow_mountain::warn();
        if(game.area == AREA_SEAL_CHAMBER)
            return seal::lit_count() == 3   ? dialog::hollow_mountain::darken_three()
                   : seal::lit_count() == 2 ? dialog::hollow_mountain::darken_two()
                                            : dialog::hollow_mountain::darken_one();
        if(game.area != AREA_HOLLOW_MOUNTAIN && game.area != AREA_SEAL_CHAMBER)
            return dialog::hollow_mountain::stairs();
        if(game.get_flag(FLAG_HOLLOW_SHORTCUT))
            return dialog::hollow_mountain::enter();
        if(game.get_flag(FLAG_MINE_DRAINED))
            return dialog::hollow_mountain::cross();
        if(game.get_flag(FLAG_TIMBER_BROKEN))
            return dialog::hollow_mountain::drain();
        return game.get_flag(FLAG_MINE_POINTS) ? dialog::hollow_mountain::release()
                                               : dialog::hollow_mountain::points();
    }

    static bool marker(uint8_t area, TilePos& out) {
        using namespace positions;
        if(status() != QUEST_ACTIVE)
            return false;
        if(game.get_flag(FLAG_VENLOR_KEY))
            return quest_actor_marker<BramBesideBridge>(NPC_BRAM, area, out);
        if(area == AREA_SEAL_CHAMBER && game.area == area) {
            out = seal::nearest();
            return true;
        }
        if(area != AREA_HOLLOW_MOUNTAIN)
            return quest_fixed_marker<MineTorch>(area, out);
        if(game.get_flag(FLAG_HOLLOW_SHORTCUT))
            return quest_fixed_marker<HollowDoor>(area, out);
        if(game.get_flag(FLAG_MINE_DRAINED))
            return quest_fixed_marker<HollowStoneE>(area, out);
        if(game.get_flag(FLAG_TIMBER_BROKEN))
            return quest_fixed_marker<HollowDrain>(area, out);
        return game.get_flag(FLAG_MINE_POINTS) ? quest_fixed_marker<HollowCart>(area, out)
                                               : quest_fixed_marker<HollowPoints>(area, out);
    }

    static bool consistent() {
        return quest_follows(FLAG_MINE_POINTS, FLAG_MINE_STAIR) &&
               quest_follows(FLAG_TIMBER_BROKEN, FLAG_MINE_POINTS) &&
               quest_follows(FLAG_MINE_DRAINED, FLAG_TIMBER_BROKEN) &&
               quest_follows(FLAG_HOLLOW_SHORTCUT, FLAG_MINE_DRAINED) &&
               quest_follows(FLAG_VENLOR_KEY, FLAG_HOLLOW_SHORTCUT) &&
               quest_follows(FLAG_BRAM_WARNED, FLAG_VENLOR_KEY);
    }
};
