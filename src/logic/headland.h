#ifndef LOGIC_HEADLAND_H
#define LOGIC_HEADLAND_H

#include "area_ids.h"
#include "area_village.h" // The outdoor area's tables.
#include "container_rewards.h"
#include "dialog.h"
#include "encounter.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "story.h"
#include "tile_ids.h"

// The headland east of the road, past the bridge (quests/ghost_ship.h): a path from the road with a
// hut that the lost crew used for a galley, a crag with a chest, a shore where their ship was
// lost, and a far chest at the end of the path. This header owns the crew's fight, the shore's
// scene handler and the places on the headland that hold equipment:
//
//   Crag Bow       the chest on the crag, with a clear view down the shore
//   Hermit's Coin  the chest at the far end of the path
//   Lunar Dial     the captain's compass, on a mooring stump at the shore, once the crew has gone
//   Hearth Ember   the old stove in the hut, once the crew has gone

// The ghost captain and two skeletons of his crew. They never stand in the world: the shore's scene
// starts their fight. Their defeat bit is FLAG_SHIP_CLEAR, and the catalog place of the spawn is the
// middle of the shore.
inline constexpr BattleEncounter PROGMEM BATTLE_SHIP =
    battle_encounter(battlefields(BATTLEFIELD_MEADOW, BATTLEFIELD_RIVERBANK), ENEMY_GHOST,
                     ENEMY_SKELETON, ENEMY_SKELETON);

struct ShipHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The farewell plays from the black of the battle.
    static void victory() {
        ship_victory();
    }
};

using HeadlandEnemies = TypeList<EnemySpawn<positions::ShipSite, &BATTLE_SHIP, 27, ENEMY_WANDER,
                                            SPEED_NORMAL, 0, RESPAWN_NEVER, ShipHooks>>;

namespace handler_impl {

// A traveler who has taken the errand and comes down to the shore finds the fog closing in. The map
// puts this where dialog handlers already run, so that no walk elsewhere pays for it. The world is
// refreshed once more between the scene and the fight that it starts, with the traveler still in the
// region, and the scene must not ask for itself again then.
template <TilePos POS> void ship_fog(Dialog<POS>) {
    if(game.get_flag(FLAG_SHIP_STARTED) && !game.get_flag(FLAG_SHIP_CLEAR) && !encounter_pending() &&
       game.player_is_in_region(positions::ShipRegion))
        game.set_flag(FLAG_CUTSCENE_PENDING);
}

template <>
struct ChestReward<positions::LookoutChest> : ContainerReward<0, ItemReward{ITEM_CRAG_BOW}> {
    static constexpr auto MESSAGE = dialog::chests::lookout();
};

template <>
struct ChestReward<positions::FarChest> : ContainerReward<0, ItemReward{ITEM_HERMITS_COIN}> {
    static constexpr auto MESSAGE = dialog::chests::hermit();
};

// The compass lies on the mooring stump where the crew's ship came ashore, and cannot be reached
// while the crew is still there.
template <> struct FindReward<positions::ShipCompass> : ItemFind<ITEM_LUNAR_DIAL> {
    static constexpr auto MESSAGE = dialog::finds::lunar_dial_found();
    static constexpr auto EMPTY = dialog::finds::lunar_dial_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_SHIP_CLEAR)) {
            dialog_show(dialog::finds::lunar_dial_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

// The hut's stove is cold until the crew has gone.
template <> struct FindReward<positions::HutStove> : ItemFind<ITEM_HEARTH_EMBER> {
    static constexpr auto MESSAGE = dialog::finds::hearth_ember_found();
    static constexpr auto EMPTY = dialog::finds::hearth_ember_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_SHIP_CLEAR)) {
            dialog_show(dialog::finds::hearth_ember_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

} // namespace handler_impl

#endif
