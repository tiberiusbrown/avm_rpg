#include "story.h"

#include "dialog.h"
#include "encounter.h"
#include "lights_out_cave.h"
#include "logic/veteran.h"
#include "logic/madness.h"
#include "logic/village_services.h"
#include "npc.h"
#include "quests/clear_the_mine.h"
#include "quests/cold_iron.h"
#include "logic/seal.h"
#include "quests/giant_rat.h"
#include "quests/go_home.h"
#include "quests/hungry_mirror.h"
#include "quests/lost_explorer.h"
#include "quests/missing_watchman.h"
#include "quests/moon_hunt.h"
#include "quests/reader_of_marks.h"
#include "quests/rubbings.h"
#include "quests/trouble_close_to_home.h"
#include "sfx.h"

// A character who has been sent walking is seen on the way. Out of sight, they finish the walk
// unseen and are cast where they belong; a walk that ends at a door takes them through it.
static void finish_walk(NPC_ID id) {
    Npc const* walker = npc_find(id);
    if(!walker)
        return;
    if(walker->behavior == NPC_ROUTE) {
        npc_depart(id);
    } else if(npc_location(id).area != game.area) {
        sfx_play(SFX_DOOR_CLOSE);
        npc_leave_scene(id);
    }
}

// Bram steps off the bridge, and Garrick leaves the watchtower, returns to the village and goes
// home. On the way to the ruin Garrick waits for the traveler instead. Out of line, so that the
// story's frame stays small.
RPG_NOINLINE static void finish_walks() {
    if(game.get_flag(FLAG_TROUBLE_REPORTED))
        finish_walk(NPC_BRAM);
    if(game.get_flag(FLAG_RUINS_SEEN) ||
       (game.get_flag(FLAG_GARRICK_LEADING) && game.area == AREA_WATCHTOWER))
        finish_walk(NPC_GARRICK);
}

RPG_NOINLINE void story_update() {
    if(game.area == AREA_SEAL_CHAMBER) {
        seal::update();
        return;
    }
    finish_walks();
    // The quests in order. Go Home moving the story on lets its panel appear first; the others
    // wait on facts that exclude one another.
    if(go_home_update())
        return;
    giant_rat_update();
    trouble_update();
    missing_watchman_update();
}

// Until the traveler has dealt with the rat, Bram turns them back, and hears of any fight with one
// of the creatures. Out of line, so that the exploration frame, where conversations start, stays
// small.
RPG_NOINLINE static void talk_to_bram() {
    dialog::bram::blocked();
    if(game.get_flag(FLAG_RAT_DEFEATED))
        dialog::bram::rat_reply();
}

void story_talk(NPC_ID id) {
    if(!giant_rat_talk(id) && !trouble_talk(id) && !missing_watchman_talk(id) &&
       !cold_iron_talk(id) && !rubbings_talk(id) && !mine_talk(id) && !lost_explorer_talk(id) &&
       !veteran_talk(id)) {
        if(id == NPC_BRAM)
            talk_to_bram();
        else if(id == NPC_TOBIN || id == NPC_ANSELM)
            village_talk(id);
    }
}

RPG_NOINLINE void story_show_rewards() {
    dialog_close();
    show_quest_updates();
}

// Walking into one of the wolves at Dunn's wagon starts their fight at once, with no scene.
void story_moon_wolf_run_into() {
    game.transient_bits.set_flag(OUTDOOR_BIT_MOON_RUN_IN);
    encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + MOON_SPAWN));
}

void story_tower_cleared() {
    missing_watchman_tower_cleared();
}

void story_garrick_arrived() {
    missing_watchman_garrick_arrived();
}

void story_watchtower_rest() {
    missing_watchman_rest();
}

// Out of line for the same reason: every boulder answers through it.
RPG_NOINLINE void story_push_boulder(NPC_ID id) {
    if(id == NPC_LIGHTS_OUT_CAVE_BOULDER)
        lights_out_cave_push_boulder();
    else
        go_home_push_boulder(id);
}

// Out of line: the exploration loop asks every frame, and inlining would grow the frame that
// every deep path stands on.
RPG_NOINLINE bool story_class_choice_due() {
    return giant_rat_class_choice_due();
}

void story_choose_classes(MOVEMENT_CLASS movement, ATTACK_CLASS attack) {
    PartyMember& traveler = game.party.members[0];
    traveler.movement_class = movement;
    traveler.attack_class = attack;
    game.set_flag(FLAG_CLASSES_CHOSEN);
}

