#ifndef LOGIC_AREA_INSCRIPTION_SHRINE_H
#define LOGIC_AREA_INSCRIPTION_SHRINE_H

#include "area_ids.h"
#include "container_rewards.h"
#include "inscription_shrine.h"
#include "mechanisms.h"
#include "overlay.h"
#include "tile_ids.h"

// The inscription shrine, under the abandoned house of the village. Markings that only its lantern
// shows (inscription_shrine.h) lead through a hidden wall, across a cursed floor and to the order
// of four seals, which open a sealed chamber with a chest and a way back to the first chamber.

namespace handler_impl {

inline constexpr DungeonLink INSCRIPTION_SHRINE_LINKS[] = {
    {positions::InscriptionShrineLadder, positions::InscriptionShrineRoomsRegion},
};

// The way in is the trapdoor of the abandoned house, which its dresser covers.
template <> struct AreaPassages<AREA_INSCRIPTION_SHRINE> {
    static constexpr Passage TABLE[] = {
        {positions::AbandonedHouseTrapdoor, positions::InscriptionShrineLadder, 1},
    };
};

// Solving the shrine opens the sealed chamber and the way back to the first chamber.
template <> struct AreaMechanisms<AREA_INSCRIPTION_SHRINE> {
    static constexpr Mechanism TABLE[] = {
        {MECHANISM_GATE, one_cell(positions::InscriptionShrineVaultGate),
         FLAG_INSCRIPTION_SHRINE_SOLVED, DUNGEON_TILE_GATE_SIDE_OPEN},
        {MECHANISM_GATE, one_cell(positions::InscriptionShrineShortcut),
         FLAG_INSCRIPTION_SHRINE_SOLVED, DUNGEON_TILE_GATE_FRONT_OPEN},
        {MECHANISM_CHEST, one_cell(positions::InscriptionShrineChest),
         FLAG_INSCRIPTION_SHRINE_LOOTED, DUNGEON_TILE_CHEST_OPEN},
    };
};

template <>
struct ChestReward<positions::InscriptionShrineChest>
    : ContainerReward<30, ItemReward{ITEM_ASH_CLOAK}> {
    static constexpr auto MESSAGE = F("You found 30 G and an Ash Cloak!");
};

template <> struct AreaMessages<AREA_INSCRIPTION_SHRINE> {
    static constexpr Message TABLE[] = {
        {positions::InscriptionShrineEntrancePlaque, F("Some words show only by their own light.")},
        {positions::InscriptionShrineSealPlaque,
         F("Wake the four seals in the order that the old hand wrote.")},
    };
};

// The way up leaves the abandoned house's dresser aside.
template <TilePos POS> void inscription_shrine_ladder(Gameplay<POS>) {
    if(player_is_walking_onto<POS>() &&
       teleport_player<passage_arrival<POS>()>(passage_facing<POS>()))
        shrine_left();
}

// The pedestal holds the lantern until the traveler takes it.
template <TilePos POS> void inscription_shrine_pedestal(Dialog<POS>) {
    if(!player_just_interacted<POS>())
        return;
    if(shrine_lantern_held()) {
        dialog_show(F("The pedestal is empty."));
        return;
    }
    set_tile<POS>(DUNGEON_TILE_PEDESTAL);
    shrine_take_lantern();
}

template <TilePos POS> void inscription_shrine_pedestal(Tiles<POS>) {
    if(shrine_lantern_held())
        set_tile<POS>(DUNGEON_TILE_PEDESTAL);
}

// Whether the lantern shows a tile this frame.
template <TilePos POS> bool shrine_shows() {
    return shrine_lantern_reaches(POS, (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                                  (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT)) &&
           shrine_lantern_held();
}

// Declared and never defined. A marking that the shrine does not name fails to compile.
void shrine_rune_missing();

// The marking on a tile: the path across the cursed floor and the trail to the hidden wall, or one
// of the clues, each a seal's symbol with its number east of it.
consteval uint8_t shrine_rune_frame(TilePos pos) {
    constexpr TilePos TRAIL[] = {
        positions::InscriptionShrineTrailA, positions::InscriptionShrineTrailB,
        positions::InscriptionShrineTrailC, positions::InscriptionShrineTrailD,
        positions::InscriptionShrineTrailE};
    constexpr TileRegion CLUES[SEAL_COUNT] = {positions::InscriptionShrineDiamondClueRegion,
                                              positions::InscriptionShrineCircleClueRegion,
                                              positions::InscriptionShrineTriangleClueRegion,
                                              positions::InscriptionShrineSquareClueRegion};
    if(shrine_floor_safe(pos))
        return OVERLAY_RUNE_PATH;
    for(TilePos step : TRAIL)
        if(step == pos)
            return OVERLAY_RUNE_PATH;
    for(uint8_t seal = 0; seal < SEAL_COUNT; ++seal) {
        TileRegion const clue = CLUES[seal];
        if(clue.contains(pos))
            return pos == clue.origin
                       ? (uint8_t)(OVERLAY_RUNE_DIAMOND + seal)
                       : (uint8_t)(OVERLAY_RUNE_ONE + shrine_seal_place((SHRINE_SEAL)seal));
    }
    shrine_rune_missing();
    return OVERLAY_EMPTY;
}

template <TilePos POS> void inscription_shrine_rune(Tiles<POS>) {
    constexpr uint8_t frame = shrine_rune_frame(POS);
    if(shrine_shows<POS>())
        set_overlay(POS, frame);
}

// The wall at the end of the trail. By the lantern its mark shows, and A while facing it then
// opens it.
template <TilePos POS> void inscription_shrine_hidden_wall(Gameplay<POS>) {
    if(!shrine_passage_open() && shrine_lantern_held() && player_just_interacted<POS>())
        shrine_open_passage();
}

template <TilePos POS> void inscription_shrine_hidden_wall(Tiles<POS>) {
    if(shrine_passage_open())
        set_tile<POS>(DUNGEON_TILE_ARCHWAY);
    else if(shrine_shows<POS>())
        set_overlay(POS, OVERLAY_RUNE_PASSAGE);
}

// The part of the cursed floor that lies in the chunk of a tile.
constexpr TileRegion shrine_floor_part(TilePos pos) {
    constexpr TileRegion floor = SHRINE_CURSED_FLOOR;
    uint8_t left = (uint8_t)(pos.x / CHUNK_WIDTH * CHUNK_WIDTH);
    uint8_t top = (uint8_t)(pos.y / CHUNK_HEIGHT * CHUNK_HEIGHT);
    uint8_t right = (uint8_t)(left + CHUNK_WIDTH), bottom = (uint8_t)(top + CHUNK_HEIGHT);
    if(left < floor.origin.x)
        left = floor.origin.x;
    if(top < floor.origin.y)
        top = floor.origin.y;
    if(right > floor.origin.x + floor.width)
        right = (uint8_t)(floor.origin.x + floor.width);
    if(bottom > floor.origin.y + floor.height)
        bottom = (uint8_t)(floor.origin.y + floor.height);
    return {{pos.area, left, top}, (uint8_t)(right - left), (uint8_t)(bottom - top)};
}

// The map puts this handler on the whole cursed floor, and it runs once for each chunk's part.
template <TilePos POS>
    requires(shrine_floor_part(POS).origin == POS)
void inscription_shrine_cursed_floor(Dialog<POS>) {
    shrine_floor_step(shrine_floor_part(POS));
}

// A seal lights when it is touched in its turn. A lit seal takes no more touches.
consteval SHRINE_SEAL shrine_seal_at(TilePos pos) {
    constexpr TilePos SEALS[SEAL_COUNT] = {
        positions::InscriptionShrineDiamondSeal, positions::InscriptionShrineCircleSeal,
        positions::InscriptionShrineTriangleSeal, positions::InscriptionShrineSquareSeal};
    uint8_t seal = 0;
    while(seal < SEAL_COUNT && SEALS[seal] != pos)
        ++seal;
    if(seal == SEAL_COUNT)
        shrine_rune_missing();
    return (SHRINE_SEAL)seal;
}

template <TilePos POS> void inscription_shrine_seal(Gameplay<POS>) {
    constexpr uint8_t place = shrine_seal_place(shrine_seal_at(POS));
    if(!shrine_seal_lit(place) && player_just_interacted<POS>())
        shrine_touch_seal(place);
}

template <TilePos POS> void inscription_shrine_seal(Tiles<POS>) {
    constexpr uint8_t place = shrine_seal_place(shrine_seal_at(POS));
    if(shrine_seal_lit(place))
        set_overlay(POS, OVERLAY_SEAL_LIT);
}

} // namespace handler_impl

#endif
