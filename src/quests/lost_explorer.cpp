#include "quests/lost_explorer.h"

#include "dialog.h"
#include "logic/npc_logic.h"
#include "logic/story.h"
#include "map_positions.h"
#include "npc.h"

static constexpr uint8_t EXPLORER_EXPERIENCE = 20, EXPLORER_GOLD = 30;

// A walker who has been sent stands again once they arrive or give up, with the target they were
// given. One who has not been sent has no target row: a cast character's route shares its storage
// with the target's column alone, and nobody is sent to row zero.
static bool has_walked(Npc const& npc) {
    return npc.target.y != 0;
}

// The traveler and whoever is speaking to them turn to one another.
RPG_NOINLINE static void face(NPC_ID id) {
    Npc* other = npc_find(id);
    if(!other)
        return;
    int16_t const dx = (int16_t)(other->actor.x - game.player.x);
    int16_t const dy = (int16_t)(other->actor.y - game.player.y);
    DIRECTION toward = dx > 0 ? EAST : WEST;
    if((dx < 0 ? -dx : dx) < (dy < 0 ? -dy : dy))
        toward = dy > 0 ? SOUTH : NORTH;
    game.player.facing = toward;
    game.player.walking = 0;
    other->actor.facing = (DIRECTION)((toward + 2) & 3);
    other->actor.walking = 0;
}

static inline void report() {
    dialog::lost_explorer::report();
    game.set_flag(FLAG_EXPLORER_REPORTED);
    quest_award_reward(QUEST_LOST_EXPLORER, EXPLORER_EXPERIENCE, EXPLORER_GOLD);
    story_show_rewards();
    dialog::lost_explorer::farewell();
}

RPG_NOINLINE static void talk_to_nessa() {
    if(game.get_flag(FLAG_EXPLORER_REPORTED)) {
        dialog::lost_explorer::farewell();
    } else if(game.get_flag(FLAG_EXPLORER_THANKED)) {
        report();
    } else if(game.get_flag(FLAG_EXPLORER_STARTED)) {
        dialog::lost_explorer::waiting();
    } else if(game.get_flag(FLAG_EXPLORER_NOTE)) {
        // The note sent the traveler for the key.
        face(NPC_NESSA);
        dialog::lost_explorer::key_asked();
        game.set_flag(FLAG_EXPLORER_STARTED);
    } else {
        if(nessa_waiting_by_road()) {
            face(NPC_NESSA);
            dialog::lost_explorer::returned();
        } else {
            dialog::lost_explorer::barn();
        }
        dialog::lost_explorer::request();
        quest_start(QUEST_LOST_EXPLORER);
    }
}

// Jory asks to join. One who does not stays put, and belongs at home from here on: in the sunken
// hall Jory is gone as soon as they are out of sight, as the NPC engine retires anyone whose place
// is elsewhere. Nothing walks them out, since that cost the frames of the cell's hall too much.
RPG_NOINLINE static void offer_to_join() {
    if(game.party.count >= PARTY_CAPACITY) {
        dialog::lost_explorer::full();
    } else if(dialog::lost_explorer::offer()) {
        dialog::lost_explorer::join();
        party_recruit(NPC_JORY);
        return;
    } else {
        dialog::lost_explorer::decline();
    }
}

// Jory's thanks outside the cell.
RPG_NOINLINE static void thank() {
    face(NPC_JORY);
    dialog::lost_explorer::thanks();
    game.set_flag(FLAG_EXPLORER_THANKED);
    offer_to_join();
}

// Jory behind the bars, just freed, still in the hall after saying their piece, and at home.
RPG_NOINLINE static void talk_to_jory() {
    if(!game.get_flag(FLAG_EXPLORER_FREED)) {
        dialog::lost_explorer::bars();
    } else if(!game.get_flag(FLAG_EXPLORER_THANKED)) {
        thank();
    } else if(game.area == positions::JoryCell.area) {
        dialog::lost_explorer::leaving();
    } else {
        dialog::lost_explorer::home();
        offer_to_join();
    }
}

bool lost_explorer_talk(NPC_ID id) {
    if(id == NPC_NESSA)
        talk_to_nessa();
    else if(id == NPC_JORY)
        talk_to_jory();
    else
        return false;
    return true;
}

// Waiting by the bridge, Nessa calls to the traveler, and then asks from where they stand.
void story_nessa_calls() {
    // Keep the call quiet near Edda's post during the bridge defense.
    if(game.get_flag(FLAG_VENLOR_KEY) && !game.get_flag(FLAG_EDDA_PLAN))
        return;
    Npc const* nessa = npc_find(NPC_NESSA);
    if(!nessa || nessa->behavior != NPC_STAND || !npc_visible(nessa->actor.x, nessa->actor.y))
        return;
    face(NPC_NESSA);
    dialog::lost_explorer::call();
    npc_talk(NPC_NESSA);
}

// Jory's note, on the wall of the antechamber. Reading it first starts the quest, which sends the
// traveler to Nessa for the key.
void story_jory_note() {
    dialog::lost_explorer::note();
    if(quest_status(QUEST_LOST_EXPLORER) != QUEST_NOT_STARTED)
        return;
    game.set_flag(FLAG_EXPLORER_NOTE);
    quest_announce_start(QUEST_LOST_EXPLORER);
}

// The gate past the antechamber, while it is locked.
void story_jory_gate() {
    if(!game.get_flag(FLAG_EXPLORER_STARTED)) {
        dialog::lost_explorer::gate_locked();
        return;
    }
    game.set_flag(FLAG_EXPLORER_GATE);
    sfx_play(SFX_GRIND_OPEN);
    dialog::lost_explorer::gate_unlocked();
}

// The bars are up. Once in view, Jory calls out and walks over, and having arrived has their say.
// Nothing holds the traveler still meanwhile. Jory stops in the clear column between the door and
// the plates, a row above or below the door:
// - never on the plates, which are in the Companion Exclusions layer, where one who joined could
//   not follow;
// - never before the door or in it, since one who stays behind stands there until unseen, and must
//   not bar the way to the chest.
void story_jory_freed() {
    Npc const* jory = npc_find(NPC_JORY);
    if(!jory || jory->behavior != NPC_STAND || !npc_visible(jory->actor.x, jory->actor.y))
        return;
    if(has_walked(*jory)) {
        npc_talk(NPC_JORY);
        return;
    }
    constexpr uint16_t clear_x = (positions::SunkenCellGate.x + 1) * TILE;
    constexpr uint8_t door_row = positions::SunkenCellGate.y;
    // The traveler's side of the door, unless they stand in that column themself.
    bool const below = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT) > door_row;
    bool const in_column = game.player.x < clear_x + TILE;
    uint8_t const row = (uint8_t)(below != in_column ? door_row + 1 : door_row - 1);
    // Sent before the call is spoken: nothing moves while a box is open, and a conversation this
    // deep in the frame must hold as little of the stack as it can.
    npc_move_to(NPC_JORY, clear_x, (uint16_t)(row * TILE));
    dialog::lost_explorer::freed();
}
