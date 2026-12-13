#include "quests/hollow_mountain.h"

void venlor_key() {
    dialog::hollow_mountain::key();
    game.set_flag(FLAG_CUTSCENE_PENDING);
    quest_select(QUEST_HOLLOW_MOUNTAIN);
}

RPG_NOINLINE void warn_bram() {
    if(game.get_flag(FLAG_BRAM_WARNED)) {
        dialog::hollow_mountain::again();
        return;
    }
    dialog::hollow_mountain::alarm();
    game.set_flag(FLAG_BRAM_WARNED);
    quest_award_reward(QUEST_HOLLOW_MOUNTAIN, 60, 0);
}
