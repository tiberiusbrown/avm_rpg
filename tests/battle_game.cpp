#include "rpg.h"

// The battle tests link the game rules, whose equipment and quest calls reach the world and the
// story. These tests never show dialog.
bool dialog_show(char const PROGMEM*) {
    return true;
}

bool dialog_show(NPC_ID, char const PROGMEM*) {
    return true;
}

bool dialog_ask(char const PROGMEM*) {
    return false;
}

bool dialog_ask(NPC_ID, char const PROGMEM*) {
    return false;
}