// The scene of the Serpent of the Ford that is set pending where the traveler stands: the bite
// beside Hamlin, Piers's account beside the bench, or the pull at the causeway's rock.
static RPG_NOINLINE CUTSCENE ford_scene_due() {
    constexpr auto hamlin = positions::HamlinBank, bench = positions::FordBench;
    constexpr TileRegion bank{{hamlin.area, hamlin.x - 1, hamlin.y - 1}, 3, 3};
    constexpr TileRegion seat{{bench.area, bench.x - 1, bench.y - 1}, 3, 3};
    if(!game.get_flag(FLAG_FORD_STARTED))
        return game.get_flag(FLAG_TROUBLE_REPORTED) && game.player_is_in_region(bank)
                   ? CUTSCENE_FORD_BITE
                   : CUTSCENE_NONE;
    if(!game.get_flag(FLAG_FORD_LOCATED) && game.player_is_in_region(seat))
        return CUTSCENE_FORD_WITNESS;
    return game.player_is_in_region(positions::FordRegion) ? CUTSCENE_FORD : CUTSCENE_NONE;
}

// The scene of The Backward Burglar that is set pending where the traveler stands outdoors: the
// watch in the west street, the handcart on the west road, or Osbert's rounds in the square.
static RPG_NOINLINE CUTSCENE burglar_scene_due() {
    constexpr auto square = positions::OsbertSquare;
    constexpr TileRegion list{{square.area, square.x - 1, square.y - 1}, 3, 3};
    if(game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR))
        return game.player_is_in_region(list) ? CUTSCENE_BURGLAR_ROUNDS : CUTSCENE_NONE;
    if(game.player_is_in_region(positions::StakeoutRegion))
        return CUTSCENE_BURGLAR_WATCH;
    if(!game.player_is_in_region(positions::HandcartRoadRegion))
        return CUTSCENE_NONE;
    return game.get_flag(FLAG_BURGLAR_ROAD_CLEAR) ? CUTSCENE_BURGLAR_CART : CUTSCENE_BURGLAR_DINNER;
}

