#ifndef LOGIC_STORY_H
#define LOGIC_STORY_H

#include "rpg.h"

// The story: what happens when the traveler reaches the characters and objects of the world. Each
// quest's part lives in src/quests/<quest>.cpp, and story.cpp calls into them. The per-frame hooks
// are declared in rpg.h.

// A conversation with an essential character, which the quests answer in priority order.
void story_talk(NPC_ID id);

// Interactions in the dormitory and the laboratory below it (The Fallen Brother).
void fallen_search();
void fallen_desk();

// Beneath Stonehaven, in the Archive, toll office, and undercroft.
void stonehaven_edda();
void stonehaven_iven();
void stonehaven_receipt();
void stonehaven_map();

// Odile's and the townspeople's conversations, which belong to The Reader of Marks
// (quests/reader_of_marks.h). Returns whether the quest had something to say.
bool reader_of_marks_talk(NPC_ID id);
// Hale's conversation, and the hoist above the goblins' chains, which belong to The Chains Below
// (quests/chains_below.h).
void chains_hale_talk();
void chains_hoist();
// Petra's conversation, and what the glass of the abandoned house says when it does not carry the
// traveler in, which belong to The Hungry Mirror (quests/hungry_mirror.h).
void hungry_mirror_petra_talk();
void hungry_mirror_glass();
// The people of The Moon Hunt (quests/moon_hunt.h): Isolde and Fenn at the inn, and Dunn.
void moon_hunt_isolde_talk();
void moon_hunt_fenn_talk();
void moon_hunt_dunn_talk();
// The wolves at the wagon are beaten.
void moon_hunt_wolves_beaten();
// The traveler walked into one of those wolves.
void story_moon_wolf_run_into();
// The One That Got Away (quests/serpent_ford.h): Hamlin, the ferryman Piers on the bench, and the
// float and the rod on the trail. Each scene's end is reported here, and the fight's victory.
void ford_hamlin_talk();
void ford_piers_talk();
void ford_float_examine();
void ford_rod_examine();
void ford_rod_recovered();
void ford_bite_played();
void ford_witness_played();
// The people of The Briar Queen (quests/briar_queen.h): Tessa at the orchard gate, and Lowen in
// Stonehaven.
void briar_tessa_talk();
void briar_lowen_talk();
// The people of The Bell of the Dead (quests/bell_of_the_dead.h): Cuthbert in the infirmary and his
// substitute Wilfrid, the traveler's knock at the oldest grave, and Alys's commission in
// Stonehaven. The honor guard is down, and the farewell that follows has played.
void bell_cuthbert_talk();
void bell_wilfrid_talk();
void bell_grave_knock();
void bell_farewell_played();
void bell_victory();
void bell_pendant_offer();
// The ghost and slime of the old garden path are beaten: the tooth that the slime sat on is found.
void bell_garden_won();
// The people of The Black Knight (quests/black_knight.h): Maud in the gate hall, Dara at the gate
// once the relief has come, and the armor's stand. The traveler beat the armor, and the armor's
// bout was lost.
void black_knight_maud_talk();
bool black_knight_dara_talk();
void black_knight_stand();
void black_knight_victory();
void black_knight_lost();
// The people of The Stolen Hour (quests/stolen_hour.h): Hesper in her bakery, Corin on the bank,
// the clockmaker's wall of clocks. The bakery's scene has played, and the imp and its cousin are
// down.
void hour_hesper_talk();
void hour_corin_talk();
void hour_scene_played();
void hour_bench();
void hour_clock_wall();
void hour_victory();
// Pell's letter from the captain of the sunken ship (quests/ghost_ship.h), and the crew down on the
// headland shore.
void ship_pell_talk();
void ship_stove();
void ship_stump();
void ship_victory();
// The people of The Wizard's Familiar (quests/wizards_familiar.h) after the pie: Malrec, wherever
// he is held, and Eliza. Each returns whether the quest had something to say. The rat's escape has
// played, or been skipped, and the rat and the two it called are beaten.
bool familiar_malrec_talk();
bool familiar_eliza_talk();
void familiar_escape_played();
void familiar_victory();
// The Vanishing Act (quests/vanishing_act.h). A person, or the Town Hall's notice (NPC_NONE), has
// a word about the weaver, if there is one to say. The rest are the things on the showman's trail,
// the fights won along it, and the scenes that end in words.
void rose_rumor(NPC_ID id);
void rose_door();
void rose_house_played();
void rose_stool();
void rose_fold_poster();
void rose_act_played();
void rose_river_note();
void rose_bridge_figure();
void rose_bridge_won();
void rose_finale_won();
void rose_after_played();
void rose_agnes_talk();
void rose_pettifer_talk();
// The Unbeatable Sir Bertram (quests/unbeatable.h). A person has a word about him, if there is one
// to say, and Greta one about her guest. The rest are the ballad, the plaques at the three caves,
// Sir Bertram and Linnet at the inn, his sewing basket, the fights won, and the scenes that end in
// words.
void bertram_rumor(NPC_ID id);
void bertram_greta_talk();
void bertram_ballad();
void bertram_plaque(uint8_t site);
void bertram_talk();
void bertram_linnet_talk();
void bertram_basket();
bool bertram_thread_marker(uint8_t area, TilePos& out);
void bertram_fight_won();
void bertram_tale_played();
void bertram_truth_played();
// The Backward Burglar (quests/backward_burglar.h). A person, or the Town Hall's notice (NPC_NONE),
// has a word about the burglar, if there is one to say. Voss shows his boot, Iven his receipts and
// his plan, and Bess and Osbert have words of their own. The rest are the brass key, a store's shut
// door, the third sack, the ledger, Bess behind the granary's grille, the fights won, and the
// scenes that end in words.
void burglar_rumor(NPC_ID id);
bool burglar_voss_talk();
bool burglar_iven_plan();
void burglar_iven_talk();
void burglar_osbert_talk();
void burglar_bess_talk();
void burglar_key_found();
void burglar_door();
void burglar_sack_moved();
void burglar_ledger();
void burglar_tally_read(bool lake);
void burglar_lock_bess(bool second);
void burglar_fight_won();
void burglar_visit_played();
void burglar_rounds_played();
// Rolls a boulder one tile away from the traveler, if the gate or the cave's niche has room.
void story_push_boulder(NPC_ID id);
// A reward has just been handed over in a conversation: the dialog closes and the waiting quest
// panels show at once, before anyone goes on talking.
void story_show_rewards();

