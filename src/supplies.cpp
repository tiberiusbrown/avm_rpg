#include "rpg.h"

uint8_t supply_count(Supplies const& supplies, SUPPLY_ID id) {
    return supply_valid(id) ? supplies.quantity[id] : 0;
}

bool supplies_can_add(Supplies const& supplies, SUPPLY_ID id, uint8_t amount) {
    return supply_valid(id) && supplies.quantity[id] + amount <= supply_limit(id);
}

bool supplies_add(Supplies& supplies, SUPPLY_ID id, uint8_t amount) {
    if(!supplies_can_add(supplies, id, amount))
        return false;
    supplies.quantity[id] += amount;
    return true;
}

static bool injured(PartyMember const& member) {
    return member.hp && member.hp < party_max_hp(member);
}

bool supply_can_use(SUPPLY_ID id, Party const& party, uint8_t target) {
    if(id == SUPPLY_ELIXIR) {
        if(target == SUPPLY_NO_TARGET)
            for(uint8_t i = 0; i < party.count; ++i)
                if(injured(party.members[i]))
                    return true;
        return false;
    }
    if(target >= party.count)
        return false;
    PartyMember const& member = party.members[target];
    switch(id) {
        case SUPPLY_POTION:
            return injured(member);
        case SUPPLY_REVIVE:
            return !member.hp && party_max_hp(member);
        case SUPPLY_ETHER:
            return member.ap < party_max_ap(member);
        // The drinks are for the living, and are refused at the ceiling.
        case SUPPLY_FORTIFYING:
            return member.hp && member.hp < party_hp_ceiling(member);
        case SUPPLY_CLEARBELL:
            return member.hp && member.ap < party_ap_ceiling(member);
        default:
            return false;
    }
}

// A drink adds to the current value, up to a ceiling above the maximum. A member who is already at
// the ceiling is refused by supply_can_use.
static uint8_t drink(uint8_t current, uint8_t ceiling, uint8_t amount) {
    return current + amount < ceiling ? current + amount : ceiling;
}

bool supply_use(Supplies& supplies, Party& party, SUPPLY_ID id, uint8_t target) {
    if(!supply_count(supplies, id) || !supply_can_use(id, party, target))
        return false;
    if(id == SUPPLY_ELIXIR) {
        for(uint8_t i = 0; i < party.count; ++i) {
            PartyMember& member = party.members[i];
            if(injured(member)) {
                uint8_t bonus = equipment_get(member, SLOT_ARMOR) == ITEM_HOPPER_VEST;
                member.hp = recover(member.hp, party_max_hp(member), 4 + bonus);
            }
        }
    } else {
        PartyMember& member = party.members[target];
        if(id == SUPPLY_ETHER)
            member.ap = recover(member.ap, party_max_ap(member), 3);
        else if(id == SUPPLY_FORTIFYING)
            member.hp = drink(member.hp, party_hp_ceiling(member), 3);
        else if(id == SUPPLY_CLEARBELL)
            member.ap = drink(member.ap, party_ap_ceiling(member), 1);
        else if(id == SUPPLY_REVIVE) {
            uint8_t amount = equipment_get(member, SLOT_RELIC) == ITEM_TESSAS_ROSETTE ? 7 : 5;
            member.hp = recover(member.hp, party_max_hp(member), amount);
        } else {
            uint8_t bonus = equipment_get(member, SLOT_ARMOR) == ITEM_SOFT_BANDAGES ? 2 : 0;
            member.hp = recover(member.hp, party_max_hp(member), 8 + bonus);
            for(uint8_t i = 0; i < party.count; ++i) {
                PartyMember& other = party.members[i];
                if(i != target && injured(other) &&
                   equipment_get(other, SLOT_RELIC) == ITEM_SHARED_CUP)
                    ++other.hp;
            }
        }
    }
    --supplies.quantity[id];
    return true;
}

void party_rest(Party& party) {
    for(uint8_t i = 0; i < party.count; ++i) {
        PartyMember& member = party.members[i];
        // Resting fills what is missing and keeps a surplus.
        member.hp = recover(member.hp, party_max_hp(member), party_max_hp(member));
        member.ap = recover(member.ap, party_max_ap(member), party_max_ap(member));
    }
}
