#ifndef ACTOR_DRAW_ORDER_H
#define ACTOR_DRAW_ORDER_H

#include "companions.h"
#include "npc.h"

inline constexpr uint8_t FIRST_COMPANION_DRAW_SLOT = NPC_CAPACITY;
inline constexpr uint8_t PLAYER_DRAW_SLOT = FIRST_COMPANION_DRAW_SLOT + COMPANION_CAPACITY;
inline constexpr uint8_t ACTOR_DRAW_CAPACITY = PLAYER_DRAW_SLOT + 1;
static_assert(ACTOR_DRAW_CAPACITY <= 16 && MAX_MAP_HEIGHT * TILE <= 4096);

inline uint8_t actor_draw_slot(uint16_t ordered) {
    return (uint8_t)(ordered & 15);
}

inline uint8_t actor_draw_order(uint16_t (&order)[ACTOR_DRAW_CAPACITY]) {
    uint8_t count = 0;
    auto insert = [&](uint8_t slot, uint16_t y) {
        // The low nibble orders ties by NPC slot, then companion slot, then the player.
        // All sprites have the same height, so origin Y orders their feet.
        uint16_t const entry = (uint16_t)((y << 4) | slot);
        uint16_t* at = order + count;
        while(at != order && at[-1] > entry) {
            *at = at[-1];
            --at;
        }
        *at = entry;
        ++count;
    };
    for(uint8_t slot = 0; slot < NPC_CAPACITY; ++slot) {
        Npc const& npc = game.npcs.actors[slot];
        Actor const& actor = npc.actor;
        if(!npc.id)
            break;
        if(!npc_visible(actor.x, actor.y))
            continue;

        insert(slot, actor.y);
    }

    for(uint8_t member = 0; member < companion_count(); ++member) {
        Actor const& actor = companion_actor(member);
        if(!npc_visible(actor.x, actor.y))
            continue;
        insert((uint8_t)(FIRST_COMPANION_DRAW_SLOT + member), actor.y);
    }

    insert(PLAYER_DRAW_SLOT, game.player.y);
    return count;
}

#endif