// A new game opens with its cutscene before the first exploration frame, which is the one in which
// the traveler speaks on waking. Every other scene waits for a handler or a conversation to set
// FLAG_CUTSCENE_PENDING, because none of them may start a scene itself, and the area that the
// traveler stands in says which. Out of line, because the exploration loop asks every frame.
RPG_NOINLINE CUTSCENE story_cutscene_due() {
    if(!game.get_flag(FLAG_INTRO_SHOWN))
        return CUTSCENE_OPENING;
    if(!game.get_flag(FLAG_CUTSCENE_PENDING))
        return CUTSCENE_NONE;
    switch(game.area) {
        case AREA_OUTDOOR: {
            constexpr auto post = positions::BramBesideBridge;
            constexpr TileRegion bridge{{post.area, post.x - 1, post.y - 1}, 3, 3};
            if(game.get_flag(FLAG_GIANT_DEFEATED) && !game.get_flag(FLAG_EDDA_PLAN) &&
               game.player_is_in_region(bridge))
                return CUTSCENE_CROSSING_AFTER;
            if(game.get_flag(FLAG_ROOK_SAFE) && !game.get_flag(FLAG_GIANT_DEFEATED) &&
               game.player_is_in_region(bridge))
                return game.get_flag(FLAG_WAVE_HELD) ? CUTSCENE_GIANT : CUTSCENE_CROSSING;
            if(game.flags.read_bits(FLAG_DECK_LENGTH, 2) == 3 &&
               !game.get_flag(FLAG_BRIDGE_BUILT) && game.player_is_on_tile(positions::WestLanding))
                return CUTSCENE_BRIDGE;
            if(game.player_is_in_region(positions::MineMarkingSightRegion))
                return CUTSCENE_MINE_MARK;
            constexpr auto hoist = positions::QuarryHoist;
            constexpr TileRegion lift{{hoist.area, hoist.x - 1, hoist.y - 1}, 3, 3};
            if(game.get_flag(FLAG_CHAINS_STARTED) && game.player_is_in_region(lift))
                return game.get_flag(FLAG_CHAINS_CLEAR) ? CUTSCENE_CHAINS_REUNION
                                                        : CUTSCENE_CHAINS_DESCENT;
            if(game.get_flag(FLAG_GARRICK_AT_RUINS) && !game.get_flag(FLAG_RUINS_SEEN) &&
               npc_find(NPC_GARRICK))
                return CUTSCENE_RUIN_SLIME;
            if(moon_wolves_waiting() &&
               game.player_is_in_region(positions::MoonWagonApproachRegion))
                return CUTSCENE_MOON_HUNT;
            if(!game.get_flag(FLAG_FORD_CLEAR))
                if(CUTSCENE const ford = ford_scene_due())
                    return ford;
            if(!game.get_flag(FLAG_BRIAR_CLEAR) &&
               game.player_is_in_region(positions::OrchardGateRegion))
                return CUTSCENE_BRIAR;
            if(game.player_is_in_region(positions::ShipRegion))
                return game.get_flag(FLAG_SHIP_CLEAR) ? CUTSCENE_SHIP_FAREWELL : CUTSCENE_SHIP;
            if(game.player_is_in_region(positions::GraveRegion))
                return game.get_flag(FLAG_BELL_CLEAR) ? CUTSCENE_BELL_FAREWELL : CUTSCENE_BELL;
            if(rubbings_site_here() < RUBBING_SITES)
                return CUTSCENE_RUBBING;
            if(rose_carried() && !game.get_flag(FLAG_ROSE_FIELD_CLEAR) &&
               game.player_is_in_region(positions::RoseFieldRegion))
                return CUTSCENE_ROSE_FIELD;
            if(game.get_flag(FLAG_ROSE_AGNES) && !rose_settled() &&
               game.player_is_in_region(positions::FairGreenRegion))
                return game.get_flag(FLAG_ROSE_FINALE_CLEAR) ? CUTSCENE_ROSE_AFTER
                                                             : CUTSCENE_ROSE_FINALE;
            if(game.get_flag(FLAG_BERTRAM_THREAD) && !game.get_flag(FLAG_BERTRAM_LINNET) &&
               game.player_is_in_region(positions::StrandShoreRegion))
                return CUTSCENE_BERTRAM_LUNCH;
            if(CUTSCENE const burglar = burglar_scene_due())
                return burglar;
            game.clear_flag(FLAG_CUTSCENE_PENDING);
            return CUTSCENE_NONE;
        }
        case AREA_VILLAGE_INTERIORS:
            if(game.get_flag(FLAG_RAT_ACCEPTED) && !game.get_flag(FLAG_RAT_DEFEATED) &&
               !game.get_flag(FLAG_RAT_SIGHTED) &&
               game.player_is_in_region(positions::ElizaBedroomRegion))
                return CUTSCENE_RAT_RAMPAGE;
            if(game.get_flag(FLAG_FAMILIAR_STARTED) && !game.get_flag(FLAG_FAMILIAR_REPORTED) &&
               game.player_is_in_region(positions::ElizaBedroomRegion))
                return game.get_flag(FLAG_FAMILIAR_CLEAR) ? CUTSCENE_FAMILIAR_AFTER
                                                          : CUTSCENE_FAMILIAR_NEST;
            if(game.get_flag(FLAG_MIRROR_SOLVED) && !game.get_flag(FLAG_MIRROR_REPORTED) &&
               game.player_is_in_region(positions::AbandonedHouseRoomsRegion))
                return CUTSCENE_MIRROR;
            return CUTSCENE_NONE;
        case AREA_OLD_FOLD:
            return CUTSCENE_ROSE_ACT;
        case AREA_HALL_OF_CABINETS:
            return CUTSCENE_ROSE_AGNES;
        case AREA_TARN_CAVE:
        case AREA_TOR_CAVE:
        case AREA_CRAG_CAVE:
            return CUTSCENE_BERTRAM_FALL;
        case AREA_STRAND_CAVE:
            return game.get_flag(FLAG_BERTRAM_STRAND_CLEAR) ? CUTSCENE_BERTRAM_STORY
                                                            : CUTSCENE_BERTRAM_VERSE;
        case AREA_QUARRY_STORE:
            return CUTSCENE_BURGLAR_FLOOD;
        case AREA_GRANARY_VAULT:
            return game.get_flag(FLAG_BURGLAR_OSBERT_CLEAR) ? CUTSCENE_BURGLAR_CAUGHT
                                                            : CUTSCENE_BURGLAR_PAID;
        case AREA_STONEHAVEN_INTERIORS:
            if(game.player_is_in_region(positions::VeteranRoomsRegion))
                return CUTSCENE_BURGLAR_VISIT;
            if(game.player_is_in_region(positions::StonehavenInnRoomsRegion))
                return game.get_flag(FLAG_BERTRAM_STRAND_CLEAR) ? CUTSCENE_BERTRAM_TRUTH
                                                                : CUTSCENE_BERTRAM_TALE;
            if(game.player_is_in_region(positions::WeaverRoomsRegion))
                return CUTSCENE_ROSE_HOUSE;
            if(game.player_is_in_region(positions::ArchiveRoomsRegion))
                return CUTSCENE_SLIME_AGAIN;
            if(game.player_is_in_region(positions::GatehouseRoomsRegion))
                return game.get_flag(FLAG_KNIGHT_CLEAR) ? CUTSCENE_KNIGHT_DOWN : CUTSCENE_KNIGHT;
            if(game.player_is_in_region(positions::BakerRoomsRegion))
                return CUTSCENE_HOUR;
            if(game.player_is_in_region(positions::ClockmakerRoomsRegion))
                return game.get_flag(FLAG_HOUR_CLEAR) ? CUTSCENE_HOUR_RESTORED
                                                      : CUTSCENE_HOUR_FIGHT;
            return CUTSCENE_FORGING;
        case AREA_ABBEY_INTERIORS: {
            // Malrec's rat bolts when the traveler speaks to him at the abbey, after the pie.
            constexpr auto malrec = positions::MalrecAbbey;
            constexpr TileRegion near{{malrec.area, malrec.x - 2, malrec.y - 2}, 5, 5};
            if(game.get_flag(FLAG_PIE) && game.get_flag(FLAG_ABBEY_CUSTODY) &&
               !game.get_flag(FLAG_FAMILIAR_STARTED) && game.player_is_in_region(near))
                return CUTSCENE_FAMILIAR_ESCAPE;
            return CUTSCENE_COPIES_TAKEN;
        }
        case AREA_UNDERCROFT:
            // The same, through the bars of the keep's cell.
            if(game.get_flag(FLAG_PIE) && !game.get_flag(FLAG_ABBEY_CUSTODY) &&
               !game.get_flag(FLAG_FAMILIAR_STARTED))
                return CUTSCENE_FAMILIAR_ESCAPE;
            return CUTSCENE_NONE;
        case AREA_RITUAL:
            return CUTSCENE_MADNESS;
        case AREA_SEAL_CHAMBER:
            if(game.get_flag(FLAG_VENLOR_KEY))
                return CUTSCENE_BREAKOUT;
            if(!seal::introduced())
                return CUTSCENE_SEAL_ARRIVAL;
            if(seal::interrupted(seal::dark()))
                return CUTSCENE_KING_SLIME;
            game.clear_flag(FLAG_CUTSCENE_PENDING);
            return CUTSCENE_NONE;
        default:
            return CUTSCENE_NONE;
    }
}

