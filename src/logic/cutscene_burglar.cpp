#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "logic/story.h"
#include "map_positions.h"
#include "npc.h"
#include "sfx.h"

// The Backward Burglar (quests/backward_burglar.h). Eight scenes: a night visit to Voss; three
// people who watch for a burglar and wish her a good evening; dinner for something else at Bess's
// handcart, and an invitation to tea; the strongroom in the flood winter; Osbert paying for his
// burglar, and paying for it; and his rounds with a wheelbarrow.

namespace {

constexpr uint8_t ALDEN = 0, BESS = 1, OSBERT = 2, VOSS = 3, IVEN = 4, FIRST = 5;
constexpr uint8_t ALDEN_ROW = 0, IVEN_ROW = 2, LOWEN_ROW = 3, VOSS_ROW = 4, GRETA_ROW = 14,
                  RAT_ROW = 16, BRUTE_ROW = 25, GOBLIN_ROW = 26;
constexpr uint8_t BOOT = cutscene_static_row(NPC_STATIC_BOOT),
                  BRASS_KEY = cutscene_static_row(NPC_STATIC_BRASS_KEY),
                  SLEEPER_HEAD = cutscene_static_row(NPC_STATIC_SLEEPER_HEAD),
                  SLEEPER_BODY = cutscene_static_row(NPC_STATIC_SLEEPER_BODY),
                  SNORE = cutscene_static_row(NPC_STATIC_SNORE),
                  BOOT_FLOUR = cutscene_static_row(NPC_STATIC_BOOT_FLOUR),
                  LADLE = cutscene_static_row(NPC_STATIC_LADLE),
                  SACK = cutscene_static_row(NPC_STATIC_SHEAF_SACK),
                  SACK_SPLIT = cutscene_static_row(NPC_STATIC_SACK_SPLIT),
                  WHEELBARROW = cutscene_static_row(NPC_STATIC_WHEELBARROW),
                  SPEAR = cutscene_static_row(NPC_STATIC_SPEAR),
                  CART = cutscene_static_row(NPC_STATIC_HANDCART),
                  PARCEL = cutscene_static_row(NPC_STATIC_PARCEL),
                  CLOAK = cutscene_static_row(NPC_STATIC_CLOAK);

constexpr TilePos from(TilePos origin, int8_t dx, int8_t dy) {
    return {origin.area, (uint8_t)(origin.x + dx), (uint8_t)(origin.y + dy)};
}

constexpr TilePos in_room(int8_t dx, int8_t dy) {
    return from(positions::VossQuarters, dx, dy);
}

constexpr TilePos in_street(int8_t dx, int8_t dy) {
    return from(positions::StakeoutSpot, dx, dy);
}

constexpr TilePos by_cart(int8_t dx, int8_t dy) {
    return from(positions::BessCart, dx, dy);
}

constexpr TilePos in_vault(int8_t dx, int8_t dy) {
    return from(positions::VaultStage, dx, dy);
}

constexpr TilePos in_square(int8_t dx, int8_t dy) {
    return from(positions::OsbertSquare, dx, dy);
}

// The strongroom is the storeroom under the Keep, and its door is the one behind the armory's
// counter.
constexpr TilePos in_store(int8_t dx, int8_t dy) {
    return from({positions::UndercroftCase.area, positions::UndercroftCase.x, 3}, dx, dy);
}

constexpr TilePos in_armory(int8_t dx, int8_t dy) {
    return from(positions::UndercroftDoor, dx, dy);
}

RPG_NOINLINE bool step(uint8_t actor, TilePos to, DIRECTION then, uint8_t pace = 2) {
    cutscene_walk(actor, to, pace);
    sfx_play(SFX_STEP);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(actor, then);
    return true;
}

RPG_NOINLINE void slide(uint8_t actor, TilePos to, uint8_t pace = 1) {
    cutscene_walk(actor, to, pace, CUTSCENE_WALK_SLIDE);
}

RPG_NOINLINE bool hit(TilePos at, SFX sound, uint8_t frames) {
    sfx_play(sound);
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, at);
    return cutscene_wait(frames);
}

