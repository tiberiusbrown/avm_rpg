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

namespace bram {

DIALOG_BEAT void blocked();
DIALOG_BEAT void rat_reply();

} // namespace bram

namespace giant_rat {

DIALOG_BEAT void greeting();
DIALOG_BEAT bool plea();
DIALOG_BEAT void thanks();
DIALOG_BEAT void refusal();
DIALOG_BEAT void waiting();
DIALOG_BEAT void sighting();
DIALOG_BEAT void party_hint();
DIALOG_BEAT void report();

} // namespace giant_rat

namespace go_home {

DIALOG_BEAT void waking();
DIALOG_BEAT void which_way();
DIALOG_BEAT void journal_hint();
DIALOG_BEAT void boulders();

} // namespace go_home

namespace opening {

DIALOG_BEAT void hour();
DIALOG_BEAT void come_forth();
DIALOG_BEAT void be_free();

} // namespace opening

} // namespace dialog
