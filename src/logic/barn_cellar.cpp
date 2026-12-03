#include "logic/area_barn_cellar.h"

namespace handler_impl {

template <TilePos FROM, TilePos TO, uint8_t HALF_PERIOD>
static PixelPos saw_on_rail(uint8_t delay) {
    static_assert(FROM.area == AREA_BARN_CELLAR && TO.area == FROM.area);
    static_assert((FROM.x == TO.x && FROM.y < TO.y) || (FROM.y == TO.y && FROM.x < TO.x));
    static_assert(HALF_PERIOD == 64 || HALF_PERIOD == 128);
    constexpr uint16_t start_x = FROM.x * TILE, start_y = FROM.y * TILE;
    constexpr uint16_t length = (TO.x - FROM.x + TO.y - FROM.y) * TILE;
    static_assert(length <= HALF_PERIOD);
    uint8_t phase = (uint8_t)((game.ticks - delay) & (2 * HALF_PERIOD - 1));
    uint8_t leg = phase <= HALF_PERIOD ? phase : (uint8_t)(2 * HALF_PERIOD - phase);
    uint8_t distance = (uint8_t)((uint16_t)leg * length / HALF_PERIOD);
    if constexpr(FROM.x == TO.x)
        return {start_x, (uint16_t)(start_y + distance)};
    else
        return {(uint16_t)(start_x + distance), start_y};
}

struct RailSaws {
    PixelPos position[2];
    uint8_t count;
};

static RailSaws barn_rail_saws(BARN_RAIL rail) {
    using namespace positions;
    switch(rail) {
        case BARN_RAIL_SOUTH:
            return {{saw_on_rail<BarnCellarSouthRailTop, BarnCellarSouthRailBottom, 64>(0)}, 1};
        case BARN_RAIL_EAST:
            return {{saw_on_rail<BarnCellarEastRailWest, BarnCellarEastRailEast, 128>(56),
                     saw_on_rail<BarnCellarEastRailWest, BarnCellarEastRailEast, 128>(116)},
                    2};
        case BARN_RAIL_NECK:
            return {{saw_on_rail<BarnCellarNeckRailWest, BarnCellarNeckRailEast, 64>(12),
                     saw_on_rail<BarnCellarNeckRailWest, BarnCellarNeckRailEast, 64>(24)},
                    2};
        case BARN_RAIL_NORTH:
            return {{saw_on_rail<BarnCellarNorthRailTop, BarnCellarNorthRailBottom, 64>(40),
                     saw_on_rail<BarnCellarNorthRailTop, BarnCellarNorthRailBottom, 64>(84)},
                    2};
    }
    return {};
}

void barn_judge_rail(BARN_RAIL rail) {
    RailSaws saws = barn_rail_saws(rail);
    for(uint8_t i = 0; i < saws.count; ++i) {
        PixelPos saw = saws.position[i];
        // Contact with the edge of the saw's 16x16 body counts, including when it blocks the
        // player's next step. Only the player's feet are vulnerable.
        if((uint16_t)(game.player.x + FOOT_RIGHT + 1 - saw.x) < TILE + FOOT_WIDTH + 1 &&
           (uint16_t)(game.player.y + FOOT_BOTTOM + 1 - saw.y) < TILE + FOOT_HEIGHT + 1) {
            player_defeat();
            return;
        }
    }
}

void barn_show_rail(BARN_RAIL rail) {
    static_assert(NPC_STATIC_SAW_3 == NPC_STATIC_SAW_0 + 3 && NPC_CAPACITY >= 7);
    static_assert(RPG_TRANSIENT_BITS >= 8 * (BARN_RAIL_NORTH + 1));
    RailSaws saws = barn_rail_saws(rail);
    uint8_t phase = (uint8_t)((game.ticks >> 1) & 3);
    uint8_t frames[] = {(uint8_t)(NPC_STATIC_SAW_0 + phase),
                        (uint8_t)(NPC_STATIC_SAW_3 - phase)};

    // A rail updates in its middle chunk, while it can be seen or reached. On return its
    // blades pick up at the current clock position. Each rail's actors live until scene exit.
    NPC_ID first = (NPC_ID)game.transient_bits.read_byte(rail);
    if(!first) {
        StaticNpcSpawn group[] = {{saws.position[0], frames[0]}, {saws.position[1], frames[1]}};
        game.transient_bits.write_byte(rail, npc_static_spawn(group, saws.count));
        return;
    }
    for(uint8_t i = 0; i < saws.count; ++i) {
        Npc* saw = npc_find((NPC_ID)(first + i));
        saw->actor.x = saws.position[i].x;
        saw->actor.y = saws.position[i].y;
        saw->waypoint = frames[i];
    }
}

} // namespace handler_impl