RPG_NOINLINE bool close(uint8_t frames) {
    return cutscene_wait(frames) && cutscene_fade_out(6);
}

// Where the traveler stands when a region starts a scene.
RPG_NOINLINE void place_traveler() {
    cutscene_place(ALDEN, ALDEN_ROW,
                   {game.area, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                    (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)},
                   game.player.facing);
}

// ---- A Visitor ----

// The room from the head of the bed to the key, which are four tiles.
RPG_NOINLINE void visit_scene() {
    cutscene_set_scene(in_room(0, 0));
    cutscene_shift_camera(0, TILE / 2);
}

// He is fast asleep, unless he sleeps on the road these days.
RPG_NOINLINE bool visit_snore() {
    if(party_contains(NPC_VOSS))
        return cutscene_wait(40);
    cutscene_place(FIRST + 2, SNORE, in_room(-1, -1), SOUTH);
    if(!cutscene_wait(36))
        return false;
    cutscene_remove(FIRST + 2);
    return cutscene_wait(20);
}

// The door, and a small dark shape with a basket. The boot goes at the foot of the bed.
RPG_NOINLINE bool visit_night() {
    visit_scene();
    if(!party_contains(NPC_VOSS)) {
        cutscene_place(VOSS, SLEEPER_HEAD, in_room(-2, -1), SOUTH);
        cutscene_place(IVEN, SLEEPER_BODY, in_room(-2, 0), SOUTH);
    }
    if(!cutscene_fade_in(10) || !visit_snore() || !visit_snore())
        return false;
    sfx_play(SFX_DOOR_UNLOCK);
    if(!cutscene_wait(30))
        return false;
    cutscene_place(BESS, BESS_SHADE_ROW, in_room(0, 3), NORTH);
    if(!step(BESS, in_room(0, 1), WEST, 3) || !cutscene_wait(24) ||
       !step(BESS, in_room(-1, 1), WEST, 3))
        return false;
    sfx_play(SFX_PLATE_DOWN);
    cutscene_place(FIRST, BOOT, in_room(-2, 1), SOUTH);
    return cutscene_wait(40);
}

// She tucks him in, and something bright falls out of the basket on the way out.
RPG_NOINLINE bool visit_leaves() {
    if(!step(BESS, in_room(-1, 0), WEST, 3))
        return false;
    sfx_play(SFX_SWEEP);
    if(!cutscene_wait(20) || !visit_snore() || !step(BESS, in_room(0, 1), SOUTH, 3) ||
       !step(BESS, in_room(1, 2), WEST, 3))
        return false;
    cutscene_place(FIRST + 1, BRASS_KEY, positions::BurglarKey, SOUTH);
    sfx_play(SFX_CRYSTAL_CHIME);
    cutscene_effect(1, CUTSCENE_EFFECT_CASCADE, positions::BurglarKey, 30);
    if(!step(BESS, in_room(0, 2), SOUTH, 3) || !step(BESS, in_room(0, 3), SOUTH, 3))
        return false;
    cutscene_remove(BESS);
    sfx_play(SFX_DOOR_CLOSE);
    return cutscene_wait(50) && cutscene_fade_out(8);
}

// He shakes the boot out, and it is full of flour.
RPG_NOINLINE bool visit_flour() {
    cutscene_face(VOSS, SOUTH);
    for(uint8_t i = 0; i < 3; ++i) {
        cutscene_place(FIRST, BOOT, in_room(-1, 2), SOUTH);
        if(!cutscene_wait(12))
            return false;
        sfx_play(SFX_SWEEP);
        cutscene_place(FIRST, BOOT_FLOUR, in_room(-1, 2), SOUTH);
        if(!cutscene_wait(20))
            return false;
    }
    cutscene_remove(FIRST);
    return true;
}

