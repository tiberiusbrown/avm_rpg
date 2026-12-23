#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

namespace {
using namespace positions;

constexpr TilePos road(int8_t dx, int8_t dy) {
    return {BramPost.area, (uint8_t)(BramPost.x + dx), (uint8_t)(BramPost.y + dy)};
}

void defenders() {
    cutscene_place(0, 0, road(0, -1), SOUTH);
    cutscene_place(1, 7, BramPost, NORTH);
}

constexpr TilePos near(TilePos base, int8_t dx, int8_t dy) {
    return {base.area, (uint8_t)(base.x + dx), (uint8_t)(base.y + dy)};
}

bool inn_lane() {
    constexpr TilePos lane = near(InnDoor, 0, 2);
    cutscene_set_scene(lane);
    cutscene_place(0, 9, near(lane, party_contains(NPC_BRENNA) ? 2 : -2, -1), SOUTH);
    cutscene_place(1, 6, near(lane, -2, 0), EAST);
    cutscene_place(2, LOG_LEFT_ROW, near(lane, 1, 0), SOUTH);
    cutscene_place(3, LOG_RIGHT_ROW, near(lane, 2, 0), SOUTH);
    if(!cutscene_fade_in(2))
        return false;
    dialog::last_crossing::miners();
    cutscene_walk(1, near(lane, -1, 0), 1);
    sfx_play(SFX_SCRAPE_CLOSE);
    cutscene_walk(2, near(lane, 1, 1), 1);
    cutscene_walk(3, near(lane, 2, 1), 1);
    return cutscene_wait_actors() && cutscene_wait(6) && cutscene_fade_out(2);
}

bool pond_watch() {
    cutscene_set_scene(near(HamlinBank, 0, 1));
    cutscene_place(0, 33, near(HamlinBank, party_contains(NPC_JORY) ? 1 : -1, 0), SOUTH);
    if(!cutscene_fade_in(2))
        return false;
    cutscene_walk(0, HamlinBank, 1);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_WATER_SPLASH);
    cutscene_effect(0, CUTSCENE_EFFECT_BURST, near(HamlinBank, 1, 0), 12);
    if(!cutscene_wait(12))
        return false;
    dialog::last_crossing::pond();
    return cutscene_fade_out(2);
}

bool east_road() {
    cutscene_set_scene(near(EastLanding, -2, 0));
    for(uint8_t i = 0; i < 3; ++i)
        cutscene_place(i, i == 0 ? 1 : 7, near(EastLanding, i, 0), WEST);
    if(!cutscene_fade_in(2))
        return false;
    for(uint8_t i = 0; i < 3; ++i)
        cutscene_walk(i, near(WestLanding, i, 0), 1);
    return cutscene_wait_actors() && cutscene_fade_out(2);
}
} // namespace

RPG_NOINLINE bool cutscene_crossing() {
    if(game.get_flag(FLAG_MINE_QUEST_REPORTED) && !inn_lane())
        return false;
    if(game.get_flag(FLAG_EXPLORER_REPORTED) && !pond_watch())
        return false;
    // The bridge is one tile wide, so whoever came to help stands on the bank behind it.
    cutscene_set_scene(road(0, -1));
    defenders();
    if(game.get_flag(FLAG_COLD_IRON_REPORTED))
        cutscene_place(6, CRATE_ROW, road(-3, -2), SOUTH);
    bool drill = game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN));
    if(drill) {
        cutscene_place(2, 4, road(party_contains(NPC_VOSS) ? 1 : 2, -3), WEST);
        cutscene_place(3, 5, road(-2, -2), EAST);
        cutscene_place(4, 8, road(-1, -2), EAST);
    }
    if(!cutscene_fade_in(2))
        return false;
    if(drill) {
        cutscene_walk(2, road(1, -2), 1);
        if(!cutscene_wait_actors())
            return false;
        cutscene_face(2, WEST);
        dialog::last_crossing::watch();
        cutscene_face(3, SOUTH);
        if(!cutscene_wait(6))
            return false;
        cutscene_face(4, SOUTH);
        if(!cutscene_wait(8))
            return false;
        cutscene_remove(3);
        cutscene_remove(4);
    }
    cutscene_face(1, NORTH);
    dialog::last_crossing::pledge();
    if(!cutscene_wait(8))
        return false;
    cutscene_face(0, SOUTH);
    cutscene_face(1, SOUTH);
    cutscene_pan(road(0, 1), 20);
    cutscene_place(3, 25, CrossingGiant, NORTH);
    cutscene_walk(3, CrossingWave, 2);
    cutscene_place(4, 21, road(0, 4), NORTH);
    cutscene_walk(4, CrossingGiant, 2);
    if(!cutscene_wait_camera() || !cutscene_wait_actors())
        return false;
    dialog::last_crossing::charge();
    return cutscene_fade_out(4);
}

