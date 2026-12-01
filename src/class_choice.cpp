#include "class_choice.h"

// Each description gives the class's base movement or attack and where it shines.
char const PROGMEM* class_movement_text(uint8_t movement) {
    switch(movement) {
        case MOVEMENT_STEP:
            return F("[Easy] Step one cell up, down, or sideways. A front-line defender for tight "
                     "formations.");
        case MOVEMENT_CHARGE:
            return F("Rush up to two cells in a clear row or column. Strong early pressure down "
                     "open lanes.");
        case MOVEMENT_VAULT:
            return F("Vault two cells straight over units or terrain. A late-blooming brawler for "
                     "crowded front lines.");
        case MOVEMENT_GLIDE:
            return F("Glide up to two cells on a clear diagonal. A flanking skirmisher who learns "
                     "to cut foes in passing.");
        case MOVEMENT_LEAP:
            return F("[Hard] Jump over obstacles like a chess knight, two cells one way and one "
                     "sideways. Strong early mobility and late crowd damage.");
        default:
            return F("");
    }
}

char const PROGMEM* class_attack_text(uint8_t attack) {
    switch(attack) {
        case ATTACK_STRIKE:
            return F("[Easy] Hit a foe directly beside you. A steady duelist who excels against "
                     "isolated foes.");
        case ATTACK_REACH:
            return F("[Easy] Hit a foe up to two cells away in a clear row or column. A flexible "
                     "frontliner for chokepoints.");
        case ATTACK_DRAIN:
            return F("Hit a foe directly beside you and recover health. An endurance fighter who "
                     "grows into a party healer.");
        case ATTACK_REND:
            return F("Hit a foe beside you, harder when it's badly wounded. A finisher for builds "
                     "that wound foes on the move.");
        case ATTACK_IMPACT:
            return F("Hit a foe beside you and push it back if there's room. A brawler who breaks "
                     "formations with collisions.");
        case ATTACK_SHOOT:
            return F("Shoot a foe two to four cells away in a clear row or column. A back-line "
                     "sniper who shines with allies up front.");
        case ATTACK_RECOIL:
            return F("Hit a foe beside you, then retreat if there's room. A hit-and-run duelist "
                     "who learns to pull foes out of position.");
        case ATTACK_BLAST:
            return F("Fire two or three cells along a clear row or column. Splash hits foes beside "
                     "the target. Built for crowd control.");
        case ATTACK_ARC:
            return F("[Hard] Hit a foe one cell away diagonally. A late-blooming sweeper for "
                     "mobile close-range builds.");
        case ATTACK_FLANK:
            return F("[Hard] Hit a foe beside you, harder if an ally is beside it too. "
                     "A team striker for surrounding and quickly finishing one foe.");
        default:
            return F("");
    }
}

char const PROGMEM* class_choice_text(ClassChoiceUi const& ui) {
    if(ui.page == CLASS_PAGE_MOVEMENT_DETAILS)
        return class_movement_text(ui.movement);
    if(ui.page == CLASS_PAGE_ATTACK_DETAILS)
        return class_attack_text(ui.attack);
    return nullptr;
}

void class_choice_open(ClassChoiceUi& ui) {
    PartyMember const& traveler = game.party.members[0];
    ui = {};
    ui.page = CLASS_PAGE_MOVEMENT;
    ui.movement = traveler.movement_class < MOVEMENT_CLASS_COUNT ? traveler.movement_class : 0;
    ui.attack = traveler.attack_class < ATTACK_CLASS_COUNT ? traveler.attack_class : 0;
}

static CLASS_CHOICE_EVENT turn(ClassChoiceUi& ui, CLASS_CHOICE_PAGE page,
                               CLASS_CHOICE_EVENT event) {
    ui.page = page;
    ui.scroll = 0;
    ui.line_count = 0;
    return event;
}

static CLASS_CHOICE_EVENT press_list(ClassChoiceUi& ui, uint8_t pressed, uint8_t& selected,
                                     uint8_t count) {
    if(!(pressed & (BTN_UP | BTN_DOWN)))
        return CLASS_CHOICE_NONE;
    if(pressed & BTN_DOWN)
        selected = selected + 1 < count ? (uint8_t)(selected + 1) : 0;
    else
        selected = selected ? (uint8_t)(selected - 1) : (uint8_t)(count - 1);
    ui.scroll = 0;
    return CLASS_CHOICE_TICK;
}

static CLASS_CHOICE_EVENT scroll(ClassChoiceUi& ui, uint8_t pressed) {
    if(!(pressed & (BTN_UP | BTN_DOWN)))
        return CLASS_CHOICE_NONE;
    if((pressed & BTN_DOWN) && ui.scroll + CLASS_TEXT_ROWS < ui.line_count) {
        ++ui.scroll;
        return CLASS_CHOICE_TICK;
    }
    if((pressed & BTN_UP) && ui.scroll) {
        --ui.scroll;
        return CLASS_CHOICE_TICK;
    }
    return CLASS_CHOICE_EDGE;
}

CLASS_CHOICE_EVENT class_choice_press(ClassChoiceUi& ui, uint8_t pressed) {
    bool forward = pressed & BTN_A, back = !forward && (pressed & BTN_B);
    switch(ui.page) {
        case CLASS_PAGE_MOVEMENT:
            if(forward)
                return turn(ui, CLASS_PAGE_MOVEMENT_DETAILS, CLASS_CHOICE_SELECT);
            if(back)
                return CLASS_CHOICE_EDGE;
            return press_list(ui, pressed, ui.movement, MOVEMENT_CLASS_COUNT);
        case CLASS_PAGE_MOVEMENT_DETAILS:
            if(forward)
                return turn(ui, CLASS_PAGE_ATTACK, CLASS_CHOICE_SELECT);
            if(back)
                return turn(ui, CLASS_PAGE_MOVEMENT, CLASS_CHOICE_CANCEL);
            return scroll(ui, pressed);
        case CLASS_PAGE_ATTACK:
            if(forward)
                return turn(ui, CLASS_PAGE_ATTACK_DETAILS, CLASS_CHOICE_SELECT);
            if(back)
                return turn(ui, CLASS_PAGE_MOVEMENT, CLASS_CHOICE_CANCEL);
            return press_list(ui, pressed, ui.attack, ATTACK_CLASS_COUNT);
        case CLASS_PAGE_ATTACK_DETAILS:
            if(forward)
                return turn(ui, CLASS_PAGE_CONFIRM, CLASS_CHOICE_SELECT);
            if(back)
                return turn(ui, CLASS_PAGE_ATTACK, CLASS_CHOICE_CANCEL);
            return scroll(ui, pressed);
        case CLASS_PAGE_CONFIRM:
            if(forward)
                return CLASS_CHOICE_CONFIRM;
            if(back)
                return turn(ui, CLASS_PAGE_ATTACK, CLASS_CHOICE_CANCEL);
            return CLASS_CHOICE_NONE;
    }
    return CLASS_CHOICE_NONE;
}