// Morning. He finds it, and looks for whoever brought it.
RPG_NOINLINE bool visit_morning() {
    visit_scene();
    cutscene_place(FIRST, BOOT, in_room(-2, 1), SOUTH);
    cutscene_place(FIRST + 1, BRASS_KEY, positions::BurglarKey, SOUTH);
    cutscene_place(VOSS, VOSS_ROW, in_room(-1, 0), EAST);
    if(!cutscene_fade_in(8))
        return false;
    sfx_play(SFX_BIRD_CHIRP);
    if(!cutscene_wait(30) || !step(VOSS, in_room(-1, 1), WEST) || !cutscene_wait(40))
        return false;
    cutscene_face(VOSS, NORTH);
    if(!cutscene_wait(20))
        return false;
    cutscene_face(VOSS, EAST);
    if(!cutscene_wait(20))
        return false;
    cutscene_face(VOSS, WEST);
    if(!cutscene_wait(20))
        return false;
    cutscene_remove(FIRST);
    sfx_play(SFX_SWEEP);
    return cutscene_wait(24) && visit_flour() && step(VOSS, in_room(0, 1), SOUTH, 2) && close(40);
}

// ---- Keeping Watch ----

RPG_NOINLINE bool watch_out() {
    cutscene_set_scene(in_street(-1, 0));
    cutscene_place(IVEN, IVEN_ROW, positions::IvenWatch, WEST);
    cutscene_place(VOSS, VOSS_ROW, positions::VossWatch, EAST);
    cutscene_place(ALDEN, ALDEN_ROW, in_street(0, 0), WEST);
    if(!cutscene_fade_in(8) || !cutscene_wait(20))
        return false;
    dialog::backward_burglar::scene_watch();
    if(!cutscene_wait(20))
        return false;
    // The door beside them opens, and she comes round the three of them with her basket.
    sfx_play(SFX_DOOR_OPEN);
    cutscene_place(BESS, BESS_ROW, in_street(1, 0), SOUTH);
    if(!cutscene_wait(24) || !step(BESS, in_street(1, 1), WEST) ||
       !step(BESS, in_street(-1, 1), NORTH))
        return false;
    cutscene_face(ALDEN, SOUTH);
    cutscene_face(VOSS, SOUTH);
    cutscene_face(IVEN, SOUTH);
    dialog::backward_burglar::scene_watch_bess();
    cutscene_face(IVEN, WEST);
    cutscene_face(VOSS, EAST);
    return true;
}

// Into the cooper's house, which isn't hers, and out again with less in her basket.
RPG_NOINLINE bool watch_her() {
    constexpr TilePos door = positions::CooperDoor;
    if(!step(BESS, from(door, 0, 3), NORTH) || !step(BESS, from(door, 0, 1), NORTH))
        return false;
    sfx_play(SFX_DOOR_UNLOCK);
    if(!cutscene_wait(20))
        return false;
    cutscene_remove(BESS);
    cutscene_face(ALDEN, WEST);
    if(!cutscene_wait(70))
        return false;
    cutscene_place(BESS, BESS_ROW, from(door, 0, 1), SOUTH);
    sfx_play(SFX_DOOR_CLOSE);
    if(!cutscene_wait(20))
        return false;
    cutscene_face(BESS, NORTH);
    sfx_play(SFX_DOOR_UNLOCK);
    if(!cutscene_wait(24) || !step(BESS, from(door, 0, 3), EAST))
        return false;
    dialog::backward_burglar::scene_watch_back();
    cutscene_walk(BESS, from(door, -5, 3), 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait_actors() || !cutscene_wait(40))
        return false;
    cutscene_face(VOSS, WEST);
    dialog::backward_burglar::scene_watch_end();
    // The traveler looks after her, and nobody else does.
    return close(50);
}

// ---- Dinner Time ----

RPG_NOINLINE bool dinner_meet() {
    cutscene_set_scene(by_cart(1, 0));
    cutscene_place(FIRST, CART, positions::Handcart, SOUTH);
    cutscene_place(BESS, BESS_ROW, by_cart(0, 0), WEST);
    place_traveler();
    if(!cutscene_fade_in(5) || !step(ALDEN, by_cart(0, 1), NORTH))
        return false;
    cutscene_face(BESS, SOUTH);
    dialog::backward_burglar::scene_dinner();
    // He looks for himself.
    if(!step(ALDEN, by_cart(-1, 1), NORTH))
        return false;
    dialog_show(dialog::backward_burglar::cart());
    if(!step(ALDEN, by_cart(0, 1), NORTH))
        return false;
    // A sack comes from nowhere, and splits beside her.
    cutscene_place(FIRST + 1, SACK, by_cart(5, 0), SOUTH);
    sfx_play(SFX_FALL);
    slide(FIRST + 1, by_cart(1, 0));
    if(!cutscene_wait_actors())
        return false;
    cutscene_place(FIRST + 1, SACK_SPLIT, by_cart(1, 0), SOUTH);
    if(!hit(by_cart(1, 0), SFX_SMASH, 24))
        return false;
    cutscene_face(BESS, EAST);
    cutscene_face(ALDEN, EAST);
    dialog::backward_burglar::scene_dinner_sack();
    return true;
}

