#include "equipment.h"

static constexpr EquipmentItem PROGMEM ITEMS[] = {
    {SLOT_WEAPON, F("Firststrike Sword"), F("First attack +2"),
     F("The first normal attack each battle deals +2 damage.")},
    {SLOT_WEAPON, F("Hunter's Blade"), F("First wound +3"),
     F("The first normal hit against a previously injured target deals +3 damage.")},
    {SLOT_WEAPON, F("Needle Spear"), F("Full target +1"),
     F("Normal hits against enemies at full HP deal +1 damage.")},
    {SLOT_WEAPON, F("Cracked Saber"), F("Low HP hit +3"),
     F("Normal hits deal +1. At half HP or less, the first normal hit deals +3 instead. Max HP -3.")},
    {SLOT_WEAPON, F("Brass Knuckle"), F("Surrounded +1"),
     F("Normal hits deal +1 damage while at least two enemies are adjacent to the wielder.")},
    {SLOT_WEAPON, F("Stonebreaker"), F("Target in cover +1"),
     F("Normal hits deal +1 damage if the target is adjacent to a solid obstacle.")},
    {SLOT_WEAPON, F("Wolf Fang"), F("Ally support +1"),
     F("Normal hits deal +1 damage if another living party member is adjacent to the target.")},
    {SLOT_WEAPON, F("Thorn Pike"), F("Engage one +1"),
     F("Each move deals +1 engagement damage to one adjacent enemy.")},
    {SLOT_WEAPON, F("Pathfinder's Knife"), F("Leave cover +2"),
     F("Move from beside an obstacle to beside none: +2 damage to the lowest-HP adjacent enemy. "
       "Once per battle.")},
    {SLOT_WEAPON, F("Woodcut Axe"), F("Board edge +1"),
     F("Normal hits deal +1 damage to a target on the battle board's outer edge.")},
    {SLOT_WEAPON, F("Mud Sling"), F("Range and cover +2"),
     F("Normal hits deal +2 at range 3 or more while standing beside an obstacle.")},
    {SLOT_WEAPON, F("Barn Fork"), F("At full HP +1"),
     F("Normal hits deal +1 damage while the wielder is at full HP.")},
    {SLOT_ARMOR, F("Guard Vest"), F("First hit -2"),
     F("Reduce the first enemy hit each battle by 2 damage.")},
    {SLOT_ARMOR, F("Leather Jerkin"), F("Max HP +3"), F("+3 maximum HP.")},
    {SLOT_ARMOR, F("Oak Shield"), F("Low HP guard"),
     F("Reduce enemy hits by 1 damage while the wearer is at or below half HP.")},
    {SLOT_ARMOR, F("Reed Armor"), F("Solo heavy hit -2"),
     F("While the wearer has no adjacent ally, reduce the first enemy hit that would deal at least "
       "3 "
       "damage by 2.")},
    {SLOT_ARMOR, F("River Cloak"), F("First ranged hit -3"),
     F("The first enemy hit from at least three cells away deals 3 less damage.")},
    {SLOT_ARMOR, F("Ash Cloak"), F("Free quiet move"),
     F("+1 maximum HP. The first move without engagement costs 1 less HP.")},
    {SLOT_ARMOR, F("Scout Sandals"), F("Free engage move"),
     F("+1 maximum HP. The first move that ends with engagement costs 1 less HP.")},
    {SLOT_ARMOR, F("Soft Bandages"), F("Potion HP +2"),
     F("Potions heal the wearer for up to 2 extra HP.")},
    {SLOT_ARMOR, F("Padded Shawl"), F("First ally guard -3"),
     F("The first enemy hit taken while adjacent to a living ally deals 3 less damage.")},
    {SLOT_ARMOR, F("Lead Boots"), F("Hits -1, move HP +1"),
     F("Reduce enemy hits by 1 damage and increase each move's HP cost by 1.")},
    {SLOT_ARMOR, F("Turnshoe"), F("First edge hit -3"),
     F("Reduce the first enemy hit taken on a board edge each battle by 3 damage.")},
    {SLOT_ARMOR, F("Hopper Vest"), F("HP +1, Elixir +1"),
     F("+1 maximum HP. Elixirs heal the wearer for up to 1 extra HP.")},
    {SLOT_RELIC, F("Moon Shard"), F("Max AP +1"), F("+1 maximum AP.")},
    {SLOT_RELIC, F("Survivor's Ribbon"), F("Win HP +1"),
     F("Restore 1 HP to the conscious wearer after each victory.")},
    {SLOT_RELIC, F("Ferry Bead"), F("Win heal ally"),
     F("Win while conscious to heal the adjacent living ally missing the most HP for 2 HP. "
       "Ties use party order.")},
    {SLOT_RELIC, F("Thorn Ring"), F("First crowd +1"),
     F("The first move that engages at least two enemies deals +1 damage to each adjacent enemy.")},
    {SLOT_RELIC, F("Grave Token"), F("At 1 HP +3"),
     F("At exactly 1 HP, each hit on the wearer's action deals +3 damage, including engagement and "
       "secondary hits.")},
    {SLOT_RELIC, F("Sluice Tally"), F("Win gold +1"),
     F("Gain 1 extra G after every victory while equipped, up to wallet capacity.")},
    {SLOT_RELIC, F("Shared Cup"), F("Potion heals wearer"),
     F("When the party uses a Potion on another member, the conscious wearer also heals up to 1 "
       "HP.")},
    {SLOT_RELIC, F("Lantern Wick"), F("Guard ally once"),
     F("The first enemy hit against a conscious ally adjacent to the wearer deals 2 less damage, "
       "once "
       "per battle.")},
    {SLOT_RELIC, F("Tessa's Rosette"), F("HP +1, Revive 7"),
     F("+1 maximum HP. A Revive used on the wearer returns them to up to 7 HP.")},
    {SLOT_RELIC, F("Split Button"), F("Win at 1 HP: +4"),
     F("If the wearer finishes a victory at exactly 1 HP, restore 4 HP to them.")},
    {SLOT_WEAPON, F("Iron Fang"), F("Direct hit +1"),
     F("Normal and special attacks deal +1 damage to their primary target.")},
    {SLOT_WEAPON, F("Duelist's Rapier"), F("Isolated target +2"),
     F("Normal hits deal +2 damage if the target has no adjacent enemy allies.")},
    {SLOT_WEAPON, F("Jagged Halberd"), F("Injured engage +1"),
     F("Each move deals +1 engagement damage to every adjacent enemy that was already injured.")},
    {SLOT_WEAPON, F("Vanguard Lance"), F("First engage +3"),
     F("The first move with engagement deals +3 damage to one adjacent enemy.")},
    {SLOT_WEAPON, F("Mercy Blade"), F("Hit +1, kill heals"),
     F("Normal hits deal +1 damage. The first normal hit that defeats its target heals you for 2 HP.")},
    {SLOT_WEAPON, F("Cleaver Axe"), F("Adjacent splash 1"),
     F("Normal hits also deal 1 damage to enemies beside the target's original cell.")},
    {SLOT_WEAPON, F("Siege Hammer"), F("Target in cover +2"),
     F("Normal hits deal +2 damage to targets adjacent to a solid obstacle.")},
    {SLOT_WEAPON, F("Crag Bow"), F("First long hit +3"),
     F("The first normal hit from at least three cells away deals +3 damage.")},
    {SLOT_WEAPON, F("Sparring Mace"), F("Beside ally +2"),
     F("Normal hits deal +2 damage if the wielder is adjacent to a living ally.")},
    {SLOT_WEAPON, F("Winch Hook"), F("Long move pushes"),
     F("A move spanning two or more cells along either axis pushes all surviving adjacent "
       "enemies one open cell away.")},
    {SLOT_WEAPON, F("Rage Axe"), F("Low HP hit +2"),
     F("Normal hits deal +2 damage while the wielder is at or below half of their own max HP.")},
    {SLOT_ARMOR, F("Traveler's Boots"), F("Max HP +4"),
     F("+4 maximum HP.")},
    {SLOT_ARMOR, F("Guardian Crest"), F("First hit -3"),
     F("Reduce the first enemy hit each battle by 3 damage.")},
    {SLOT_ARMOR, F("Iron Mail"), F("Guard, long move +1"),
     F("Reduce enemy hits by 1 damage. Longer moves that span at least two cells along either "
       "axis cost 1 extra HP.")},
    {SLOT_ARMOR, F("Hare Boots"), F("First long step"),
     F("The first walk each battle can go one cell farther if the straight path is clear.")},
    {SLOT_ARMOR, F("Thornmail"), F("First melee 3 back"),
     F("After the first hit from an adjacent enemy, deal 3 damage back to the attacker if the "
       "wearer survives.")},
    {SLOT_ARMOR, F("Moonweave Robe"), F("Max HP +2, AP +1"),
     F("+2 maximum HP and +1 maximum AP.")},
    {SLOT_ARMOR, F("Wallguard Armor"), F("Hits in cover -1"),
     F("Reduce enemy hits by 1 damage while next to a solid obstacle.")},
    {SLOT_ARMOR, F("Tether Belt"), F("Resist first push"),
     F("Cancel the first forced move from an enemy attack. Damage still resolves.")},
    {SLOT_ARMOR, F("Field Robe"), F("Low HP victory heal"),
     F("After winning at or below half HP, the conscious wearer recovers 2 HP.")},
    {SLOT_ARMOR, F("Riveted Apron"), F("HP +3, melee guard"),
     F("+3 maximum HP. Reduce the first hit from an adjacent enemy by 2 damage. Hits from "
       "enemies two or more cells away deal +1 damage.")},
    {SLOT_RELIC, F("Dawn Pendant"), F("Win AP +1"),
     F("Recover 1 additional AP after each victory, up to maximum AP.")},
    {SLOT_RELIC, F("Vital Pendant"), F("Max HP +4"),
     F("+4 maximum HP.")},
    {SLOT_RELIC, F("Balanced Hourglass"), F("AP +1, first hit +1"),
     F("+1 maximum AP. The first normal hit each battle deals +1 damage.")},
    {SLOT_RELIC, F("Lunar Dial"), F("Win at 0 AP heals 2"),
     F("Finish a victory at 0 AP to heal 2 HP.")},
    {SLOT_RELIC, F("Siphon Tooth"), F("First kill heals 3"),
     F("Heal 3 HP the first time a normal hit defeats its target from 3 HP or more.")},
    {SLOT_RELIC, F("Ram Horn"), F("First engage pushes"),
     F("On the first move that engages, push each surviving adjacent enemy one cell directly "
       "away if its landing cell is open.")},
    {SLOT_RELIC, F("Pack Totem"), F("Two allies +4"),
     F("If at least two other living party members are adjacent to the target, the wearer's "
       "normal hit deals +4 damage.")},
    {SLOT_RELIC, F("Hermit's Coin"), F("Solo attacks +2"),
     F("Normal attacks deal +2 damage while the wearer is the only conscious party member on the "
       "battlefield.")},
    {SLOT_RELIC, F("Hearth Ember"), F("Win party heal"),
     F("If all deployed allies survive, heal 2 HP to you and 1 HP to the ally missing the most. "
       "Ties use party order.")},
    {SLOT_ARMOR, F("Scarecrow's Coat"), F("Rise once at 3 HP"),
     F("The first time you fall in a battle, get back up with 3 HP.")},
    {SLOT_RELIC, F("Trickster's Hat"), F("Swap places once"),
     F("Once per battle, trade places with any friend or foe.")},
    {SLOT_ARMOR, F("Poacher's Cloak"), F("Start anywhere"),
     F("Before a battle, start on any open square, even behind the foe.")},
};

