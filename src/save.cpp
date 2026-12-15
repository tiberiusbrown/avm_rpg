#include "rpg.h"
#include "equipment.h"
#include "encounter.h"
#include "npc.h"
#include "quest.h"

bool save_valid() {
    constexpr uint8_t LEGACY_VOLUME_MAX = 30;
    if(game.options.music > LEGACY_VOLUME_MAX || game.options.sfx > LEGACY_VOLUME_MAX)
        return false;
    if(game.save_version != SAVE_VERSION || game.player.facing > WEST || !game.level || !game.rng)
        return false;
    for(uint8_t id = 0; id < SUPPLY_COUNT; ++id)
        if(game.supplies.quantity[id] > supply_limit((SUPPLY_ID)id))
            return false;
    if(!game.party.count || game.party.count > PARTY_CAPACITY ||
       game.party.members[0].id != NPC_ALDEN)
        return false;
    for(uint8_t i = 0; i < game.party.count; ++i) {
        PartyMember member = game.party.members[i];
        if(member.id == NPC_NONE || member.id >= NPC_ID_LIMIT ||
           member.movement_class >= MOVEMENT_CLASS_COUNT || member.attack_class >= ATTACK_CLASS_COUNT)
            return false;
        // A drink lifts HP and AP a little above the maximum, and nothing lifts them further.
        if(!party_progress_valid(member) || member.hp > party_hp_ceiling(member) ||
           member.ap > party_ap_ceiling(member))
            return false;
        for(uint8_t j = 0; j < i; ++j)
            if(game.party.members[j].id == member.id)
                return false;
    }
    if(!equipment_saved_state_valid() || !companion_records_valid())
        return false;
    if(FLAG_COUNT % 8 && (game.flags.bytes[WorldFlags::BYTE_COUNT - 1] >> (FLAG_COUNT % 8)))
        return false;
    if(EXPLORE_CHUNK_COUNT % 8 &&
       (game.explored.bytes[ExploredChunks::BYTE_COUNT - 1] >> (EXPLORE_CHUNK_COUNT % 8)))
        return false;
    // Malformed quest IDs and impossible quest-specific states are rejected, not repaired.
    if(!quest_saved_state_valid() || !encounter_save_valid())
        return false;
    // These visits can hold manually managed actors whose state only lasts until scene reset.
    if(game.area == AREA_RUNIC_CAVE || game.area == AREA_BARN_CELLAR ||
       game.area == AREA_SUNKEN_HALL || game.area == AREA_UNDERCROFT ||
       game.area == AREA_HOLLOW_MOUNTAIN || game.area == AREA_SEAL_CHAMBER)
        return false;
    Area const PROGMEM* area = world_area(game.area);
    if(!area)
        return false;
    MapDimensions dimensions{area->width, area->height};
    return dimensions.pixel_bounds(game.player.x, game.player.y) &&
           npc_saved_state_valid(dimensions);
}

bool save_restore() {
    if(!save_valid())
        return false;

    // The entire pointer-free Game is saved in place, the NPC pool and the clock included.
    // Rebuild what it derives from the world before resuming, including overlap repair in the
    // caller's first cache refresh.
    game.can_interact = false;
    // A loaded save resumes with no pending evaluation. A stale tracked quest is dropped.
    quest_restore();
    return world_resume();
}
