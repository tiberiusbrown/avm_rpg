#ifndef FLAGS_H
#define FLAGS_H

#include "equipment_ids.h"

// Keep the original range fixed so new defeat slots cannot renumber later world flags.
inline constexpr uint8_t ENEMY_DEFEAT_FIRST_COUNT = 16;
inline constexpr uint8_t ENEMY_DEFEAT_EXTRA_END = 32;
// The slots from index 32 up sit at the end of the world flags, after the southern mine's flags.
inline constexpr uint8_t ENEMY_DEFEAT_LATE_END = 40;
inline constexpr uint8_t ENEMY_DEFEAT_KEEP_END = 48;
// The wilderness's creatures (src/logic/wilderness.h) are the spawns after the familiar's fight,
// and their defeat bits follow the world flags in one run.
inline constexpr uint8_t ENEMY_WILD_FIRST = 65;
// The wild band on the river's south bank, which the debug starts that try a piece of equipment
// fight (logic/debug_start.cpp).
inline constexpr uint8_t ITEM_TRIAL_SPAWN = ENEMY_WILD_FIRST + 64;
inline constexpr uint8_t ENEMY_DEFEAT_WILD_COUNT = 66;
inline constexpr uint8_t ENEMY_DEFEAT_CAPACITY = ENEMY_WILD_FIRST + ENEMY_DEFEAT_WILD_COUNT;
// The seal chamber's slimes come back on every visit, so their fight saves no defeat bit: it is the
// spawn after the wilderness's, where enemy_defeated_flag_at gives no flag.
inline constexpr uint8_t SEAL_SLIME_SPAWN = ENEMY_DEFEAT_CAPACITY;
// The four fights of The Vanishing Act, whose defeat bits are quest flags.
inline constexpr uint8_t ROSE_FIELD_SPAWN = SEAL_SLIME_SPAWN + 1;
inline constexpr uint8_t ROSE_BRIDGE_SPAWN = SEAL_SLIME_SPAWN + 2;
inline constexpr uint8_t ROSE_HALL_SPAWN = SEAL_SLIME_SPAWN + 3;
inline constexpr uint8_t ROSE_FINALE_SPAWN = SEAL_SLIME_SPAWN + 4;
// The four fights of The Unbeatable Sir Bertram, whose defeat bits are quest flags too.
inline constexpr uint8_t BERTRAM_TARN_SPAWN = ROSE_FINALE_SPAWN + 1;
inline constexpr uint8_t BERTRAM_TOR_SPAWN = ROSE_FINALE_SPAWN + 2;
inline constexpr uint8_t BERTRAM_CRAG_SPAWN = ROSE_FINALE_SPAWN + 3;
inline constexpr uint8_t BERTRAM_STRAND_SPAWN = ROSE_FINALE_SPAWN + 4;
// The five fights of The Backward Burglar, whose defeat bits are quest flags as well.
inline constexpr uint8_t BURGLAR_MILL_SPAWN = BERTRAM_STRAND_SPAWN + 1;
inline constexpr uint8_t BURGLAR_LAKE_SPAWN = BERTRAM_STRAND_SPAWN + 2;
inline constexpr uint8_t BURGLAR_ROAD_SPAWN = BERTRAM_STRAND_SPAWN + 3;
inline constexpr uint8_t BURGLAR_QUARRY_SPAWN = BERTRAM_STRAND_SPAWN + 4;
inline constexpr uint8_t BURGLAR_OSBERT_SPAWN = BERTRAM_STRAND_SPAWN + 5;
inline constexpr uint8_t ENEMY_SPAWN_CAPACITY = BURGLAR_OSBERT_SPAWN + 1;

// A dismissed companion's 16-bit slot keeps their level in bits 0–3, their perk ranks in bits
// 4–9, and their experience toward the next level in bits 10–15. Zero denotes an empty slot, and
// a level of zero never appears in a slot that holds anything.
inline constexpr uint8_t COMPANION_RECORD_BITS = 16;

