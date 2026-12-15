#ifndef LOGIC_GRAVEYARD_H
#define LOGIC_GRAVEYARD_H

#include "area_ids.h"
#include "area_village.h" // The outdoor area's tables.
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "south_road.h" // LowlandHooks.
#include "story.h"
#include "tile_ids.h"

// The abbey's graveyard and the grounds about it (quests/bell_of_the_dead.h). The oldest grave
// holds a knight's ghost, whose honor guard fights as an actorless encounter on the world's boards,
// and the old garden path holds a ghost and a slime that anyone may fight. This header owns both
// fights and the finds that lie about the grounds.

// The skeletons and the zombie that were the knight's honor guard. They never stand in the world:
// the scene at the grave starts their fight with encounter_contact. Their defeat bit is
// FLAG_BELL_CLEAR, and the catalog place of the spawn is the open ground east of the grave.
inline constexpr BattleEncounter PROGMEM BATTLE_BELL =
    battle_encounter(ENEMY_SKELETON, ENEMY_SKELETON, ENEMY_ZOMBIE);

struct BellHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The farewell follows the fight at once, so it begins from the black of the battle. The world
    // does not fade in between, and nobody speaks until the scene.
    static void victory() {
        bell_victory();
    }
};

// A ghost that drifts over the cobbles of the old garden path with the slime that it keeps for
// company. Whoever beats them finds what the slime was sitting on.
inline constexpr BattleEncounter PROGMEM BATTLE_GARDEN = battle_encounter(ENEMY_GHOST, ENEMY_SLIME);

struct GardenHooks : LowlandHooks {
    static void after_victory() {
        bell_garden_won();
    }
};

using GraveyardEnemies =
    TypeList<EnemySpawn<positions::BellGuard, &BATTLE_BELL, 23, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, BellHooks>,
             EnemySpawn<positions::GardenGhost, &BATTLE_GARDEN, 27, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, GardenHooks>>;

namespace handler_impl {

// The oldest grave answers a knock until the knight has been quieted, and then gives up the token
// that he left on it. The knock is a question, so no traveler is taken to the fight unasked.
template <> struct FindReward<positions::OldestGrave> : ItemFind<ITEM_GRAVE_TOKEN> {
    static constexpr auto MESSAGE = dialog::finds::grave_token_found();
    static constexpr auto EMPTY = dialog::finds::grave_token_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_BELL_CLEAR)) {
            bell_grave_knock();
            return false;
        }
        return ItemFind::claim();
    }
};

// The boots stand in the roots of the old oak behind the hives.
template <> struct FindReward<positions::OakBoots> : ItemFind<ITEM_HARE_BOOTS> {
    static constexpr auto MESSAGE = dialog::finds::hare_boots_found();
    static constexpr auto EMPTY = dialog::finds::hare_boots_empty();
};

} // namespace handler_impl

#endif
