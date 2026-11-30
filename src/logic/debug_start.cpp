#include "logic/debug_start.h"

#include "handlers.h"

// A new game with the story told: both quests done, the rat gone and every menu unlocked, so that
// nothing interrupts the area under test.
static void start_after_story() {
    game_start();
    for(FLAG flag : {FLAG_INTRO_SHOWN, FLAG_HOME_STARTED, FLAG_BOULDERS_NOTICED, FLAG_LEFT_CLEARING,
                     FLAG_HOME_REACHED, FLAG_ELIZA_GREETED, FLAG_RAT_ACCEPTED, FLAG_RAT_SIGHTED,
                     FLAG_CLASSES_CHOSEN, FLAG_RAT_DEFEATED, FLAG_RAT_REPORTED, FLAG_MENU_JOURNAL,
                     FLAG_MENU_PARTY, FLAG_MENU_SUPPLIES})
        game.set_flag(flag);
}

// Places the player where the passage with the outside end `ENTRANCE` brings them in.
template <TilePos ENTRANCE> static void arrive() {
    constexpr TilePos at = handler_impl::passage_arrival<ENTRANCE>();
    world_place(at.area, at.x * TILE, at.y * TILE, handler_impl::passage_facing<ENTRANCE>());
}

void debug_start_lights_out_cave() {
    start_after_story();
    // The boulder has been pushed off the hole, so the way back out is open.
    game.set_flag(FLAG_LIGHTS_OUT_CAVE_OPENED);
    arrive<positions::LightsOutCaveEntrance>();
}

void debug_start_laser_vault() {
    start_after_story();
    arrive<positions::LaserVaultEntrance>();
}

void debug_start_inscription_shrine() {
    start_after_story();
    // The way back out climbs past the abandoned house's dresser, which the ladder moves aside.
    arrive<positions::AbandonedHouseTrapdoor>();
}

void debug_start_crystal_cave() {
    start_after_story();
    arrive<positions::CrystalCaveEntrance>();
}

void debug_start(DEBUG_START_AREA area) {
    switch(area) {
        case DEBUG_START_LIGHTS_OUT_CAVE:
            debug_start_lights_out_cave();
            break;
        case DEBUG_START_LASER_VAULT:
            debug_start_laser_vault();
            break;
        case DEBUG_START_INSCRIPTION_SHRINE:
            debug_start_inscription_shrine();
            break;
        case DEBUG_START_CRYSTAL_CAVE:
            debug_start_crystal_cave();
            break;
        default:
            break;
    }
}
