#ifndef LOGIC_STOLEN_HOUR_H
#define LOGIC_STOLEN_HOUR_H

#include "area_ids.h"
#include "area_village.h" // The outdoor area's tables.
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "gatehouse.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "story.h"
#include "tile_ids.h"

// The baker's shop and the clockmaker's shop in Stonehaven (quests/stolen_hour.h). The baker's door
// opens with the gatehouse's, once the giant is beaten, and the traveler finds the shop's hour stopped
// in the middle of a word. The clockmaker's door opens after that. This header owns the imp's fight,
// Hesper's and Corin's places, the stopped oven and the wall of clocks.
//
//   Dawn Pendant        Corin's thanks (quests/stolen_hour.cpp)
//   Balanced Hourglass  Corin's spare, on his bench once the hour is back
//   Cleaver Axe         Hesper's offer, once her oven is going again (quests/stolen_hour.cpp)

// The imp and its cousin: two goblins on a shop's board. They never stand in the world: the shaken
// wall's scene starts their fight. Their defeat bit is FLAG_HOUR_CLEAR, which the riddle sets too.
inline constexpr BattleEncounter PROGMEM BATTLE_HOUR =
    battle_encounter(battlefield_bit(BATTLEFIELD_HOUSE_STORE), ENEMY_GOBLIN, ENEMY_GOBLIN);

struct HourHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The hour is out, and the bakery starts again from the black of the battle.
    static void victory() {
        hour_victory();
    }
};

using ClockmakerEnemies = TypeList<EnemySpawn<positions::CorinBench, &BATTLE_HOUR, 26, ENEMY_WANDER,
                                              SPEED_NORMAL, 0, RESPAWN_NEVER, HourHooks>>;

namespace handler_impl {

template <TilePos POS> void baker_door(Gameplay<POS>) {
    if(stonehaven_doors_open())
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void baker_door(Dialog<POS>) {
    if(!stonehaven_doors_open() && player_just_interacted<POS>())
        dialog_show(dialog::signs::baker_closed());
}

template <TilePos POS> void clockmaker_door(Gameplay<POS>) {
    if(game.get_flag(FLAG_HOUR_STARTED))
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void clockmaker_door(Dialog<POS>) {
    if(!game.get_flag(FLAG_HOUR_STARTED) && player_just_interacted<POS>())
        dialog_show(dialog::signs::clockmaker_closed());
}

// The glass that the imp took from the clockmaker's bench is on it again, once time has resumed.
template <> struct FindReward<positions::CorinBench> : ItemFind<ITEM_BALANCED_HOURGLASS> {
    static constexpr auto MESSAGE = dialog::finds::hourglass_found();
    static constexpr auto EMPTY = dialog::finds::hourglass_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_HOUR_CLEAR)) {
            dialog_show(dialog::finds::hourglass_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

// The oven stands stopped, with a loaf in the air above its coals, until the hour is back.
template <TilePos POS> void bakery_oven(Dialog<POS>) {
    if(!player_just_interacted<POS>())
        return;
    if(game.get_flag(FLAG_HOUR_CLEAR))
        dialog::stolen_hour::oven_lit();
    else
        dialog::stolen_hour::oven_stopped();
}

template <TilePos POS> void bakery_oven(Tiles<POS>) {
    if(game.get_flag(FLAG_HOUR_CLEAR))
        set_tile<POS>(HOUSE_TILE_FIREPLACE_LIT);
}

// The wall of clocks.
template <TilePos POS> void clock_wall(Dialog<POS>) {
    if(player_just_interacted<POS>())
        hour_clock_wall();
}

} // namespace handler_impl

#endif