// Stable bit indices, not masks. Append new flags before FLAG_COUNT.
enum FLAG : uint16_t {
    FLAG_RESERVED = 0,
    // The opening in the forest clearing and the way home.
    FLAG_INTRO_SHOWN,      // The traveler spoke on waking.
    FLAG_HOME_STARTED,     // Go Home is under way.
    FLAG_BOULDERS_NOTICED, // The traveler saw that boulders block the way out.
    FLAG_LEFT_CLEARING,    // The traveler passed the boulders.
    FLAG_HOME_REACHED,     // The traveler stepped inside their home: Go Home is complete.
    // Eliza's Giant Rat.
    FLAG_ELIZA_GREETED, // Eliza asked for help on finding the traveler.
    FLAG_RAT_ACCEPTED,  // The traveler agreed to get rid of the rat.
    FLAG_RAT_SIGHTED,   // The traveler saw the rat in Eliza's bedroom.
    FLAG_CLASSES_CHOSEN,
    FLAG_RAT_REPORTED, // Eliza heard that the rat is gone: the quest is complete.
    // Pause menu items that the story unlocks.
    FLAG_MENU_JOURNAL,
    FLAG_MENU_PARTY,
    FLAG_MENU_SUPPLIES,
    // One contiguous ownership bit range, indexed by ITEM_ID.
    FLAG_ITEM_FIRST,
    FLAG_ITEM_END = FLAG_ITEM_FIRST + ITEM_LATE_FIRST,
    FLAG_ENEMY_FIRST = FLAG_ITEM_END,
    FLAG_ENEMY_END = FLAG_ENEMY_FIRST + ENEMY_DEFEAT_FIRST_COUNT,
    // The lights-out cave.
    FLAG_LIGHTS_OUT_CAVE_OPENED = FLAG_ENEMY_END, // The boulder was pushed off the hole.
    FLAG_LIGHTS_OUT_CAVE_SOLVED, // Every plate was down at once: the gate stays open.
    FLAG_LIGHTS_OUT_CAVE_LOOTED, // The chest behind the gate was opened.
    // The laser vault.
    FLAG_LASER_VAULT_SOLVED, // The beam reached the receptor: the gate stays open.
    FLAG_LASER_VAULT_LOOTED, // The chest behind the gate was opened.
    // The inn. Set by paying for a room, and cleared by sleeping in it.
    FLAG_INN_ROOM_RESERVED,
    // The inscription shrine.
    FLAG_INSCRIPTION_SHRINE_SOLVED, // The four seals were lit in order: the gates stay open.
    FLAG_INSCRIPTION_SHRINE_LOOTED, // The chest of the sealed chamber was opened.
    // The crystal cave.
    FLAG_CRYSTAL_CAVE_SHORTCUT, // The plate by the vault was pressed: the shortcut stays open.
    FLAG_CRYSTAL_CAVE_LOOTED,   // The chest of the vault was opened.
    // Trouble Close to Home.
    FLAG_TROUBLE_STARTED,   // Bram asked the traveler to look into the creatures by the old mine.
    FLAG_MINE_MARKING_SEEN, // The traveler found the mark burned into the southern clearing.
    FLAG_TROUBLE_REPORTED,  // Bram heard of it: the quest is complete and the bridge is open.
    // The Missing Watchman.
    FLAG_WATCHMAN_STARTED,        // Bram asked the traveler to find Garrick.
    FLAG_GARRICK_FOUND,           // The traveler found Garrick in the watchtower.
    FLAG_GARRICK_LEADING,         // Garrick set out from the watchtower to show the ruin.
    FLAG_GARRICK_AT_RUINS,        // Garrick reached the ruin.
    FLAG_RUINS_SEEN,              // The traveler saw the ruin, and Garrick left for the village.
    FLAG_WATCHMAN_REPORTED,       // Bram heard of it: the quest is complete and Garrick is home.
    FLAG_SOUTH_ROAD_CHEST_LOOTED, // The traveler opened the chest left by the south road.
    // Dismissed companions each keep one record. Garrick's and Brenna's lie together here.
    FLAG_GARRICK_RECORD_FIRST,
    FLAG_BRENNA_RECORD_FIRST = FLAG_GARRICK_RECORD_FIRST + COMPANION_RECORD_BITS,
    FLAG_ENEMY_EXTRA_FIRST = FLAG_BRENNA_RECORD_FIRST + COMPANION_RECORD_BITS,
    FLAG_RUNIC_CAVE_SOLVED =
        FLAG_ENEMY_EXTRA_FIRST + ENEMY_DEFEAT_EXTRA_END - ENEMY_DEFEAT_FIRST_COUNT,
    FLAG_RUNIC_CAVE_LOOTED,
    FLAG_BARN_HATCH_REVEALED,
    FLAG_BARN_CELLAR_SHORTCUT,
    // Clear the Mine.
    FLAG_MINE_QUEST_STARTED,  // The foreman asked the traveler to clear the southern mine.
    FLAG_MINE_QUEST_REPORTED, // The foreman heard that the mine is clear: the quest is complete.
    FLAG_MINE_GOBLIN_CHEST_LOOTED, // The chest behind the goblins was opened.
    FLAG_MINE_LIGHTS_OUT_SOLVED,   // Every light of the side chamber was out: the gate stays open.
    FLAG_MINE_LIGHTS_OUT_LOOTED,   // The chest behind the side gate was opened.
    FLAG_MINE_SHORTCUT,            // The plate of the rat chamber was pressed: the gate stays open.
    // Defeat slots for spawn indices 32-39.
    FLAG_ENEMY_LATE_FIRST,
    // The Lost Explorer, and the sunken hall that it leads into.
    FLAG_EXPLORER_STARTED = FLAG_ENEMY_LATE_FIRST + ENEMY_DEFEAT_LATE_END - ENEMY_DEFEAT_EXTRA_END,
    FLAG_SUNKEN_BLOCKS_SOLVED, // The blocks rest on their seals: the first gate stays open.
    FLAG_SUNKEN_LIGHT_SOLVED,  // Both crystals were lit: the portcullis stays open.
    FLAG_EXPLORER_FREED,       // The plates showed the pattern: the cell stands open.
    FLAG_EXPLORER_THANKED,     // Jory thanked the traveler, and has left the cell.
    FLAG_EXPLORER_REPORTED,    // Nessa heard of it: the quest is complete.
    FLAG_SUNKEN_CHEST_LOOTED,  // The chest in the cell was opened.
    FLAG_JORY_RECORD_FIRST,
    // Cold Iron, and the veteran of Stonehaven.
    FLAG_COLD_IRON_STARTED = FLAG_JORY_RECORD_FIRST + COMPANION_RECORD_BITS,
    FLAG_COLD_IRON_ORE,      // The foreman handed over the cold iron ore.
    FLAG_COLD_IRON_REPORTED, // The smith forged a piece from it: the quest is complete.
    FLAG_VOSS_MET,           // The traveler has spoken with the veteran.
    FLAG_VOSS_RECORD_FIRST,
    // Rubbings: four burned marks to copy, and what the copies show.
    FLAG_RUBBINGS_STARTED = FLAG_VOSS_RECORD_FIRST + COMPANION_RECORD_BITS,
    FLAG_RUBBED_EAST,       // The mark in the meadow east of the road, north of Stonehaven.
    FLAG_RUBBED_OAK,        // The mark by the great oak in the southern lowlands.
    FLAG_RUBBED_QUARRY,     // The mark on the terrace above the quarry's river.
    FLAG_RUBBED_RUINS,      // The mark among the ruin's stones.
    FLAG_RUBBINGS_SHOWN,    // The archivist read the four copies against her register.
    FLAG_RUBBINGS_REPORTED, // Brother Anselm read them: the quest is complete.
    // A scene that a handler or a conversation asked for, which the exploration loop plays once
    // the frame is over, and the forging that the loop plays between Ulf's two conversations.
    FLAG_CUTSCENE_PENDING, // Set by whoever asks, cleared once the scene has played.
    FLAG_COLD_IRON_FORGED, // The smith forged the fang: it waits for the traveler's hand.
    // The Reader of Marks: from Bram's request to the traveler's first word with Edda.
    FLAG_READER_STARTED,  // Bram sent the traveler to Stonehaven to ask who can read the marks.
    FLAG_READER_ODILE,    // Someone in Stonehaven named Odile, who lodges at the village inn.
    FLAG_READER_EDDA,     // The traveler knows of Edda: from the notice, a neighbor or Odile.
    FLAG_READER_REPORTED, // The traveler has met Edda: the quest is complete.
    // The Fallen Brother, in story order.
    FLAG_FALLEN_OSWIN,
    FLAG_FALLEN_CLUE,
    FLAG_FALLEN_STAIR,
    FLAG_FALLEN_LIT,
    FLAG_FALLEN_NOTEBOOK,
    FLAG_FALLEN_REPORTED,
    FLAG_MATTHIAS_RECORD_FIRST,
    // Beneath Stonehaven. Keep the original 40 defeat slots at their saved indices.
    FLAG_ARCHIVE_OPEN = FLAG_MATTHIAS_RECORD_FIRST + COMPANION_RECORD_BITS,
    FLAG_ARCHIVE_RECEIPT,
    FLAG_UNDERCROFT_KEY,
    FLAG_SOUTH_GATE_WEDGED,
    FLAG_NORTH_GATE_WEDGED,
    FLAG_SEAL_MAP,
    FLAG_SEAL_MAP_READ,
    FLAG_ENEMY_KEEP_FIRST,
    FLAG_SELLA_MET = FLAG_ENEMY_KEEP_FIRST + ENEMY_DEFEAT_KEEP_END - ENEMY_DEFEAT_LATE_END,
    FLAG_MINE_STAIR,
    FLAG_BRIDGE_ACCEPTED,
    FLAG_NORTH_RUNNER, // Two bits per runner, 0 to 2 pushes toward the chalk.
    FLAG_SOUTH_RUNNER = FLAG_NORTH_RUNNER + 2,
    FLAG_HAULING_LINE = FLAG_SOUTH_RUNNER + 2,
    FLAG_LINE_LOOPED,
    FLAG_DECK_LENGTH, // Two bits, one section per pull.
    FLAG_BRIDGE_BUILT = FLAG_DECK_LENGTH + 2,
    FLAG_TAMSIN_RECORD_FIRST,
    FLAG_PUNT_RETURN = FLAG_TAMSIN_RECORD_FIRST + COMPANION_RECORD_BITS,
    FLAG_MINE_POINTS,
    FLAG_TIMBER_BROKEN,
    FLAG_MINE_DRAINED,
    FLAG_HOLLOW_SHORTCUT,
    FLAG_BRAM_WARNED,
    FLAG_GIANT_DEFEATED,
    FLAG_ROOK_SAFE,
    FLAG_EDDA_PLAN,
    FLAG_WEST_IDOL, // Two bits per likeness, clockwise turns from the original facing.
    FLAG_EAST_IDOL = FLAG_WEST_IDOL + 2,
    FLAG_SOUTH_IDOL = FLAG_EAST_IDOL + 2,
    FLAG_ROYAL_CHEST = FLAG_SOUTH_IDOL + 2,
    FLAG_BANQUET_CLEAR,
    FLAG_CELLS_CLEAR,
    FLAG_FIRST_SUMMONS,
    FLAG_SECOND_SUMMONS,
    FLAG_MALREC_BEATEN,
    FLAG_DRAGON_BEATEN,
    FLAG_CIRCLE_BROKEN,
    FLAG_ABBEY_CUSTODY,
    FLAG_PIE,
    FLAG_VENLOR_OPEN,
    FLAG_CAMP_TRACKS, // Ask Garrick at home about the trail from the old camp.
    // The Chains Below. The goblins' defeat bit, spawn 55, sits beside them.
    FLAG_CHAINS_STARTED,  // Hale asked the traveler to go down the lift for his sister.
    FLAG_CHAINS_CLEAR,    // The goblins below the lift are beaten: the defeat bit of CHAINS_SPAWN.
    FLAG_CHAINS_REPORTED, // Hale thanked the traveler: the quest is complete.
    // The Hungry Mirror. The wolves' defeat bit, spawn 56, sits beside the Moon Hunt's flags.
    FLAG_MIRROR_STARTED,  // Petra asked the traveler about the glass in the abandoned house.
    FLAG_MIRROR_SOLVED,   // The light reached the girl in the mirror room.
    FLAG_MIRROR_REPORTED, // Petra thanked the traveler: the quest is complete.
    // The Moon Hunt.
    FLAG_MOON_STARTED,  // Isolde pointed the traveler down the south road toward the horn.
    FLAG_MOON_CLEAR,    // The wolves are beaten: the defeat bit of MOON_SPAWN.
    FLAG_MOON_REPORTED, // The trader thanked the traveler: the quest is complete.
    FLAG_ISOLDE_RECORD_FIRST,
    // The Serpent of the Ford. The snake and slime's defeat bit, spawn 57, sits beside them.
    FLAG_FORD_STARTED =
        FLAG_ISOLDE_RECORD_FIRST + COMPANION_RECORD_BITS, // Something took Hamlin's rod.
    FLAG_FORD_CLEAR,    // The snake and the slime are beaten: the defeat bit of FORD_SPAWN.
    FLAG_FORD_REPORTED, // Hamlin thanked the traveler: the quest is complete.
    // The Briar Queen. The spider and mushrooms' defeat bit, spawn 58, sits beside them.
    FLAG_BRIAR_STARTED,  // Lowen or Tessa sent the traveler into the orchard.
    FLAG_BRIAR_CLEAR,    // The spider and the mushrooms are beaten: the defeat bit of BRIAR_SPAWN.
    FLAG_BRIAR_REPORTED, // Tessa thanked the traveler: the quest is complete.
    FLAG_TESSA_RECORD_FIRST,
    // The Bell of the Dead. The honor guard's defeat bit, spawn 59, and the garden's, spawn 60, sit
    // beside them.
    FLAG_BELL_STARTED = FLAG_TESSA_RECORD_FIRST + COMPANION_RECORD_BITS, // Cuthbert or the grave.
    FLAG_BELL_CLEAR,    // The honor guard is beaten: the defeat bit of BELL_SPAWN.
    FLAG_BELL_REPORTED, // Cuthbert thanked the traveler: the quest is complete.
    FLAG_GARDEN_CLEAR,  // The ghost and the slime of the old garden path are beaten.
    FLAG_CUTHBERT_RECORD_FIRST,
    // The first drinks, one of each, lie in a chest that holds nothing else, so that a full pack
    // cannot keep back a reward or a quest's progress (finds.h). Each chest keeps its own flag,
    // because the ownership bit that records an equipment find does not apply to a supply.
    FLAG_DRAUGHT_SAMPLE_TAKEN = FLAG_CUTHBERT_RECORD_FIRST + COMPANION_RECORD_BITS,
    FLAG_TEA_SAMPLE_TAKEN,
    // The Black Knight. The knight's defeat bit, spawn 61, sits beside them.
    FLAG_KNIGHT_STARTED,  // Maud showed the traveler the split shield.
    FLAG_KNIGHT_CLEAR,    // The knight is beaten: the defeat bit of KNIGHT_SPAWN.
    FLAG_KNIGHT_REPORTED, // Maud thanked the traveler: the quest is complete, and her relief is
                          // here.
    FLAG_MAUD_RECORD_FIRST,
    // The Stolen Hour. The imps' defeat bit, spawn 62, sits beside them.
    FLAG_HOUR_STARTED =
        FLAG_MAUD_RECORD_FIRST + COMPANION_RECORD_BITS, // The hour stopped in the bakery.
    FLAG_HOUR_CLEAR, // The imp is caught, by the riddle or the fight: the defeat bit of HOUR_SPAWN.
    FLAG_HOUR_REPORTED, // Corin thanked the traveler: the quest is complete.
    // The Ghost Ship. The crew's defeat bit, spawn 63, sits beside them.
    FLAG_SHIP_STARTED,  // Pell showed the traveler the captain's letter.
    FLAG_SHIP_CLEAR,    // The crew is beaten: the defeat bit of SHIP_SPAWN.
    FLAG_SHIP_REPORTED, // Pell has the crew's letters.
    FLAG_HOUR_KEY,      // The traveler found Corin's clock key on the bench.
    FLAG_SHIP_SIGNAL,   // The traveler read the signals on the galley stove.
    // The Wizard's Familiar, after the pie. The three rats' defeat bit, spawn 64, sits beside them.
    FLAG_FAMILIAR_STARTED,  // Malrec's rat sneezed and bolted from his place of custody.
    FLAG_FAMILIAR_CLEAR,    // The familiar and the two rats that it called are beaten: the defeat
                            // bit of FAMILIAR_SPAWN.
    FLAG_FAMILIAR_ELIZA,    // The traveler left the rat with Eliza, not with Malrec.
    FLAG_FAMILIAR_REPORTED, // Eliza or Malrec has the rat: the quest is complete.
    // The defeat bits of the wilderness's creatures, spawns ENEMY_WILD_FIRST and up.
    FLAG_WILD_FIRST,
    // The clues of the Serpent of the Ford, after the wilderness's run so that no saved bit moves.
    FLAG_FORD_FLOAT = FLAG_WILD_FIRST + ENEMY_DEFEAT_WILD_COUNT, // Hamlin's float is found.
    FLAG_FORD_LOCATED,             // Piers has shown where the rod is.
    FLAG_STONEHAVEN_ROOM_RESERVED, // A night is paid for at Greta's inn and not yet slept.
    // The ownership bits of ITEM_LATE_FIRST and the pieces after it, at the end so that no saved
    // bit moves.
    FLAG_ITEM_LATE_FIRST,
    // The Lost Explorer's antechamber, after the item run so that no saved bit moves: Jory's note
    // has been read, and their spare key has unlocked the gate.
    FLAG_EXPLORER_NOTE = FLAG_ITEM_LATE_FIRST + ITEM_DEFINED_COUNT - ITEM_LATE_FIRST,
    FLAG_EXPLORER_GATE,
    // The Vanishing Act (quests/vanishing_act.h), in the order of the showman's trail. The four
    // _CLEAR flags are the defeat bits of the quest's fights.
    FLAG_ROSE_STARTED,
    FLAG_ROSE_HOUSE,
    FLAG_ROSE_FIELD_CLEAR,
    FLAG_ROSE_FOLD,
    FLAG_ROSE_RIVER,
    FLAG_ROSE_BRIDGE_CLEAR,
    FLAG_ROSE_HALL_ONE,
    FLAG_ROSE_HALL_CLEAR,
    FLAG_ROSE_HALL_TWO,
    FLAG_ROSE_AGNES,
    FLAG_ROSE_FINALE_CLEAR,
    FLAG_ROSE_REPORTED,
    // The Unbeatable Sir Bertram (quests/unbeatable.h). The _CLEAR flags are the defeat bits of
    // the quest's fights, and the _OPEN flags the caves' boards, solved for good. The three sites
    // come in any order.
    FLAG_BERTRAM_STARTED,
    FLAG_BERTRAM_HIRED,
    FLAG_BERTRAM_TARN_OPEN,
    FLAG_BERTRAM_TARN_CLEAR,
    FLAG_BERTRAM_TOR_OPEN,
    FLAG_BERTRAM_TOR_CLEAR,
    FLAG_BERTRAM_CRAG_OPEN,
    FLAG_BERTRAM_CRAG_CLEAR,
    FLAG_BERTRAM_THREAD,
    FLAG_BERTRAM_LINNET,
    FLAG_BERTRAM_STRAND_OPEN,
    FLAG_BERTRAM_STRAND_CLEAR,
    FLAG_BERTRAM_REPORTED,
    // The Backward Burglar (quests/backward_burglar.h). The _CLEAR flags are the defeat bits of the
    // quest's fights, and the _OPEN flags the stores' locks, open for good. The mill and the lake
    // come in either order.
    FLAG_BURGLAR_STARTED,
    FLAG_BURGLAR_HEARD, // Somebody in Stonehaven told of the burglar.
    FLAG_BURGLAR_VISIT, // The burglar's visit to Voss has been seen.
    FLAG_BURGLAR_KEY,   // The small brass key from his floor.
    FLAG_BURGLAR_MILL_OPEN,
    FLAG_BURGLAR_MILL_CLEAR,
    FLAG_BURGLAR_LAKE_OPEN,
    FLAG_BURGLAR_LAKE_CLEAR,
    FLAG_BURGLAR_PLAN,    // Iven proposed to keep watch.
    FLAG_BURGLAR_WATCHED, // The watch was kept.
    FLAG_BURGLAR_ROAD_CLEAR,
    FLAG_BURGLAR_KITCHEN, // Bess gave the traveler the quarry's key.
    FLAG_BURGLAR_QUARRY_OPEN,
    FLAG_BURGLAR_QUARRY_CLEAR,
    FLAG_BURGLAR_LEDGER, // Osbert's ledger is read.
    FLAG_BURGLAR_SACK,   // The third sack is off the way down.
    FLAG_BURGLAR_GRANARY_FIRST,
    FLAG_BURGLAR_GRANARY_OPEN,
    FLAG_BURGLAR_OSBERT_CLEAR,
    FLAG_BURGLAR_REPORTED,
    // Lowen's bell, a clue to the lake, and the tallies that he has read in the first two stores.
    FLAG_BURGLAR_BELL,
    FLAG_BURGLAR_TALLY,
    FLAG_BURGLAR_LAKE_TALLY,
    FLAG_COUNT
};

