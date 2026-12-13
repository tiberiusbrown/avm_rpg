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

// A helper already in the party comes down the road with Alden.
bool arrive(uint8_t row, int8_t side, bool companion) {
    cutscene_place(2, row, companion ? road(0, -3) : road(side * 4, -3), SOUTH);
    cutscene_walk(2, road(side, -2), 1);
    return cutscene_wait_actors();
}

bool leave(int8_t side) {
    cutscene_walk(2, road(side * 5, -3), 2, CUTSCENE_WALK_LEAVE);
    return cutscene_wait_actors();
}
} // namespace

RPG_NOINLINE bool cutscene_crossing() {
    cutscene_set_scene(road(0, -2));
    defenders();
    if(!cutscene_fade_in(5))
        return false;
    if(game.get_flag(FLAG_MINE_QUEST_REPORTED)) {
        if(!arrive(9, -1, party_contains(NPC_BRENNA)))
            return false;
        dialog::last_crossing::miners();
        if(!leave(-1))
            return false;
    }
    if(game.get_flag(FLAG_EXPLORER_REPORTED)) {
        if(!arrive(33, -1, party_contains(NPC_JORY)))
            return false;
        dialog::last_crossing::pond();
        if(!leave(-1))
            return false;
    }
    if(game.get_flag(enemy_defeated_flag_at(VOSS_DUEL_SPAWN))) {
        if(!arrive(4, 1, party_contains(NPC_VOSS)))
            return false;
        dialog::last_crossing::watch();
        if(!leave(1))
            return false;
    }
    if(party_contains(NPC_MATTHIAS)) {
        if(!arrive(37, -1, true))
            return false;
        dialog::last_crossing::brothers();
        if(!leave(-1))
            return false;
    }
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
    cutscene_set_scene(road(0, -2));
    defenders();
    if(!cutscene_fade_in(5))
        return false;
    if(game.get_flag(FLAG_BRIDGE_BUILT)) {
        if(!arrive(1, 1, false))
            return false;
        dialog::last_crossing::pell();
        if(!leave(1))
            return false;
    }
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
