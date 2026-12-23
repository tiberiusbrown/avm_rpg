#include "logic/village_services.h"

#include "dialog.h"
#include "equipment.h"
#include "logic/story.h"
#include "quests/fallen_brother.h"
#include "sfx.h"
#include "shop.h"

// How long a night at the inn holds the screen black, in frames.
static constexpr uint8_t INN_NIGHT_FRAMES = 50;

// Maren heard from Eliza that the rat is gone, and sells the bandages that she rolled.
RPG_NOINLINE static void offer_bandages() {
    if(!dialog::shop::bandages())
        return;
    if(game.gold < BANDAGES_PRICE) {
        dialog::shop::bandages_short();
        return;
    }
    game.gold -= BANDAGES_PRICE;
    equipment_acquire(ITEM_SOFT_BANDAGES);
    sfx_play(SFX_PRICE);
    dialog::shop::bandages_sold();
}

// Out of line: the keeper and every cell of the counter share it.
RPG_NOINLINE void shop_serve() {
    rose_rumor(NPC_MAREN);
    if(game.get_flag(FLAG_SEAL_MAP_READ))
        dialog::fifth_seal::maren();
    else
        dialog::shop::welcome();
    if(game.get_flag(FLAG_RAT_REPORTED) && !equipment_owned(ITEM_SOFT_BANDAGES))
        offer_bandages();
    // Exploration opens the shop once the conversation has returned.
    shop_requested = SHOP_STOCK_GENERAL;
}

// Alys says her piece, and her counter holds the supplies that she keeps.
// She brews the Fortifying Draught for the quarry crew once the traveler has brought Marit up, or
// for the gatehouse guards once the traveler has beaten the armor.
RPG_NOINLINE void apothecary_serve() {
    dialog::stonehaven::alys();
    bool draught = game.get_flag(FLAG_CHAINS_REPORTED) || game.get_flag(FLAG_KNIGHT_REPORTED);
    if(game.get_flag(FLAG_CHAINS_REPORTED))
        dialog::stonehaven::alys_draught();
    else if(draught)
        dialog::stonehaven::alys_draught_guard();
    bell_pendant_offer();
    shop_requested = SHOP_STOCK_APOTHECARY | (draught ? SHOP_STOCK_FORTIFYING : 0);
}

// Jerome says his piece, and his table holds the supplies that he keeps. He brews Clearbell Tea
// once the traveler has laid the knight's bell to rest or fed the mirror.
RPG_NOINLINE void workshop_serve() {
    dialog::bell_of_the_dead::jerome();
    bool tea = game.get_flag(FLAG_BELL_REPORTED) || game.get_flag(FLAG_MIRROR_REPORTED);
    if(tea)
        dialog::bell_of_the_dead::jerome_tea();
    shop_requested = SHOP_STOCK_WORKSHOP | (tea ? SHOP_STOCK_CLEARBELL : 0);
}

// Out of line: the keeper and every cell of the counter share it.
RPG_NOINLINE void inn_serve() {
    if(game.get_flag(FLAG_BRAM_WARNED) && !game.get_flag(FLAG_GIANT_DEFEATED))
        dialog::last_crossing::beds();
    if(game.get_flag(FLAG_INN_ROOM_RESERVED)) {
        dialog::inn::reserved();
        return;
    }
    // The village does not charge the traveler who brought it through the night of the giant.
    if(game.get_flag(FLAG_PIE)) {
        if(!dialog::homecoming::inn_offer()) {
            dialog::inn::declined();
            return;
        }
        game.set_flag(FLAG_INN_ROOM_RESERVED);
        dialog::inn::reserved();
        return;
    }
    if(!dialog::inn::offer()) {
        dialog::inn::declined();
        return;
    }
    if(game.gold < INN_ROOM_PRICE) {
        dialog::inn::short_of_gold();
        return;
    }
    game.gold -= INN_ROOM_PRICE;
    game.set_flag(FLAG_INN_ROOM_RESERVED);
    sfx_play(SFX_PRICE);
    dialog::inn::directions();
}