static_assert(FLAG_ENEMY_EXTRA_FIRST - FLAG_GARRICK_RECORD_FIRST == 2 * COMPANION_RECORD_BITS);

inline constexpr uint8_t TIMBER_BEETLES_SPAWN = 42;
inline constexpr uint8_t UNDERCROFT_RAT_SPAWN = 40, UNDERCROFT_GHOST_SPAWN = 41;
inline constexpr uint8_t CELLAR_SLIME_SPAWN = 38, CELLAR_EYE_SPAWN = 39;

// The giant rat is entry 0 of the enemy catalog; area_village.h checks it.
inline constexpr FLAG FLAG_RAT_DEFEATED = FLAG_ENEMY_FIRST;
// The creatures by the old mine and around the watchtower fight as groups, so a group's members
// are defeated together. area_village.h and south_road.h check their catalog places.
inline constexpr uint8_t CLEARING_BAT_SPAWN = 1, CLEARING_RAT_SPAWN = 2;
inline constexpr uint8_t TOWER_SKELETON_SPAWN = 3, TOWER_BAT_SPAWN = 4;
inline constexpr FLAG FLAG_CLEARING_DEFEATED = (FLAG)(FLAG_ENEMY_FIRST + CLEARING_BAT_SPAWN);
inline constexpr FLAG FLAG_TOWER_DEFEATED = (FLAG)(FLAG_ENEMY_FIRST + TOWER_SKELETON_SPAWN);

