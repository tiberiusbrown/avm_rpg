#ifndef HAZARD_H
#define HAZARD_H

#include "rpg.h"

// Environmental defeat, shared by every area with obstacles that kill.
//
// An obstacle judges the traveler in its gameplay handler, from the game clock and where they
// stand, and calls player_defeat() when it strikes. The gameplay stage runs before the tile window
// is rebuilt and before blocking terrain moves the traveler, so ground that vanishes beneath them
// is judged where they stood. A defeat freezes the world as it struck: no more stages run, the
// traveler takes no step and the clock does not advance. The exploration loop then plays the defeat
// and ends the game as a lost battle does. A scene that is only being prepared, after a load or a
// teleport's arrival, is never judged.
//
// No area with obstacles offers Save (save_areas.h), so every attempt starts from a save made
// outside, and no obstacle has to allow for a load.

// Whether a tile lies close enough to the traveler for its warning to matter to them.
inline bool hazard_in_earshot(TilePos tile, uint8_t reach_x, uint8_t reach_y) {
    uint8_t const x = (uint8_t)((game.player.x + FOOT_CENTER_X) >> TILE_SHIFT),
                  y = (uint8_t)((game.player.y + FOOT_CENTER_Y) >> TILE_SHIFT);
    return (uint8_t)(tile.x - x + reach_x) <= 2 * reach_x &&
           (uint8_t)(tile.y - y + reach_y) <= 2 * reach_y;
}

// A map obstacle strikes the traveler. Only a gameplay handler calls it.
void player_defeat();
// Whether the latest world update ended in the traveler's defeat. Each update starts them standing
// again, as does every new or loaded world.
bool player_defeated();

// The foot box overlaps a tile of `region`.
bool player_foot_overlaps(TileRegion region);
// Whether the first tile of `region` that the foot box touches lies in `part` of it. A region that
// spans chunks gives a handler to each chunk's part, and the one whose part this answers judges the
// whole region, once a frame.
bool player_foot_first_in(TileRegion region, TileRegion part);

#endif