// The world fades out, the night passes, and it fades back in. Host tests show only the fades,
// which they stand in for.
RPG_NOINLINE void rest_overnight() {
#ifdef RPG_AVM
    // The frame that answered the press ends before the fade draws the world.
    input_wait_frame();
#endif
    fade_world_out();
    sfx_play(SFX_ORB_LIGHT);
#ifdef RPG_AVM
    for(uint8_t frame = 0; frame < INN_NIGHT_FRAMES; ++frame)
        input_wait_frame();
#endif
    fade_world_in();
}

// Out of line: both cells of the bed share it.
RPG_NOINLINE void inn_rest() {
    if(!game.get_flag(FLAG_INN_ROOM_RESERVED)) {
        dialog::inn::unpaid();
        return;
    }
    game.clear_flag(FLAG_INN_ROOM_RESERVED);
    party_rest(game.party);
    rest_overnight();
    dialog::inn::rested();
}

// Out of line: every taken bed shares it.
RPG_NOINLINE void inn_taken_bed_line() {
    dialog::inn::taken();
}

// Greta lets a room in Stonehaven as Corwin does in the village: the price first, then the bed.
RPG_NOINLINE void stonehaven_inn_serve() {
    rose_rumor(NPC_GRETA);
    bertram_greta_talk();
    burglar_rumor(NPC_GRETA);
    if(game.get_flag(FLAG_STONEHAVEN_ROOM_RESERVED)) {
        dialog::inn::greta_reserved();
        return;
    }
    if(!dialog::inn::greta_offer()) {
        dialog::inn::greta_declined();
        return;
    }
    if(game.gold < INN_ROOM_PRICE) {
        dialog::inn::greta_short();
        return;
    }
    game.gold -= INN_ROOM_PRICE;
    game.set_flag(FLAG_STONEHAVEN_ROOM_RESERVED);
    sfx_play(SFX_PRICE);
    dialog::inn::greta_directions();
}

RPG_NOINLINE void stonehaven_inn_rest() {
    if(!game.get_flag(FLAG_STONEHAVEN_ROOM_RESERVED)) {
        dialog::inn::greta_unpaid();
        return;
    }
    game.clear_flag(FLAG_STONEHAVEN_ROOM_RESERVED);
    party_rest(game.party);
    rest_overnight();
    dialog::inn::rested();
}

// Alden's own bed and the abbey's bed for travelers ask first, and cost nothing.
RPG_NOINLINE void alden_sleep() {
    if(!dialog::inn::own_bed())
        return;
    party_rest(game.party);
    rest_overnight();
    dialog::inn::own_rested();
}

RPG_NOINLINE void guest_sleep() {
    if(!dialog::inn::guest_bed())
        return;
    party_rest(game.party);
    rest_overnight();
    dialog::inn::rested();
}