// The southern mine's three encounters, appended after the lowlands'. The rats' defeat bit lies in
// the late range. area_southern_mine.h checks their catalog places.
inline constexpr uint8_t MINE_SKELETON_SPAWN = 30, MINE_GOBLIN_SPAWN = 31, MINE_RATS_SPAWN = 32;

// The two spiders of the sunken hall, which fight as one group. area_sunken_hall.h checks their
// catalog places.
inline constexpr uint8_t SUNKEN_SPIDER_WEST_SPAWN = 33, SUNKEN_SPIDER_EAST_SPAWN = 34;

// The veteran's duel, appended after the sunken hall's spiders. It is an actorless enemy: the
// veteran never stands in the world as one. Its defeat bit is the record that the traveler won.
// area_stonehaven.h checks its catalog place.
inline constexpr uint8_t VOSS_DUEL_SPAWN = 35;
inline constexpr uint8_t BARN_LANE_SPAWN = 46, CROSSING_WAVE_SPAWN = 47, GIANT_SPAWN = 48;
inline constexpr uint8_t BANQUET_SPAWN = 49, FIRST_SUMMONS_SPAWN = 51, DRAGON_SPAWN = 54;
inline constexpr uint8_t RUIN_SLIME_SPAWN = 37;
// The goblins who hold Hale's sister below the quarry lift: an actorless fight, appended after the
// dragon, whose defeat bit sits at the end of the world flags.
inline constexpr uint8_t CHAINS_SPAWN = 55;
// The wolves that circle the trader's wagon on the south road: an actorless fight, appended after
// the goblins below the lift.
inline constexpr uint8_t MOON_SPAWN = 56;
// The snake and slime that hold the ferryman's rock in the river, and the spider and mushrooms
// that hold the orchard: actorless fights, appended after the wolves.
inline constexpr uint8_t FORD_SPAWN = 57;
inline constexpr uint8_t BRIAR_SPAWN = 58;
// The honor guard that rises with a knight's ghost in the abbey's graveyard, and the ghost and
// slime that haunt the old garden path: appended after the orchard's spider.
inline constexpr uint8_t BELL_SPAWN = 59;
inline constexpr uint8_t GARDEN_SPAWN = 60;
// The Black Knight's bout in the gatehouse armory, the imp and its cousin in the clockmaker's shop,
// and the ghost ship's crew on the headland: actorless fights, appended after the garden's.
inline constexpr uint8_t KNIGHT_SPAWN = 61;
inline constexpr uint8_t HOUR_SPAWN = 62;
inline constexpr uint8_t SHIP_SPAWN = 63;
// Malrec's familiar and the two giant rats that it calls, in Eliza's bedroom: an actorless fight,
// appended after the ghost crew's.
inline constexpr uint8_t FAMILIAR_SPAWN = 64;

