#ifndef LOGIC_AREA_MARKS_H
#define LOGIC_AREA_MARKS_H

#include "handler_defaults.h"
#include "map_positions.h"
#include "quests/rubbings.h"

#include "encounter.h"
#include "overlay.h"
#include "sfx.h"

namespace handler_impl {

// The site whose mark has `POS` as its top-left cell.
template <TilePos POS> consteval uint8_t rubbing_site() {
    for(uint8_t site = 0; site < RUBBING_SITES; ++site)
        if(POS.area == rubbing_mark(site).area && POS.x == rubbing_mark(site).x &&
           POS.y == rubbing_mark(site).y)
            return site;
    return RUBBING_SITES;
}

inline bool field_action(uint8_t site) {
    return frame_simulating && rubbing_available(site) && !game.get_flag(FLAG_CUTSCENE_PENDING) &&
           !encounter_pending();
}

inline void mark_hint(uint8_t site) {
    if((frame_pressed & BTN_A) || game.transient_bits.get_flag(MARK_HINT + site))
        return;
    game.transient_bits.set_flag(MARK_HINT + site);
    switch(site) {
        case RUBBING_EAST:
            dialog::rubbings::meadow_hint();
            break;
        case RUBBING_OAK:
            dialog::rubbings::root_hint();
            break;
        case RUBBING_QUARRY:
            dialog::rubbings::wet();
            break;
        default:
            dialog::rubbings::stone_hint();
            break;
    }
}

template <TilePos POS> void inspect_ring() {
    using namespace dialog::rubbings;
    if(!game.player_is_in_region({POS, 2, 2}))
        return;
    if(!player_just_interacted<POS>() &&
       !player_just_interacted<TilePos{POS.area, POS.x + 1, POS.y}>() &&
       !player_just_interacted<TilePos{POS.area, POS.x, POS.y + 1}>() &&
       !player_just_interacted<TilePos{POS.area, POS.x + 1, POS.y + 1}>()) {
        mark_hint(RUBBING_EAST);
        return;
    }
    game.transient_bits.set_flag(MARK_HINT + RUBBING_EAST);
    if constexpr(POS == positions::EastMark)
        dialog::rubbings::ash_real();
    else if constexpr(POS == positions::MeadowAshWest)
        dialog::rubbings::ash_west();
    else
        dialog::rubbings::ash_east();
    if(dialog::rubbings::choose_ring() != CHOOSE_RING::COPY)
        return;
    if constexpr(POS == positions::EastMark) {
        if(rubbing_eligible(RUBBING_EAST))
            game.set_flag(FLAG_CUTSCENE_PENDING);
    } else if constexpr(POS == positions::MeadowAshWest)
        dialog::rubbings::ash_only();
    else
        dialog::rubbings::no_groove();
}

template <TilePos POS> void meadow_ash(Dialog<POS>) {
    if constexpr(POS == positions::MeadowAshWest || POS == positions::MeadowAshEast)
        if(field_action(RUBBING_EAST))
            inspect_ring<POS>();
}

template <TilePos POS> void meadow_ash(Tiles<POS>) {
    constexpr bool west = POS.x < positions::EastMark.x;
    constexpr auto start = west ? positions::MeadowAshWest : positions::MeadowAshEast;
    constexpr int corner = POS.x - start.x + 2 * (POS.y - start.y);
    if(game.get_flag(FLAG_RUBBINGS_STARTED) && !rubbed(RUBBING_EAST) &&
       (corner != (west ? 3 : 0) || (game.ticks & 32)))
        set_overlay(POS, (uint8_t)(OVERLAY_SCORCH_NORTH_WEST + corner));
}

template <TilePos POS> void meadow_survey(Dialog<POS>) {
    if(field_action(RUBBING_EAST) && player_just_interacted<POS>()) {
        game.transient_bits.set_flag(MARK_HINT + RUBBING_EAST);
        dialog::rubbings::meadow_hint();
    }
}

template <TilePos POS> void oak_cut(Dialog<POS>) {
    using namespace dialog::rubbings;
    if(!field_action(RUBBING_OAK) || !player_just_interacted<POS>())
        return;
    if(rubbing_ready(RUBBING_OAK))
        dialog::rubbings::root_ready();
    else if(dialog::rubbings::trace() == TRACE::TRACE) {
        game.transient_bits.set_flag(OAK_TRACED);
        sfx_play(SFX_SCRAPE_OPEN);
        dialog::rubbings::trace_result();
    }
}

template <TilePos POS> void quarry_brake(Dialog<POS>) {
    using namespace dialog::rubbings;
    if(!field_action(RUBBING_QUARRY) || !player_just_interacted<POS>())
        return;
    if(rubbing_ready(RUBBING_QUARRY))
        dialog::rubbings::water_aside();
    else if(dialog::rubbings::brake() == BRAKE::TURN) {
        game.transient_bits.set_flag(WATER_DIVERTED);
        sfx_play(SFX_WATER_SPLASH);
        dialog::rubbings::diverted();
    }
}

template <TilePos POS> void quarry_runoff(Tiles<POS>) {
    if((game.ticks & 16) && (rubbed(RUBBING_QUARRY) || rubbing_ready(RUBBING_QUARRY)))
        set_overlay(POS, OVERLAY_WAVE_OMEN);
}

template <TilePos POS> void stone_rest(Tiles<POS>) {
    if(rubbed(RUBBING_RUINS) || rubbing_ready(RUBBING_RUINS))
        set_overlay(POS, OVERLAY_GUARDIAN_RUBBLE);
}

template <TilePos POS> void decor_scorch_north_west(Tiles<POS>) {
    if constexpr(POS == positions::QuarryMark)
        if((game.ticks & 16) && rubbing_available(RUBBING_QUARRY) &&
           !rubbing_ready(RUBBING_QUARRY)) {
            set_overlay(POS, OVERLAY_WAVE_OMEN);
            return;
        }
    set_overlay(POS, OVERLAY_SCORCH_NORTH_WEST);
}

template <TilePos POS> void decor_scorch_north_east(Tiles<POS>) {
    constexpr auto ruin = positions::RuinsMark;
    if constexpr(POS == TilePos{ruin.area, ruin.x + 1, ruin.y})
        if(rubbing_available(RUBBING_RUINS) && !rubbing_ready(RUBBING_RUINS)) {
            set_overlay(POS, OVERLAY_GUARDIAN_RUBBLE);
            return;
        }
    set_overlay(POS, OVERLAY_SCORCH_NORTH_EAST);
}

// One owner even at the ruin, where the southern half lies in the next chunk.
template <TilePos POS> void decor_scorch_north_west(Dialog<POS>) {
    constexpr uint8_t site = rubbing_site<POS>();
    static_assert(site < RUBBING_SITES);
    if(!field_action(site))
        return;
    if constexpr(site == RUBBING_EAST) {
        inspect_ring<POS>();
        return;
    }
    if constexpr(site == RUBBING_RUINS) {
        constexpr TilePos slab{POS.area, POS.x + 1, POS.y};
        if(!rubbing_ready(site) && player_just_interacted<slab>()) {
            if(game.player.facing == NORTH) {
                game.transient_bits.set_flag(STONE_SHIFTED);
                sfx_play(SFX_BOULDER_ROLL);
            } else
                dialog::rubbings::stone_direction();
            return;
        }
    }
    if(!game.player_is_in_region({POS, 2, 2}))
        return;
    if(!rubbing_ready(site))
        mark_hint(site);
    else if(!(frame_pressed & BTN_A) && rubbing_eligible(site))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

} // namespace handler_impl

#endif
