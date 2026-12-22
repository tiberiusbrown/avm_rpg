#include "rpg.h"

#include <avm.h>
#include "ambient.h"
#include "music.h"
#include "sfx.h"

struct SfxTrack {
    void const AVM_PROGMEM* data;
};

#include "sfx_data.h"
static_assert(sizeof(SFX_TRACKS) / sizeof(SFX_TRACKS[0]) == SFX_COUNT);

constexpr uint8_t VOLUME_STEP = 255 / OPTION_VOLUME_MAX;

// Disabling the audio hardware stops playback. Remember the song to start when enabled again.
static void const PROGMEM* muted_song;

// The last peaceful song that the shuffle chose, with SHUFFLING set while it plays through once and
// another is to follow it.
static constexpr uint8_t SHUFFLING = 0x80;
static uint8_t shuffle;

// The status bits that say the music plays or is paused.
constexpr uint8_t MUSIC_STATUS_ACTIVE = 1 | 2;

static uint8_t music_random() {
    return (uint8_t)(ambient_hash((uint16_t)avm_millis()) >> 4);
}

static MUSIC_TRACK shuffle_next() {
    return peaceful_after((MUSIC_TRACK)(shuffle & (uint8_t)~SHUFFLING), music_random());
}

static void const PROGMEM* requested_song() {
    auto pending = avm_audio_get_fade_song();
    return pending ? pending : avm_audio_get_music();
}

void music_play(MUSIC_TRACK track) {
    // A song asked for by name loops. Only the shuffle's songs play through once.
    music_hold();
    auto song = MUSIC_TRACKS[track].data;
    if(game.options.disabled) {
        muted_song = song;
        return;
    }

    // While a fade runs, the queued song is the one that will play, not the one fading out.
    // Asking for the fading song then replaces the queue and restarts it.
    if(requested_song() != song)
        avm_audio_play_fade(song);
}

// Out of line: inlined into the exploration loop, a constant song pointer would be held on the
// stack across that loop, under every deep path.
RPG_NOINLINE void music_play_area() {
    MUSIC_TRACK song = area_music(game.area);
    if(song != MUSIC_PEACEFUL) {
        music_play(song);
        return;
    }

    // A peaceful song that already plays carries on, so that a door never restarts it.
    song = music_current();
    if(peaceful_index(song) == PEACEFUL_SONG_COUNT)
        song = shuffle_next();
    music_play(song);
    avm_audio_music_loop(0);
    shuffle = SHUFFLING | song;
}

RPG_NOINLINE void music_play_battle() {
    music_play(battle_song(music_random()));
}

RPG_NOINLINE void music_update() {
    // Silence with the sound off, or while a fade has yet to start its song, is no song's end.
    if(!(shuffle & SHUFFLING) || (avm_audio_status() & MUSIC_STATUS_ACTIVE) ||
       game.options.disabled || avm_audio_get_fade_song())
        return;

    MUSIC_TRACK next = shuffle_next();
    shuffle = SHUFFLING | next;
    avm_audio_play(MUSIC_TRACKS[next].data);
}

void music_hold() {
    shuffle &= (uint8_t)~SHUFFLING;
    avm_audio_music_loop(1);
}

MUSIC_TRACK music_current() {
    auto song = game.options.disabled ? muted_song : requested_song();
    uint8_t track = 0;
    while(track < MUSIC_COUNT && MUSIC_TRACKS[track].data != song)
        ++track;
    return (MUSIC_TRACK)track;
}

void music_stop() {
    avm_audio_stop();
    // A stop during a fade drops the queued song but leaves the music at the faded level.
    avm_audio_music_volume(game.options.music * VOLUME_STEP);
}

char const PROGMEM* music_title(MUSIC_TRACK track) {
    return MUSIC_TRACKS[track].title;
}

// The effect that waits for the playing one to end, plus one, so that zero means none.
static uint8_t sfx_waiting;

// The status bit that says an effect is playing.
constexpr uint8_t SFX_STATUS_PLAYING = 4;

RPG_NOINLINE void sfx_play(SFX effect, SFX then) {
    sfx_waiting = 0;
    if(effect == SFX_NONE) {
        effect = then;
        then = SFX_NONE;
    }
    // A muted effect still takes the music's voices, so silence means no effect at all.
    if(effect == SFX_NONE || game.options.disabled || !game.options.sfx)
        return;

    avm_audio_sfx(SFX_TRACKS[effect].data);
    if(then != SFX_NONE)
        sfx_waiting = (uint8_t)(then + 1);
}

RPG_NOINLINE void sfx_ambient(SFX effect) {
    if(effect == SFX_NONE || sfx_waiting || (avm_audio_status() & SFX_STATUS_PLAYING))
        return;
    sfx_play(effect);
}

