#include "quests/clear_the_mine.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/area_southern_mine.h"
#include "logic/story.h"
#include "map_positions.h"
#include "npc.h"

static constexpr uint8_t MINE_EXPERIENCE = 20, MINE_GOLD = 40;

// Brenna hears that the mine is clear, rewards the traveler and gives them the best lantern wick
// she owns. `told` is the traveler's own report, which a traveler who cleared the mine before they
// were asked has already made in the conversation.
RPG_NOINLINE static void complete(bool told) {
    if(told)
        dialog::clear_the_mine::report();
    game.set_flag(FLAG_MINE_QUEST_REPORTED);
    quest_award_reward(QUEST_CLEAR_THE_MINE, MINE_EXPERIENCE, MINE_GOLD);
    story_show_rewards();
    dialog::clear_the_mine::wick();
    if(!equipment_owned(ITEM_LANTERN_WICK)) {
        equipment_acquire(ITEM_LANTERN_WICK);
        dialog_show(dialog::clear_the_mine::lantern_wick());
    }
}

static void start_quest() {
    quest_start(QUEST_CLEAR_THE_MINE);
    quest_select(QUEST_CLEAR_THE_MINE);
}

RPG_NOINLINE static void visit_brenna() {
    dialog::clear_the_mine::thanks();
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::clear_the_mine::recruit_full();
    } else if(dialog::clear_the_mine::recruit_offer()) {
        dialog::clear_the_mine::recruit_join();
        party_recruit(NPC_BRENNA);
    } else {
        dialog::clear_the_mine::recruit_decline();
    }
}

RPG_NOINLINE static void talk_to_brenna() {
    if(game.get_flag(FLAG_MINE_QUEST_REPORTED)) {
        visit_brenna();
    } else if(game.get_flag(FLAG_MINE_QUEST_STARTED)) {
        if(mine_cleared())
            complete(true);
        else
            dialog::clear_the_mine::waiting();
    } else if(mine_cleared()) {
        dialog::clear_the_mine::already_clear();
        start_quest();
        complete(false);
    } else if(dialog::clear_the_mine::offer()) {
        dialog::clear_the_mine::accept();
        start_quest();
    } else {
        dialog::clear_the_mine::decline();
    }
}

bool mine_talk(NPC_ID id) {
    if(id != NPC_BRENNA)
        return false;
    talk_to_brenna();
    return true;
}
