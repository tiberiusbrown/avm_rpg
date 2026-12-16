#ifndef LOGIC_FINDS_H
#define LOGIC_FINDS_H

#include "container_rewards.h"
#include "dialog.h"
#include "map_positions.h"
#include "mechanisms.h"
#include "village_services.h"

// The pieces of equipment that lie about the village, the countryside and the quarry for a traveler
// who looks. Each is a find (take_find) or a chest (open_chest), and the ownership bit of its item
// is the only record that it was taken (mechanisms.h), so none has a flag of its own.
//
//   Needle Spear     the barn's tool rack, beside the loose sack
//   Cracked Saber    the cookpot at the old camp
//   Oak Shield       the hollow trunk in the western meadow
//   Wallguard Armor  the niche in the ruin's broken wall
//   Rage Axe         the foreman's crate in the Hollow Mountain's northwest corner, past the
//   landing Sluice Tally     the chest on the lake's south shore Lead Boots       the chest on the
//   plateau in the northeast Brass Knuckle    Garrick's locker in the tower, once he is home Jagged
//   Halberd   the crew's tool rack beside the miners' shed Siege Hammer     the chest on the far
//   terrace at the quarry's south edge, up its ramp Tether Belt      the winch hook beside the
//   lift, once Marit is up (quests/chains_below.cpp) Winch Hook       Hale's locker in the miners'
//   dwelling, once Marit is up Soft Bandages    Maren sells them after the rat is reported
//   (village_services.cpp) Shared Cup       the spare place at Gilbert's table, once Hugh has
//   mentioned it Split Button     the inn's mending box (area_village.h) Fortifying Draught  one,
//   in the crew's chest south of the quarry's work shed (a flag) Clearbell Tea       one, in the
//   chest in the abandoned house (a flag)
//
// The rescue at the quarry pays one headline reward, Hale's Riveted Apron. The rest wait for a
// traveler who looks, fights or returns.

namespace handler_impl {

template <> struct FindReward<positions::BarnToolRack> : ItemFind<ITEM_NEEDLE_SPEAR> {
    static constexpr auto MESSAGE = dialog::finds::barn_rack_found();
    static constexpr auto EMPTY = dialog::finds::barn_rack_empty();
};

// The cookpot breaks when the saber is out of it.
template <> struct FindReward<positions::CampPot> : ItemFind<ITEM_CRACKED_SABER> {
    static constexpr auto MESSAGE = dialog::finds::camp_pot_found();
    static constexpr auto EMPTY = dialog::finds::camp_pot_empty();
    static constexpr uint8_t TAKEN = TILE_POT_BROKEN;
};

// Either half of the trunk answers.
struct HollowLogFind : ItemFind<ITEM_OAK_SHIELD> {
    static constexpr auto MESSAGE = dialog::finds::hollow_log_found();
    static constexpr auto EMPTY = dialog::finds::hollow_log_empty();
};

template <> struct FindReward<positions::HollowLogWest> : HollowLogFind {};

template <> struct FindReward<positions::HollowLogEast> : HollowLogFind {};

// The foreman's crate stands in the northwest corner of the old mine, past the stones. It is no
// part of the way through, and the way through needs nothing from it.
template <> struct FindReward<positions::ForemanCrate> : ItemFind<ITEM_RAGE_AXE> {
    static constexpr auto MESSAGE = dialog::finds::foreman_crate_found();
    static constexpr auto EMPTY = dialog::finds::foreman_crate_empty();
};

template <> struct FindReward<positions::RuinNiche> : ItemFind<ITEM_WALLGUARD_ARMOR> {
    static constexpr auto MESSAGE = dialog::finds::ruin_niche_found();
    static constexpr auto EMPTY = dialog::finds::ruin_niche_empty();
};

template <> struct FindReward<positions::QuarryTools> : ItemFind<ITEM_JAGGED_HALBERD> {
    static constexpr auto MESSAGE = dialog::finds::quarry_tools_found();
    static constexpr auto EMPTY = dialog::finds::quarry_tools_empty();
};

// The spare place at the end of Gilbert's table is laid for a traveler that the kitchen has told
// about it. Hugh does (village_services.cpp), and the visit remembers that he did.
template <> struct FindReward<positions::RefectorySparePlace> : ItemFind<ITEM_SHARED_CUP> {
    static constexpr auto MESSAGE = dialog::finds::shared_cup_found();
    static constexpr auto EMPTY = dialog::finds::shared_cup_empty();

    static bool claim() {
        if(!game.transient_bits.get_flag(ABBEY_BIT_COOKS)) {
            dialog_show(dialog::finds::shared_cup_wait());
            return false;
        }
        return ItemFind::claim();
    }
};

template <>
struct ChestReward<positions::LakeshoreChest> : ContainerReward<0, ItemReward{ITEM_SLUICE_TALLY}> {
    static constexpr auto MESSAGE = dialog::chests::lakeshore();
};

template <>
struct ChestReward<positions::PlateauChest> : ContainerReward<0, ItemReward{ITEM_LEAD_BOOTS}> {
    static constexpr auto MESSAGE = dialog::chests::plateau();
};

template <>
struct ChestReward<positions::QuarryFarChest> : ContainerReward<0, ItemReward{ITEM_SIEGE_HAMMER}> {
    static constexpr auto MESSAGE = dialog::chests::quarry_far();
};

// Garrick leaves the key in the lock when he goes home.
template <>
struct ChestReward<positions::WatchtowerLocker>
    : ContainerReward<0, ItemReward{ITEM_BRASS_KNUCKLE}> {
    static constexpr auto MESSAGE = dialog::chests::watchtower_locker();

    static bool claim() {
        if(!game.get_flag(FLAG_WATCHMAN_REPORTED)) {
            dialog_show(dialog::chests::watchtower_locker_shut());
            return false;
        }
        return ContainerReward::claim();
    }
};

// Hale opens his locker for the traveler who brought his sister up.
template <>
struct ChestReward<positions::MinerLocker> : ContainerReward<0, ItemReward{ITEM_WINCH_HOOK}> {
    static constexpr auto MESSAGE = dialog::chests::miner_locker();

    static bool claim() {
        if(!game.get_flag(FLAG_CHAINS_REPORTED)) {
            dialog_show(dialog::chests::miner_locker_shut());
            return false;
        }
        return ContainerReward::claim();
    }
};

// The first of each drink lies in a chest of its own, with nothing else in it, so that a full pack
// cannot keep back an item or a quest's progress. The chest says that it cannot be emptied until
// there is room, and keeps what it holds until then. Neither is behind a quest: the sample comes
// before the shop that sells more.
template <>
struct ChestReward<positions::QuarryShedChest>
    : ContainerReward<0, ItemReward{}, SupplyReward{SUPPLY_FORTIFYING, 1}> {
    static constexpr auto MESSAGE = dialog::chests::quarry_shed();
};

template <>
struct ChestReward<positions::AbandonedHouseChest>
    : ContainerReward<0, ItemReward{}, SupplyReward{SUPPLY_CLEARBELL, 1}> {
    static constexpr auto MESSAGE = dialog::chests::abandoned_house();
};

} // namespace handler_impl

#endif
