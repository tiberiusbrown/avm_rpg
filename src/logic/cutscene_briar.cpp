#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The Briar Queen (quests/briar_queen.h). Tessa keeps the gate of her orchard while the traveler
// walks in under the trees. A giant spider drops out of the branches in front of them, and two
// mushrooms come up in the grass on either side of it: they were not there yesterday. The scene
// ends as they close, and their fight follows. The scene is shown rather than told: the creatures
// never speak.

namespace {

constexpr uint8_t TESSA = 0, ALDEN = 1, SPIDER = 2, WEST_MUSHROOM = 3, EAST_MUSHROOM = 4;
constexpr uint8_t ALDEN_ROW = 0, SPIDER_ROW = 19, MUSHROOM_ROW = 28;

// Offsets from the heart of the orchard, in tiles. The gate stands four tiles east of it, and the
// old tree with its web three tiles to the north-west.
constexpr TilePos in_orchard(int8_t dx, int8_t dy) {
    TilePos from = positions::OrchardHeart;
    return {from.area, (uint8_t)(from.x + dx), (uint8_t)(from.y + dy)};
}

} // namespace

bool cutscene_briar() {
    cutscene_set_scene(in_orchard(2, 0));
    cutscene_place(TESSA, TESSA_ROW, positions::TessaPost, WEST);
    cutscene_place(ALDEN, ALDEN_ROW, in_orchard(4, -1), WEST);
    if(!cutscene_fade_in(5))
        return false;

    // The traveler goes in through the gate and under the branches, and stops in the open grass.
    cutscene_walk(ALDEN, in_orchard(1, 0), 2);
    if(!cutscene_wait_actors() || !cutscene_wait(12))
        return false;
    // Something moves in the old tree, and drops. Tessa shouts from the gate.
    cutscene_place(SPIDER, SPIDER_ROW, in_orchard(-1, -2), SOUTH, CUTSCENE_ARRIVE_BLINK);
    sfx_play(SFX_FALL);
    cutscene_face(ALDEN, NORTH);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES))
        return false;
    cutscene_walk(SPIDER, in_orchard(-1, 0), 2);
    dialog::briar_queen::fall();
    cutscene_pan(in_orchard(0, 0), 20);

    // The mushrooms come up in the grass on either side, where nothing stood a moment ago.
    cutscene_place(WEST_MUSHROOM, MUSHROOM_ROW, in_orchard(-2, 1), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    cutscene_place(EAST_MUSHROOM, MUSHROOM_ROW, in_orchard(1, 2), SOUTH, CUTSCENE_ARRIVE_SMOKE);
    sfx_play(SFX_STEP);
    if(!cutscene_wait(CUTSCENE_ARRIVAL_FRAMES) || !cutscene_wait_actors())
        return false;
    return cutscene_wait(12) && cutscene_fade_out(6);
}
