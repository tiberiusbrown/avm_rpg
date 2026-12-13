#include "cutscenes.h"

#include "cutscene.h"
#include "dialog.h"
#include "map_positions.h"
#include "overlay.h"

// Keep the burn and the witnesses together above the dialog panel.
bool cutscene_mark(bool ruin) {
    constexpr uint8_t ALDEN = 0, GARRICK = 1, SLIME = 2;
    TilePos const mark = ruin ? positions::RuinsMark : positions::MineMarking;
    TilePos const witness = ruin ? positions::GarrickRuins : mark;
    TilePos const alden{witness.area, (uint8_t)(witness.x - 1), witness.y};
    TilePos const flash{mark.area, mark.x, witness.y};
    cutscene_set_scene(alden);
    cutscene_decal(mark, OVERLAY_SCORCH_NORTH_WEST);
    cutscene_place(ALDEN, 0, alden, EAST);
    if(ruin)
        cutscene_place(GARRICK, 5, positions::GarrickRuins, EAST);
    if(!cutscene_fade_in(4) || !cutscene_wait(20))
        return false;
    if(ruin)
        dialog::missing_watchman::flash();

    cutscene_effect(0, CUTSCENE_EFFECT_BURST, flash);
    sfx_play(SFX_ARCANE_SPARK);
    if(!cutscene_wait(12))
        return false;
    if(ruin)
        cutscene_place(SLIME, 22, flash, WEST, CUTSCENE_ARRIVE_FLASH);
    if(!cutscene_wait(45))
        return false;
    if(ruin)
        dialog::missing_watchman::slime();
    else
        dialog::trouble_close_to_home::marking();
    return cutscene_fade_out(4);
}