// For a moment a man in a cloak is on the road behind her, and then he is not. What he has called
// to dinner comes from the trees.
RPG_NOINLINE bool dinner_served() {
    cutscene_place(OSBERT, OSBERT_CLOAK_ROW, by_cart(4, 0), WEST, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES + 40))
        return false;
    cutscene_remove(OSBERT);
    sfx_play(SFX_SUMMON_BLINK);
    if(!cutscene_wait(30))
        return false;
    cutscene_place(VOSS, BRUTE_ROW, by_cart(5, 1), WEST);
    cutscene_place(IVEN, GOBLIN_ROW, by_cart(5, -1), WEST);
    sfx_play(SFX_RUMBLE);
    cutscene_walk(VOSS, by_cart(3, 1), 2);
    cutscene_walk(IVEN, by_cart(3, 0), 2);
    if(!cutscene_wait_actors())
        return false;
    dialog::backward_burglar::scene_dinner_guests();
    // He goes between them and her.
    return step(ALDEN, by_cart(1, 1), EAST, 1) && close(16);
}

// ---- The Flood Winter ----

// Rain, and two soldiers with their backs to the strongroom's door.
RPG_NOINLINE bool flood_guard() {
    cutscene_set_scene(in_armory(0, 2));
    cutscene_place(VOSS, VOSS_ROW, in_armory(-1, 1), SOUTH);
    cutscene_place(IVEN, IVEN_ROW, in_armory(1, 1), SOUTH);
    if(!cutscene_fade_in(8))
        return false;
    for(uint8_t i = 0; i < 4; ++i) {
        sfx_play(i == 2 ? SFX_RUMBLE : SFX_WATER_SPLASH);
        if(i == 2)
            cutscene_effect(1, CUTSCENE_EFFECT_FLASH, in_armory(0, 0));
        if(!cutscene_wait(28))
            return false;
    }
    dialog::backward_burglar::scene_flood_guard();
    return close(30);
}

RPG_NOINLINE TilePos hoard(uint8_t index) {
    static constexpr int8_t PLACES[5][2] = {{-2, -1}, {-1, -1}, {1, -1}, {2, -1}, {2, 0}};
    return in_store(PLACES[index][0], PLACES[index][1]);
}

RPG_NOINLINE void flood_store() {
    cutscene_set_scene(in_store(0, 0));
    for(uint8_t i = 0; i < 5; ++i)
        cutscene_place((uint8_t)(FIRST + i),
                       i == 1   ? BOOT
                       : i == 3 ? SPEAR
                                : PARCEL,
                       hoard(i), SOUTH);
}

// Behind the door somebody is suddenly there, and then nothing else is.
RPG_NOINLINE bool flood_theft() {
    cutscene_place(OSBERT, OSBERT_CLOAK_ROW, in_store(0, 0), SOUTH, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES + 30))
        return false;
    for(uint8_t i = 0; i < 5; ++i) {
        cutscene_face(OSBERT, i < 2 ? WEST : EAST);
        sfx_play(SFX_SWEEP);
        cutscene_effect(0, CUTSCENE_EFFECT_BURST, hoard(i));
        cutscene_remove((uint8_t)(FIRST + i));
        if(!cutscene_wait(20))
            return false;
    }
    // He puts his hood down to look at the bare room.
    cutscene_face(OSBERT, SOUTH);
    if(!cutscene_wait(30))
        return false;
    cutscene_place(OSBERT, OSBERT_ROW, in_store(0, 0), SOUTH);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(40))
        return false;
    dialog::backward_burglar::scene_flood_theft();
    if(!cutscene_wait(20))
        return false;
    cutscene_place(OSBERT, OSBERT_CLOAK_ROW, in_store(0, 0), SOUTH);
    if(!cutscene_wait(20))
        return false;
    cutscene_remove(OSBERT);
    sfx_play(SFX_SUMMON_BLINK);
    return cutscene_wait(40) && cutscene_fade_out(6);
}

