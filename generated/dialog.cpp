// Generated from assets/dialog by tools/compile_dialog.py; do not edit.
#include "dialog.h"

#include "rpg.h"

namespace dialog {

namespace abandoned_house {

void stuck() {
    ::dialog_show(NPC_ALDEN, F("It won't budge from this side. Long scratches run across the "
                               "floor beside it...."));
}

} // namespace abandoned_house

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
                                     "my home... bigger than anything I've ever seen! Please get "
                                     "rid of it?"));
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
    ::dialog_show(NPC_ELIZA, F("I hope you didn't get too scratched up in the fight. Here, take "
                               "this potion, just in case."));
}

void supplies_hint() {
    ::dialog_show(NPC_NONE, F("Press B to access the Supplies menu, where you can use potions "
                              "and other items to restore your party."));
}

void grateful() {
    ::dialog_show(NPC_ELIZA, F("Thank you again, Alden. My home is quiet at last, and I can tend "
                               "my garden in peace."));
    ::dialog_show(NPC_ELIZA, F("If you're ever worn out, Corwin lets rooms at the inn. Don't "
                               "push yourself too hard."));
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

namespace inn {

bool offer() {
    ::dialog_show(NPC_CORWIN, F("Welcome to the inn, traveler."));
    return ::dialog_ask(NPC_CORWIN, F("A room for the night is 10 gold. Would you like one?"));
}

void directions() {
    ::dialog_show(NPC_CORWIN, F("Thank you kindly. Yours is the only free room: the last one "
                                "down the hall, at the east end."));
}

void declined() {
    ::dialog_show(NPC_CORWIN, F("Another time, then. The fire's warm whenever you want it."));
}

void short_of_gold() {
    ::dialog_show(NPC_CORWIN, F("I'm afraid that isn't quite enough. A room is 10 gold."));
}

void reserved() {
    ::dialog_show(NPC_CORWIN, F("Your room is waiting: the last one down the hall, at the east "
                                "end. Get some rest."));
}

void unpaid() {
    ::dialog_show(NPC_ALDEN, F("I should pay Corwin for a room before I use a bed here."));
}

void taken() {
    ::dialog_show(NPC_ALDEN, F("Someone else is staying here. I'd better leave their bed alone."));
}

void rested() {
    ::dialog_show(NPC_ALDEN, F("Ahh... that's much better. We're all rested up."));
}

void isolde() {
    ::dialog_show(NPC_ISOLDE, F("I only meant to stay one night. Then the bridge closed, and "
                                "here I still am."));
}

void fenn() {
    ::dialog_show(NPC_FENN, F("I can't settle. I walked all day to get here, and my feet haven't "
                              "heard that we've stopped."));
}

void odile() {
    ::dialog_show(NPC_ODILE, F("I came to study old writing. My books speak of a shrine to the "
                               "study of magic somewhere near this village."));
    ::dialog_show(NPC_ODILE, F("If its inscriptions survive, I doubt ordinary light would show "
                               "them."));
}

} // namespace inn

namespace inscription_shrine {

void lantern() {
    ::dialog_show(NPC_ALDEN, F("An old lantern.... Where its pale light falls, marks appear on "
                               "the stones!"));
}

} // namespace inscription_shrine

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

namespace shop {

void welcome() {
    ::dialog_show(NPC_MAREN, F("Welcome in! Potions, elixirs and the like. Have a look."));
}

} // namespace shop

namespace village {

void tilda() {
    ::dialog_show(NPC_TILDA, F("Another beautiful day!"));
    ::dialog_show(NPC_TILDA, F("I could stand out here all afternoon, watching the clouds go "
                               "over."));
}

void rook() {
    ::dialog_show(NPC_ROOK, F("The other night I could have sworn I saw a bat the size of a dog."));
    ::dialog_show(NPC_ROOK, F("It went flapping over the rooftops, and I haven't slept right "
                              "since."));
}

void willa() {
    ::dialog_show(NPC_WILLA, F("Someone keeps the torches by that old mine burning, and it "
                               "certainly isn't me."));
}

void hamlin() {
    ::dialog_show(NPC_HAMLIN, F("The river's running high. With nobody allowed over the bridge, "
                                "the fish have the far bank all to themselves."));
}

void petra() {
    ::dialog_show(NPC_PETRA, F("Nobody has lived in that old house for years."));
    ::dialog_show(NPC_PETRA, F("Still, some nights I hear something heavy scraping across its "
                               "floor."));
}

} // namespace village

} // namespace dialog
