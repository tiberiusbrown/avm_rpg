#pragma once
#include "music_ids.h"
#include "rpg.h"

// Queue a different song with the interpreter's asynchronous music fade.
// Same-song requests leave playback alone; master/SFX volume is unchanged.
void music_play(MUSIC_TRACK track);
// Plays the music of the zone the player is in (music_zones.h), and follows the player from zone to
// zone until a song is asked for by name. A song of the zone's that already plays carries on.
void music_play_area();
// Changes the music when the player has walked into another zone. Exploration calls this.
void music_follow();
// music_play for one of the battle songs, chosen at random.
void music_play_battle();
// Starts the zone's next song when one that takes turns has ended. Every waiting loop calls this.
void music_update();
// Loops the playing song, so that no other follows it, and stops following the player.
void music_hold();
// The song that plays or that a fade has queued. While sound is off, the song that turning it on
// starts. MUSIC_COUNT when there is none.
MUSIC_TRACK music_current();
// Silences the music until the next music_play.
void music_stop();
char const PROGMEM* music_title(MUSIC_TRACK track);
