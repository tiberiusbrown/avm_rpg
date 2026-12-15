#include "quests/hungry_mirror.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"

static constexpr uint8_t MIRROR_EXPERIENCE = 12, MIRROR_GOLD = 8;

// The girl has said she is sorry, and Petra will not touch the sandwich.
RPG_NOINLINE static void hand_over_the_robe() {
    game.set_flag(FLAG_MIRROR_REPORTED);
    dialog::hungry_mirror::reward();
    quest_award_reward(QUEST_HUNGRY_MIRROR, MIRROR_EXPERIENCE, MIRROR_GOLD);
    story_show_rewards();
    if(!equipment_owned(ITEM_MOONWEAVE_ROBE)) {
        equipment_acquire(ITEM_MOONWEAVE_ROBE);
        dialog_show(dialog::hungry_mirror::moonweave_robe());
    }
    dialog::hungry_mirror::thanks();
}

// Petra says what she says about the old house, and then asks.
RPG_NOINLINE static void offer() {
    village_talk(NPC_PETRA);
    if(dialog::hungry_mirror::offer()) {
        dialog::hungry_mirror::accept();
        quest_start(QUEST_HUNGRY_MIRROR);
        quest_select(QUEST_HUNGRY_MIRROR);
    } else {
        dialog::hungry_mirror::decline();
    }
}

void hungry_mirror_petra_talk() {
    if(game.get_flag(FLAG_MIRROR_REPORTED))
        dialog::hungry_mirror::thanks();
    else if(game.get_flag(FLAG_MIRROR_SOLVED))
        hand_over_the_robe();
    else if(game.get_flag(FLAG_MIRROR_STARTED))
        dialog::hungry_mirror::waiting();
    else
        offer();
}

// What the glass says when it does not carry the traveler in: before Petra has asked, after the
// girl has gone, and once she hangs in a frame.
RPG_NOINLINE void hungry_mirror_glass() {
    if(game.get_flag(FLAG_MIRROR_REPORTED))
        dialog_show(dialog::hungry_mirror::portrait());
    else if(game.get_flag(FLAG_MIRROR_SOLVED))
        dialog_show(dialog::hungry_mirror::glass_quiet());
    else
        dialog_show(dialog::hungry_mirror::glass());
}