// The scene was seen, or skipped. A flag that a scene sets waits until now, when quests can notice
// it, and a scene that was skipped still leaves the story where it would have taken it.
RPG_NOINLINE void story_cutscene_played(CUTSCENE scene) {
    if(scene == CUTSCENE_OPENING)
        return;
    if(scene == CUTSCENE_PRACTICE) {
        // No story scene, so one that is waiting stays pending. A skipped session still summons.
        practice_reset();
        return;
    }
    game.clear_flag(FLAG_CUTSCENE_PENDING);
    if(scene == CUTSCENE_RAT_RAMPAGE)
        game.set_flag(FLAG_RAT_SIGHTED);
    else if(scene == CUTSCENE_MINE_MARK)
        game.set_flag(FLAG_MINE_MARKING_SEEN);
    else if(scene == CUTSCENE_CROSSING_AFTER)
        game.npcs.entering = 1;
    else if(scene == CUTSCENE_CROSSING || scene == CUTSCENE_GIANT) {
        uint8_t index = scene == CUTSCENE_GIANT ? GIANT_SPAWN : CROSSING_WAVE_SPAWN;
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + index));
    } else if(scene == CUTSCENE_MADNESS)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + FIRST_SUMMONS_SPAWN + madness::round()));
    else if(scene == CUTSCENE_SEAL_ARRIVAL) {
        game.transient_bits.set_flag(seal::INTRO);
        game.transient_bits.write_byte(seal::CLOCK, 0);
        game.transient_bits.write_byte(seal::BEATEN, 0);
    } else if(scene == CUTSCENE_KING_SLIME)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + KING_SLIME_SPAWN));
    else if(scene == CUTSCENE_RUIN_SLIME)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + RUIN_SLIME_SPAWN));
    else if(scene == CUTSCENE_CHAINS_DESCENT)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + CHAINS_SPAWN));
    else if(scene == CUTSCENE_MOON_HUNT)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + MOON_SPAWN));
    else if(scene == CUTSCENE_FORD_BITE) {
        ford_bite_played();
    } else if(scene == CUTSCENE_FORD_WITNESS) {
        ford_witness_played();
    } else if(scene == CUTSCENE_FORD)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + FORD_SPAWN));
    else if(scene == CUTSCENE_BRIAR)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + BRIAR_SPAWN));
    else if(scene == CUTSCENE_BELL)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + BELL_SPAWN));
    else if(scene == CUTSCENE_BELL_FAREWELL)
        bell_farewell_played();
    else if(scene == CUTSCENE_KNIGHT)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + KNIGHT_SPAWN));
    else if(scene == CUTSCENE_HOUR)
        hour_scene_played();
    else if(scene == CUTSCENE_HOUR_FIGHT)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + HOUR_SPAWN));
    else if(scene == CUTSCENE_SHIP)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + SHIP_SPAWN));
    else if(scene == CUTSCENE_FAMILIAR_ESCAPE)
        familiar_escape_played();
    else if(scene == CUTSCENE_FAMILIAR_NEST)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + FAMILIAR_SPAWN));
    else if(scene == CUTSCENE_RUBBING)
        rubbings_copied_here();
    else if(scene == CUTSCENE_ROSE_HOUSE)
        rose_house_played();
    else if(scene == CUTSCENE_ROSE_FIELD)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + ROSE_FIELD_SPAWN));
    else if(scene == CUTSCENE_ROSE_ACT)
        rose_act_played();
    else if(scene == CUTSCENE_ROSE_AGNES)
        game.set_flag(FLAG_ROSE_AGNES);
    else if(scene == CUTSCENE_ROSE_FINALE)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + ROSE_FINALE_SPAWN));
    else if(scene == CUTSCENE_ROSE_AFTER)
        rose_after_played();
    else if(scene == CUTSCENE_BERTRAM_TALE)
        bertram_tale_played();
    else if(scene == CUTSCENE_BERTRAM_LUNCH)
        game.set_flag(FLAG_BERTRAM_LINNET);
    else if(scene == CUTSCENE_BERTRAM_VERSE)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + BERTRAM_STRAND_SPAWN));
    else if(scene == CUTSCENE_BERTRAM_TRUTH)
        bertram_truth_played();
    else if(scene == CUTSCENE_BURGLAR_VISIT)
        burglar_visit_played();
    else if(scene == CUTSCENE_BURGLAR_WATCH)
        game.set_flag(FLAG_BURGLAR_WATCHED);
    else if(scene == CUTSCENE_BURGLAR_DINNER)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + BURGLAR_ROAD_SPAWN));
    else if(scene == CUTSCENE_BURGLAR_CART)
        npc_leave_scene(NPC_BESS); // She has wheeled the cart home.
    else if(scene == CUTSCENE_BURGLAR_FLOOD)
        game.set_flag(FLAG_BURGLAR_LEDGER);
    else if(scene == CUTSCENE_BURGLAR_PAID)
        encounter_contact((NPC_ID)(NPC_ENEMY_FIRST + BURGLAR_OSBERT_SPAWN));
    else if(scene == CUTSCENE_BURGLAR_ROUNDS)
        burglar_rounds_played();
    else if(scene == CUTSCENE_FORGING)
        game.set_flag(FLAG_COLD_IRON_FORGED);
}

uint16_t story_locked_menu_items() {
    uint16_t locked = 0;
    if(!game.get_flag(FLAG_MENU_PARTY))
        locked |= 1u << PAUSE_PARTY;
    if(!game.get_flag(FLAG_MENU_SUPPLIES))
        locked |= 1u << PAUSE_SUPPLIES;
    if(!game.get_flag(FLAG_MENU_JOURNAL))
        locked |= 1u << PAUSE_JOURNAL;
    return locked;
}
