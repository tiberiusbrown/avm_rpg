#ifndef LOGIC_AREA_RUNIC_CAVE_H
#define LOGIC_AREA_RUNIC_CAVE_H

#include "container_rewards.h"
#include "hazard.h"
#include "mechanisms.h"
#include "sliding_blocks.h"

namespace handler_impl {

inline constexpr DungeonLink RUNIC_CAVE_LINKS[] = {
    {positions::RunicCaveExit, positions::RunicCaveRoomsRegion},
};

template <> struct AreaPassages<AREA_RUNIC_CAVE> {
    static constexpr Passage TABLE[] = {
        {positions::RunicCaveEntrance, positions::RunicCaveExit, -1},
    };
};

template <> struct AreaMechanisms<AREA_RUNIC_CAVE> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_GATE, one_cell(positions::RunicCaveGate), FLAG_RUNIC_CAVE_SOLVED,
         CAVE_TILE_GATE_FRONT_OPEN},
        {MECHANISM_CHEST, one_cell(positions::RunicCaveChest), FLAG_RUNIC_CAVE_LOOTED,
         CAVE_TILE_CHEST_OPEN},
    };
};

template <>
struct ChestReward<positions::RunicCaveChest> : ContainerReward<20, ItemReward{ITEM_STONEBREAKER}> {
    static constexpr auto MESSAGE = F("You found 20 G and Stonebreaker!");
};

template <> struct AreaMessages<AREA_RUNIC_CAVE> {
    static constexpr Message TABLE[] = {
        {positions::RunicCaveInscription,
         F("Face a carved end and press A to slide the stone toward that end. "
           "Lay the royal stone over both diamonds. Use the lever to reset.")},
    };
};

namespace runic_cave {

constexpr SlidingBlock block(TilePos pos, bool vertical, uint8_t length, bool royal = false) {
    constexpr TileRegion board = positions::RunicCaveBoardRegion;
    uint8_t minimum = vertical ? board.origin.y : board.origin.x;
    uint8_t span = vertical ? board.height : board.width;
    uint8_t tile = royal      ? CAVE_TILE_ROYAL_SARCOPHAGUS_WEST
                   : vertical ? CAVE_TILE_SARCOPHAGUS_NORTH
                              : CAVE_TILE_SARCOPHAGUS_WEST;
    uint8_t frame = royal      ? NPC_STATIC_ROYAL_SARCOPHAGUS_WEST
                    : vertical ? NPC_STATIC_SARCOPHAGUS_NORTH
                               : NPC_STATIC_SARCOPHAGUS_WEST;
    return {pos, vertical, length, minimum, (uint8_t)(minimum + span - length), tile, frame};
}

inline constexpr SlidingBlock ROYAL_BLOCK = block(positions::RunicCaveBlockA, false, 2, true);
inline constexpr auto BLOCK_DATA PROGMEM = [] {
    struct Definitions {
        SlidingBlock blocks[9];
    };
    return Definitions{{
        ROYAL_BLOCK,
        block(positions::RunicCaveBlockB, false, 3),
        block(positions::RunicCaveBlockC, true, 2),
        block(positions::RunicCaveBlockD, false, 2),
        block(positions::RunicCaveBlockE, true, 2),
        block(positions::RunicCaveBlockF, false, 3),
        block(positions::RunicCaveBlockG, false, 2),
        block(positions::RunicCaveBlockH, false, 2),
        block(positions::RunicCaveBlockI, false, 2),
    }};
}();

inline constexpr auto DEFINITIONS = BLOCK_DATA.blocks;
inline constexpr SlidingBlocks BOARD =
    sliding_blocks(0, DEFINITIONS, sizeof(BLOCK_DATA.blocks) / sizeof(SlidingBlock));
inline constexpr uint16_t SOLVED_THIS_VISIT = BOARD.end_bit();
inline constexpr uint8_t ROYAL = 0;
inline constexpr int8_t SOLVED_OFFSETS[] PROGMEM = {4, 2, 3, 0, 1, -1, 1, 0, -2};
static_assert(sliding_blocks_valid(BOARD) && SOLVED_THIS_VISIT < RPG_TRANSIENT_BITS);
static_assert(sizeof(SOLVED_OFFSETS) == BOARD.count);
static_assert(positions::RunicCaveTargetRegion.height == 1 &&
              positions::RunicCaveTargetRegion.width == ROYAL_BLOCK.length &&
              ROYAL_BLOCK.cell(ROYAL_BLOCK.initial_axis() + SOLVED_OFFSETS[ROYAL]) ==
                  positions::RunicCaveTargetRegion.origin);

void advance();
void show();
void interact();

} // namespace runic_cave

// The whole room has one eligible part each pass: the one holding the player's foot.
// Its tile pass writes every cached block cell, and gameplay keeps moving offscreen blocks.
template <TilePos POS> constexpr TileRegion runic_part() {
    return chunk_part(positions::RunicCaveRoomsRegion, POS);
}

template <TilePos POS>
    requires(runic_part<POS>().origin == POS)
void runic_cave_board(Gameplay<POS>) {
    if(frame_simulating && player_foot_first_in(positions::RunicCaveRoomsRegion, runic_part<POS>()))
        runic_cave::advance();
}

template <TilePos POS>
    requires(runic_part<POS>().origin == POS)
void runic_cave_board(Tiles<POS>) {
    if(player_foot_first_in(positions::RunicCaveRoomsRegion, runic_part<POS>()))
        runic_cave::show();
}

template <TilePos POS>
    requires(runic_part<POS>().origin == POS)
void runic_cave_board(Dialog<POS>) {
    if(player_foot_first_in(positions::RunicCaveRoomsRegion, runic_part<POS>()))
        runic_cave::interact();
}

template <TilePos POS> void runic_cave_reset(Dialog<POS>) {
    static_assert(POS == positions::RunicCaveReset);
    if(!game.get_flag(FLAG_RUNIC_CAVE_SOLVED) && player_just_interacted<POS>()) {
        sfx_play(SFX_LEVER_ON);
        teleport_player<positions::RunicCaveSpawn>(NORTH);
    }
}

} // namespace handler_impl

#endif