RPG_NOINLINE void village_talk(NPC_ID id) {
    switch(id) {
        case NPC_ISOLDE:
            if(game.get_flag(FLAG_TROUBLE_REPORTED))
                dialog::inn::isolde_open();
            else
                dialog::inn::isolde();
            break;
        case NPC_FENN:
            if(game.transient_bits.clear_flag(INN_BIT_MENDING_BOX))
                dialog::inn::fenn_coat();
            else
                dialog::inn::fenn();
            break;
        case NPC_ODILE:
            dialog::inn::odile();
            break;
        case NPC_TILDA:
            if(game.get_flag(FLAG_PIE))
                dialog::homecoming::tilda();
            else
                dialog::village::tilda();
            break;
        case NPC_ROOK:
            if(game.get_flag(FLAG_PIE))
                dialog::homecoming::rook();
            else if(game.get_flag(FLAG_BRAM_WARNED))
                crossing::rook();
            else if(game.get_flag(FLAG_SEAL_MAP_READ) && !game.get_flag(FLAG_MINE_STAIR))
                dialog::fifth_seal::rook();
            else if(game.get_flag(FLAG_TROUBLE_REPORTED))
                dialog::village::rook_relieved();
            else if(game.get_flag(FLAG_TROUBLE_STARTED))
                dialog::village::rook_hunt();
            else
                dialog::village::rook();
            break;
        case NPC_WILLA:
            if(game.get_flag(FLAG_PIE)) {
                if(game.get_flag(FLAG_ABBEY_CUSTODY))
                    dialog::homecoming::willa_abbey();
                else
                    dialog::homecoming::willa_keep();
            } else if(game.get_flag(FLAG_SEAL_MAP_READ) && !game.get_flag(FLAG_MINE_STAIR)) {
                if(game.get_flag(FLAG_SELLA_MET))
                    dialog::fifth_seal::willa_mine();
                else
                    dialog::fifth_seal::willa();
            } else if(game.get_flag(FLAG_TROUBLE_STARTED) && !game.get_flag(FLAG_CLEARING_DEFEATED))
                dialog::village::willa_creatures();
            else
                dialog::village::willa();
            break;
        case NPC_HAMLIN:
            if(game.get_flag(FLAG_PIE)) {
                if(game.get_flag(FLAG_BRIDGE_BUILT))
                    dialog::homecoming::hamlin_built();
                else
                    dialog::homecoming::hamlin_open();
            } else
                dialog::village::hamlin();
            break;
        case NPC_PETRA:
            if(game.get_flag(FLAG_PIE)) {
                if(game.get_flag(FLAG_MIRROR_REPORTED))
                    dialog::homecoming::petra_mirror();
                else
                    dialog::homecoming::petra_scrape();
            } else
                dialog::village::petra();
            break;
        case NPC_NIM:
            dialog::stonehaven::nim();
            break;
        case NPC_ORRIN:
            dialog::stonehaven::orrin();
            break;
        case NPC_TOBIN:
            if(game.get_flag(FLAG_MINE_QUEST_REPORTED))
                dialog::clear_the_mine::tobin_clear();
            else if(game.get_flag(FLAG_MINE_QUEST_STARTED))
                dialog::clear_the_mine::tobin_started();
            else
                dialog::clear_the_mine::tobin();
            break;
        case NPC_HALE:
            if(game.get_flag(FLAG_MINE_QUEST_REPORTED))
                dialog::clear_the_mine::hale_clear();
            else if(game.get_flag(FLAG_MINE_QUEST_STARTED))
                dialog::clear_the_mine::hale_started();
            else
                dialog::clear_the_mine::hale();
            if(game.transient_bits.clear_flag(OUTDOOR_BIT_CROOKED_CART))
                dialog::clear_the_mine::hale_wheel();
            break;
        case NPC_OSWIN:
            fallen_oswin();
            break;
        case NPC_PERRIN:
            dialog::abbey::perrin();
            break;
        case NPC_HOLLIS:
            dialog::abbey::hollis();
            break;
        case NPC_WENDEL:
            dialog::abbey::wendel();
            break;
        case NPC_COLM:
            dialog::abbey::colm();
            break;
        case NPC_AMBROSE:
            if(game.get_flag(FLAG_BELL_CLEAR))
                dialog::bell_of_the_dead::ambrose_quiet();
            else
                dialog::abbey::ambrose();
            break;
        case NPC_LINUS:
            dialog::abbey::linus();
            bertram_rumor(NPC_LINUS);
            break;
        case NPC_BENET:
            dialog::abbey::benet();
            break;
        case NPC_SIMEON:
            dialog::abbey::simeon();
            rose_rumor(NPC_SIMEON);
            break;
        case NPC_MATTHIAS:
            fallen_matthias();
            break;
        case NPC_ODO:
            if(game.get_flag(FLAG_BELL_CLEAR))
                dialog::bell_of_the_dead::odo_quiet();
            else
                dialog::abbey::odo();
            break;
        case NPC_GILBERT:
            if(game.get_flag(FLAG_FALLEN_OSWIN) && !game.get_flag(FLAG_FALLEN_REPORTED))
                dialog::fallen_brother::gilbert();
            else
                dialog::abbey::gilbert();
            break;
        case NPC_HUGH:
            dialog::abbey::hugh();
            // The cooks have been met: the spare place at Gilbert's table is theirs to show.
            game.transient_bits.set_flag(ABBEY_BIT_COOKS);
            break;
        case NPC_FABIAN:
            if(game.transient_bits.clear_flag(ABBEY_BIT_PILLOW))
                dialog::bell_of_the_dead::fabian_boots();
            else
                dialog::abbey::fabian();
            break;
        case NPC_ANSELM:
            dialog::abbey::anselm();
            break;
        case NPC_BEDE:
            dialog::abbey::bede();
            break;
        case NPC_CUTHBERT:
            bell_cuthbert_talk();
            break;
        case NPC_WILFRID:
            bell_wilfrid_talk();
            break;
        default:
            break;
    }
}