constexpr FLAG enemy_defeated_flag_at(unsigned index) {
    if(index < ENEMY_DEFEAT_FIRST_COUNT)
        return (FLAG)(FLAG_ENEMY_FIRST + index);
    if(index < ENEMY_DEFEAT_EXTRA_END)
        return (FLAG)(FLAG_ENEMY_EXTRA_FIRST + index - ENEMY_DEFEAT_FIRST_COUNT);
    if(index < ENEMY_DEFEAT_LATE_END)
        return (FLAG)(FLAG_ENEMY_LATE_FIRST + index - ENEMY_DEFEAT_EXTRA_END);
    if(index < ENEMY_DEFEAT_KEEP_END)
        return (FLAG)(FLAG_ENEMY_KEEP_FIRST + index - ENEMY_DEFEAT_LATE_END);
    if(index == GIANT_SPAWN)
        return FLAG_GIANT_DEFEATED;
    if(index < CHAINS_SPAWN)
        return (FLAG)(FLAG_BANQUET_CLEAR + index - BANQUET_SPAWN);
    if(index == CHAINS_SPAWN)
        return FLAG_CHAINS_CLEAR;
    if(index == MOON_SPAWN)
        return FLAG_MOON_CLEAR;
    if(index == FORD_SPAWN)
        return FLAG_FORD_CLEAR;
    if(index == BRIAR_SPAWN)
        return FLAG_BRIAR_CLEAR;
    if(index == BELL_SPAWN)
        return FLAG_BELL_CLEAR;
    if(index == GARDEN_SPAWN)
        return FLAG_GARDEN_CLEAR;
    if(index == KNIGHT_SPAWN)
        return FLAG_KNIGHT_CLEAR;
    if(index == HOUR_SPAWN)
        return FLAG_HOUR_CLEAR;
    if(index == SHIP_SPAWN)
        return FLAG_SHIP_CLEAR;
    if(index == FAMILIAR_SPAWN)
        return FLAG_FAMILIAR_CLEAR;
    if(index >= ENEMY_WILD_FIRST && index < ENEMY_DEFEAT_CAPACITY)
        return (FLAG)(FLAG_WILD_FIRST + index - ENEMY_WILD_FIRST);
    if(index == ROSE_FIELD_SPAWN)
        return FLAG_ROSE_FIELD_CLEAR;
    if(index == ROSE_BRIDGE_SPAWN)
        return FLAG_ROSE_BRIDGE_CLEAR;
    if(index == ROSE_HALL_SPAWN)
        return FLAG_ROSE_HALL_CLEAR;
    if(index == ROSE_FINALE_SPAWN)
        return FLAG_ROSE_FINALE_CLEAR;
    if(index == BERTRAM_TARN_SPAWN)
        return FLAG_BERTRAM_TARN_CLEAR;
    if(index == BERTRAM_TOR_SPAWN)
        return FLAG_BERTRAM_TOR_CLEAR;
    if(index == BERTRAM_CRAG_SPAWN)
        return FLAG_BERTRAM_CRAG_CLEAR;
    if(index == BERTRAM_STRAND_SPAWN)
        return FLAG_BERTRAM_STRAND_CLEAR;
    if(index == BURGLAR_MILL_SPAWN)
        return FLAG_BURGLAR_MILL_CLEAR;
    if(index == BURGLAR_LAKE_SPAWN)
        return FLAG_BURGLAR_LAKE_CLEAR;
    if(index == BURGLAR_ROAD_SPAWN)
        return FLAG_BURGLAR_ROAD_CLEAR;
    if(index == BURGLAR_QUARRY_SPAWN)
        return FLAG_BURGLAR_QUARRY_CLEAR;
    if(index == BURGLAR_OSBERT_SPAWN)
        return FLAG_BURGLAR_OSBERT_CLEAR;
    return FLAG_COUNT;
}

