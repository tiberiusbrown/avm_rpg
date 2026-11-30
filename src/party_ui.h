#ifndef PARTY_UI_H
#define PARTY_UI_H

#include "rpg.h"
#include "equipment.h"
#include "text_wrap.h"

// The Party screen is one state machine with a page for each screen. A press moves one level down
// with A, one level up with B, or within the page with the D-pad. The state is transient: it lives
// in the screen's frame and is never saved. Pressing a button reads the party but never changes it.
enum PARTY_PAGE : uint8_t {
    PARTY_PAGE_OVERVIEW,        // the member's header and the categories
    PARTY_PAGE_SPECIALS,        // the member's available specials
    PARTY_PAGE_SPECIAL_DETAILS, // one special's cost, range, and effect
    PARTY_PAGE_PERKS,           // the perk index: two tracks, equipment perks, and learning
    PARTY_PAGE_PERK_LIST,       // a movement or attack track, or the equipment perks
    PARTY_PAGE_PERK_CHOICE,     // the next rank of each track, for learning
    PARTY_PAGE_PERK_DETAILS,    // one perk or rank, reached from PERK_LIST or PERK_CHOICE
    PARTY_PAGE_PERK_CONFIRM,
    PARTY_PAGE_EQUIPMENT,    // the weapon, armor and relic slots
    PARTY_PAGE_ITEM_LIST,    // the owned items of one slot
    PARTY_PAGE_ITEM_DETAILS, // one item
    PARTY_PAGE_DISMISS,      // confirming that a companion leaves the party
    PARTY_PAGE_COUNT,
};

// What a press asks the screen to do. The screen plays the matching sound and closes on CLOSE.
enum PARTY_EVENT : uint8_t {
    PARTY_EVENT_NONE,
    PARTY_EVENT_TICK,   // the highlight moved, or a description scrolled
    PARTY_EVENT_SELECT, // a page opened
    PARTY_EVENT_CANCEL, // a page closed to the page above it
    PARTY_EVENT_EDGE,   // nothing moved, because the list or description has no further entry
    PARTY_EVENT_LEARN,  // the controller commits the confirmed choice
    PARTY_EVENT_EQUIP,
    PARTY_EVENT_UNEQUIP,
    PARTY_EVENT_DISMISS, // the controller removes the confirmed member
    PARTY_EVENT_CLOSE,   // the Party panel closes
};

// The overview's categories, in order. Dismiss is offered only for a member who can leave the
// party, so the traveler has the others alone.
enum PARTY_CATEGORY : uint8_t {
    CATEGORY_SPECIALS,
    CATEGORY_PERKS,
    CATEGORY_EQUIPMENT,
    CATEGORY_DISMISS,
    CATEGORY_COUNT
};

// The rows of the perk index. The first three open lists, and the last opens the choice screen.
enum PARTY_PERK_ROW : uint8_t {
    PERK_ROW_MOVEMENT,
    PERK_ROW_ATTACK,
    PERK_ROW_EQUIPMENT,
    PERK_ROW_CHOICE,
    PERK_ROW_COUNT
};

// A description is wrapped to this many pixels and shown a few lines at a time. The longest
// description is PARTY_TEXT_LINES lines, and native tests check the shipped descriptions.
inline constexpr uint8_t PARTY_TEXT_WIDTH = 110;
inline constexpr uint8_t PARTY_TEXT_ROWS = 4;
inline constexpr uint8_t PARTY_TEXT_LINES = 8;

// Equipment perk codes are PERK_EQUIPMENT plus the granting item's ID.
inline constexpr uint8_t PARTY_PERK_TRACK_COUNT = PERK_TRACK_COUNT;
inline constexpr uint8_t PERK_EQUIPMENT = PARTY_PERK_TRACK_COUNT * PERK_TRACK_RANKS;

constexpr uint8_t party_perk_code(uint8_t track, uint8_t rank) {
    return (uint8_t)(track * PERK_TRACK_RANKS + rank);
}

// The track of a rank code, or PARTY_NO_TRACK for an equipment effect.
inline constexpr uint8_t PARTY_NO_TRACK = 0xff;

