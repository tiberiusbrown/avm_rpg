// Engine tests run without the game's story. These stand-ins keep it silent.
#include "logic/story.h"
#include "quests/reader_of_marks.h"
#ifndef RPG_QUEST_REGISTRY_HEADER
#include "quests/rubbings.h"

char const PROGMEM* Quest<QUEST_RUBBINGS>::objective() {
    return nullptr;
}

bool Quest<QUEST_RUBBINGS>::marker(uint8_t, TilePos&) {
    return false;
}
#endif

void fallen_oswin() {}
void fallen_matthias() {}
void fallen_search() {}
void fallen_desk() {}

void story_update() {}

bool story_class_choice_due() {
    return false;
}

void story_choose_classes(MOVEMENT_CLASS, ATTACK_CLASS) {}

uint16_t story_locked_menu_items() {
    return 0;
}

void story_talk(NPC_ID) {}

void story_push_boulder(NPC_ID) {}

void story_nessa_calls() {}

void story_jory_note() {}

void story_jory_gate() {}

void reader_of_marks_read_notice() {}

bool reader_of_marks_talk(NPC_ID) {
    return false;
}

void story_jory_freed() {}

void chains_hale_talk() {}

void hungry_mirror_petra_talk() {}

void hungry_mirror_glass() {}

void moon_hunt_isolde_talk() {}

void moon_hunt_fenn_talk() {}

void moon_hunt_dunn_talk() {}

void moon_hunt_wolves_beaten() {}

void ford_hamlin_talk() {}

void ford_piers_talk() {}

void ford_float_examine() {}

void ford_rod_examine() {}

void ford_rod_recovered() {}

void briar_tessa_talk() {}

void briar_lowen_talk() {}

void bell_cuthbert_talk() {}

void bell_wilfrid_talk() {}

void bell_grave_knock() {}

void bell_farewell_played() {}

void bell_victory() {}

void bell_pendant_offer() {}

void bell_garden_won() {}

void black_knight_maud_talk() {}

bool black_knight_dara_talk() {
    return false;
}

void black_knight_stand() {}

void black_knight_victory() {}

void black_knight_lost() {}

void hour_hesper_talk() {}

void hour_corin_talk() {}

void hour_scene_played() {}

void hour_bench() {}
void hour_clock_wall() {}

void hour_victory() {}

void ship_pell_talk() {}

void ship_stove() {}
void ship_stump() {}
void ship_victory() {}

bool familiar_malrec_talk() {
    return false;
}
bool familiar_eliza_talk() {
    return false;
}
void familiar_escape_played() {}
void familiar_victory() {}

void rose_rumor(NPC_ID) {}

void rose_door() {}

void rose_house_played() {}

void rose_stool() {}

void rose_fold_poster() {}

void rose_act_played() {}

void rose_river_note() {}

void rose_bridge_figure() {}

void rose_bridge_won() {}

void rose_finale_won() {}

void rose_after_played() {}

void rose_agnes_talk() {}

void rose_pettifer_talk() {}

void burglar_rumor(NPC_ID) {}

bool burglar_voss_talk() {
    return false;
}

bool burglar_iven_plan() {
    return false;
}

void burglar_iven_talk() {}

void burglar_osbert_talk() {}

void burglar_bess_talk() {}

void burglar_key_found() {}

void burglar_door() {}

void burglar_sack_moved() {}

void burglar_ledger() {}

void burglar_tally_read(bool) {}

void burglar_lock_bess(bool) {}

void burglar_fight_won() {}

void burglar_visit_played() {}

void burglar_rounds_played() {}

void bertram_rumor(NPC_ID) {}

void bertram_greta_talk() {}

void bertram_ballad() {}

void bertram_plaque(uint8_t) {}

void bertram_talk() {}

void bertram_linnet_talk() {}

void bertram_basket() {}

void bertram_fight_won() {}

void bertram_tale_played() {}

void bertram_truth_played() {}

void chains_hoist() {}

void story_tower_cleared() {}

void story_garrick_arrived() {}

void story_moon_wolf_run_into() {}

void story_watchtower_rest() {}


void stonehaven_edda() {}
void stonehaven_iven() {}
void stonehaven_receipt() {}
void stonehaven_map() {}

void try_mine_torch() {}
void sella_talk() {}
void warn_bram() {}
void venlor_key() {}
namespace madness {
void turn(FLAG) {}
void treasure() {}
void circle() {}
void erase_circle() {}
void home() {}
void visit() {}
void won() {}
} // namespace madness
namespace crossing {
void bram() {}
void rook() {}
void edda() {}
void wave_won() {}
} // namespace crossing
namespace bridge {
void tamsin() {}
void bell() {}
void roll(bool) {}
void reset() {}
void loop() {}
void haul() {}
} // namespace bridge

bool rubbing_available(uint8_t) {
    return false;
}

bool bertram_thread_marker(uint8_t, TilePos&) {
    return false;
}

bool rubbing_eligible(uint8_t) {
    return false;
}

namespace seal {
void operate(uint8_t) {}

TilePos nearest() {
    return {};
}
} // namespace seal
