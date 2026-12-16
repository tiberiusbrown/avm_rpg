#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// The last pull has exposed the entire bridge painted on the outdoor map.
bool cutscene_bridge() {
    using namespace positions;
    constexpr TilePos first = BridgeDeckRegion.origin;
    constexpr TilePos focus{first.area, first.x + 1, first.y};
    cutscene_set_scene(focus);
    cutscene_place(0, 0, WestLanding, EAST);
    cutscene_place(1, 12, EastLanding, WEST);
    cutscene_place(2, 1, {first.area, EastLanding.x + 1, first.y}, WEST);
    sfx_play(SFX_LEVER_ON);
    if(!cutscene_fade_in(6))
        return false;
    cutscene_walk(1, first, 2);
    if(!cutscene_wait_actors())
        return false;
    cutscene_walk(0, {first.area, WestLanding.x, WestLanding.y + 1}, 1);
    cutscene_walk(2, EastLanding, 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_walk(1, WestLanding, 1);
    if(!cutscene_wait_actors())
        return false;
    cutscene_face(1, EAST);
    cutscene_face(2, SOUTH);
    dialog::shorter_road::inspect();
    cutscene_walk(2, {first.area, EastLanding.x - 1, first.y}, 2);
    if(!cutscene_wait_actors())
        return false;
    dialog::shorter_road::postbag();
    return cutscene_wait(16) && cutscene_fade_out(6);
}