static_assert(sizeof(ITEMS) / sizeof(*ITEMS) == ITEM_DEFINED_COUNT);

EquipmentItem const PROGMEM* equipment_item(ITEM_ID item) {
    return equipment_valid_item(item) ? &ITEMS[item] : nullptr;
}

bool equipment_owned(ITEM_ID item) {
    return equipment_valid_item(item) && game.get_flag(equipment_flag(item));
}

bool equipment_acquire(ITEM_ID item) {
    if(!equipment_valid_item(item) || equipment_owned(item))
        return false;
    game.set_flag(equipment_flag(item));
    return true;
}

uint8_t equipment_wearer(ITEM_ID item) {
    if(equipment_valid_item(item)) {
        EQUIPMENT_SLOT slot = ITEMS[item].slot;
        for(uint8_t i = 0; i < game.party.count; ++i)
            if(equipment_get(game.party.members[i], slot) == item)
                return i;
    }
    return PARTY_CAPACITY;
}

// What a change of equipment does to a current value. A lower maximum clamps the member to it,
// except for a member above the old maximum, who keeps the same margin above the new one: a hero at
// 21/18 who takes off a +4 piece is at 17/14. A raised maximum leaves the current value alone, so
// that dressing a hero never heals them and a margin is spent by wearing more.
static uint8_t after_change(uint8_t current, uint8_t before, uint8_t now) {
    if(now >= before)
        return current;
    if(current > before)
        return (uint8_t)(now + (current - before));
    return current > now ? now : current;
}

