#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Vanishing Act (quests/vanishing_act.h). Six scenes: the weaver's empty house; Pettifer and
// Agnes in the western field, who leave two wolves in their place; the old act as it was played
// thirty years ago, which the poster in the cellar calls up; Agnes found in the Hall of Cabinets,
// and lost again; the town on the fair green, where she takes her name back; and the end of the
// show. Whenever the hat trades someone away, something else is left standing there.

namespace {

constexpr uint8_t ALDEN = 0, PETTIFER = 1, AGNES = 2, VOSS = 3, CROWD = 4;
constexpr uint8_t PROP = 7;
constexpr uint8_t ALDEN_ROW = 0, BARE_PETTIFER_ROW = 2, VOSS_ROW = 4, AGNES_ROW = 15, WOLF_ROW = 17,
                  SPIDER_ROW = 19, PETTIFER_ROW = 46, ROSALIND_ROW = 47;
constexpr uint8_t EFFECT = 0, OTHER_EFFECT = 1;

constexpr TilePos from(TilePos origin, int8_t dx, int8_t dy) {
    return {origin.area, (uint8_t)(origin.x + dx), (uint8_t)(origin.y + dy)};
}

constexpr TilePos at_loom(int8_t dx, int8_t dy) {
    return from(positions::WeaverLoom, dx, dy);
}

constexpr TilePos at_stool(int8_t dx, int8_t dy) {
    return from(positions::LoomStool, dx, dy);
}

constexpr TilePos at_agnes(int8_t dx, int8_t dy) {
    return from(positions::HallAgnes, dx, dy);
}

constexpr TilePos on_stage(int8_t dx, int8_t dy) {
    return from(positions::FairGreenStage, dx, dy);
}

// Greta, Corin, and Alys stand in a row before the stage.
RPG_NOINLINE void gather_crowd() {
    cutscene_place(CROWD, 14, on_stage(-2, 1), NORTH);
    cutscene_place(CROWD + 1, 10, on_stage(2, 1), NORTH);
    cutscene_place(CROWD + 2, 8, on_stage(3, 1), NORTH);
}

RPG_NOINLINE bool step(uint8_t actor, TilePos to, DIRECTION then, uint8_t pace = 2) {
    cutscene_walk(actor, to, pace);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(actor, then);
    return true;
}

RPG_NOINLINE bool arrivals() {
    return cutscene_wait(CUTSCENE_ARRIVAL_FRAMES);
}

RPG_NOINLINE bool close(uint8_t frames) {
    return cutscene_wait(frames) && cutscene_fade_out(6);
}

} // namespace

// The room from the inside: somebody sits at the loom, the bolted door shakes and gives way, and
// whoever it is never turns round. What Agnes tore off her kidnapper's coat lies beside the loom.
bool cutscene_rose_house() {
    constexpr uint8_t ROSE = 1;
    constexpr TilePos entrance = positions::WeaverExit;
    cutscene_leave_player(at_loom(1, 1), EAST);
    cutscene_set_scene(at_loom(1, 1));
    cutscene_place(ROSE, SILK_ROSE_ROW, at_loom(1, 1), SOUTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(30))
        return false;
    sfx_play(SFX_STRIKE);
    if(!cutscene_wait(30))
        return false;
    cutscene_pan(from(entrance, 0, -1), 36);
    if(!cutscene_wait_camera())
        return false;
    sfx_play(SFX_STRIKE);
    if(!cutscene_wait(24))
        return false;
    sfx_play(SFX_SMASH);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_BURST, entrance);
    cutscene_place(PROP, WRECK_ROW, positions::WeaverDoorWreck, WRECK_DEBRIS);
    cutscene_place(ALDEN, ALDEN_ROW, entrance, NORTH);
    if(!cutscene_wait(24))
        return false;

    cutscene_pan(at_loom(1, 1), 64);
    if(!step(ALDEN, at_loom(1, 2), NORTH) || !cutscene_wait(30) ||
       !step(ALDEN, at_loom(0, 2), NORTH) || !step(ALDEN, at_loom(0, 1), NORTH, 3) ||
       !cutscene_wait(40))
        return false;
    cutscene_face(ALDEN, EAST);
    if(!cutscene_wait(20) || !step(ALDEN, at_loom(1, 1), EAST))
        return false;
    cutscene_remove(ROSE);
    return close(16);
}