// Morning. The treasurer blames the two of them, across the counter, and dismisses them. They lay
// their spears on it, and go round its end and out by the passage, Voss first.
RPG_NOINLINE bool flood_blame() {
    cutscene_set_scene(in_armory(0, 2));
    cutscene_place(VOSS, VOSS_ROW, in_armory(-1, 1), SOUTH);
    cutscene_place(IVEN, IVEN_ROW, in_armory(1, 1), SOUTH);
    cutscene_place(OSBERT, OSBERT_ROW, in_armory(0, 3), NORTH);
    if(!cutscene_fade_in(6) || !cutscene_wait(24))
        return false;
    dialog::backward_burglar::scene_flood_blame();
    for(uint8_t i = 0; i < 2; ++i) {
        uint8_t const who = i ? IVEN : VOSS;
        TilePos const counter = in_armory(i ? 1 : -1, 2);
        cutscene_place((uint8_t)(FIRST + i), SPEAR, counter, SOUTH);
        if(!hit(counter, SFX_CLASH, 24) || !step(who, in_armory(-2, 2), WEST))
            return false;
        cutscene_walk(who, in_armory(-5, 2), 2, CUTSCENE_WALK_LEAVE);
    }
    return cutscene_wait_actors() && close(20);
}

// And the treasurer, who is very sorry for everybody, gives away grain.
RPG_NOINLINE bool flood_grain() {
    cutscene_set_scene(in_square(-2, 1));
    cutscene_place(OSBERT, OSBERT_ROW, in_square(0, 0), SOUTH);
    cutscene_place(FIRST, GRETA_ROW, in_square(-1, 2), NORTH);
    cutscene_place(FIRST + 1, LOWEN_ROW, in_square(0, 2), NORTH);
    if(!cutscene_fade_in(6) || !cutscene_wait(20))
        return false;
    dialog::backward_burglar::scene_flood_grain();
    for(uint8_t i = 0; i < 2; ++i) {
        cutscene_place((uint8_t)(FIRST + 2 + i), SACK, in_square(0, 0), SOUTH);
        slide((uint8_t)(FIRST + 2 + i), in_square((int8_t)(i - 1), 1));
        sfx_play(SFX_SCRAPE_OPEN);
        if(!cutscene_wait(40))
            return false;
    }
    sfx_play(SFX_VICTORY);
    // Two men without spears go down the street behind them.
    cutscene_place(VOSS, VOSS_ROW, in_square(-5, -3), SOUTH);
    cutscene_place(IVEN, IVEN_ROW, in_square(-5, -4), SOUTH);
    cutscene_walk(VOSS, in_square(-5, 4), 3, CUTSCENE_WALK_LEAVE);
    cutscene_walk(IVEN, in_square(-5, 3), 3, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(90))
        return false;
    cutscene_face(OSBERT, WEST);
    return cutscene_wait(90) && cutscene_fade_out(8);
}

// ---- Paid in Full ----

RPG_NOINLINE bool paid_counted() {
    cutscene_set_scene(in_vault(0, 0));
    cutscene_place(OSBERT, OSBERT_ROW, in_vault(-1, 0), WEST);
    cutscene_place(FIRST, RAT_ROW, in_vault(-2, -1), EAST);
    cutscene_place(FIRST + 1, RAT_ROW, in_vault(-2, 1), EAST);
    cutscene_place(FIRST + 2, SACK_SPLIT, in_vault(-2, 0), SOUTH);
    place_traveler();
    if(!cutscene_fade_in(5))
        return false;
    for(uint8_t i = 0; i < 2; ++i) {
        sfx_play(SFX_BITE);
        if(!cutscene_wait(24))
            return false;
    }
    if(!step(ALDEN, in_vault(1, 0), WEST))
        return false;
    cutscene_face(OSBERT, EAST);
    dialog::backward_burglar::scene_paid();
    // She has come in behind the traveler.
    cutscene_place(BESS, BESS_ROW, in_vault(4, 2), WEST);
    return step(BESS, in_vault(2, 1), WEST) && cutscene_wait(40);
}

