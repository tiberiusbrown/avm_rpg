#pragma once
#include "area_ids.h"
#include "music_ids.h"
#include "rpg.h"

// The song an area plays while the player explores it. Every area names its song here, so a
// new score for an area replaces its line and nothing else. MUSIC_PEACEFUL stands for the three
// peaceful songs, which take turns.
constexpr MUSIC_TRACK area_music(uint8_t area) {
    switch(area) {
        case AREA_OUTDOOR: return MUSIC_PEACEFUL;
        case AREA_VILLAGE_INTERIORS: return MUSIC_PEACEFUL;
        case AREA_ABBEY_INTERIORS:
        case AREA_STONEHAVEN_INTERIORS:
        case AREA_ARCHIVE_VAULT:
        case AREA_STONEHAVEN_FORTRESS:
            return MUSIC_PEACEFUL;
        case AREA_BARN:
        case AREA_WATCHTOWER:
            return MUSIC_PEACEFUL;
        case AREA_VILLAGE_CAVES: return MUSIC_CAVE;
        case AREA_VENLOR:
        case AREA_RITUAL:
            return MUSIC_CREEPY;
        case AREA_HOLLOW_MOUNTAIN:
        case AREA_SEAL_CHAMBER:
        case AREA_UNDERCROFT:
        case AREA_MALREC_CELLAR:
        case AREA_LASER_VAULT:
        case AREA_MIRROR_ROOM:
            return MUSIC_CAVE;
        case AREA_INSCRIPTION_SHRINE:
            return MUSIC_CAVE;
        case AREA_CRYSTAL_CAVE:
        case AREA_RUNIC_CAVE:
        case AREA_BARN_CELLAR:
        case AREA_SOUTHERN_MINE:
            return MUSIC_CAVE;
        default: return MUSIC_DEFAULT;
    }
}

inline constexpr uint8_t PEACEFUL_SONG_COUNT = 3;
inline constexpr MUSIC_TRACK PEACEFUL_SONGS[PEACEFUL_SONG_COUNT] PROGMEM = {
    MUSIC_PEACEFUL,
    MUSIC_PEACEFUL2,
    MUSIC_PEACEFUL3,
};

// The place of a song in PEACEFUL_SONGS, or PEACEFUL_SONG_COUNT for a song that is not peaceful.
constexpr uint8_t peaceful_index(MUSIC_TRACK track) {
    uint8_t index = 0;
    while(index < PEACEFUL_SONG_COUNT && PEACEFUL_SONGS[index] != track)
        ++index;
    return index;
}

// The shuffle's next song, chosen by a random number: any peaceful song but `last`.
constexpr MUSIC_TRACK peaceful_after(MUSIC_TRACK last, uint8_t random) {
    uint8_t index = peaceful_index(last);
    index = index == PEACEFUL_SONG_COUNT ? random % PEACEFUL_SONG_COUNT
                                         : (index + 1 + random % 2) % PEACEFUL_SONG_COUNT;
    return PEACEFUL_SONGS[index];
}

// The songs of battle. Each battle chooses one and keeps it to the end.
inline constexpr uint8_t BATTLE_SONG_COUNT = 2;
inline constexpr MUSIC_TRACK BATTLE_SONGS[BATTLE_SONG_COUNT] PROGMEM = {
    MUSIC_BATTLE,
    MUSIC_BATTLE2,
};

constexpr MUSIC_TRACK battle_song(uint8_t random) {
    return BATTLE_SONGS[random % BATTLE_SONG_COUNT];
}

// Queue a different song with the interpreter's asynchronous music fade.
// Same-song requests leave playback alone; master/SFX volume is unchanged.
void music_play(MUSIC_TRACK track);
// music_play for the song of the area the player is in. Among the peaceful songs, one that already
// plays carries on.
void music_play_area();
// music_play for one of the battle songs, chosen at random.
void music_play_battle();
// Starts the next peaceful song when a shuffled one has ended. Every waiting loop calls this.
void music_update();
// Loops the playing song, so that no other follows it.
void music_hold();
// The song that plays or that a fade has queued. While sound is off, the song that turning it on
// starts. MUSIC_COUNT when there is none.
MUSIC_TRACK music_current();
// Silences the music until the next music_play.
void music_stop();
char const PROGMEM* music_title(MUSIC_TRACK track);
