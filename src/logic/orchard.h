#ifndef LOGIC_ORCHARD_H
#define LOGIC_ORCHARD_H

#include "area_ids.h"
#include "area_village.h" // Resident, and the outdoor area's tables.
#include "container_rewards.h"
#include "dialog.h"
#include "enemy_spawn.h"
#include "mechanisms.h"
#include "npc_content.h"
#include "npc_policy.h"
#include "story.h"
#include "tile_ids.h"

// Tessa's orchard in the east meadow, off the road past the bridge works (quests/briar_queen.h). A
// fence runs round loose rows of apple trees with a gap for the gate, and Tessa keeps the gate. The
// trees hold a giant spider, and this header owns its fight, Tessa's policy and content, and the
// places about the orchard and the meadow that hold equipment.

// The giant spider that drops from the branches and the two mushrooms that come up beside it. They
// never stand in the world: the scene at the gate starts their fight with encounter_contact, on
// the grove's board, whose trees give the spider cover to leap behind. Their defeat bit is
// FLAG_BRIAR_CLEAR, and the catalog place of the spawn is the middle of the orchard.
inline constexpr BattleEncounter PROGMEM BATTLE_BRIAR = battle_encounter(
    battlefield_bit(BATTLEFIELD_GROVE), ENEMY_GIANT_SPIDER, ENEMY_MUSHROOM, ENEMY_MUSHROOM);

struct BriarHooks : EnemyHooks {
    static constexpr bool actorless = true;

    static bool available() {
        return false;
    }
};

using BriarEnemies = TypeList<EnemySpawn<positions::OrchardHeart, &BATTLE_BRIAR, 19, ENEMY_WANDER,
                                         SPEED_NORMAL, 0, RESPAWN_NEVER, BriarHooks>>;

#ifndef RPG_NPC_POLICY_HEADER
// Tessa keeps the gate, and returns to it when she is dismissed from the party.
template <> struct NpcPolicy<NPC_TESSA> : AtOneOf<positions::TessaPost> {};
#endif

template <> struct NpcContent<NPC_TESSA> {
    static constexpr auto name = F("Tessa");
    static constexpr NpcDefinition PROGMEM definition{
        NPC_STAND, SOUTH, 2, 64, 32, 0, 0, 3, 0, TESSA_ROW, true, NPC_BODY_FIXED, TILE};

    static void talk() {
        briar_tessa_talk();
    }
};

namespace handler_impl {

// The pike stands in the roots of the old tree where the web hangs.
template <> struct FindReward<positions::OrchardRoots> : ItemFind<ITEM_THORN_PIKE> {
    static constexpr auto MESSAGE = dialog::finds::thorn_pike_found();
    static constexpr auto EMPTY = dialog::finds::thorn_pike_empty();
};

// The ring hangs in the web of the hollow, which cannot be reached while the spider holds it.
template <> struct FindReward<positions::OrchardHollow> : ItemFind<ITEM_THORN_RING> {
    static constexpr auto MESSAGE = dialog::finds::thorn_ring_found();
    static constexpr auto EMPTY = dialog::finds::thorn_ring_empty();

    static bool claim() {
        if(!game.get_flag(FLAG_BRIAR_CLEAR)) {
            dialog_show(dialog::finds::thorn_ring_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

// The chopping block lies at the far edge of the orchard, reached by going round the fence.
template <> struct FindReward<positions::OrchardBlock> : ItemFind<ITEM_WOODCUT_AXE> {
    static constexpr auto MESSAGE = dialog::finds::woodcut_axe_found();
    static constexpr auto EMPTY = dialog::finds::woodcut_axe_empty();
};

// The picking gear hangs on the rack beside the gate.
template <> struct FindReward<positions::OrchardRack> : ItemFind<ITEM_HOPPER_VEST> {
    static constexpr auto MESSAGE = dialog::finds::hopper_vest_found();
    static constexpr auto EMPTY = dialog::finds::hopper_vest_empty();
};

// The horn lies by the gate of the upper meadow, where a shepherd says that it does.
template <> struct FindReward<positions::MeadowGateHorn> : ItemFind<ITEM_RAM_HORN> {
    static constexpr auto MESSAGE = dialog::finds::ram_horn_found();
    static constexpr auto EMPTY = dialog::finds::ram_horn_empty();
};

} // namespace handler_impl

#endif