// The hood goes up, and nobody is there. The ladle is still falling when he speaks.
RPG_NOINLINE bool paid_vanishes() {
    cutscene_place(OSBERT, OSBERT_CLOAK_ROW, in_vault(-1, 0), EAST);
    sfx_play(SFX_SWEEP);
    if(!cutscene_wait(30))
        return false;
    cutscene_place(OSBERT, LADLE, in_vault(-1, 0), SOUTH);
    sfx_play(SFX_SUMMON_BLINK);
    slide(OSBERT, in_vault(-1, 1), 2);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_CLASH);
    cutscene_remove(FIRST);
    cutscene_remove(FIRST + 1);
    if(!cutscene_wait(20))
        return false;
    cutscene_place(VOSS, OSBERT_CLOAK_ROW, in_vault(3, 0), WEST, CUTSCENE_ARRIVE_BLINK);
    cutscene_place(FIRST, RAT_ROW, in_vault(1, -2), SOUTH, CUTSCENE_ARRIVE_BLINK);
    cutscene_place(FIRST + 1, RAT_ROW, in_vault(1, 2), NORTH, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    dialog::backward_burglar::scene_paid_behind();
    cutscene_face(ALDEN, EAST);
    cutscene_face(BESS, EAST);
    return close(24);
}

// ---- The Rounds ----

// One stop: the wheelbarrow, Osbert with Voss two steps behind him, Bess with her list, and
// somebody at their door. They come from the west, and to the shepherd's, which has the river
// there, from the east.
constexpr int8_t rounds_side(TilePos door) {
    return door == positions::ShepherdDoor ? 1 : -1;
}

RPG_NOINLINE void rounds_door(TilePos door, uint8_t owner) {
    int8_t const side = rounds_side(door);
    DIRECTION const ahead = side < 0 ? EAST : WEST;
    cutscene_set_scene(from(door, 0, 1));
    cutscene_place(FIRST, owner, from(door, 0, 1), SOUTH);
    cutscene_place(FIRST + 1, WHEELBARROW, from(door, (int8_t)(4 * side), 2), SOUTH);
    cutscene_place(OSBERT, OSBERT_ROW, from(door, (int8_t)(5 * side), 2), ahead);
    if(owner != VOSS_ROW)
        cutscene_place(VOSS, VOSS_ROW, from(door, (int8_t)(7 * side), 2), ahead);
    cutscene_place(BESS, BESS_ROW, from(door, (int8_t)-side, 2), side < 0 ? WEST : EAST);
}

// The barrow comes to the door, and the owner's thing goes out of it.
RPG_NOINLINE bool rounds_stop(TilePos door, uint8_t thing) {
    int8_t const side = rounds_side(door);
    slide(FIRST + 1, from(door, 0, 2), 2);
    cutscene_walk(OSBERT, from(door, side, 2), 2);
    cutscene_walk(VOSS, from(door, (int8_t)(3 * side), 2), 2);
    sfx_play(SFX_BOULDER_ROLL);
    if(!cutscene_wait_actors())
        return false;
    cutscene_place(FIRST + 2, thing, from(door, 0, 2), SOUTH);
    slide(FIRST + 2, from(door, side, 1), 2);
    return cutscene_wait_actors() && cutscene_wait(8);
}

// She ticks it off.
RPG_NOINLINE bool rounds_ticked() {
    sfx_play(SFX_SELECT);
    return cutscene_wait(24) && cutscene_fade_out(4);
}

