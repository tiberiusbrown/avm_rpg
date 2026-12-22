#ifndef JUKEBOX_H
#define JUKEBOX_H

#include "music_ids.h"
#include "rpg.h"

inline constexpr uint8_t JUKEBOX_WIDTH = 128;
inline constexpr uint8_t JUKEBOX_ROWS = 5;
inline constexpr uint8_t JUKEBOX_FIRST_BASELINE = 22;
inline constexpr uint8_t JUKEBOX_ROW_STEP = 7;

// The list holds the whole song catalog, which is in title order: a row is a MUSIC_TRACK.
struct JukeboxView {
    uint8_t selected; // The row of the cursor.
    uint8_t first;    // The first row shown.
};

// Scrolls the list so that the cursor is shown.
constexpr void jukebox_reconcile(JukeboxView& view) {
    if(view.selected < view.first)
        view.first = view.selected;
    else if(view.selected >= view.first + JUKEBOX_ROWS)
        view.first = (uint8_t)(view.selected - JUKEBOX_ROWS + 1);
}

// Opens with the cursor on the playing song, or at the top when none plays.
constexpr JukeboxView jukebox_open(MUSIC_TRACK playing) {
    JukeboxView view{};
    if(playing < MUSIC_COUNT)
        view.selected = playing;
    jukebox_reconcile(view);
    return view;
}

constexpr void jukebox_move(JukeboxView& view, bool down) {
    if(down)
        view.selected = view.selected + 1 == MUSIC_COUNT ? 0 : view.selected + 1;
    else
        view.selected = view.selected ? view.selected - 1 : MUSIC_COUNT - 1;
    jukebox_reconcile(view);
}

void render_jukebox(uint8_t revealed, bool closing, JukeboxView const& view);

#endif
