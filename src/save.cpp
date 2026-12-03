#include "rpg.h"
#include "equipment.h"
#include "encounter.h"
#include "npc.h"
#include "quest.h"

static constexpr uint8_t LEGACY_CLASS_SAVE_VERSION = 32;

// Version 32 stored these classes in a different order. Perk ranks are relative to the class,
// so migrating the two IDs keeps the learned perks.
static void restore_class_order(PartyMember& member) {
    static constexpr MOVEMENT_CLASS PROGMEM MOVEMENTS[] = {
        MOVEMENT_STEP, MOVEMENT_LEAP, MOVEMENT_CHARGE, MOVEMENT_VAULT, MOVEMENT_GLIDE,
    };
    static constexpr ATTACK_CLASS PROGMEM ATTACKS[] = {
        ATTACK_STRIKE, ATTACK_SHOOT, ATTACK_REACH, ATTACK_IMPACT, ATTACK_REND,
        ATTACK_ARC, ATTACK_DRAIN, ATTACK_RECOIL, ATTACK_FLANK, ATTACK_BLAST,
    };
    static_assert(sizeof(MOVEMENTS) / sizeof(*MOVEMENTS) == MOVEMENT_CLASS_COUNT);
    static_assert(sizeof(ATTACKS) / sizeof(*ATTACKS) == ATTACK_CLASS_COUNT);
    member.movement_class = MOVEMENTS[member.movement_class];
    member.attack_class = ATTACKS[member.attack_class];
}

bool save_valid() {
    constexpr uint8_t LEGACY_VOLUME_MAX = 30;
    if(game.options.music > LEGACY_VOLUME_MAX || game.options.sfx > LEGACY_VOLUME_MAX)
        return false;
    bool legacy_classes = game.save_version == LEGACY_CLASS_SAVE_VERSION;
    if((game.save_version != SAVE_VERSION && !legacy_classes) || game.player.facing > WEST ||
       !game.level || !game.rng)
        return false;
    for(uint8_t quantity : game.supplies.quantity)
        if(quantity > SUPPLY_LIMIT)
            return false;
    if(!game.party.count || game.party.count > PARTY_CAPACITY ||
       game.party.members[0].id != NPC_ALDEN)
        return false;
    for(uint8_t i = 0; i < game.party.count; ++i) {
        PartyMember member = game.party.members[i];
        if(member.id == NPC_NONE || member.id >= NPC_ID_LIMIT ||
           member.movement_class >= MOVEMENT_CLASS_COUNT || member.attack_class >= ATTACK_CLASS_COUNT)
            return false;
        if(legacy_classes)
            restore_class_order(member);
        if(!party_progress_valid(member) || member.hp > party_max_hp(member) ||
           member.ap > party_max_ap(member))
            return false;
        for(uint8_t j = 0; j < i; ++j)
            if(game.party.members[j].id == member.id)
                return false;
    }
    if(!equipment_saved_state_valid() || !companion_records_valid())
        return false;
    if(FLAG_COUNT % 8 && (game.flags.bytes[WorldFlags::BYTE_COUNT - 1] >> (FLAG_COUNT % 8)))
        return false;
    // Malformed quest IDs and impossible quest-specific states are rejected, not repaired.
    if(!quest_saved_state_valid() || !encounter_save_valid())
        return false;
    // These visits can hold manually managed actors whose state only lasts until scene reset.
    if(game.area == AREA_RUNIC_CAVE || game.area == AREA_BARN_CELLAR)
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

    if(game.save_version == LEGACY_CLASS_SAVE_VERSION) {
        for(uint8_t i = 0; i < game.party.count; ++i)
            restore_class_order(game.party.members[i]);
        game.save_version = SAVE_VERSION;
    }

    // The entire pointer-free Game is saved in place, the NPC pool and the clock included.
    // Rebuild what it derives from the world before resuming, including overlap repair in the
    // caller's first cache refresh.
    game.can_interact = false;
    // A loaded save resumes with no pending evaluation. A stale tracked quest is dropped.
    quest_restore();
    return world_resume();
}