// Alden comes on them from wherever he walked in, so the scene is laid out to face his side.
bool cutscene_rose_field() {
    TilePos const found{positions::LoomStool.area,
                        (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                        (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)};
    bool const east = found.x >= positions::LoomStool.x;
    DIRECTION const toward = east ? EAST : WEST, away = east ? WEST : EAST;
    // Counted from the stool, away from him.
    auto beyond = [&](int8_t dx, int8_t dy) { return at_stool(east ? (int8_t)-dx : dx, dy); };
    cutscene_leave_player(beyond(-1, 1), away);
    cutscene_set_scene(at_stool(0, 0));
    cutscene_place(PETTIFER, PETTIFER_ROW, beyond(1, 0), away);
    cutscene_place(AGNES, AGNES_ROW, beyond(2, 0), toward);
    cutscene_place(ALDEN, ALDEN_ROW, found, away);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;
    dialog::vanishing_act::scene_field();

    if(!step(ALDEN, beyond(-1, 1), away, 1))
        return false;
    cutscene_face(PETTIFER, toward);
    dialog::vanishing_act::scene_field_seen();

    // The trade: he takes her arm, and wolves stand where the two of them stood.
    sfx_play(SFX_ARCANE_SWIRL);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_SWIRL, beyond(1, 0), 44);
    cutscene_effect(OTHER_EFFECT, CUTSCENE_EFFECT_SWIRL, beyond(2, 0), 44);
    if(!cutscene_wait(44))
        return false;
    cutscene_place(PETTIFER, WOLF_ROW, beyond(1, 0), toward, CUTSCENE_ARRIVE_SMOKE);
    cutscene_place(AGNES, WOLF_ROW, beyond(2, 0), toward, CUTSCENE_ARRIVE_SMOKE);
    if(!arrivals() || !cutscene_wait(30))
        return false;
    sfx_play(SFX_LEAP);
    cutscene_walk(PETTIFER, beyond(0, 1), 1, CUTSCENE_WALK_DOWN_FIRST);
    cutscene_walk(AGNES, beyond(1, 1), 1, CUTSCENE_WALK_DOWN_FIRST);
    return cutscene_wait_actors() && close(6);
}

bool cutscene_rose_act() {
    if(!cutscene_caption(dialog::vanishing_act::caption_act()))
        return false;
    cutscene_set_scene(on_stage(0, 0));
    cutscene_place(PETTIFER, BARE_PETTIFER_ROW, on_stage(1, 0), SOUTH);
    cutscene_place(AGNES, ROSALIND_ROW, on_stage(-1, 0), SOUTH);
    cutscene_place(PROP, CABINET_ROW, on_stage(0, 0), SOUTH);
    cutscene_place(VOSS, VOSS_ROW, on_stage(-1, 1), NORTH);
    gather_crowd();
    if(!cutscene_fade_in(8))
        return false;
    dialog::vanishing_act::scene_act_open();

    // Rosalind steps in, and the door shuts behind her.
    cutscene_face(PROP, EAST);
    sfx_play(SFX_DOOR_OPEN);
    if(!cutscene_wait(20))
        return false;
    cutscene_walk(AGNES, on_stage(0, 0), 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(PROP, SOUTH);
    sfx_play(SFX_DOOR_CLOSE);
    if(!cutscene_wait(24))
        return false;
    sfx_play(SFX_ARCANE_SWIRL);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_SWIRL, on_stage(0, 0), 60);
    if(!cutscene_wait(70))
        return false;
    cutscene_face(PROP, EAST);
    sfx_play(SFX_DOOR_OPEN);
    if(!cutscene_wait(20))
        return false;

    // A scarecrow topples out in her place.
    cutscene_place(AGNES, SCARECROW_ROW, on_stage(0, 0), SOUTH);
    cutscene_walk(AGNES, on_stage(0, 1), 1, CUTSCENE_WALK_SLIDE);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(PETTIFER, WEST);
    dialog::vanishing_act::scene_act_empty();
    if(!step(VOSS, on_stage(-1, 0), EAST))
        return false;
    dialog::vanishing_act::scene_act_crowd();

    // The town runs him off the green, between the trees.
    cutscene_walk(PETTIFER, on_stage(5, 0), 1, CUTSCENE_WALK_LEAVE);
    cutscene_walk(CROWD, on_stage(-2, 0), 2);
    sfx_play(SFX_CLASH);
    if(!cutscene_wait(24))
        return false;
    cutscene_walk(CROWD + 1, on_stage(5, 0), 2, CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST);
    cutscene_walk(CROWD + 2, on_stage(5, 0), 2, CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST);
    return cutscene_wait_actors() && close(40);
}

