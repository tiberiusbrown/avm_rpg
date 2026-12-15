#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Bell of the Dead (quests/bell_of_the_dead.h). The traveler stands at the oldest grave of the
// abbey's graveyard, and the ground heaves: a knight's ghost rises from the stone and steps back to
// the grass behind it, with a bell that hangs in the air above its head and swings and swings.
// Brother Ambrose, who keeps the graves, reads the knight's story from the burial book, and the
// knight's honor guard, two skeletons and a zombie, marches in from the east, late. The scene ends
// as they close on the traveler. The farewell that follows their fight shows the knight salute
// and drift away with his bell, and the scene is shown rather than told: the ghost never speaks,
// and the bell, which is drawn and moves, is heard by nobody with the sound off.

namespace {

// Slots draw in order where actors stand on the same row, so the bell comes before the people.
constexpr uint8_t BELL = 0, GHOST = 1, AMBROSE = 2, ALDEN = 3, GUARD_A = 4, GUARD_B = 5, ZOMBIE = 6;
constexpr uint8_t ALDEN_ROW = 0, AMBROSE_ROW = 36, GUARD_ROW = 23, ZOMBIE_ROW = 24, GHOST_ROW = 27;
constexpr uint8_t EFFECT = 0;

// Offsets from the oldest grave, in tiles.
constexpr TilePos at_grave(int8_t dx, int8_t dy) {
    TilePos from = positions::OldestGrave;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

// The knight stands in the grass behind his stone, and his bell hangs above him.
constexpr TilePos KNIGHT = at_grave(0, -1), HANGING = at_grave(0, -2);

// The people of the scene stand where the traveler can see all of them: the traveler south of the
// stone, and Ambrose with his book to the north-east.
void stand() {
    cutscene_place(AMBROSE, AMBROSE_ROW, at_grave(2, -2), WEST);
    cutscene_place(ALDEN, ALDEN_ROW, at_grave(0, 1), NORTH);
}

// The bell swings for as long as its facing is east, and hangs still when it is south.
RPG_NOINLINE bool ring(uint8_t frames) {
    cutscene_face(BELL, EAST);
    sfx_play(SFX_CRYSTAL_CHIME);
    return cutscene_wait(frames);
}

} // namespace

bool cutscene_bell() {
    cutscene_set_scene(at_grave(1, 0));
    stand();
    if(!cutscene_fade_in(5) || !cutscene_wait(12))
        return false;

    // The ground heaves under the stone, and the knight rises out of it and steps back.
    sfx_play(SFX_GUARDIAN_STIR);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_SWIRL, at_grave(0, 0), 40);
    if(!cutscene_wait(40))
        return false;
    cutscene_place(GHOST, GHOST_ROW, at_grave(0, 0), SOUTH, CUTSCENE_ARRIVE_BLINK);
    sfx_play(SFX_CHAIN_RATTLE);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    cutscene_walk(GHOST, KNIGHT, 2);
    if(!cutscene_wait_actors())
        return false;

    // The bell comes after him, and rings.
    cutscene_place(BELL, BELL_ROW, HANGING, SOUTH, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES) || !ring(40))
        return false;
    cutscene_face(AMBROSE, SOUTH);
    dialog::bell_of_the_dead::rising();
    if(!ring(24))
        return false;
    dialog::bell_of_the_dead::book();

    // The honor guard arrives along the path from the east: the first skeleton goes to the
    // traveler's side, and the others follow it into line.
    cutscene_face(BELL, SOUTH);
    cutscene_face(GHOST, EAST);
    cutscene_place(GUARD_A, GUARD_ROW, at_grave(6, 0), WEST);
    cutscene_place(GUARD_B, GUARD_ROW, at_grave(7, 0), WEST);
    cutscene_place(ZOMBIE, ZOMBIE_ROW, at_grave(8, 0), WEST);
    cutscene_walk(GUARD_A, at_grave(1, 1), 2);
    cutscene_walk(GUARD_B, at_grave(1, 0), 2);
    cutscene_walk(ZOMBIE, at_grave(2, 0), 2);
    if(!cutscene_wait(70))
        return false;
    cutscene_face(AMBROSE, EAST);
    dialog::bell_of_the_dead::guard();
    sfx_play(SFX_STEP);
    cutscene_face(ALDEN, EAST);
    return cutscene_wait_actors() && cutscene_wait(14) && cutscene_fade_out(6);
}

bool cutscene_bell_farewell() {
    cutscene_set_scene(at_grave(1, 0));
    stand();
    cutscene_place(GHOST, GHOST_ROW, KNIGHT, SOUTH);
    cutscene_place(BELL, BELL_ROW, HANGING, SOUTH);
    cutscene_face(ALDEN, NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;

    // The knight looks at the traveler and the bell rings once for him, the way a salute is
    // given, and then it hangs still.
    if(!ring(40))
        return false;
    cutscene_face(BELL, SOUTH);
    if(!cutscene_wait(20))
        return false;

    // He drifts north with the bell, and is gone.
    cutscene_face(AMBROSE, SOUTH);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_CASCADE, KNIGHT, 48);
    cutscene_walk(GHOST, at_grave(0, -4), 4, CUTSCENE_WALK_LEAVE);
    cutscene_walk(BELL, at_grave(0, -5), 4, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors() || !cutscene_wait(16))
        return false;
    dialog::bell_of_the_dead::farewell();
    return cutscene_wait(12) && cutscene_fade_out(6);
}
