#ifndef NPC_IDS_H
#define NPC_IDS_H

#include <stdint.h>

// Explicit identities are save/quest contracts, never slot or authoring indices.
enum NPC_ID : uint8_t {
    NPC_NONE,
    NPC_ELIZA,
    NPC_BRAM,
    NPC_ALDEN, // The player: a named speaker that is never placed on the map.
    // Static objects: the boulders in the way out of the forest clearing.
    NPC_BOULDER_A,
    NPC_BOULDER_B,
    NPC_BOULDER_C,
    NPC_BOULDER_D,
    NPC_HOODED_FIGURE,           // Malrec, also visitable after his defeat.
    NPC_LIGHTS_OUT_CAVE_BOULDER, // A static object: the boulder over the lights-out cave.
    // The shop and the inn: the keepers, and the guests in three of the inn's four rooms.
    NPC_MAREN,
    NPC_CORWIN,
    NPC_ISOLDE,
    NPC_FENN,
    NPC_ODILE,
    // Villagers with a few words for a passer-by.
    NPC_TILDA,
    NPC_ROOK,
    NPC_WILLA,
    NPC_HAMLIN,
    NPC_PETRA,
    NPC_ABANDONED_HOUSE_DRESSER, // A static object: the dresser over the old house's trapdoor.
    NPC_GARRICK, // The watchman who went to the old watchtower, and the first companion.
    // The crew that reopened the southern mine.
    NPC_BRENNA, // The foreman, inside the miners' dwelling.
    NPC_TOBIN,  // A miner outside the dwelling.
    NPC_HALE,   // A miner outside the dwelling.
    // The lost explorer and the friend who waits for word of him.
    NPC_NESSA, // Paces outside the storehouse until the explorer is found.
    NPC_JORY,  // The explorer, shut in a cell of the sunken hall, and a companion.
    // The brothers of the abbey, with a few words for a passer-by.
    NPC_OSWIN, // The abbot.
    NPC_PERRIN,
    NPC_HOLLIS,
    NPC_WENDEL,
    NPC_COLM,
    NPC_AMBROSE,
    NPC_LINUS, // Walks between the two ends of a path by turns.
    NPC_BENET,
    // The brothers indoors: three in the church and its tower, and the rest about the abbey.
    NPC_SIMEON,   // The sacristan, before the altar.
    NPC_MATTHIAS, // At prayer between the pews.
    NPC_ODO,      // The bell ringer.
    NPC_GILBERT,  // At the refectory table.
    NPC_HUGH,     // In the kitchen.
    NPC_FABIAN,   // In the dormitory.
    NPC_ANSELM,   // The copyist, at a desk.
    NPC_BEDE,     // Keeps the shelves of the scriptorium.
    NPC_CUTHBERT, // The infirmarian.
    // Stonehaven's smith, the veteran who becomes a companion, and the archivist.
    NPC_ULF,  // The smith, behind the counter of the smithy.
    NPC_VOSS, // The veteran, in his rooms, and a companion.
    NPC_EDDA, // The archivist, beside the writing desk of the Archive.
    // The townspeople of Stonehaven, out in its streets, who know where to send a stranger who asks
    // about the burned marks: Pell names Odile of the village inn, the others name Edda.
    NPC_JOSS,   // A carter.
    NPC_HESPER, // A baker.
    NPC_LOWEN,  // A shepherd.
    NPC_PELL,   // A ferryman, who carries the post.
    NPC_DARA,   // The tollkeeper.
    NPC_CORIN,  // A clockmaker.
    NPC_IVEN,   // Retired quartermaster, in the tollkeeper's office.
    NPC_TAMSIN, // Boatwright and bridge builder.
    NPC_SELLA,  // Retired watchwoman.
    NPC_MARIT,  // Hale's sister, who waits below the quarry lift: a named speaker, never placed.
    // The trades of Stonehaven, each in a room of its own.
    NPC_NIM,   // The cooper, in the cooperage.
    NPC_ALYS,  // The apothecary, behind the counter of the apothecary's shop.
    NPC_ORRIN, // The scholar, in the scholar's study.
    // The Hungry Mirror and the Moon Hunt.
    NPC_MIRRA, // The pale girl in the mirror room: a named speaker of one scene, and a stander.
    NPC_DUNN,  // The trader on the wagon, and then the carriers' hall's keeper.
    // The Serpent of the Ford and the Briar Queen.
    NPC_PIERS, // The ferryman on the rock in the river, and then on the bank by his bench.
    NPC_TESSA, // The orchard keeper, who may travel with the traveler: a companion.
    // The Bell of the Dead.
    NPC_JEROME,  // The brother who keeps the abbey's workshop, and sells from its table.
    NPC_WILFRID, // Cuthbert's substitute, from the abbey that was sent the knight's invitation.
    // The Black Knight.
    NPC_MAUD,  // The newest guard of Stonehaven's gatehouse, who may travel with the traveler.
    NPC_GRETA, // The keeper of Stonehaven's inn.
    // The two wolves that hold Dunn at his wagon: static objects, which the traveler cannot pass.
    NPC_MOON_WOLF_NORTH,
    NPC_MOON_WOLF_SOUTH,
    // The weaver of Stonehaven and the showman who took her (quests/vanishing_act.h).
    NPC_AGNES,
    NPC_PETTIFER,
    // The hero whom nothing has beaten, and his sister (quests/unbeatable.h).
    NPC_BERTRAM,
    NPC_LINNET,
    // The burglar who gives things back, and the treasurer who took them
    // (quests/backward_burglar.h).
    NPC_BESS,
    NPC_OSBERT
};
// One past the last essential identity. Party and quest dialog use this range.
#ifndef RPG_NPC_ID_LIMIT
#define RPG_NPC_ID_LIMIT 76
#endif
inline constexpr uint8_t NPC_ID_LIMIT = RPG_NPC_ID_LIMIT;

inline constexpr uint8_t NPC_ENEMY_FIRST = NPC_ID_LIMIT;
static_assert(NPC_ENEMY_FIRST > NPC_GARRICK, "enemy NPC identity range");

inline constexpr uint8_t NPC_MANUAL_FIRST = 224;
inline constexpr unsigned NPC_MANUAL_END = 256;

#endif