// Nessa has a request for a traveler who has proved themself, and waits by the bridge to make it.
inline bool nessa_waiting_by_road() {
    return game.get_flag(FLAG_WATCHMAN_REPORTED) && !game.get_flag(FLAG_EXPLORER_STARTED);
}

// The trader's wagon stands on the south road from the moment the bridge opens until the trader has
// been heard out (quests/moon_hunt.h), and his carriers' hall in Stonehaven opens after.
inline bool moon_wagon_standing() {
    return game.get_flag(FLAG_TROUBLE_REPORTED) && !game.get_flag(FLAG_MOON_REPORTED);
}

// The wolves walk round the wagon until the traveler beats them.
inline bool moon_wolves_waiting() {
    return moon_wagon_standing() && !game.get_flag(FLAG_MOON_CLEAR);
}

inline bool moon_hall_open() {
    return game.get_flag(FLAG_MOON_REPORTED);
}

// The traveler carries the silk rose, which the showman's painted doors and practice hats answer
// to.
inline bool rose_carried() {
    return game.get_flag(FLAG_ROSE_HOUSE);
}

// The traveler has read all that Pettifer wrote on the way to the bridge, where a guard waits.
inline bool rose_trail_read() {
    return game.get_flag(FLAG_ROSE_FIELD_CLEAR) && game.get_flag(FLAG_ROSE_FOLD) &&
           game.get_flag(FLAG_ROSE_RIVER);
}

// Whether the creatures of one of Sir Bertram's three sites are beaten: the tarn, the tor, or the
// crag, in the order of their flags.
inline bool bertram_site_cleared(uint8_t site) {
    static_assert(FLAG_BERTRAM_TOR_CLEAR == FLAG_BERTRAM_TARN_CLEAR + 2 &&
                  FLAG_BERTRAM_CRAG_CLEAR == FLAG_BERTRAM_TARN_CLEAR + 4);
    return game.get_flag((FLAG)(FLAG_BERTRAM_TARN_CLEAR + 2 * site));
}

// Sir Bertram has his helmet, his shield, and his sword.
inline bool bertram_gear_found() {
    return bertram_site_cleared(0) && bertram_site_cleared(1) && bertram_site_cleared(2);
}

// The mill's store and the lake's, which the brass key opens, have both been searched. Iven's
// plan comes after both, and a save from before the lake's tally was kept has only the plan.
inline bool burglar_stores_found() {
    return game.get_flag(FLAG_BURGLAR_PLAN) ||
           (game.get_flag(FLAG_BURGLAR_TALLY) && game.get_flag(FLAG_BURGLAR_LAKE_TALLY));
}

inline bool rose_settled() {
    return game.get_flag(FLAG_ROSE_REPORTED);
}

// Jory's cell is open and Jory has not yet had their say.
inline bool jory_to_thank() {
    return game.get_flag(FLAG_EXPLORER_FREED) && !game.get_flag(FLAG_EXPLORER_THANKED);
}

// The scenes of "The Lost Explorer" that map handlers start, in the dialog stage
// (quests/lost_explorer.cpp): Nessa calls to a traveler who comes up from the bridge, the traveler
// reads Jory's note or tries the locked gate beside it, and Jory, freed, walks out of the cell and
// has their say.
void story_nessa_calls();
void story_jory_note();
void story_jory_gate();
void story_jory_freed();
// The creatures around the watchtower are gone.
void story_tower_cleared();
// The slime that appeared while Garrick was speaking is gone.
void missing_watchman_slime_cleared();
// Garrick has walked to the end of his route.
void story_garrick_arrived();
// A rest on the cot in the watchtower.
void story_watchtower_rest();

#endif
