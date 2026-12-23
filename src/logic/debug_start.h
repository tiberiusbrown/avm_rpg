#ifndef LOGIC_DEBUG_START_H
#define LOGIC_DEBUG_START_H

#include <stdint.h>

// Debug starts begin a new game at a puzzle, quest step, encounter or timed event.
//
// To use one, set DEBUG_START below, build the rpg target, and press A at the title in
// rpg.debug.arduboy. The standard packages always use the normal title flow.
//
// A debug start takes the place of the saved game, whatever save there is, and every press of A at
// the title starts it afresh. The story is told as far as the start needs and every menu unlocked,
// and what comes after is untouched. Saving during one overwrites the save slot.
//
// Every puzzle interior area has a debug start. Add one with each new area.
enum DEBUG_START_POINT : uint8_t {
    DEBUG_START_NONE,
    DEBUG_START_LIGHTS_OUT_CAVE,
    DEBUG_START_LASER_VAULT,
    DEBUG_START_INSCRIPTION_SHRINE,
    DEBUG_START_CRYSTAL_CAVE,
    DEBUG_START_CRYSTAL_CAVE_PARTY, // Outside the cave with Garrick, Eliza, and Brenna.
    DEBUG_START_RUNIC_CAVE,
    DEBUG_START_BARN,
    DEBUG_START_BARN_CELLAR,
    DEBUG_START_SOUTHERN_MINE, // Level 5 with supplies, to clear all three fights in one go.
    DEBUG_START_ABBEY,         // In the abbey's court, by the fountain and the church.
    // Eliza's Giant Rat, in story order. Each has the traveler who has just got home, with no
    // classes yet chosen, and everything that happened before it.
    DEBUG_START_RAT_GREETING, // In Alden's home: Eliza calls out the moment the traveler is here.
    DEBUG_START_RAT_PLEA,     // Facing Eliza, who has not yet asked for help.
    DEBUG_START_RAT_BEDROOM,  // In the hall by Eliza's bedroom: step in and the rat scene plays.
    DEBUG_START_RAT_CLASSES,  // In the bedroom, the rat seen: the class choice is next.
    DEBUG_START_RAT_REPORT,   // Facing Eliza, the rat beaten: she has the potion.
    // Points in Cold Iron, The Reader of Marks and Rubbings, in story order. Each has the traveler
    // of the abbey start, and everything that happened before it. The request of The Reader of
    // Marks is Bram's, at DEBUG_START_WATCHMAN_REPORT.
    DEBUG_START_COLD_IRON_OFFER, // In the smithy, facing Ulf, who has not yet asked for ore.
    DEBUG_START_COLD_IRON_FORGE, // In the smithy, facing Ulf with the ore: the forging scene is
                                 // next.
    DEBUG_START_STONEHAVEN_GATE, // At the gate of Stonehaven, sent to ask who can read the marks.
    DEBUG_START_READER_ODILE,    // By the village inn, sent to Odile by a neighbor in Stonehaven.
    DEBUG_START_RUBBINGS_OFFER,  // In the Archive, facing Edda, who has not yet given the paper.
    DEBUG_START_RUBBINGS_EAST,   // Three tiles north of the meadow's mark, with the paper.
    DEBUG_START_RUBBINGS_OAK,    // South of the oak's mark, with the east mark copied.
    DEBUG_START_RUBBINGS_QUARRY, // East of the quarry's mark, with two copied.
    DEBUG_START_RUBBINGS_RUINS,  // East of the ruin's mark, with three copied: the last.
    DEBUG_START_RUBBINGS_ANSELM, // In the scriptorium, facing Anselm with all four copies read.
    // The Chains Below, in story order. Each has the traveler of the abbey start with Garrick
    // along, a party that wins the goblins' fight, and everything that happened before it.
    DEBUG_START_CHAINS_OFFER, // At the quarry, facing Hale, who has not yet asked.
    DEBUG_START_CHAINS_HOIST, // Facing the hoist, the quest taken: say yes, and the cage goes down.
    DEBUG_START_CHAINS_REPORT, // Facing Hale, the goblins beaten and Marit up: he has the apron.
    // Points in The Hungry Mirror and The Moon Hunt, whose fights and puzzle have no saving.
    DEBUG_START_MIRROR_ROOM,  // Just inside the room of mirrors, the quest taken.
    DEBUG_START_MOON_ROAD,    // On the south road, two tiles north of the pennants, bridge open.
    DEBUG_START_ISOLDE_OFFER, // In the inn, facing Isolde, with the wagon and the watchman home.
    DEBUG_START_ISOLDE_FULL,  // The same, with all four party slots taken.
    // The Fallen Brother, in story order.
    DEBUG_START_FALLEN_OSWIN,    // Face Oswin outside the church after Rubbings.
    DEBUG_START_FALLEN_MATTHIAS, // Ask Matthias about Malrec.
    DEBUG_START_FALLEN_SEARCH,   // Inspect the scratches beside the last bed.
    DEBUG_START_FALLEN_STAIR,    // Walk north down the revealed stair.
    DEBUG_START_MALREC_CELLAR,   // Just inside, both creatures alive.
    DEBUG_START_FALLEN_MIRRORS,  // Face the first mirror with the gallery clear.
    DEBUG_START_FALLEN_DESK,     // Open the lit desk.
    DEBUG_START_FALLEN_RECRUIT,  // Offer Matthias a place in the party.
    DEBUG_START_FALLEN_FULL,     // Face Matthias with all four slots occupied.
    DEBUG_START_FALLEN_ANSELM,   // Hand over the notebook.
    DEBUG_START_FALLEN_EDDA,     // Ask Edda about the map.
    // Beneath Stonehaven, in story order.
    DEBUG_START_BENEATH_EDDA,       // Ask Edda for the map.
    DEBUG_START_BENEATH_VAULT_DOOR, // Enter the unlocked vault.
    DEBUG_START_BENEATH_VAULT,      // Just inside the vault.
    DEBUG_START_BENEATH_RECEIPT,    // Inspect the long case.
    DEBUG_START_BENEATH_IVEN,       // Show Iven the receipt.
    DEBUG_START_BENEATH_BOOTS,      // Meet Iven with Voss along.
    DEBUG_START_BENEATH_ARMORY,     // Enter the Keep’s undercroft.
    DEBUG_START_BENEATH_UNDERCROFT, // Just inside the undercroft.
    DEBUG_START_BENEATH_SOUTH,      // Face the first stone.
    DEBUG_START_BENEATH_SPIKES,     // Watch the first trap from safe ground.
    DEBUG_START_BENEATH_NORTH,      // Face the second stone.
    DEBUG_START_BENEATH_STORES,     // Clear both groups in the storeroom.
    DEBUG_START_BENEATH_CASE,       // Retrieve the dry map.
    DEBUG_START_BENEATH_REPORT,     // Read the map and see Malrec at Venlor.
    DEBUG_START_ROAD_SIGN,          // Before the north road bends west.
    DEBUG_START_ROAD_EAST,          // Talk to Tamsin.
    DEBUG_START_ROAD_WEST,          // Ring the bell from the village side.
    DEBUG_START_ROAD_BEETLES,       // Approach the stack after accepting.
    DEBUG_START_ROAD_EARLY,         // Defeated the beetles before accepting.
    DEBUG_START_ROAD_LOGS,          // Push the first runner.
    DEBUG_START_ROAD_RESET,         // Reset a partly finished yard.
    DEBUG_START_ROAD_BOAT,          // Take the line across.
    DEBUG_START_ROAD_POST,          // Loop the line.
    DEBUG_START_ROAD_HAUL,          // Work the windlass.
    DEBUG_START_ROAD_LAST,          // Draw the last section across.
    DEBUG_START_ROAD_JOIN,          // Meet Tamsin on the village bank.
    DEBUG_START_ROAD_FULL,          // Meet her with a full party.
    DEBUG_START_ROAD_SHOP,          // Ask her again at the boatwright's.
    DEBUG_START_FIFTH_WILLA,        // First word back in the village.
    DEBUG_START_FIFTH_SELLA,        // Ask Sella about the lights.
    DEBUG_START_FIFTH_TORCH,        // Open the hidden stair.
    DEBUG_START_FIFTH_DIRECT,       // Go straight to the mine by the old road.
    // The Hollow Mountain.
    DEBUG_START_HOLLOW_MOUNTAIN, // Inside Sella's stair.
    DEBUG_START_HOLLOW_CART,     // The points are set.
    DEBUG_START_HOLLOW_DRAIN,    // West of the flooded rails.
    DEBUG_START_HOLLOW_RIVER,    // The first pulse stone.
    DEBUG_START_HOLLOW_TUNNEL,   // Beyond the river, gate open.
    DEBUG_START_SEAL_CHAMBER,    // Watch the arrival, then darken all three crystals.
    DEBUG_START_HOLLOW_ESCAPE,   // King Slime defeated, the pack escapes.
    DEBUG_START_HOLLOW_BRAM,     // Report at the village bridge.
    // The Last Crossing.
    DEBUG_START_CROSSING_LANE,   // Face the bat by the barn.
    DEBUG_START_CROSSING_HIDING, // Visit Rook before clearing the lane.
    DEBUG_START_CROSSING_ROOK,   // Get Rook out.
    DEBUG_START_CROSSING_INN,    // Visit the infirmary.
    DEBUG_START_CROSSING_ALONE,  // No optional help at the bridge.
    DEBUG_START_CROSSING_GIANT_ALONE,
    DEBUG_START_CROSSING_WATCH, // Ask Bram about the full watch or stand with him.
    DEBUG_START_CROSSING_GIANT, // The east road is covered.
    DEBUG_START_CROSSING_EDDA,  // Hear the plan for Venlor.
    DEBUG_START_VENLOR_DOOR,
    DEBUG_START_VENLOR,
    DEBUG_START_VENLOR_BANQUET,
    DEBUG_START_VENLOR_CELLS,
    DEBUG_START_VENLOR_STAIRS,
    DEBUG_START_RITUAL,
    DEBUG_START_RITUAL_SECOND,
    DEBUG_START_MALREC,
    DEBUG_START_DRAGON,
    DEBUG_START_DRAGON_SOLO,
    DEBUG_START_DRAGON_ENRAGED,
    DEBUG_START_DRAGON_BREATH,
    DEBUG_START_CIRCLE,
    DEBUG_START_MALREC_ABBEY,
    DEBUG_START_MALREC_CELL,
    DEBUG_START_PIE,
    // Points in The Lost Explorer, in story order.
    DEBUG_START_EXPLORER_OFFER,    // In the village near Nessa, who paces outside the barn.
    DEBUG_START_EXPLORER_RETURN,   // South of the village, back from the ruin, as Nessa waits.
    DEBUG_START_EXPLORER_ENTRANCE, // By the way down to the sunken hall, with the quest taken.
    DEBUG_START_SUNKEN_HALL,       // Just inside the sunken hall.
    DEBUG_START_PRACTICE,          // Near the defeated camp rats, five seconds before the reset.
    // Points in The Serpent of the Ford and The Briar Queen.
    DEBUG_START_FORD_OFFER,   // Beside Hamlin on the village bank, who has not yet asked.
    DEBUG_START_FORD_ROCK,    // On the causeway's rock facing the jammed rod, the trail followed:
                              // press A and say yes, and the scene runs.
    DEBUG_START_FORD_REPORT,  // Beside Hamlin, the snake and slime beaten: he has the bead.
    DEBUG_START_BRIAR_OFFER,  // Outside the orchard gate, facing Tessa, who has not yet asked.
    DEBUG_START_BRIAR_REPORT, // The same, the queen beaten: she thanks the traveler and offers to
                              // join.
    // Points in The Bell of the Dead.
    DEBUG_START_BELL_OFFER,  // In the infirmary, facing Cuthbert, who has not yet asked.
    DEBUG_START_BELL_GRAVE,  // South of the oldest grave, the quest not taken: press A to knock.
    DEBUG_START_BELL_REPORT, // In the infirmary, the honor guard beaten: Cuthbert has his thanks.
    // Points in The Black Knight, The Stolen Hour and The Ghost Ship, which the giant's fall opens.
    DEBUG_START_KNIGHT_OFFER,  // In the gatehouse, facing Maud, who has not yet asked.
    DEBUG_START_KNIGHT_STAND,  // Before the armor's stand, the quest taken: press A to challenge.
    DEBUG_START_KNIGHT_REPORT, // Facing Maud, the armor beaten: she has her thanks.
    DEBUG_START_HOUR_BAKERY,   // In the bakery, facing Hesper, who has not yet asked.
    DEBUG_START_HOUR_CLOCKS,   // At the clock wall with Corin's key.
    DEBUG_START_HOUR_REPORT,   // On the east bank, facing Corin, with the hour restored.
    DEBUG_START_SHIP_OFFER,    // On the street, facing Pell, who has not yet asked.
    DEBUG_START_SHIP_SHORE,    // Facing the mooring stump, with the signals learned.
    DEBUG_START_SHIP_REPORT,   // Facing Pell, the ghost beaten: he has his thanks.
    // Points in The Wizard's Familiar, after the pie.
    DEBUG_START_FAMILIAR_ABBEY, // At the abbey, facing Malrec, who has not yet said a word.
    DEBUG_START_FAMILIAR_KEEP,  // At the bars of the keep's cell, with Malrec in it.
    DEBUG_START_FAMILIAR_NEST,  // Before Eliza's bedroom, with the rat loose and the quest taken.
    DEBUG_START_FAMILIAR_HOME,  // Facing Eliza, the rat and its two beaten and asleep in her plant.
    // The Vanishing Act, in story order. The quest waits for nothing, but these starts come
    // after the giant's fall, with the veteran party. Each start has everything that
    // happened before it, and the party of the three quests above.
    DEBUG_START_ROSE_DOOR,   // At the weaver's door, with nobody asked: press A to break it in.
    DEBUG_START_ROSE_FIELD,  // West of the western field, with the silk rose.
    DEBUG_START_OLD_FOLD,    // Just inside the cellar of the old fold.
    DEBUG_START_ROSE_RIVER,  // West of the river's islets.
    DEBUG_START_ROSE_BRIDGE, // South of the scarecrow by the abbey bridge, its guard about.
    DEBUG_START_HALL_OF_CABINETS, // Just inside the Hall of Cabinets.
    DEBUG_START_ROSE_HALL_TWO,    // Past the creature, before the hall's second board.
    DEBUG_START_ROSE_GREEN,       // North of the old fair green, where the town is gathered.
    // The Unbeatable Sir Bertram, in story order, set out as the starts above are. The three sites
    // can be done in any order, and each of their starts has the ones before it done.
    DEBUG_START_BERTRAM_INN,    // In Stonehaven's inn, facing Sir Bertram, with nobody asked.
    DEBUG_START_BERTRAM_TARN,   // Just inside the cave of the Tarn, before its board.
    DEBUG_START_BERTRAM_TOR,    // Just inside the cave of the Tor.
    DEBUG_START_BERTRAM_CRAG,   // Just inside the cave of the Crag.
    DEBUG_START_BERTRAM_ROOM,   // In the inn, before his room, with all three pieces of his gear.
    DEBUG_START_BERTRAM_SHORE,  // North of the shore, where the red thread ends and Linnet waits.
    DEBUG_START_BERTRAM_STRAND, // Just inside the cave on the Strand, before its board.
    DEBUG_START_BERTRAM_BEAST,  // Before the Beast's den, with the board open.
    DEBUG_START_BERTRAM_TRUTH,  // In the inn, facing Sir Bertram, with the Beast beaten.
    // The Backward Burglar, in story order, set out as the starts above are. The mill and the lake
    // can be done in either order, and the lake's start has the mill done.
    DEBUG_START_BURGLAR_BOOT,    // At home with Voss, who has met Alden, with nobody asked.
    DEBUG_START_BURGLAR_MILL,    // Just inside the mill cellar, before its lesson.
    DEBUG_START_BURGLAR_LAKE,    // Just inside the store at the lake.
    DEBUG_START_BURGLAR_WATCH,   // In the west street, before the barrels where Iven and Voss hide.
    DEBUG_START_BURGLAR_CART,    // On the west road, before the handcart.
    DEBUG_START_BURGLAR_KITCHEN, // In Bess's kitchen, facing her.
    DEBUG_START_BURGLAR_QUARRY,  // Just inside the quarry store.
    DEBUG_START_BURGLAR_GRANARY, // In the granary, with the ledger read.
    DEBUG_START_BURGLAR_LOCK,    // Under the granary, before the first of its two locks.
    DEBUG_START_BURGLAR_LOCK_TWO, // Between the two locks.
    DEBUG_START_BURGLAR_OSBERT,   // Past both locks, before the last room.
    DEBUG_START_BURGLAR_ROUNDS,   // In the square, facing Bess, with Osbert caught.
    // Points in Trouble Close to Home and The Missing Watchman, in story order: each start has
    // everything that happened before it.
    DEBUG_START_TROUBLE_OFFER,    // Facing Bram on the bridge, with the rat dealt with.
    DEBUG_START_TROUBLE_CLEARING, // In the southern clearing, where the creatures wait.
    DEBUG_START_TROUBLE_REPORT,   // Facing Bram, with the creatures gone and the mark seen.
    DEBUG_START_WATCHMAN_BRIDGE,  // On the opened bridge, sent to find Garrick.
    DEBUG_START_WATCHMAN_TOWER,   // At the watchtower's door, among its creatures.
    DEBUG_START_WATCHMAN_ESCORT,  // After the spear handoff, as Garrick sets out.
    DEBUG_START_WATCHMAN_REPORT,  // Facing Bram beside the bridge, with the ruin seen.
    DEBUG_START_GARRICK_HOME,     // In Garrick's home, before asking them to join.
    // Above the rocks of the stone guardian, with every quest done, from the least prepared to
    // the best. docs/content_authoring.md lists the party of each.
    DEBUG_START_GUARDIAN_UNPREPARED, // Level 3, nothing equipped: a fight that cannot be won.
    DEBUG_START_GUARDIAN_ARMED,      // Level 3, Leap and Rend, one piece of armor: hard.
    DEBUG_START_GUARDIAN_EVEN,       // Level 4, Charge and Strike, weapon and armor: even.
    DEBUG_START_GUARDIAN_VETERAN,    // Level 4, Charge and Reach, every slot filled: strong.
    DEBUG_START_GUARDIAN_COMPANION,  // Level 3, Glide and Arc, bare, with Garrick along.
    // Places around the map, midway through the main story, for walking the world: A Shorter Road
    // is done, the Fifth Seal is under way, and the stone guardian has fallen. Every start has the
    // same full party of four at level 10 in the best gear, with supplies. The wilderness's
    // creatures are out, and the starts are clear of their reach. docs/content_authoring.md lists
    // each.
    DEBUG_START_MIDWAY_VILLAGE,      // Below Alden's door.
    DEBUG_START_MIDWAY_NORTH_MEADOW, // The meadow north of the village, off the cave road.
    DEBUG_START_MIDWAY_WEST_MEADOW,  // The open ground by the watchtower road.
    DEBUG_START_MIDWAY_TOWER,        // At the watchtower's door.
    DEBUG_START_MIDWAY_QUARRY,       // At the quarry, below the hoist.
    DEBUG_START_MIDWAY_ABBEY,        // In the abbey's court.
    DEBUG_START_MIDWAY_STONEHAVEN,   // At the sign on the road into Stonehaven.
    DEBUG_START_MIDWAY_SOUTH_ROAD,   // The south road, west of Stonehaven.
    DEBUG_START_MIDWAY_RIDGE,        // On the hills in the middle of the map.
    DEBUG_START_MIDWAY_LAKE,         // By the lake's south shore, near its chest.
    DEBUG_START_MIDWAY_PLATEAU,      // Below the ramp up to the northeastern plateau.
    DEBUG_START_MIDWAY_VENLOR_ROAD,  // West of the road to Venlor, before its bridge.
    DEBUG_START_MIDWAY_KEEP_LAWN,    // The lawn west of the keep, in the country of Venlor.
    DEBUG_START_MIDWAY_HEADLAND,     // On the headland road, below the lookout.
    DEBUG_START_MIDWAY_ARMORY,       // Below Alden's door, owning every piece of equipment.
    // Trials of pieces that the world does not give out yet: the midway party with the piece on
    // Alden, beside a band of four creatures on the river's south bank, and the battle with them
    // about to start.
    DEBUG_START_HEROS_COAT, // Alden has 2 HP, so that the first blow knocks him down.
    DEBUG_START_SHOWMANS_HAT,
    DEBUG_START_BURGLARS_CLOAK,
};

// Where the debug package starts, or DEBUG_START_NONE for the normal title flow.
inline constexpr DEBUG_START_POINT DEBUG_START = DEBUG_START_BURGLAR_OSBERT;

// Each of these starts a new game just inside the entrance of its area, as the player would arrive
// there. The caller then prepares and reveals the world, as after a load.
void debug_start_lights_out_cave();
void debug_start_laser_vault();
void debug_start_inscription_shrine();
void debug_start_crystal_cave();
void debug_start_runic_cave();
void debug_start_barn();
void debug_start_barn_cellar();
void debug_start_southern_mine();
void debug_start_sunken_hall();
void debug_start_malrec_cellar();
void debug_start_archive_vault();
void debug_start_undercroft();
void debug_start_hollow_mountain();
void debug_start_seal_chamber();
// Begin at the chosen debug start. DEBUG_START_NONE does nothing.
void debug_start(DEBUG_START_POINT point);

#endif
