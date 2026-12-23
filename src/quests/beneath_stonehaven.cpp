#include "quests/beneath_stonehaven.h"

#include "logic/story.h"
#include "sfx.h"

RPG_NOINLINE void stonehaven_edda() {
    if(!game.get_flag(FLAG_ARCHIVE_OPEN)) {
        dialog::fallen_brother::archive();
        sfx_play(SFX_DOOR_OPEN);
        dialog::beneath_stonehaven::unlock();
        game.set_flag(FLAG_ARCHIVE_OPEN);
    } else if(game.get_flag(FLAG_SEAL_MAP_READ)) {
        if(game.get_flag(FLAG_BRIDGE_BUILT))
            dialog::beneath_stonehaven::road_open();
        else
            dialog::beneath_stonehaven::road();
    } else if(game.get_flag(FLAG_SEAL_MAP)) {
        dialog::beneath_stonehaven::reading();
        dialog::beneath_stonehaven::road();
        game.set_flag(FLAG_SEAL_MAP_READ);
        quest_award_reward(QUEST_BENEATH_STONEHAVEN, 40, 80);
        quest_announce_start(QUEST_FIFTH_SEAL);
        game.set_flag(FLAG_CUTSCENE_PENDING);
    } else if(game.get_flag(FLAG_UNDERCROFT_KEY)) {
        dialog::beneath_stonehaven::keep();
    } else if(game.get_flag(FLAG_ARCHIVE_RECEIPT)) {
        dialog::beneath_stonehaven::lead();
    } else {
        dialog::beneath_stonehaven::unlock();
    }
}

void stonehaven_receipt() {
    if(game.get_flag(FLAG_ARCHIVE_RECEIPT)) {
        dialog::beneath_stonehaven::empty();
        return;
    }
    dialog::beneath_stonehaven::receipt();
    game.set_flag(FLAG_ARCHIVE_RECEIPT);
}

RPG_NOINLINE void stonehaven_iven() {
    if(burglar_iven_plan())
        return;
    if(!game.get_flag(FLAG_ARCHIVE_RECEIPT)) {
        dialog::beneath_stonehaven::greeting();
        burglar_iven_talk();
    } else if(game.get_flag(FLAG_SEAL_MAP)) {
        dialog::beneath_stonehaven::returned();
        rose_rumor(NPC_IVEN);
        burglar_iven_talk();
    } else if(game.get_flag(FLAG_UNDERCROFT_KEY)) {
        dialog::beneath_stonehaven::waiting();
        burglar_iven_talk();
    } else {
        dialog::beneath_stonehaven::request();
        if(party_contains(NPC_VOSS))
            dialog::beneath_stonehaven::boots();
        dialog::beneath_stonehaven::key();
        game.set_flag(FLAG_UNDERCROFT_KEY);
    }
}

void stonehaven_map() {
    if(!storeroom_clear()) {
        dialog::beneath_stonehaven::guard();
    } else if(!game.get_flag(FLAG_SEAL_MAP)) {
        dialog::beneath_stonehaven::dry();
        game.set_flag(FLAG_SEAL_MAP);
    }
}
