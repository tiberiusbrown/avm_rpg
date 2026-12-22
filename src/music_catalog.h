#pragma once
#include "area_ids.h"
#include "music_ids.h"
#include "rpg.h"

// The song an area plays while the player explores it. Every area names its song here, so a
// new score for an area replaces its line and nothing else.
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

// Queue a different song with the interpreter's asynchronous music fade.
// Same-song requests leave playback alone; master/SFX volume is unchanged.
void music_play(MUSIC_TRACK track);
// music_play for the song of the area the player is in.
void music_play_area();
// The song that plays or that a fade has queued. While sound is off, the song that turning it on
// starts. MUSIC_COUNT when there is none.
MUSIC_TRACK music_current();
// Silences the music until the next music_play.
void music_stop();
char const PROGMEM* music_title(MUSIC_TRACK track);