RPG_NOINLINE bool rounds_doors() {
    rounds_door(positions::StonehavenInnDoor, GRETA_ROW);
    if(!cutscene_fade_in(4) || !rounds_stop(positions::StonehavenInnDoor, LADLE))
        return false;
    dialog::backward_burglar::scene_rounds_first();
    if(!rounds_ticked())
        return false;
    rounds_door(positions::ShepherdDoor, LOWEN_ROW);
    if(!cutscene_fade_in(4) || !rounds_stop(positions::ShepherdDoor, PARCEL))
        return false;
    dialog::backward_burglar::scene_rounds_second();
    if(!rounds_ticked())
        return false;
    rounds_door(positions::VeteranDoor, VOSS_ROW);
    if(!cutscene_fade_in(4) || !rounds_stop(positions::VeteranDoor, SPEAR))
        return false;
    dialog::backward_burglar::scene_rounds_last();
    // He stands up straight with it.
    cutscene_face(FIRST, EAST);
    if(!cutscene_wait(40))
        return false;
    cutscene_remove(FIRST + 2);
    cutscene_face(FIRST, SOUTH);
    sfx_play(SFX_VICTORY);
    if(!cutscene_wait(60))
        return false;
    // That was the last door, and he takes Osbert away himself.
    dialog::backward_burglar::scene_rounds_cell();
    if(!step(FIRST, from(positions::VeteranDoor, -1, 1), SOUTH))
        return false;
    cutscene_walk(OSBERT, from(positions::VeteranDoor, -6, 2), 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(40))
        return false;
    cutscene_walk(FIRST, from(positions::VeteranDoor, -6, 2), 2,
                  CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST);
    return cutscene_wait_actors() && rounds_ticked();
}

// The last thing in the barrow is on nobody's list.
RPG_NOINLINE bool rounds_cloak() {
    cutscene_set_scene(in_square(0, 1));
    cutscene_place(FIRST + 1, WHEELBARROW, in_square(1, 1), SOUTH);
    cutscene_place(BESS, BESS_ROW, in_square(0, 0), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, in_square(0, 1), NORTH);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;
    dialog::backward_burglar::scene_list();
    if(!cutscene_wait(20))
        return false;
    cutscene_place(FIRST, CLOAK, in_square(1, 1), SOUTH);
    sfx_play(SFX_SCRAPE_OPEN);
    slide(FIRST, in_square(1, 0), 2);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(BESS, EAST);
    if(!cutscene_wait(40))
        return false;
    sfx_play(SFX_SELECT);
    if(!cutscene_wait(40))
        return false;
    cutscene_face(BESS, SOUTH);
    dialog::backward_burglar::scene_list_cloak();
    // Round his shoulders it goes, and for a moment there is nobody there.
    cutscene_remove(FIRST);
    sfx_play(SFX_SWEEP);
    cutscene_place(ALDEN, OSBERT_CLOAK_ROW, in_square(0, 1), NORTH);
    if(!cutscene_wait(30))
        return false;
    cutscene_remove(ALDEN);
    sfx_play(SFX_SUMMON_BLINK);
    if(!cutscene_wait(40))
        return false;
    cutscene_place(ALDEN, OSBERT_CLOAK_ROW, in_square(-1, 2), EAST, CUTSCENE_ARRIVE_BLINK);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    cutscene_face(BESS, SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, in_square(-1, 2), NORTH);
    return cutscene_wait(50);
}

// She takes the barrow home.
RPG_NOINLINE bool rounds_home() {
    slide(FIRST + 1, in_square(-1, 1), 2);
    if(!step(BESS, in_square(0, 1), WEST))
        return false;
    sfx_play(SFX_BOULDER_ROLL);
    slide(FIRST + 1, in_square(-7, 1), 2);
    cutscene_walk(BESS, in_square(-6, 1), 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(40))
        return false;
    cutscene_face(ALDEN, WEST);
    return cutscene_wait_actors() && close(16);
}

} // namespace

bool cutscene_burglar_visit() {
    cutscene_leave_player(in_room(0, 2), NORTH);
    return cutscene_caption(dialog::backward_burglar::caption_visit()) && visit_night() &&
           visit_leaves() && visit_morning();
}

bool cutscene_burglar_watch() {
    cutscene_leave_player(in_street(0, 0), WEST);
    return watch_out() && watch_her();
}

