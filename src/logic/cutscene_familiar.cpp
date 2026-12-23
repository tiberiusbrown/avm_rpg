#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// Malrec's familiar is a giant rat. It never speaks: it sneezes, squeaks and runs.

namespace {

constexpr uint8_t ALDEN = 0, FAMILIAR = 1, RAT_A = 2, RAT_B = 3, MALREC = 2;
constexpr uint8_t ALDEN_ROW = 0, RAT_ROW = 16, MALREC_ROW = 31;
constexpr uint8_t PUFF = 0;

// Offsets from a tile, in tiles.
constexpr TilePos beside(TilePos from, int8_t dx, int8_t dy) {
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

// A sneeze: a hiss and a small burst over the rat.
void sneeze(TilePos at) {
    sfx_play(SFX_BAT_SQUEAK, SFX_STEAM_HISS);
    cutscene_effect(PUFF, CUTSCENE_EFFECT_BURST, at, 12);
}

} // namespace

namespace {

// Malrec is held in the cell below the keep or in the abbey, and the traveler stands where they
// spoke to him: south of the bars at the cell, and east of him at the abbey. The positions are
// template arguments, so that each is a constant of the script.
template <TilePos MALREC_AT, int8_t TRAVELER_DX, int8_t TRAVELER_DY> bool escape_scene() {
    constexpr TilePos traveler = beside(MALREC_AT, TRAVELER_DX, TRAVELER_DY);
    constexpr TilePos hood = beside(MALREC_AT, -1, 0);
    cutscene_set_scene(beside(MALREC_AT, 0, 1));
    cutscene_place(MALREC, MALREC_ROW, MALREC_AT, SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, traveler, TRAVELER_DX ? WEST : NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;

    // Something small and crowned steps out of the hood and sniffs the air.
    cutscene_place(FAMILIAR, RAT_ROW, hood, WEST, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES) || !cutscene_wait(16))
        return false;
    sneeze(hood);
    if(!cutscene_wait(14))
        return false;

    // It bolts, and the traveler turns to watch it go.
    cutscene_walk(FAMILIAR, beside(MALREC_AT, -6, 0), 1, CUTSCENE_WALK_LEAVE);
    cutscene_face(ALDEN, WEST);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors() || !cutscene_wait(14))
        return false;
    dialog::wizards_familiar::bolted();
    return cutscene_wait(8) && cutscene_fade_out(6);
}

} // namespace

bool cutscene_familiar_escape() {
    if(game.get_flag(FLAG_ABBEY_CUSTODY))
        return escape_scene<positions::MalrecAbbey, 1, 0>();
    return escape_scene<positions::MalrecCell, 0, 2>();
}

namespace {

// The bedroom as the camera frames it for the rat's first scene: the hall, the doorway and the
// five-tile floor.
void frame_bedroom(TilePos nest) {
    cutscene_set_scene(beside(nest, -1, -1));
    cutscene_shift_camera(-8, 8);
}

} // namespace

bool cutscene_familiar_nest() {
    constexpr TilePos nest = positions::RatNest;
    frame_bedroom(nest);
    cutscene_place(ALDEN, ALDEN_ROW, positions::RatHall, EAST);
    cutscene_place(FAMILIAR, RAT_ROW, nest, WEST);
    if(!cutscene_fade_in(2))
        return false;

    // The traveler walks up to the nest, and the rat looks up from it.
    cutscene_walk(ALDEN, beside(nest, -4, 0), 2);
    if(!cutscene_wait_actors() || !cutscene_wait(10))
        return false;
    dialog::wizards_familiar::nest();

    // It sneezes, and the sneeze brings two more.
    sneeze(nest);
    if(!cutscene_wait(14))
        return false;
    dialog::wizards_familiar::sneeze();
    sfx_play(SFX_SUMMON_SMOKE);
    cutscene_place(RAT_A, RAT_ROW, beside(nest, -1, -1), WEST, CUTSCENE_ARRIVE_SMOKE);
    cutscene_place(RAT_B, RAT_ROW, beside(nest, -1, 1), WEST, CUTSCENE_ARRIVE_SMOKE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;

    // The familiar scuttles behind them.
    cutscene_walk(FAMILIAR, beside(nest, 1, 0), 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(FAMILIAR, WEST);
    dialog::wizards_familiar::summoned();
    return cutscene_wait(8) && cutscene_fade_out(2);
}

bool cutscene_familiar_after() {
    constexpr TilePos nest = positions::RatNest;
    frame_bedroom(nest);
    cutscene_place(ALDEN, ALDEN_ROW, beside(nest, -4, 0), EAST);
    cutscene_place(FAMILIAR, RAT_ROW, nest, WEST);
    if(!cutscene_fade_in(2))
        return false;

    // Alone at last, the rat sneezes once more, and curls up on its nest.
    cutscene_walk(ALDEN, beside(nest, -2, 0), 2);
    if(!cutscene_wait_actors() || !cutscene_wait(10))
        return false;
    sneeze(nest);
    if(!cutscene_wait(16))
        return false;
    cutscene_face(FAMILIAR, SOUTH);
    if(!cutscene_wait(24))
        return false;
    dialog::wizards_familiar::beaten();
    return cutscene_wait(8) && cutscene_fade_out(2);
}