RPG_NOINLINE void sfx_update() {
    if(!sfx_waiting || (avm_audio_status() & SFX_STATUS_PLAYING))
        return;
    SFX effect = (SFX)(sfx_waiting - 1);
    sfx_waiting = 0;
    // The player may have muted the effects while the first one played, in the Audio screen.
    if(!game.options.disabled && game.options.sfx)
        avm_audio_sfx(SFX_TRACKS[effect].data);
}

void sfx_menu_tick() {
    // Frames are 20 ms apart, so the clock at a press depends on when the player pressed.
    sfx_play(sfx_variant(SFX_MENU_TICKS_FIRST, SFX_MENU_TICKS_LAST, ambient_hash(avm_millis())));
}

uint8_t option_level(OPTION_ITEM item) {
    return item == OPTION_MUSIC ? game.options.music : game.options.sfx;
}

void option_toggle_audio() {
    game.options.disabled ^= 1;
    if(game.options.disabled) {
        muted_song = requested_song();
        sfx_waiting = 0;
        avm_audio_disable();
    } else if(muted_song) {
        avm_audio_play(muted_song);
        muted_song = nullptr;
    }
}

void option_adjust(OPTION_ITEM item, bool increase) {
    uint8_t level = option_level(item);
    if(increase ? level == OPTION_VOLUME_MAX : level == 0)
        return;
    level = (uint8_t)(level + (increase ? 1 : -1));
    if(item == OPTION_MUSIC) {
        // Finish a queued song change so its saved fade gain cannot undo this volume edit.
        auto pending = avm_audio_get_fade_song();
        if(pending)
            avm_audio_play(pending);
        game.options.music = level;
        avm_audio_music_volume(level * VOLUME_STEP);
    } else {
        game.options.sfx = level;
        avm_audio_sfx_volume(level * VOLUME_STEP);
    }
}

#ifdef RPG_DEVICE_QA
volatile uint16_t frame_serial;
volatile uint8_t frame_marker;
volatile uint8_t world_phase;

extern "C" __attribute__((noinline)) void rpg_frame_begin() {
    frame_marker = 1;
}

extern "C" __attribute__((noinline)) void rpg_frame_end() {
    frame_marker = 0;
    frame_serial = (uint16_t)(frame_serial + 1);
}

extern "C" __attribute__((noinline)) void rpg_render_begin() {
    frame_marker = 2;
}

extern "C" __attribute__((noinline)) void rpg_render_end() {
    frame_marker = 3;
}

// 1 from a frame's start to its wait for the next, and 2 once it is marked as a transition.
volatile uint8_t qa_frame_busy;

extern "C" __attribute__((noinline)) void rpg_qa_frame_start() {
    qa_frame_busy = 1;
}

extern "C" __attribute__((noinline)) void rpg_qa_frame_wait() {
    qa_frame_busy = 0;
}

extern "C" __attribute__((noinline)) void rpg_qa_frame_transition() {
    qa_frame_busy = 2;
}
#endif

bool game_load() {
    shop_requested = 0;
    if(!save_exists)
        return false;
    AudioOptions options = game.options;
    bool loaded = avm_load(&game, sizeof(game));
    game.options = options;
    if(!loaded || !save_restore()) {
        save_exists = false;
        game_start();
        return false;
    }
    return true;
}

void game_save() {
    avm_save(&game, sizeof(game));
    save_exists = true;
}

extern "C" void setup() {
    avm_set_frame_rate(50);
    avm_set_text_font(AVM_FONT_BR5D);
    avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    save_exists = avm_load(&game, sizeof(game)) && save_valid();
    if(!save_exists)
        game.options = AudioOptions{};
    if(game.options.music > OPTION_VOLUME_MAX)
        game.options.music = OPTION_VOLUME_MAX;
    if(game.options.sfx > OPTION_VOLUME_MAX)
        game.options.sfx = OPTION_VOLUME_MAX;
    avm_audio_music_volume(game.options.music * VOLUME_STEP);
    avm_audio_sfx_volume(game.options.sfx * VOLUME_STEP);
    game_start();
}

static RPG_NOINLINE void prepare_play(PLAY_EXIT action) {
    if(action == PLAY_LOAD)
        game_load();
    else if(action == PLAY_NEW_GAME)
        game_start();
    else {
        music_play(MUSIC_TITLE);
        title_screen();
    }
}

extern "C" void loop() {
    pre_title_screen();

    avm_audio_rate(AVM_AUDIO_RATE_16KHZ);
    avm_audio_music_loop(1);

    PLAY_EXIT action = PLAY_GAME_OVER;
    for(;;) {
        // Release the title and load frame before the opening scene borrows the stage.
        prepare_play(action);
        cutscene_play(story_cutscene_due());
        reveal_exploration();
        action = explore();
        RPG_QA_MARK(rpg_qa_frame_transition());
        sfx_waiting = 0;
        avm_audio_stop_sfx();
    }
}