bool cutscene_burglar_dinner() {
    cutscene_leave_player(by_cart(1, 1), EAST);
    return dinner_meet() && dinner_served();
}

bool cutscene_burglar_cart() {
    cutscene_leave_player(by_cart(1, 1), WEST);
    cutscene_set_scene(by_cart(1, 0));
    cutscene_place(FIRST, CART, positions::Handcart, SOUTH);
    cutscene_place(BESS, BESS_ROW, by_cart(0, 0), SOUTH);
    cutscene_place(ALDEN, ALDEN_ROW, by_cart(1, 1), WEST);
    if(!cutscene_fade_in(5) || !cutscene_wait(20) || !step(BESS, by_cart(0, 1), EAST))
        return false;
    dialog::backward_burglar::scene_cart();
    // Round behind the cart, and off up the road to town with it.
    if(!step(BESS, by_cart(-1, 1), NORTH))
        return false;
    sfx_play(SFX_BOULDER_ROLL);
    slide(FIRST, by_cart(-1, -1), 3);
    cutscene_walk(BESS, by_cart(-1, 0), 3);
    if(!cutscene_wait_actors())
        return false;
    slide(FIRST, by_cart(7, -1), 2);
    cutscene_walk(BESS, by_cart(6, -1), 2, CUTSCENE_WALK_DOWN_FIRST | CUTSCENE_WALK_LEAVE);
    cutscene_face(ALDEN, NORTH);
    return cutscene_wait(110) && cutscene_fade_out(6);
}

bool cutscene_burglar_flood() {
    cutscene_leave_player(from(positions::QuarryLedger, 0, 1), NORTH);
    if(!cutscene_caption(dialog::backward_burglar::caption_flood()) || !flood_guard())
        return false;
    flood_store();
    return cutscene_fade_in(6) && cutscene_wait(40) && flood_theft() && flood_blame() &&
           flood_grain();
}

bool cutscene_burglar_paid() {
    cutscene_leave_player(in_vault(1, 0), EAST);
    return paid_counted() && paid_vanishes();
}

bool cutscene_burglar_caught() {
    cutscene_leave_player(in_vault(1, 1), WEST);
    cutscene_set_scene(in_vault(0, 0));
    cutscene_place(FIRST, CLOAK, in_vault(-1, 1), SOUTH);
    cutscene_place(OSBERT, OSBERT_ROW, in_vault(-1, 0), EAST);
    cutscene_place(ALDEN, ALDEN_ROW, in_vault(1, 1), WEST);
    cutscene_place(BESS, BESS_ROW, in_vault(1, -1), WEST);
    if(!cutscene_fade_in(5) || !cutscene_wait(20))
        return false;
    // Voss has come down the stairs for him, in one boot and then the other.
    cutscene_place(VOSS, VOSS_ROW, in_vault(4, 2), WEST);
    if(!step(VOSS, in_vault(2, 0), WEST) || !step(VOSS, in_vault(1, 0), WEST))
        return false;
    dialog::backward_burglar::scene_caught();
    // She has the cloak off the floor before he can think of it.
    if(!step(BESS, in_vault(-1, -1), SOUTH) || !step(BESS, in_vault(-2, 0), EAST) ||
       !step(BESS, in_vault(-2, 1), EAST))
        return false;
    cutscene_remove(FIRST);
    sfx_play(SFX_SWEEP);
    if(!cutscene_wait(30) || !step(VOSS, in_vault(2, 0), WEST))
        return false;
    cutscene_walk(OSBERT, in_vault(4, 3), 2, CUTSCENE_WALK_LEAVE);
    if(!cutscene_wait(50))
        return false;
    cutscene_walk(VOSS, in_vault(4, 3), 2, CUTSCENE_WALK_LEAVE);
    // Below the traveler, who stands in the row that she is in.
    cutscene_walk(BESS, in_vault(4, 3), 2, CUTSCENE_WALK_LEAVE | CUTSCENE_WALK_DOWN_FIRST);
    return cutscene_wait_actors() && close(16);
}

bool cutscene_burglar_rounds() {
    cutscene_leave_player(in_square(-1, 2), WEST);
    return rounds_doors() && rounds_cloak() && rounds_home();
}