constexpr FLAG equipment_flag(uint8_t item) {
    if(item < ITEM_LATE_FIRST)
        return (FLAG)(FLAG_ITEM_FIRST + item);
    return item < ITEM_DEFINED_COUNT ? (FLAG)(FLAG_ITEM_LATE_FIRST + item - ITEM_LATE_FIRST)
                                     : FLAG_COUNT;
}

// A fixed number of bits in exactly the bytes they need: the saved world flags, and the transient
// bits of custom logic. Single bits have the flag operations; runs of bits and whole bytes serve
// logic that keeps a counter or a small value beside its flags. Bit 0 is the low bit of byte 0.
// Bits and bytes outside the set read as zero, and writes to them are ignored.
template <uint16_t COUNT> struct FlagSet {
    static_assert(COUNT > 0, "a flag set needs at least one flag");
    static constexpr uint16_t BYTE_COUNT = COUNT / 8 + (COUNT % 8 != 0);
    // The most bits that one run holds.
    static constexpr uint8_t RUN_LIMIT = 16;
    uint8_t bytes[BYTE_COUNT];

    bool get_flag(uint16_t flag) const {
        return flag < COUNT && (bytes[flag / 8] & (uint8_t)(1u << (flag % 8))) != 0;
    }

    // Each mutator returns true only when it changed a valid flag, so callers can notify on change.
    bool set_flag(uint16_t flag) {
        if(flag >= COUNT || get_flag(flag))
            return false;
        bytes[flag / 8] |= (uint8_t)(1u << (flag % 8));
        return true;
    }

    bool clear_flag(uint16_t flag) {
        if(flag >= COUNT || !get_flag(flag))
            return false;
        bytes[flag / 8] &= (uint8_t)~(1u << (flag % 8));
        return true;
    }

    bool toggle_flag(uint16_t flag) {
        if(flag >= COUNT)
            return false;
        bytes[flag / 8] ^= (uint8_t)(1u << (flag % 8));
        return true;
    }

    void write_flag(uint16_t flag, bool value) {
        if(value)
            set_flag(flag);
        else
            clear_flag(flag);
    }

    // `width` bits from `first` up, up to RUN_LIMIT of them, with bit `first` in bit 0 of the
    // result.
    // It reads whole bytes: the bits past the end of the set are always clear, so a run that
    // reaches past it reads zeros, and a call costs the same however long the run.
    uint16_t read_bits(uint16_t first, uint8_t width) const {
        uint16_t const index = first >> 3;
        uint8_t const shift = first & 7;
        uint16_t value = (uint16_t)((uint16_t)read_byte(index) |
                                    (uint16_t)((uint16_t)read_byte(index + 1) << 8)) >>
                         shift;
        if(shift)
            value |= (uint16_t)((uint16_t)read_byte(index + 2) << (16 - shift));
        return width >= RUN_LIMIT ? value : (uint16_t)(value & (uint16_t)((1u << width) - 1));
    }

    // Stores the low `width` bits of `value` from bit `first` up, up to RUN_LIMIT of them. It
    // writes whole bytes, so a call costs the same however long the run, and the bits that lie
    // past the end of the set stay clear.
    void write_bits(uint16_t first, uint8_t width, uint16_t value) {
        uint16_t const mask = width >= RUN_LIMIT ? (uint16_t)0xffff : (uint16_t)((1u << width) - 1);
        value &= mask;
        uint16_t const index = first >> 3;
        uint8_t const shift = first & 7;
        put_masked(index, (uint16_t)(mask << shift), (uint16_t)(value << shift));
        if(shift)
            put_masked(index + 2, (uint16_t)(mask >> (16 - shift)),
                       (uint16_t)(value >> (16 - shift)));
    }

    // Replaces the bits of `mask` in the two bytes from `index` with those of `value`.
    void put_masked(uint16_t index, uint16_t mask, uint16_t value) {
        for(uint8_t i = 0; i < 2; ++i, ++index, mask >>= 8, value >>= 8) {
            uint8_t const keep = (uint8_t)mask;
            if(keep && index < BYTE_COUNT)
                write_byte(index, (uint8_t)((bytes[index] & ~keep) | ((uint8_t)value & keep)));
        }
    }

    // Toggles bit `first + i` for every bit i that is set in `mask`.
    void toggle_bits(uint16_t first, uint16_t mask) {
        for(; mask; ++first, mask >>= 1)
            if(mask & 1)
                toggle_flag(first);
    }

    uint8_t read_byte(uint16_t index) const {
        return index < BYTE_COUNT ? bytes[index] : 0;
    }

    void write_byte(uint16_t index, uint8_t value) {
        if(index >= BYTE_COUNT)
            return;
        // The last byte keeps clear the bits that lie past the end of the set.
        if constexpr(COUNT % 8 != 0)
            if(index == BYTE_COUNT - 1)
                value &= (uint8_t)((1u << (COUNT % 8)) - 1);
        bytes[index] = value;
    }

    void reset() {
        for(uint8_t& byte : bytes)
            byte = 0;
    }
};

inline constexpr uint8_t KING_SLIME_SPAWN = 45;
inline constexpr FLAG FLAG_VENLOR_KEY = enemy_defeated_flag_at(KING_SLIME_SPAWN);

inline constexpr FLAG FLAG_LANE_CLEAR = enemy_defeated_flag_at(BARN_LANE_SPAWN);
inline constexpr FLAG FLAG_WAVE_HELD = enemy_defeated_flag_at(CROSSING_WAVE_SPAWN);

using WorldFlags = FlagSet<FLAG_COUNT>;
static_assert(sizeof(WorldFlags) == WorldFlags::BYTE_COUNT, "flags use exactly the required bytes");

#endif
