#include "quests/black_knight.h"

#include "dialog.h"
#include "encounter.h"
#include "equipment.h"
#include "logic/story.h"
#include "map_positions.h"
#include "sfx.h"

static constexpr uint8_t KNIGHT_EXPERIENCE = 18, KNIGHT_GOLD = 12;

// Maud offers a place in the party, and the offer stands until she is in it. A full party is told
// that she is at the gatehouse. She leaves it with the traveler who says yes, and returns to it when
// she is dismissed.
RPG_NOINLINE static void offer_to_travel() {
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::black_knight::recruit_full();
    } else if(dialog::black_knight::recruit_offer()) {
        dialog::black_knight::recruit_join();
        party_recruit(NPC_MAUD);
    } else {
        dialog::black_knight::recruit_decline();
    }
}

// The armor is beaten, and Maud thanks the traveler. The report places Dara at the gate in the same
// moment, because the flag that is set here is the one that places her, and gives the traveler the
// guard's crest whether or not Maud travels.
RPG_NOINLINE static void thank_the_traveler() {
    game.set_flag(FLAG_KNIGHT_REPORTED);
    dialog::black_knight::reward();
    if(equipment_acquire(ITEM_GUARDIAN_CREST)) {
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::black_knight::guardian_crest());
    }
    quest_award_reward(QUEST_BLACK_KNIGHT, KNIGHT_EXPERIENCE, KNIGHT_GOLD);
    story_show_rewards();
    dialog::black_knight::relief();
    offer_to_travel();
}

// Maud in the gate hall. Before the armor is beaten she shows the shield, and a traveler who says
// that they will answer the challenge is started on the quest. Afterward she thanks the traveler,
// once, and her offer stands.
void black_knight_maud_talk() {
    if(game.get_flag(FLAG_KNIGHT_REPORTED)) {
        dialog::black_knight::thanks();
        offer_to_travel();
    } else if(game.get_flag(FLAG_KNIGHT_CLEAR)) {
        thank_the_traveler();
    } else if(game.get_flag(FLAG_KNIGHT_STARTED)) {
        dialog::black_knight::waiting();
    } else {
        dialog::black_knight::greeting();
        dialog::black_knight::shield();
        if(dialog::black_knight::ask()) {
            dialog::black_knight::accept();
            quest_start(QUEST_BLACK_KNIGHT);
        } else {
            dialog::black_knight::decline();
        }
    }
}

// Dara has the gate once the armor is beaten and Maud has been thanked. She minds the tolls on the
// bank until then, and the townspeople's usual talk is hers.
bool black_knight_dara_talk() {
    if(!game.get_flag(FLAG_KNIGHT_REPORTED))
        return false;
    dialog::black_knight::dara_gate();
    return true;
}

// The armor in its niche. Before the traveler has taken the quest it is only armor. Afterward it
// asks a question of whoever stands before it, and a yes begins the scene that ends in the bout. When
// it is beaten, its sword is left on the stand.
void black_knight_stand() {
    if(!game.get_flag(FLAG_KNIGHT_STARTED)) {
        dialog::black_knight::stand_plain();
    } else if(!game.get_flag(FLAG_KNIGHT_CLEAR)) {
        if(dialog::black_knight::challenge())
            game.set_flag(FLAG_CUTSCENE_PENDING);
        else
            dialog::black_knight::challenge_no();
    } else if(!equipment_owned(ITEM_DUELISTS_RAPIER)) {
        equipment_acquire(ITEM_DUELISTS_RAPIER);
        sfx_play(SFX_CHEST_OPEN);
        dialog_show(dialog::finds::armor_blade_found());
    } else {
        dialog_show(dialog::finds::armor_blade_empty());
    }
}

// The armor is down, and the scene that follows its fall begins from the black of the battle.
void black_knight_victory() {
    game.set_flag(FLAG_CUTSCENE_PENDING);
}

// A bout lost is no defeat: the party stands where it did, as it was, and Maud says so.
void black_knight_lost() {
    dialog::black_knight::lost();
}