struct PartyUi {
    PARTY_PAGE page;
    PARTY_PAGE back; // the page B returns to from a perk details page
    uint8_t member;  // the member shown, below party.count
    uint8_t entry;   // the perk, item, or special that a detail page shows
    uint8_t scroll;  // the first visible description line of a detail page
    uint8_t line_count;
    enum EQUIPMENT_FEEDBACK : uint8_t { NO_FEEDBACK, EQUIPPED, TRANSFERRED, UNEQUIPPED };
    EQUIPMENT_FEEDBACK equipment_feedback;
    bool perk_learned; // feedback on returning to the choice page
    // The highlighted entry of each page. A page keeps its highlight while a page above it is
    // open, so B returns to the same entry.
    uint8_t selection[PARTY_PAGE_COUNT];
    uint8_t starts[PARTY_TEXT_LINES + 1]; // line starts of the wrapped description
};

// Opens the Party on the overview of the first member with every highlight at its first entry.
void party_ui_open(PartyUi& ui);
// Applies the buttons that became pressed this frame. `party` is read but never changed.
PARTY_EVENT party_ui_press(PartyUi& ui, Party const& party, uint8_t pressed);

// Whether a page shows a wrapped description, not a list.
constexpr bool party_ui_describes(PARTY_PAGE page) {
    return page == PARTY_PAGE_SPECIAL_DETAILS || page == PARTY_PAGE_PERK_DETAILS ||
           page == PARTY_PAGE_ITEM_DETAILS;
}

// The entries of the current list page, or 0 for a page with no list.
uint8_t party_ui_entries(PartyUi const& ui, Party const& party);
// The starting specials a member has. Each member has one, from its attack class.
uint8_t party_special_count(PartyMember const& member);
// The track selected for inspection or confirmation.
PERK_TRACK_KIND party_ui_choice_track(PartyUi const& ui);
void party_ui_perk_learned(PartyUi& ui);
// Returns to the overview after the shown member left the party, which `party` no longer holds.
void party_ui_member_dismissed(PartyUi& ui, Party const& party);

enum PARTY_PERK_STATUS : uint8_t {
    PERK_STATUS_FUTURE, PERK_STATUS_LOCKED, PERK_STATUS_LEARNABLE, PERK_STATUS_EARNED
};
PARTY_PERK_STATUS party_perk_status(PartyMember const& member, PERK_TRACK_KIND track, uint8_t rank);

// The perk code of row `index` of a perk list or learning.
uint8_t party_ui_row_perk(PartyUi const& ui, Party const& party, uint8_t index);
// The description of a detail page, or null for any other page.
char const PROGMEM* party_ui_text(PartyUi const& ui, Party const& party);

// Wraps the description of the open detail page. Call it after a press changes the page to a detail
// page, so the scroll limits and the drawn lines are known. Other pages get no lines.
template <typename RangeWidth>
void party_ui_layout(PartyUi& ui, Party const& party, RangeWidth range_width) {
    char const PROGMEM* text = party_ui_text(ui, party);
    ui.line_count =
        text ? text_wrap(text, PARTY_TEXT_WIDTH, range_width, ui.starts, PARTY_TEXT_LINES) : 0;
}

char const PROGMEM* party_member_name(PartyMember const& member);

// Class names and the starting special's name and description, from the battle's definitions.
char const PROGMEM* party_movement_name(uint8_t movement);
char const PROGMEM* party_attack_name(uint8_t attack);
char const PROGMEM* party_special_name(uint8_t attack, uint8_t entry = 0);
char const PROGMEM* party_special_text(uint8_t attack, uint8_t entry = 0);

// Perk codes. An equipment perk has no track.
char const PROGMEM* party_perk_name(uint8_t code);
char const PROGMEM* party_perk_text(uint8_t code);
char const PROGMEM* party_perk_source(uint8_t code);
uint8_t party_perk_track(uint8_t code);
char const PROGMEM* party_track_name(uint8_t track);

// Row zero is the unequip action. The remaining rows are owned items in catalog order.
ITEM_ID party_ui_row_item(PartyUi const& ui, uint8_t row);
constexpr EQUIPMENT_SLOT party_ui_slot(PartyUi const& ui) {
    return (EQUIPMENT_SLOT)ui.selection[PARTY_PAGE_EQUIPMENT];
}
char const PROGMEM* party_slot_name(uint8_t slot);
char const PROGMEM* party_equipped(PartyMember const& member, uint8_t slot);

#endif
