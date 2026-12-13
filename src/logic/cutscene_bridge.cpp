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
    sfx_play(SFX_LEVER_ON);
    if(!cutscene_fade_in(6))
        return false;
    cutscene_walk(1, first, 2);
    if(!cutscene_wait_actors())
        return false;
    dialog::shorter_road::inspect();
    return cutscene_wait(16) && cutscene_fade_out(6);
}
