// Generated from assets/dialog by tools/compile_dialog.py; do not edit.
#pragma once
#include <stdint.h>

// Each function shows the boxes of one beat in order, and blocks until the player has read
// them. A beat that ends in a yes or no question returns the answer, and one that ends in
// options returns the choice.

// On the guest a beat is inlined into its caller, so it adds no call to the stack.
#ifdef RPG_AVM
#define DIALOG_BEAT __attribute__((always_inline))
#else
#define DIALOG_BEAT
#endif

namespace dialog {

namespace abandoned_house {

DIALOG_BEAT void stuck();

} // namespace abandoned_house

namespace bram {

DIALOG_BEAT void blocked();
DIALOG_BEAT void rat_reply();

} // namespace bram

namespace giant_rat {

DIALOG_BEAT void greeting();
DIALOG_BEAT void plea();
DIALOG_BEAT void thanks();
DIALOG_BEAT void waiting();
DIALOG_BEAT void sighting();
DIALOG_BEAT void party_hint();
DIALOG_BEAT void report();
DIALOG_BEAT void advice();
DIALOG_BEAT void supplies_hint();
DIALOG_BEAT void grateful();

} // namespace giant_rat

namespace go_home {

DIALOG_BEAT void waking();
DIALOG_BEAT void which_way();
DIALOG_BEAT void journal_hint();
DIALOG_BEAT void boulders();

} // namespace go_home

namespace inn {

DIALOG_BEAT bool offer();
DIALOG_BEAT void directions();
DIALOG_BEAT void declined();
DIALOG_BEAT void short_of_gold();
DIALOG_BEAT void reserved();
DIALOG_BEAT void unpaid();
DIALOG_BEAT void taken();
DIALOG_BEAT void rested();
DIALOG_BEAT void isolde();
DIALOG_BEAT void isolde_open();
DIALOG_BEAT void fenn();
DIALOG_BEAT void odile();

} // namespace inn

namespace inscription_shrine {

DIALOG_BEAT void lantern();

} // namespace inscription_shrine

namespace missing_watchman {

DIALOG_BEAT void send();
DIALOG_BEAT void bridge_open();
DIALOG_BEAT void waiting();
DIALOG_BEAT void found();
DIALOG_BEAT void found_clear();
DIALOG_BEAT void still_there();
DIALOG_BEAT void cleared();
DIALOG_BEAT void cleared_unmet();
DIALOG_BEAT void lead();
DIALOG_BEAT void walking();
DIALOG_BEAT void ruins();
DIALOG_BEAT void at_bridge();
DIALOG_BEAT void report();
DIALOG_BEAT void report_leave();
DIALOG_BEAT void home();
DIALOG_BEAT bool offer();
DIALOG_BEAT void join();
DIALOG_BEAT void decline();
DIALOG_BEAT void farewell();
DIALOG_BEAT void rest();
DIALOG_BEAT void rested();

} // namespace missing_watchman

namespace opening {

DIALOG_BEAT void hour();
DIALOG_BEAT void come_forth();
DIALOG_BEAT void be_free();

} // namespace opening

namespace shop {

DIALOG_BEAT void welcome();

} // namespace shop

namespace trouble_close_to_home {

DIALOG_BEAT void report_rat();
DIALOG_BEAT void waiting();
DIALOG_BEAT void marking();
DIALOG_BEAT void report();

} // namespace trouble_close_to_home

namespace village {

DIALOG_BEAT void tilda();
DIALOG_BEAT void rook();
DIALOG_BEAT void rook_hunt();
DIALOG_BEAT void rook_relieved();
DIALOG_BEAT void willa();
DIALOG_BEAT void willa_creatures();
DIALOG_BEAT void hamlin();
DIALOG_BEAT void hamlin_open();
DIALOG_BEAT void petra();

} // namespace village

} // namespace dialog
