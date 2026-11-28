// Generated from assets/dialog by tools/compile_dialog.py; do not edit.
#include "dialog.h"

#include "rpg.h"

namespace dialog {

namespace bram {

void blocked() {
    ::dialog_show(NPC_BRAM, F("Sorry, I can't let you pass right now. Some strange creatures "
                              "have appeared beyond the river, and they're rather violent."));
}

void rat_reply() {
    ::dialog_show(NPC_ALDEN, F("I know! I just fought a giant rat in Eliza's house. I'd never "
                               "seen anything like it!"));
}

} // namespace bram

namespace giant_rat {

void greeting() {
    ::dialog_show(NPC_ELIZA, F("Alden! I've been looking for you everywhere! Please, I really "
                               "need your help!"));
}

bool plea() {
    return ::dialog_ask(NPC_ELIZA, F("Alden... you have to help me! There's a giant rat inside "
                                     "my home... bigger than anything I've ever seen! Will you "
                                     "please get rid of it?"));
}

void thanks() {
    ::dialog_show(NPC_ELIZA, F("Thank you so much! I'll just wait here.... You're a much better "
                               "fighter than I am."));
}

void refusal() {
    ::dialog_show(NPC_ELIZA, F("You won't help me? Oh dear.... What am I going to do?"));
}

void waiting() {
    ::dialog_show(NPC_ELIZA, F("I'll just wait here.... You're a much better fighter than I am."));
}

void sighting() {
    ::dialog_show(NPC_ALDEN, F("Wow! That must be the giant rat Eliza mentioned. I've never seen "
                               "a rat so big!"));
    ::dialog_show(NPC_ALDEN, F("I wonder how effective my fighting style would be against such a "
                               "beast...."));
}

void party_hint() {
    ::dialog_show(NPC_NONE, F("Press B to access the Party menu, which gives information on each "
                              "party member's classes, perks, equipment, and special abilities."));
}

void report() {
    ::dialog_show(NPC_ALDEN, F("The rat is gone, Eliza."));
    ::dialog_show(NPC_ELIZA, F("Oh, thank goodness! I knew you could do it."));
}

} // namespace giant_rat

namespace go_home {

void waking() {
    ::dialog_show(NPC_ALDEN, F("Wow, I sure slept a while...."));
}

void which_way() {
    ::dialog_show(NPC_ALDEN, F("Now which way was home again?"));
}

void journal_hint() {
    ::dialog_show(NPC_NONE, F("Press B to pause the game and access your journal."));
}

void boulders() {
    ::dialog_show(NPC_ALDEN, F("Hey! Those boulders must have rolled while I slept. The way out "
                               "is blocked! Maybe I can push them back?"));
    ::dialog_show(NPC_NONE, F("Press A while facing something to interact with it."));
}

} // namespace go_home

namespace opening {

void hour() {
    ::dialog_show(NPC_HOODED_FIGURE, F("At last... the hour is nigh."));
}

void come_forth() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Come forth, my friends! My warriors! My servants...."));
}

void be_free() {
    ::dialog_show(NPC_HOODED_FIGURE, F("Be free of your imprisonment! This world calls for you. "
                                       "This world begs to be conquered!"));
}

} // namespace opening

} // namespace dialog
