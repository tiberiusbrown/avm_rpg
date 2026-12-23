#include "story_stub.h"

#include "logic/stone_guardian.h"

#include <stdio.h>
#include <stdlib.h>

static StoryEvent events[STORY_LOG_CAPACITY];
static unsigned event_count;
static unsigned battle_count;
static unsigned join_count;
static NPC_ID last_join = NPC_NONE;
static BATTLE_RESULT next_result = BATTLE_VICTORY;
static uint8_t next_choice;
static int following_choice = -1;

static SfxRecord sounds[SFX_LOG_CAPACITY];
static unsigned sound_count;

static uint8_t faded_bits;

// The outgoing world is still on screen here, so a test can see what it is drawn from.
void fade_world_out() {
    faded_bits = game.transient_bits.read_byte(0);
}

uint8_t story_stub_faded_bits() {
    return faded_bits;
}

void fade_world_in() {}

void input_wait_frame() {}

// The guardian's scenes only draw.
void stone_guardian_rise(TilePos) {}

void stone_guardian_crumble(TilePos) {}

void dialog_close() {}

static void (*panel_hook)();

void story_stub_set_panel_hook(void (*hook)()) {
    panel_hook = hook;
}

// A conversation that hands over a reward shows the quest panels at once. Without a hook they stay
// queued for the test to take.
void show_quest_updates() {
    if(panel_hook)
        panel_hook();
}

uint8_t dialog_options_ex(char const* const*, uint8_t count, bool allow_back) {
    if(next_choice >= count && !(allow_back && next_choice == 255))
        abort();
    uint8_t answer = next_choice;
    if(following_choice >= 0) {
        next_choice = following_choice;
        following_choice = -1;
    }
    return answer;
}

uint8_t dialog_options_ex(NPC_ID, char const* const* options, uint8_t count, bool allow_back) {
    return dialog_options_ex(options, count, allow_back);
}

void story_stub_set_choice(uint8_t choice, int following) {
    following_choice = following;
    next_choice = choice;
}

static void record(StoryEvent event) {
    if(event_count == STORY_LOG_CAPACITY) {
        fprintf(stderr, "story log full\n");
        exit(1);
    }
    events[event_count++] = event;
}

void story_stub_reset(BATTLE_RESULT result) {
    event_count = 0;
    battle_count = 0;
    join_count = 0;
    last_join = NPC_NONE;
    next_result = result;
    next_choice = 0;
    following_choice = -1;
}

void story_stub_set_result(BATTLE_RESULT result) {
    next_result = result;
}

void story_stub_record_dialog(char const* text) {
    record({STORY_EVENT_DIALOG, text, nullptr});
}

// Records the call and returns the configured result at once. It never runs a display loop.
PLAY_EXIT battle_show(BattleEncounter const PROGMEM* encounter) {
    ++battle_count;
    record({STORY_EVENT_BATTLE, nullptr, encounter});
    if(next_result == BATTLE_VICTORY)
        return PLAY_CONTINUE;
    // A lost duel is no defeat of the game.
    return encounter->duel ? PLAY_DUEL_LOST : PLAY_GAME_OVER;
}

unsigned story_stub_count() {
    return event_count;
}

StoryEvent const& story_stub_event(unsigned index) {
    return events[index];
}

unsigned story_stub_battles() {
    return battle_count;
}

void party_joined(NPC_ID id) {
    ++join_count;
    last_join = id;
}

unsigned story_stub_joins() {
    return join_count;
}

NPC_ID story_stub_last_join() {
    return last_join;
}

// The requests are kept up to the log's capacity, and later ones only count against the total.
static void record_sound(SfxRecord record) {
    if(sound_count < SFX_LOG_CAPACITY)
        sounds[sound_count] = record;
    ++sound_count;
}

void sfx_play(SFX effect, SFX then) {
    record_sound({effect, then, false});
}

void sfx_ambient(SFX effect) {
    record_sound({effect, SFX_NONE, true});
}

void sfx_stub_reset() {
    sound_count = 0;
}

unsigned sfx_stub_count() {
    return sound_count;
}

SfxRecord const& sfx_stub_record(unsigned index) {
    return sounds[index];
}
