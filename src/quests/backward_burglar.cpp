#include "quests/backward_burglar.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "npc.h"
#include "sfx.h"

static constexpr uint8_t BURGLAR_EXPERIENCE = 40, BURGLAR_GOLD = 60;

// Finding a store's door starts the quest as well as hearing of the burglar does.
RPG_NOINLINE static void begin() {
    if(!game.get_flag(FLAG_BURGLAR_STARTED))
        quest_start(QUEST_BACKWARD_BURGLAR);
}

// The announcement names the objective, which follows from the flags set before it.
RPG_NOINLINE static void hear() {
    game.set_flag(FLAG_BURGLAR_HEARD);
    begin();
}

// Greta, Pell, and the notice tell it once. Lowen brings up the bell again while the lake is still
// to be found. Greta leaves it until she has complained about her mop.
RPG_NOINLINE void burglar_rumor(NPC_ID id) {
    bool const heard = game.get_flag(FLAG_BURGLAR_HEARD);
    if(id == NPC_LOWEN) {
        if(game.get_flag(FLAG_BURGLAR_LAKE_OPEN))
            return;
        dialog::backward_burglar::lowen();
        game.set_flag(FLAG_BURGLAR_BELL);
    } else if(id == NPC_NONE) {
        dialog_show(game.get_flag(FLAG_BURGLAR_REPORTED) ? dialog::backward_burglar::notice_after()
                                                         : dialog::backward_burglar::notice());
    } else if(heard) {
        return;
    } else if(id == NPC_GRETA) {
        if(!game.get_flag(FLAG_BERTRAM_STARTED))
            return;
        dialog::backward_burglar::greta();
    } else {
        dialog::backward_burglar::pell();
    }
    hear();
}

// Voss shows the boot to anyone whom he has met, or who has come about the burglar, and the scene
// of the night follows. Returns whether that is all he has to say for now.
RPG_NOINLINE bool burglar_voss_talk() {
    if(game.get_flag(FLAG_BURGLAR_VISIT)) {
        if(!game.get_flag(FLAG_BURGLAR_MILL_OPEN))
            dialog::backward_burglar::voss_flour();
    } else if(game.get_flag(FLAG_VOSS_MET) || game.get_flag(FLAG_BURGLAR_STARTED)) {
        dialog::backward_burglar::voss_boot();
        game.set_flag(FLAG_CUTSCENE_PENDING);
        return true;
    }
    return false;
}

RPG_NOINLINE void burglar_visit_played() {
    game.set_flag(FLAG_BURGLAR_VISIT);
    hear();
    dialog::backward_burglar::voss_boot_after();
}

RPG_NOINLINE void burglar_key_found() {
    game.set_flag(FLAG_BURGLAR_KEY);
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(dialog::backward_burglar::brass_key());
}

// Iven proposes the watch once both stores are found, before anything else that he has to say.
RPG_NOINLINE bool burglar_iven_plan() {
    if(!burglar_stores_found() || game.get_flag(FLAG_BURGLAR_WATCHED))
        return false;
    dialog::backward_burglar::iven_plan();
    game.set_flag(FLAG_BURGLAR_PLAN);
    return true;
}

RPG_NOINLINE void burglar_iven_talk() {
    if(game.get_flag(FLAG_BURGLAR_REPORTED))
        dialog::backward_burglar::iven_after();
    else if(game.get_flag(FLAG_BURGLAR_VISIT) && !burglar_stores_found())
        dialog::backward_burglar::iven_receipts();
}

RPG_NOINLINE void burglar_door() {
    dialog_show(game.get_flag(FLAG_BURGLAR_KEY) ? dialog::backward_burglar::door_quarry_key()
                                                : dialog::backward_burglar::door_shut());
    begin();
}

RPG_NOINLINE void burglar_osbert_talk() {
    if(game.get_flag(FLAG_BURGLAR_REPORTED)) {
        dialog::backward_burglar::osbert_cell();
    } else if(!game.get_flag(FLAG_BURGLAR_HEARD)) {
        dialog::backward_burglar::osbert_ask();
        hear();
    } else if(game.get_flag(FLAG_BURGLAR_TALLY) || game.get_flag(FLAG_BURGLAR_LAKE_TALLY)) {
        dialog::backward_burglar::osbert_stores();
    } else {
        dialog::backward_burglar::osbert_waiting();
    }
}

// Bess is always one step ahead, and says so to anyone who listens.
RPG_NOINLINE void burglar_bess_talk() {
    if(game.get_flag(FLAG_BURGLAR_REPORTED)) {
        dialog::backward_burglar::bess_after();
    } else if(game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR)) {
        dialog::backward_burglar::bess_square();
        game.set_flag(FLAG_CUTSCENE_PENDING);
    } else if(game.get_flag(FLAG_BURGLAR_LEDGER)) {
        if(game.get_flag(FLAG_BURGLAR_SACK))
            dialog::backward_burglar::bess_granary_sack();
        else
            dialog::backward_burglar::bess_granary();
    } else if(game.get_flag(FLAG_BURGLAR_KITCHEN)) {
        dialog::backward_burglar::bess_quarry();
    } else if(game.get_flag(FLAG_BURGLAR_ROAD_CLEAR)) {
        dialog::backward_burglar::bess_kitchen();
        sfx_play(SFX_CHEST_OPEN);
        game.set_flag(FLAG_BURGLAR_KITCHEN);
    } else if(burglar_stores_found()) {
        dialog::backward_burglar::bess_street();
    } else if(game.get_flag(FLAG_BURGLAR_TALLY)) {
        dialog::backward_burglar::bess_lake();
    } else {
        dialog::backward_burglar::bess_mill();
    }
}

RPG_NOINLINE void burglar_sack_moved() {
    game.set_flag(FLAG_BURGLAR_SACK);
    sfx_play(SFX_SCRAPE_OPEN);
}

RPG_NOINLINE void burglar_ledger() {
    if(game.get_flag(FLAG_BURGLAR_LEDGER)) {
        dialog_show(dialog::backward_burglar::ledger_after());
        return;
    }
    dialog_show(dialog::backward_burglar::ledger());
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

// The tally counts four stores, and names the next. Reading it is what the traveler came for,
// whether or not he has fought what Osbert feeds there.
RPG_NOINLINE void burglar_tally_read(bool lake) {
    dialog_show(lake ? dialog::backward_burglar::tally_lake()
                     : dialog::backward_burglar::tally_mill());
    if(game.get_flag(lake ? FLAG_BURGLAR_LAKE_OPEN : FLAG_BURGLAR_MILL_OPEN))
        game.set_flag(lake ? FLAG_BURGLAR_LAKE_TALLY : FLAG_BURGLAR_TALLY);
}

RPG_NOINLINE void burglar_lock_bess(bool second) {
    if(second)
        dialog::backward_burglar::bess_second();
    else
        dialog::backward_burglar::bess_grille();
}

// The end of a fight goes straight on into its scene, from the black of the battle.
RPG_NOINLINE void burglar_fight_won() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

RPG_NOINLINE void burglar_rounds_played() {
    game.set_flag(FLAG_BURGLAR_REPORTED);
    npc_leave_scene(NPC_BESS); // She has gone to look after the grain.
    equipment_acquire(ITEM_BURGLARS_CLOAK);
    sfx_play(SFX_CHEST_OPEN);
    dialog_show(dialog::backward_burglar::burglars_cloak());
    quest_award_reward(QUEST_BACKWARD_BURGLAR, BURGLAR_EXPERIENCE, BURGLAR_GOLD);
    story_show_rewards();
}
