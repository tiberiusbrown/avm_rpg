#include "quests/giant_rat.h"

#include "dialog.h"
#include "logic/enemy_catalog.h"
#include "logic/story.h"
#include "map_positions.h"
#include "npc.h"

static constexpr uint8_t GIANT_RAT_EXPERIENCE = 5, GIANT_RAT_GOLD = 10, GIANT_RAT_POTIONS = 1;
// How near the traveler comes before noticing the rat, in pixels along both axes together.
static constexpr uint16_t RAT_SIGHT = 3 * TILE;

static_assert(enemy_defeated_flag(NPC_GIANT_RAT) == FLAG_RAT_DEFEATED,
              "the giant rat's catalog index is its defeat flag");

// Eliza calls out as soon as she finds the traveler, and the quest starts. The main story goes
// through it, so there is nothing to accept.
static void greet() {
    dialog::giant_rat::greeting();
    quest_start(QUEST_GIANT_RAT);
    quest_select(QUEST_GIANT_RAT);
}

static bool near_rat() {
    Npc const* rat = npc_find(NPC_GIANT_RAT);
    if(!rat)
        return false;
    uint16_t x = rat->actor.x, y = rat->actor.y;
    uint16_t dx = x > game.player.x ? x - game.player.x : game.player.x - x;
    uint16_t dy = y > game.player.y ? y - game.player.y : game.player.y - y;
    return dx + dy <= RAT_SIGHT;
}

// Eliza's greeting, the rat in her bedroom, the chase once the traveler has chosen how to fight,
// and her potion once she has heard that the rat is gone.
void giant_rat_update() {
    if(!game.get_flag(FLAG_HOME_REACHED))
        return;
    if(game.get_flag(FLAG_RAT_REPORTED)) {
        // The potion opens the Supplies menu. This follows her words in the same frame.
        if(!game.get_flag(FLAG_MENU_SUPPLIES)) {
            supplies_add(game.supplies, SUPPLY_POTION, GIANT_RAT_POTIONS);
            game.set_flag(FLAG_MENU_SUPPLIES);
            dialog::giant_rat::supplies_hint();
        }
        return;
    }
    if(!game.get_flag(FLAG_ELIZA_GREETED)) {
        if(game.player_is_in_region(positions::AldenRoomsRegion) && npc_find(NPC_ELIZA))
            greet();
        return;
    }
    if(!game.get_flag(FLAG_RAT_ACCEPTED) || game.get_flag(FLAG_RAT_DEFEATED))
        return;
    if(!game.get_flag(FLAG_RAT_SIGHTED)) {
        if(game.player_is_in_region(positions::ElizaBedroomRegion) && near_rat()) {
            game.set_flag(FLAG_RAT_SIGHTED);
            dialog::giant_rat::sighting();
        }
        return;
    }
    if(game.get_flag(FLAG_CLASSES_CHOSEN) && !game.get_flag(FLAG_MENU_PARTY)) {
        game.set_flag(FLAG_MENU_PARTY);
        dialog::giant_rat::party_hint();
        npc_start_pursuit(NPC_GIANT_RAT);
    }
}

// Eliza's conversation, from asking for help to hearing that the rat is gone.
bool giant_rat_talk(NPC_ID id) {
    if(id != NPC_ELIZA || !game.get_flag(FLAG_HOME_REACHED))
        return false;
    if(!game.get_flag(FLAG_ELIZA_GREETED)) {
        greet();
        return true;
    }
    if(game.get_flag(FLAG_RAT_REPORTED)) {
        if(game.get_flag(FLAG_BRAM_WARNED) && !game.get_flag(FLAG_GIANT_DEFEATED))
            dialog::last_crossing::shelter();
        else if(game.get_flag(FLAG_SEAL_MAP_READ))
            dialog::fifth_seal::eliza();
        else
            dialog::giant_rat::grateful();
        return true;
    }
    if(!game.get_flag(FLAG_RAT_ACCEPTED)) {
        dialog::giant_rat::plea();
        dialog::giant_rat::thanks();
        game.set_flag(FLAG_RAT_ACCEPTED);
        return true;
    }
    if(!game.get_flag(FLAG_RAT_DEFEATED)) {
        dialog::giant_rat::waiting();
        return true;
    }
    dialog::giant_rat::report();
    game.set_flag(FLAG_RAT_REPORTED);
    quest_award_reward(QUEST_GIANT_RAT, GIANT_RAT_EXPERIENCE, GIANT_RAT_GOLD);
    story_show_rewards();
    dialog::giant_rat::advice();
    return true;
}

bool giant_rat_class_choice_due() {
    return game.get_flag(FLAG_RAT_SIGHTED) && !game.get_flag(FLAG_CLASSES_CHOSEN) &&
           !game.get_flag(FLAG_RAT_DEFEATED);
}