static void set_slot(PartyMember& member, EQUIPMENT_SLOT slot, ITEM_ID item) {
    uint8_t hp = party_max_hp(member);
    uint8_t ap = party_max_ap(member);
    member.equipment[slot] = equipment_encode(item);
    member.hp = after_change(member.hp, hp, party_max_hp(member));
    member.ap = after_change(member.ap, ap, party_max_ap(member));
}

bool equipment_can_change(uint8_t member) {
    return member < game.party.count && game.party.members[member].hp;
}

bool equipment_can_equip(uint8_t member, ITEM_ID item) {
    if(!equipment_can_change(member) || !equipment_owned(item))
        return false;
    uint8_t previous = equipment_wearer(item);
    return previous != member && (previous == PARTY_CAPACITY || equipment_can_change(previous));
}

bool equipment_equip(uint8_t member, ITEM_ID item) {
    if(!equipment_can_equip(member, item))
        return false;
    uint8_t previous = equipment_wearer(item);
    EQUIPMENT_SLOT slot = ITEMS[item].slot;
    if(previous != PARTY_CAPACITY)
        set_slot(game.party.members[previous], slot, ITEM_NONE);
    set_slot(game.party.members[member], slot, item);
    return true;
}

bool equipment_unequip(uint8_t member, EQUIPMENT_SLOT slot) {
    if(!equipment_can_change(member) ||
       equipment_get(game.party.members[member], slot) == ITEM_NONE)
        return false;
    set_slot(game.party.members[member], slot, ITEM_NONE);
    return true;
}

bool equipment_saved_state_valid() {
    for(uint8_t i = 0; i < PARTY_CAPACITY; ++i) {
        PartyMember const& member = game.party.members[i];
        for(uint8_t slot = 0; slot < SLOT_COUNT; ++slot) {
            uint8_t stored = member.equipment[slot];
            if(!stored)
                continue;
            ITEM_ID item = equipment_decode(stored);
            if(i >= game.party.count || !equipment_owned(item) || ITEMS[item].slot != slot ||
               equipment_wearer(item) != i)
                return false;
        }
    }
    return true;
}
