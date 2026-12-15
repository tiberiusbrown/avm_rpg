#include "supplies_ui.h"

char const PROGMEM* supply_name(SUPPLY_ID id) {
    static char const PROGMEM* const PROGMEM NAMES[] = {
        F("Potion"),        F("Elixir"), F("Revive"), F("Ether"), F("Fortifying Draught"),
        F("Clearbell Tea"),
    };
    return NAMES[id];
}

char const PROGMEM* supply_description(SUPPLY_ID id) {
    static char const PROGMEM* const PROGMEM DESCRIPTIONS[] = {
        F("Restore up to 8 HP to one conscious party member."),
        F("Restore up to 4 HP to each conscious party member."),
        F("Restore an incapacitated party member to 5 HP, up to their maximum."),
        F("Restore up to 3 AP to one party member, even at 0 HP."),
        F("Add 3 HP to a conscious member, up to 3 above their maximum. Damage takes it first."),
        F("Add 1 AP to a conscious member, up to 1 above their maximum. Spending uses it."),
    };
    return DESCRIPTIONS[id];
}

static bool listed(Supplies const& supplies, SUPPLY_ID id) {
    return !supply_is_drink(id) || supplies.quantity[id];
}

uint8_t supplies_listed(Supplies const& supplies) {
    uint8_t rows = 0;
    for(uint8_t id = 0; id < SUPPLY_COUNT; ++id)
        rows += listed(supplies, (SUPPLY_ID)id);
    return rows;
}

SUPPLY_ID supplies_at_row(Supplies const& supplies, uint8_t row) {
    for(uint8_t id = 0; id < SUPPLY_COUNT; ++id)
        if(listed(supplies, (SUPPLY_ID)id) && !row--)
            return (SUPPLY_ID)id;
    return SUPPLY_POTION;
}

static uint8_t row_of(Supplies const& supplies, SUPPLY_ID supply) {
    uint8_t row = 0;
    for(uint8_t id = 0; id < supply; ++id)
        row += listed(supplies, (SUPPLY_ID)id);
    return row;
}

// Keeps the selected row inside the four that show.
static void scroll_to(SuppliesUi& ui, Supplies const& supplies) {
    uint8_t row = row_of(supplies, ui.supply);
    if(row < ui.first)
        ui.first = row;
    else if(row >= ui.first + SUPPLIES_ROWS)
        ui.first = row - SUPPLIES_ROWS + 1;
}

void supplies_settle(SuppliesUi& ui, Supplies const& supplies) {
    if(!listed(supplies, ui.supply))
        ui.supply = SUPPLY_POTION;
    uint8_t rows = supplies_listed(supplies);
    if(ui.first + SUPPLIES_ROWS > rows)
        ui.first = rows > SUPPLIES_ROWS ? rows - SUPPLIES_ROWS : 0;
    scroll_to(ui, supplies);
}

SUPPLIES_EVENT supplies_press(SuppliesUi& ui, Supplies const& supplies, Party const& party,
                              uint8_t pressed) {
    if(!pressed)
        return SUPPLIES_NONE;
    if(pressed & BTN_B) {
        ui.feedback = nullptr;
        if(ui.page == SUPPLIES_LIST)
            return SUPPLIES_CLOSE;
        ui.page = ui.page == SUPPLIES_DETAILS ? SUPPLIES_LIST : SUPPLIES_DETAILS;
        return SUPPLIES_BACK;
    }

    bool down = pressed & BTN_DOWN;
    if(pressed & (BTN_UP | BTN_DOWN)) {
        switch(ui.page) {
            case SUPPLIES_LIST:
                // The list skips a drink that is not carried.
                do
                    ui.supply =
                        (SUPPLY_ID)((ui.supply + (down ? 1 : SUPPLY_COUNT - 1)) % SUPPLY_COUNT);
                while(!listed(supplies, ui.supply));
                scroll_to(ui, supplies);
                ui.feedback = nullptr;
                return SUPPLIES_MOVE;
            case SUPPLIES_DETAILS:
                if(down && ui.scroll + SUPPLIES_DETAIL_LINES < ui.lines)
                    ++ui.scroll;
                else if(!down && ui.scroll)
                    --ui.scroll;
                else
                    return SUPPLIES_EDGE;
                return SUPPLIES_MOVE;
            case SUPPLIES_TARGET: {
                int16_t step = down ? 1 : -1;
                for(int16_t i = ui.target + step; i >= 0 && i < party.count; i += step) {
                    if(supply_can_use(ui.supply, party, (uint8_t)i)) {
                        ui.target = (uint8_t)i;
                        return SUPPLIES_MOVE;
                    }
                }
                return SUPPLIES_EDGE;
            }
            default:
                return SUPPLIES_NONE;
        }
    }
    if(!(pressed & BTN_A))
        return SUPPLIES_NONE;

    switch(ui.page) {
        case SUPPLIES_LIST:
            ui.page = SUPPLIES_DETAILS;
            ui.scroll = 0;
            ui.feedback = nullptr;
            return SUPPLIES_OPEN;
        case SUPPLIES_DETAILS:
            if(!supply_count(supplies, ui.supply)) {
                ui.feedback = F("None remaining");
            } else if(ui.supply == SUPPLY_ELIXIR) {
                if(supply_can_use(ui.supply, party, SUPPLY_NO_TARGET)) {
                    ui.page = SUPPLIES_CONFIRM;
                    ui.target = SUPPLY_NO_TARGET;
                    return SUPPLIES_OPEN;
                }
                ui.feedback = F("No healing needed");
            } else {
                for(uint8_t i = 0; i < party.count; ++i) {
                    if(supply_can_use(ui.supply, party, i)) {
                        ui.page = SUPPLIES_TARGET;
                        ui.target = i;
                        return SUPPLIES_OPEN;
                    }
                }
                ui.feedback = ui.supply == SUPPLY_ETHER        ? F("AP already full")
                              : ui.supply == SUPPLY_FORTIFYING ? F("HP at the limit")
                              : ui.supply == SUPPLY_CLEARBELL  ? F("AP at the limit")
                                                               : F("No valid target");
            }
            return SUPPLIES_EDGE;
        default:
            return SUPPLIES_APPLY;
    }
}
