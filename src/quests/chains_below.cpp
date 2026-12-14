#include "quests/chains_below.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "logic/village_services.h"
#include "map_positions.h"
#include "npc.h"
#include "sfx.h"

static constexpr uint8_t CHAINS_EXPERIENCE = 22, CHAINS_GOLD = 18;

// Marit is up, and Hale gives the traveler the apron that he wore in the shaft.
RPG_NOINLINE static void hand_over_the_apron() {
    game.set_flag(FLAG_CHAINS_REPORTED);
    dialog::chains_below::reward();
    quest_award_reward(QUEST_CHAINS_BELOW, CHAINS_EXPERIENCE, CHAINS_GOLD);
    story_show_rewards();
    if(!equipment_owned(ITEM_RIVETED_APRON)) {
        equipment_acquire(ITEM_RIVETED_APRON);
        dialog_show(dialog::chains_below::riveted_apron());
    }
    dialog::chains_below::thanks();
}

// Hale says what he usually says, and then asks for help with the knocking in the shaft.
RPG_NOINLINE static void offer() {
    village_talk(NPC_HALE);
    if(dialog::chains_below::offer()) {
        dialog::chains_below::accept();
        quest_start(QUEST_CHAINS_BELOW);
        quest_select(QUEST_CHAINS_BELOW);
    } else {
        dialog::chains_below::decline();
    }
}

void chains_hale_talk() {
    if(game.get_flag(FLAG_CHAINS_REPORTED))
        village_talk(NPC_HALE);
    else if(game.get_flag(FLAG_CHAINS_CLEAR))
        hand_over_the_apron();
    else if(game.get_flag(FLAG_CHAINS_STARTED))
        dialog::chains_below::waiting();
    else
        offer();
}

// Facing the hoist. Until Hale has asked, it only knocks. Once he has, and until the goblins are
// beaten, the traveler may step into the cage: the scene follows this conversation. Once Marit is
// up, the winch hook beside the lift holds Hale's tether belt for a traveler who looks.
RPG_NOINLINE void chains_hoist() {
    if(game.get_flag(FLAG_CHAINS_STARTED) && !game.get_flag(FLAG_CHAINS_CLEAR)) {
        if(dialog::chains_below::ride())
            game.set_flag(FLAG_CUTSCENE_PENDING);
    } else if(game.get_flag(FLAG_CHAINS_REPORTED) && equipment_acquire(ITEM_TETHER_BELT)) {
        // Hale left his belt on the winch hook. The hook is the way that the traveler finds it.
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::chains_below::hoist_belt());
    } else {
        dialog_show(game.get_flag(FLAG_CHAINS_CLEAR) ? dialog::chains_below::hoist_empty()
                                                     : dialog::chains_below::hoist());
    }
}

// The goblins are down, and the traveler sees to Marit: the scene follows the battle.
void chains_victory() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}
