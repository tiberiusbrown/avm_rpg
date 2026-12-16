#ifndef LOGIC_GATEHOUSE_H
#define LOGIC_GATEHOUSE_H

#include "area_ids.h"
#include "area_village.h" // The outdoor area's tables, and the Townsperson content.
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "story.h"
#include "tile_ids.h"

// The gatehouse of Stonehaven (quests/black_knight.h): its door opens once the giant is beaten, Maud
// keeps its hall, and the suit of armor in the armory niche answers a challenge with a bout. This
// header owns the bout and the things that lie about the gatehouse:
//
//   Duelist's Rapier  the armor's own sword, on its stand once the armor is beaten
//   Vanguard Lance    the armory's rack, once the armor is beaten
//   Turnshoe          Iven's left boot, in the crate of lost property, once the armor is beaten
//   Sparring Mace     the practice rack in the hall, once Dara has the gate (the relief)
//   Guardian Crest    Maud's thanks (quests/black_knight.cpp)

// The doors of the gatehouse and the town's other late buildings open when the traveler has beaten
// the giant at the bridge: the townspeople, who stayed in while it was about, have come out again.
inline bool stonehaven_doors_open() {
    return game.get_flag(FLAG_GIANT_DEFEATED);
}

// Dara keeps the gate hall once the armor is beaten and Maud has been thanked, and the tolls on the
// bank before that.
inline bool dara_at_gate() {
    return game.get_flag(FLAG_KNIGHT_REPORTED);
}

// The empty armor, fought in the armory as a bout of the whole party on a house's board. It never
// stands in the world as an enemy: its stand starts the scene that begins the fight.
inline constexpr BattleEncounter PROGMEM BATTLE_KNIGHT = battle_bout(BATTLEFIELDS_HOUSE, ENEMY_GOLEM);

struct KnightHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }

    // The armor's end plays from the black of the battle.
    static void victory() {
        black_knight_victory();
    }

    static void after_loss() {
        black_knight_lost();
    }
};

using GatehouseEnemies =
    TypeList<EnemySpawn<positions::ArmorStand, &BATTLE_KNIGHT, 30, ENEMY_WANDER, SPEED_NORMAL, 0,
                        RESPAWN_NEVER, KnightHooks>>;

#ifndef RPG_NPC_POLICY_HEADER
// Maud keeps the hall, and returns to it when she is dismissed from the party.
template <> struct NpcPolicy<NPC_MAUD> : AtOneOf<positions::MaudPost> {};
#endif

template <> struct NpcContent<NPC_MAUD> {
    static constexpr auto name = F("Maud");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, WEST, 2, 0, 0, 0, 0, 3, 0, MAUD_ROW, true, NPC_BODY_FIXED};

    static void talk() {
        black_knight_maud_talk();
    }
};

namespace handler_impl {

// The doors open for a traveler who has beaten the giant, and answer with a notice before that.
template <TilePos POS> void gatehouse_door(Gameplay<POS>) {
    if(stonehaven_doors_open())
        enter_house<POS>(Gameplay<POS>{});
}

template <TilePos POS> void gatehouse_door(Dialog<POS>) {
    if(!stonehaven_doors_open() && player_just_interacted<POS>())
        dialog_show(dialog::signs::gatehouse_closed());
}

// The armor waits in the wall niche until the bout is won.
template <TilePos POS> void black_knight_stand(Tiles<POS>) {
    if(!game.get_flag(FLAG_KNIGHT_CLEAR))
        set_tile<POS>(HOUSE_TILE_ARMOR_STAND);
}

template <TilePos POS> void black_knight_stand(Dialog<POS>) {
    if(player_just_interacted<POS>())
        ::black_knight_stand();
}

// The armory's finds are for a traveler who has beaten the armor. Before that the armor's visor
// turns toward whoever reaches for them.
template <> struct FindReward<positions::ArmoryRack> : ItemFind<ITEM_VANGUARD_LANCE> {
    static constexpr auto MESSAGE = dialog::finds::armory_rack_found();
    static constexpr auto EMPTY = dialog::finds::armory_rack_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_KNIGHT_CLEAR)) {
            dialog_show(dialog::finds::armory_rack_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

template <> struct FindReward<positions::ArmoryCrate> : ItemFind<ITEM_TURNSHOE> {
    static constexpr auto MESSAGE = dialog::finds::lost_crate_found();
    static constexpr auto EMPTY = dialog::finds::lost_crate_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_KNIGHT_CLEAR)) {
            dialog_show(dialog::finds::lost_crate_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

// The practice rack is chained until the relief has come.
template <> struct FindReward<positions::GateYardRack> : ItemFind<ITEM_SPARRING_MACE> {
    static constexpr auto MESSAGE = dialog::finds::yard_rack_found();
    static constexpr auto EMPTY = dialog::finds::yard_rack_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_KNIGHT_REPORTED)) {
            dialog_show(dialog::finds::yard_rack_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

} // namespace handler_impl

#endif
