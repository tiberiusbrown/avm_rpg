#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "sfx.h"

// Match the last shot of the opening. Leave the circle quiet for the punchline.
bool cutscene_slime_again() {
    constexpr TilePos circle = positions::RitualCircle;
    constexpr TilePos visitor{circle.area, circle.x + 2, circle.y};
    constexpr uint8_t wizard = 0, slime = 1;
    cutscene_set_scene(circle);
    cutscene_place(wizard, 31, circle, SOUTH);
    if(!cutscene_fade_in(6))
        return false;
    dialog::beneath_stonehaven::boast();
    cutscene_effect(0, CUTSCENE_EFFECT_SWIRL, circle);
    sfx_play(SFX_ARCANE_CASCADE);
    if(!cutscene_wait(40))
        return false;
    dialog::beneath_stonehaven::dragon();
    cutscene_stop_effect(0);
    cutscene_face(wizard, EAST);
    sfx_play(SFX_ARCANE_SURGE);
    cutscene_place(slime, 22, visitor, WEST, CUTSCENE_ARRIVE_FLASH);
    if(!cutscene_wait(70))
        return false;
    dialog::beneath_stonehaven::slime();
    return cutscene_wait(20) && cutscene_fade_out(8);
}
