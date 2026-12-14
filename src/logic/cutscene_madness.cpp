#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "madness.h"
#include "map_positions.h"
#include "sfx.h"

namespace {
constexpr auto circle = positions::RitualCircle;
constexpr TilePos left{circle.area, circle.x - 3, circle.y};
constexpr TilePos blast{circle.area, circle.x + 2, circle.y};
constexpr TilePos right{circle.area, circle.x + 3, circle.y};
constexpr TilePos far_wall{circle.area, circle.x + 5, circle.y};
} // namespace

RPG_NOINLINE bool cutscene_madness() {
    uint8_t phase = madness::round();
    cutscene_set_scene(circle);
    cutscene_place(0, 0, left, EAST);
    cutscene_place(1, 31, circle, WEST);
    if(!cutscene_fade_in(4))
        return false;
    if(phase == 0)
        dialog::madness::challenge();
    else if(phase == 1)
        dialog::madness::again();
    else if(phase == 2)
        dialog::madness::myself();
    else
        dialog::madness::underline();

    sfx_play(SFX_ARCANE_CASCADE);
    cutscene_effect(0, CUTSCENE_EFFECT_SWIRL, circle);
    if(phase == 2) {
        cutscene_remove(1);
        if(!cutscene_wait(14))
            return false;
        cutscene_place(1, 31, right, WEST, CUTSCENE_ARRIVE_FLASH);
    } else {
        cutscene_walk(1, right, 1);
        if(!cutscene_wait_actors())
            return false;
        cutscene_face(1, WEST);
        if(phase == 3) {
            cutscene_stop_effect(0);
            cutscene_place(2, DRAGON_ROW, circle, WEST, CUTSCENE_ARRIVE_FLASH);
            sfx_play(SFX_GUARDIAN_RISE);
            if(!cutscene_wait(48))
                return false;
            dialog::madness::triumph();
            cutscene_face(2, EAST);
            if(!cutscene_wait(26))
                return false;
            dialog::madness::wrong_way();
            // Follow the blast so Malrec stays visible all the way to the wall.
            cutscene_pan(blast, 32);
            if(!cutscene_wait_camera())
                return false;
            sfx_play(SFX_ARCANE_SURGE);
            cutscene_effect(0, CUTSCENE_EFFECT_BURST, blast, 12);
            if(!cutscene_wait(10))
                return false;
            cutscene_effect(1, CUTSCENE_EFFECT_BURST, right, 12);
            cutscene_walk(1, far_wall, 2, CUTSCENE_WALK_SLIDE);
            if(!cutscene_wait_actors())
                return false;
            sfx_play(SFX_GUARDIAN_CRUMBLE);
            cutscene_effect(1, CUTSCENE_EFFECT_BURST, far_wall, 12);
            if(!cutscene_wait(36))
                return false;
            cutscene_face(2, WEST);
            cutscene_pan(circle, 42);
            if(!cutscene_wait_camera())
                return false;
            return cutscene_wait(60) && cutscene_fade_out(4);
        } else {
            cutscene_place(2, phase ? 29 : 28, circle, WEST, CUTSCENE_ARRIVE_FLASH);
            if(!cutscene_wait(16))
                return false;
            cutscene_place(3, phase ? 21 : 25, positions::WizardDuel, WEST);
            cutscene_place(4, phase ? 20 : 18, positions::LastDragon, WEST);
        }
    }
    cutscene_stop_effect(0);
    return cutscene_wait(20) && cutscene_fade_out(4);
}