RPG_NOINLINE bool cutscene_giant() {
    bool early = game.get_flag(FLAG_BRIDGE_BUILT);
    if(early && !east_road())
        return false;
    cutscene_set_scene(early ? road(0, -1) : BramPost);
    defenders();
    if(early)
        cutscene_place(2, 1, road(1, -2), WEST);
    if(!cutscene_fade_in(3))
        return false;
    if(early)
        dialog::last_crossing::pell();
    cutscene_face(1, SOUTH);
    sfx_play(SFX_GUARDIAN_STIR);
    cutscene_pan(CrossingWave, 24);
    cutscene_place(3, GIANT_ROW, road(0, 5), NORTH);
    cutscene_walk(3, CrossingGiant, 2);
    if(!cutscene_wait_actors())
        return false;
    sfx_play(SFX_GUARDIAN_RISE);
    cutscene_walk(3, CrossingWave, 2);
    return cutscene_wait_actors() && cutscene_wait(22) && cutscene_fade_out(5);
}

RPG_NOINLINE bool cutscene_crossing_after() {
    cutscene_set_scene(CrossingWave);
    // Bram is at the end of the bridge, which is one tile wide, and the traveler on the bank.
    cutscene_place(0, 0, road(0, 2), NORTH);
    cutscene_place(1, 7, road(0, 1), NORTH);
    if(!cutscene_fade_in(3) || !cutscene_wait(12))
        return false;
    cutscene_face(1, SOUTH);
    if(!cutscene_wait(10))
        return false;
    dialog::last_crossing::breath();
    if(!game.get_flag(FLAG_BRIDGE_BUILT)) {
        cutscene_place(2, 1, road(3, 2), WEST);
        cutscene_walk(2, road(1, 2), 1);
        if(!cutscene_wait_actors())
            return false;
        dialog::last_crossing::late();
    }
    cutscene_face(1, NORTH);
    cutscene_pan(road(0, -2), 40);
    if(!cutscene_wait_camera() || !cutscene_fade_out(2))
        return false;

    cutscene_set_scene(near(ElizaDoor, 0, 1));
    if(!cutscene_fade_in(2))
        return false;
    // The last one out stops in the middle, where nobody has to pass.
    for(uint8_t i = 0; i < 3; ++i) {
        cutscene_place(i, i == 0 ? 2 : 4 + i, ElizaDoor, SOUTH);
        cutscene_walk(i,
                      near(ElizaDoor,
                           i == 0   ? 1
                           : i == 1 ? -1
                                    : 0,
                           2),
                      1, CUTSCENE_WALK_DOWN_FIRST);
        if(!cutscene_wait(17))
            return false;
    }
    if(!cutscene_wait_actors() || !cutscene_fade_out(2))
        return false;
    cutscene_set_scene(near(InnDoor, 0, 1));
    cutscene_place(0, 6, InnDoor, SOUTH);
    if(!cutscene_fade_in(2))
        return false;
    cutscene_walk(0, near(InnDoor, 0, 2), 1);
    if(!cutscene_wait_actors() || !cutscene_fade_out(2))
        return false;

    cutscene_set_scene(road(0, -3));
    cutscene_place(0, 0, road(1, -2), WEST);
    cutscene_place(1, 7, road(-1, -3), EAST);
    cutscene_place(2, 6, road(0, -5), SOUTH);
    if(!cutscene_fade_in(2))
        return false;
    cutscene_walk(2, road(0, -3), 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(2, WEST);
    dialog::last_crossing::apology();
    if(!cutscene_wait(14))
        return false;
    cutscene_place(3, 15, near(EddaBridge, 2, 0), WEST);
    cutscene_walk(3, EddaBridge, 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(3, SOUTH);
    dialog::last_crossing::held();
    return cutscene_fade_out(3);
}