bool cutscene_rose_agnes() {
    // The door that leads out is behind her.
    constexpr TilePos way_out = positions::HallWayOut, before = from(way_out, 0, 1);
    cutscene_leave_player(before, NORTH);
    cutscene_set_scene(at_agnes(0, 0));
    cutscene_place(AGNES, AGNES_ROW, at_agnes(0, 0), WEST);
    cutscene_place(ALDEN, ALDEN_ROW, at_agnes(-3, -2), EAST);
    if(!cutscene_fade_in(5) || !step(ALDEN, at_agnes(-1, 0), EAST))
        return false;
    dialog::vanishing_act::scene_agnes();

    cutscene_place(PETTIFER, PETTIFER_ROW, at_agnes(1, 0), WEST, CUTSCENE_ARRIVE_SMOKE);
    if(!arrivals())
        return false;
    cutscene_face(AGNES, EAST);
    dialog::vanishing_act::scene_agnes_taken();

    sfx_play(SFX_ARCANE_SWIRL);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_SWIRL, at_agnes(0, 0), 44);
    cutscene_effect(OTHER_EFFECT, CUTSCENE_EFFECT_SWIRL, at_agnes(1, 0), 44);
    if(!cutscene_wait(44))
        return false;
    cutscene_remove(PETTIFER);
    cutscene_place(AGNES, SCARECROW_ROW, at_agnes(0, 0), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    if(!arrivals() || !cutscene_wait(16))
        return false;

    // The rose that he carries answers the door behind her, which swings open.
    cutscene_pan(before, 40);
    if(!cutscene_wait_camera())
        return false;
    cutscene_face(ALDEN, NORTH);
    sfx_play(SFX_DOOR_UNLOCK, SFX_DOOR_OPEN);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_CASCADE, way_out, 60);
    if(!cutscene_wait(40))
        return false;
    cutscene_place(PROP, OPEN_DOOR_ROW, way_out, SOUTH);
    if(!cutscene_wait(24))
        return false;
    cutscene_walk(ALDEN, before, 2, CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(ALDEN, NORTH);
    return close(16);
}

bool cutscene_rose_finale() {
    cutscene_leave_player(on_stage(-2, 0), EAST);
    cutscene_set_scene(on_stage(0, 0));
    cutscene_place(VOSS, VOSS_ROW, on_stage(-1, 1), NORTH);
    gather_crowd();
    cutscene_place(PETTIFER, PETTIFER_ROW, on_stage(0, 0), SOUTH);
    cutscene_place(AGNES, AGNES_ROW, on_stage(1, 0), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, on_stage(-3, 0), EAST);
    if(!cutscene_fade_in(5) || !step(ALDEN, on_stage(-2, 0), EAST))
        return false;
    dialog::vanishing_act::scene_finale();

    // She turns to him, and for a moment she is the woman on the poster.
    if(!cutscene_wait(12))
        return false;
    cutscene_face(AGNES, WEST);
    cutscene_face(PETTIFER, EAST);
    sfx_play(SFX_ORB_LIGHT);
    cutscene_effect(EFFECT, CUTSCENE_EFFECT_CASCADE, on_stage(1, 0), 90);
    cutscene_place(AGNES, ROSALIND_ROW, on_stage(1, 0), WEST, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(70))
        return false;
    dialog::vanishing_act::scene_finale_mask();
    cutscene_place(AGNES, AGNES_ROW, on_stage(1, 0), WEST, CUTSCENE_ARRIVE_BLINK);
    if(!arrivals())
        return false;
    cutscene_face(PETTIFER, SOUTH);
    dialog::vanishing_act::scene_finale_turn();

    // The town scatters, and he trades for the beasts that stand in its place.
    cutscene_walk(AGNES, on_stage(5, 0), 1, CUTSCENE_WALK_LEAVE);
    cutscene_walk(CROWD, on_stage(-2, 4), 1, CUTSCENE_WALK_LEAVE);
    // A tree stands below the last of them.
    cutscene_walk(CROWD + 1, on_stage(1, 4), 1, CUTSCENE_WALK_LEAVE);
    cutscene_walk(CROWD + 2, on_stage(2, 3), 1, CUTSCENE_WALK_LEAVE);
    cutscene_walk(VOSS, on_stage(-1, 4), 1, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_ARCANE_SURGE);
    cutscene_place(CROWD, WOLF_ROW, on_stage(-1, 1), WEST, CUTSCENE_ARRIVE_SMOKE);
    cutscene_place(CROWD + 1, SPIDER_ROW, on_stage(1, 0), WEST, CUTSCENE_ARRIVE_SMOKE);
    cutscene_face(PETTIFER, WEST);
    return arrivals() && close(16);
}

bool cutscene_rose_after() {
    cutscene_leave_player(on_stage(-1, 0), EAST);
    cutscene_set_scene(on_stage(0, 0));
    cutscene_place(PETTIFER, BARE_PETTIFER_ROW, on_stage(0, 0), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, on_stage(-1, 0), EAST);
    cutscene_place(AGNES, AGNES_ROW, on_stage(1, 0), WEST);
    cutscene_place(VOSS, VOSS_ROW, on_stage(0, 1), NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(16))
        return false;
    dialog::vanishing_act::scene_after();

    // Voss steps out of his way and walks him off, and Agnes comes over to the hat.
    if(!step(VOSS, on_stage(1, 1), WEST))
        return false;
    cutscene_walk(PETTIFER, on_stage(-5, 1), 2, CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST);
    if(!cutscene_wait(20))
        return false;
    cutscene_walk(VOSS, on_stage(-5, 1), 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors() || !step(AGNES, on_stage(0, 0), WEST))
        return false;
    dialog::vanishing_act::scene_after_hat();
    return close(16);
}
