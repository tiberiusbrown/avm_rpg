#include "npc.h"

#include "enemy_catalog.h"
#include "handlers.h"
#include "npc_content.h"
// Test fixtures add characters of their own.
#ifdef RPG_NPC_CONTENT_HEADER
#include RPG_NPC_CONTENT_HEADER
#endif

using EssentialContent = NpcContentCatalog<std::make_index_sequence<NPC_ID_LIMIT - 1>>;

char const PROGMEM* npc_name(NPC_ID id) {
    return id < NPC_ID_LIMIT ? EssentialContent::names[id] : nullptr;
}

NpcDefinition const PROGMEM* npc_definition(NPC_ID id) {
    if(id < NPC_ID_LIMIT)
        return EssentialContent::definitions[id];
    return npc_is_enemy(id) ? AuthoredEnemies::definitions[id - NPC_ENEMY_FIRST] : nullptr;
}

uint8_t npc_sprite_row(Npc const& npc) {
    if(npc.policy_pending & NPC_FLAG_MANUAL)
        return npc.waypoint;
    if(npc.id < NPC_ID_LIMIT)
        return EssentialContent::sprite_rows[npc.id];
    return npc_is_enemy(npc.id) ? AuthoredEnemies::sprite_rows[npc.id - NPC_ENEMY_FIRST] : 0;
}
