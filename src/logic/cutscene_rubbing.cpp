#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "overlay.h"
#include "quests/rubbings.h"
#include "sfx.h"

#include <avm.h>

// The traveler steps onto a burned mark with the paper in hand and takes the rubbing: the traveler
// says what the mark is and that it must be recorded, the paper goes down, and the charcoal goes
// back and forth. The same scene serves all four marks, each in its own place on the map. The scene
// has no creatures: the ones that guard a mark are the world's, and the traveler is among them
// only after it.

namespace {

constexpr uint8_t ALDEN = 0, ALDEN_ROW = 0;
// The charcoal goes back and forth, and each stroke scrapes.
constexpr uint8_t STROKES = 6, STROKE_FRAMES = 14;

bool last_to_copy(uint8_t site);

// What the traveler says of the mark at `site`, before taking the rubbing.
RPG_NOINLINE void remark(uint8_t site) {
    switch(site) {
        case RUBBING_EAST:
            dialog::rubbings::rub_east();
            break;
        case RUBBING_OAK:
            dialog::rubbings::rub_oak();
            break;
        case RUBBING_QUARRY:
            if(last_to_copy(site) ||
               !(rubbed(RUBBING_EAST) || rubbed(RUBBING_OAK) || rubbed(RUBBING_RUINS)))
                dialog::rubbings::rub_quarry_first();
            else
                dialog::rubbings::rub_quarry();
            break;
        default:
            dialog::rubbings::rub_ruins();
    }
}

// Whether the three marks besides `site` are copied: this one is the last.
RPG_NOINLINE bool last_to_copy(uint8_t site) {
    for(uint8_t other = 0; other < RUBBING_SITES; ++other)
        if(other != site && !rubbed(other))
            return false;
    return true;
}

} // namespace

bool cutscene_rubbing() {
    uint8_t const site = rubbings_site_here();
    TilePos const mark = rubbing_mark(site);

    cutscene_set_scene(mark);
    cutscene_decal(mark, OVERLAY_SCORCH_NORTH_WEST);
    // The traveler stands on the mark's lower left cell, which leaves the other three in view.
    cutscene_place(ALDEN, ALDEN_ROW, {mark.area, mark.x, (uint8_t)(mark.y + 1)}, NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(24))
        return false;

    remark(site);
    if(!cutscene_wait(12))
        return false;
    for(uint8_t stroke = 0; stroke < STROKES; ++stroke) {
        cutscene_face(ALDEN, stroke & 1 ? WEST : EAST);
        sfx_play(SFX_SCRAPE_OPEN);
        if(!cutscene_wait(STROKE_FRAMES))
            return false;
    }
    cutscene_face(ALDEN, NORTH);
    if(!cutscene_wait(20))
        return false;
    if(last_to_copy(site))
        dialog::rubbings::rubbed_all();
    return cutscene_wait(10) && cutscene_fade_out(5);
}
