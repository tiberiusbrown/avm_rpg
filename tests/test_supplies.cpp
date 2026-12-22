#include "jukebox.h"
#include "pause_menu.h"
#include "supplies_ui.h"
#include "shop_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                                           \
    do {                                                                                           \
        if(!(condition)) {                                                                         \
            fprintf(stderr, "FAIL %d: %s\n", __LINE__, #condition);                                \
            exit(1);                                                                               \
        }                                                                                          \
    } while(0)

// A few of each supply to work with.
static constexpr Supplies STOCK{{2, 1, 1, 1}};
// The same, carrying both drinks, which the list shows only while one is carried.
static constexpr Supplies CARRYING{{2, 1, 1, 1, 2, 2}};

static Party make_party() {
    Party party{};
    party.count = PARTY_CAPACITY;
    for(auto& member : party.members)
        member = party_new_member(NPC_ALDEN, MOVEMENT_STEP, ATTACK_STRIKE);
    return party;
}

static void supplies_model() {
    Supplies supplies = STOCK;
    Party party = make_party();
    auto invalid = (SUPPLY_ID)255;
    CHECK(!supply_valid(invalid) && supply_count(supplies, invalid) == 0);
    CHECK(!supplies_add(supplies, invalid, 1));
    CHECK(!supplies_add(supplies, SUPPLY_POTION, 255));
    CHECK(supplies_add(supplies, SUPPLY_POTION, 13));
    CHECK(!supplies_can_add(supplies, SUPPLY_POTION, 1));
    CHECK(!supplies_add(supplies, SUPPLY_POTION, 1));
    CHECK(supply_count(supplies, SUPPLY_POTION) == SUPPLY_LIMIT);
    CHECK(!supply_use(supplies, party, invalid, 0));
    CHECK(!supply_use(supplies, party, SUPPLY_POTION, SUPPLY_NO_TARGET));

    auto& first = party.members[0];
    auto& second = party.members[1];
    auto& third = party.members[2];
    auto& fourth = party.members[3];
    CHECK(!supply_use(supplies, party, SUPPLY_POTION, 0));
    first.hp = 0;
    CHECK(!supply_use(supplies, party, SUPPLY_POTION, 0));
    CHECK(supply_count(supplies, SUPPLY_POTION) == SUPPLY_LIMIT);
    first.hp = 1;
    CHECK(supply_use(supplies, party, SUPPLY_POTION, 0) && first.hp == 9);
    first.hp = party_max_hp(first) - 1;
    CHECK(supply_use(supplies, party, SUPPLY_POTION, 0) && first.hp == party_max_hp(first));

    first.hp = 1;
    second.hp = party_max_hp(second) - 1;
    third.hp = 0;
    CHECK(!supply_use(supplies, party, SUPPLY_ELIXIR, 0));
    CHECK(supply_use(supplies, party, SUPPLY_ELIXIR, SUPPLY_NO_TARGET));
    CHECK(first.hp == 5 && second.hp == party_max_hp(second) && !third.hp);
    CHECK(fourth.hp == party_max_hp(fourth));
    CHECK(supplies_add(supplies, SUPPLY_ELIXIR, 1));
    first.hp = party_max_hp(first);
    CHECK(!supply_use(supplies, party, SUPPLY_ELIXIR, SUPPLY_NO_TARGET));
    CHECK(supply_count(supplies, SUPPLY_ELIXIR) == 1);

    third.ap = 0;
    CHECK(!supply_use(supplies, party, SUPPLY_REVIVE, 0));
    CHECK(supply_use(supplies, party, SUPPLY_REVIVE, 2));
    CHECK(third.hp == 5 && third.ap == 0);
    third.hp = 0;
    for(unsigned attempt = 0; attempt < 20; ++attempt)
        CHECK(!supply_use(supplies, party, SUPPLY_REVIVE, 2));
    CHECK(supply_count(supplies, SUPPLY_REVIVE) == 0 && third.hp == 0);
    CHECK(!supply_use(supplies, party, SUPPLY_ETHER, 0));
    CHECK(supply_use(supplies, party, SUPPLY_ETHER, 2));
    CHECK(third.hp == 0 && third.ap == (party_max_ap(third) < 3 ? party_max_ap(third) : 3));
    CHECK(supplies_add(supplies, SUPPLY_ETHER, 1));
    third.ap = party_max_ap(third) - 1;
    CHECK(supply_use(supplies, party, SUPPLY_ETHER, 2));
    CHECK(third.hp == 0 && third.ap == party_max_ap(third));
}

static void equipment_supply_modifiers() {
    Supplies supplies = STOCK;
    Party party = make_party();
    auto& target = party.members[0];
    auto& cup = party.members[1];
    auto& vest = party.members[2];
    target.equipment[SLOT_ARMOR] = equipment_encode(ITEM_SOFT_BANDAGES);
    cup.equipment[SLOT_RELIC] = equipment_encode(ITEM_SHARED_CUP);
    vest.equipment[SLOT_ARMOR] = equipment_encode(ITEM_HOPPER_VEST);
    target.hp = 1;
    cup.hp = 2;
    vest.hp = 1;
    CHECK(supply_use(supplies, party, SUPPLY_POTION, 0));
    CHECK(target.hp == 11 && cup.hp == 3);
    CHECK(supply_use(supplies, party, SUPPLY_POTION, 1));
    CHECK(cup.hp == 11);
    CHECK(supply_use(supplies, party, SUPPLY_ELIXIR, SUPPLY_NO_TARGET));
    CHECK(target.hp == 12 && cup.hp == 12 && vest.hp == 6 && party_max_hp(vest) == 13);
}

static void recovery() {
    Party party = make_party();
    for(uint8_t i = 0; i < party.count; ++i) {
        auto& member = party.members[i];
        member.level = 4 + i;
        member.experience = i;
        CHECK(party_learn_perk(member, PERK_MOVEMENT));
        CHECK(party_learn_perk(member, PERK_ATTACK));
        member.hp = i;
        member.ap = 0;
    }
    Party expected = party;
    for(auto& member : expected.members) {
        member.hp = party_max_hp(member);
        member.ap = party_max_ap(member);
    }
    party_rest(party);
    CHECK(!memcmp(&party, &expected, sizeof(Party)));
    party_rest(party);
    CHECK(!memcmp(&party, &expected, sizeof(Party)));
}

// A drink adds to the current value, up to a ceiling above the maximum, and is for the living.
static void drinks() {
    Supplies supplies = STOCK;
    Party party = make_party();
    auto& first = party.members[0];
    auto& second = party.members[1];
    uint8_t hp = party_max_hp(first), ap = party_max_ap(first);
    CHECK(party_hp_ceiling(first) == hp + 3 && party_ap_ceiling(first) == ap + 1);

    // Two of each are carried, and the supplies are refused when none are.
    CHECK(!supply_use(supplies, party, SUPPLY_FORTIFYING, 0));
    CHECK(!supply_use(supplies, party, SUPPLY_CLEARBELL, 0));
    CHECK(supplies_add(supplies, SUPPLY_FORTIFYING, 2) &&
          supplies_add(supplies, SUPPLY_CLEARBELL, 2));
    CHECK(!supplies_can_add(supplies, SUPPLY_FORTIFYING, 1) &&
          !supplies_can_add(supplies, SUPPLY_CLEARBELL, 1));
    CHECK(!supplies_add(supplies, SUPPLY_FORTIFYING, 1) &&
          !supplies_add(supplies, SUPPLY_CLEARBELL, 1));
    CHECK(supply_count(supplies, SUPPLY_FORTIFYING) == 2 &&
          supply_count(supplies, SUPPLY_CLEARBELL) == 2);

    // The draught adds three, and stops three above the maximum, where it is refused and kept.
    CHECK(supply_use(supplies, party, SUPPLY_FORTIFYING, 0) && first.hp == hp + 3);
    CHECK(!supply_use(supplies, party, SUPPLY_FORTIFYING, 0) && first.hp == hp + 3);
    CHECK(supply_count(supplies, SUPPLY_FORTIFYING) == 1);
    CHECK(!supply_can_use(SUPPLY_FORTIFYING, party, 0));
    second.hp = hp - 5;
    CHECK(supply_can_use(SUPPLY_FORTIFYING, party, 1));
    CHECK(supply_use(supplies, party, SUPPLY_FORTIFYING, 1) && second.hp == hp - 2);
    CHECK(!supply_use(supplies, party, SUPPLY_FORTIFYING, 1) && second.hp == hp - 2);
    second.hp = hp - 1;
    CHECK(supplies_add(supplies, SUPPLY_FORTIFYING, 1));
    CHECK(supply_use(supplies, party, SUPPLY_FORTIFYING, 1) && second.hp == hp + 2);
    // The draught raises the HP of a member who is one short of the ceiling by one.
    second.hp = hp + 2;
    CHECK(supply_can_use(SUPPLY_FORTIFYING, party, 1));
    CHECK(supplies_add(supplies, SUPPLY_FORTIFYING, 1));
    CHECK(supply_use(supplies, party, SUPPLY_FORTIFYING, 1) && second.hp == hp + 3);

    // The tea adds one AP, and stops one above the maximum.
    CHECK(supply_use(supplies, party, SUPPLY_CLEARBELL, 0) && first.ap == ap + 1);
    CHECK(!supply_use(supplies, party, SUPPLY_CLEARBELL, 0) && first.ap == ap + 1);
    CHECK(supply_count(supplies, SUPPLY_CLEARBELL) == 1);
    second.ap = 0;
    CHECK(supply_use(supplies, party, SUPPLY_CLEARBELL, 1) && second.ap == 1);

    // Neither drink revives, and a drink is never drunk without a target.
    second.hp = 0;
    CHECK(!supply_can_use(SUPPLY_FORTIFYING, party, 1) &&
          !supply_can_use(SUPPLY_CLEARBELL, party, 1));
    CHECK(supplies_add(supplies, SUPPLY_FORTIFYING, 1) &&
          supplies_add(supplies, SUPPLY_CLEARBELL, 1));
    CHECK(!supply_use(supplies, party, SUPPLY_FORTIFYING, 1) && second.hp == 0);
    CHECK(!supply_use(supplies, party, SUPPLY_CLEARBELL, 1) && second.ap == 1);
    CHECK(!supply_use(supplies, party, SUPPLY_FORTIFYING, SUPPLY_NO_TARGET));
    CHECK(!supply_use(supplies, party, SUPPLY_CLEARBELL, party.count));
    CHECK(!supply_can_use(SUPPLY_FORTIFYING, party, 1) &&
          !supply_can_use(SUPPLY_CLEARBELL, party, 99));
}

// Surplus is ordinary current HP and AP: no recovery adds to it or takes it away.
static void surplus() {
    CHECK(recover(5, 10, 3) == 8 && recover(5, 10, 9) == 10 && recover(10, 10, 4) == 10);
    CHECK(recover(13, 10, 4) == 13 && recover(11, 10, 255) == 11 && recover(0, 0, 3) == 0);

    Supplies supplies = STOCK;
    supplies.quantity[SUPPLY_FORTIFYING] = 2;
    Party party = make_party();
    auto& member = party.members[0];
    uint8_t hp = party_max_hp(member), ap = party_max_ap(member);

    // A hero above the maximum is not healed, and is not lowered, by anything that heals.
    member.hp = hp + 3;
    member.ap = ap + 1;
    CHECK(!supply_can_use(SUPPLY_POTION, party, 0) && !supply_can_use(SUPPLY_ETHER, party, 0));
    CHECK(!supply_use(supplies, party, SUPPLY_ELIXIR, SUPPLY_NO_TARGET));
    CHECK(!supply_use(supplies, party, SUPPLY_POTION, 0) &&
          !supply_use(supplies, party, SUPPLY_ETHER, 0));
    party_rest(party);
    CHECK(member.hp == hp + 3 && member.ap == ap + 1);

    // Resting fills what is missing, and keeps a surplus of the other kind.
    member.hp = hp + 2;
    member.ap = 0;
    party_rest(party);
    CHECK(member.hp == hp + 2 && member.ap == ap);
    member.hp = 1;
    member.ap = ap + 1;
    party_rest(party);
    CHECK(member.hp == hp && member.ap == ap + 1);

    // The first point of damage after a drink comes out of the surplus: 18 of 15 is 17 of 15.
    member.hp = hp + 3;
    --member.hp;
    CHECK(member.hp == hp + 2 && !supply_can_use(SUPPLY_POTION, party, 0));
    CHECK(supply_can_use(SUPPLY_FORTIFYING, party, 0));
    // A Potion given to a member below the maximum stops at the maximum, never above it.
    member.hp = hp - 1;
    CHECK(supply_use(supplies, party, SUPPLY_POTION, 0) && member.hp == hp);
    // Revive stops at the maximum, as it always did.
    member.hp = 0;
    CHECK(supplies_add(supplies, SUPPLY_REVIVE, 1) &&
          supply_use(supplies, party, SUPPLY_REVIVE, 0));
    CHECK(member.hp == (hp < 5 ? hp : 5));
}

static void supplies_navigation() {
    for(uint8_t count = 1; count <= PARTY_CAPACITY; ++count) {
        for(uint8_t id = 0; id < SUPPLY_COUNT; ++id) {
            Supplies supplies = CARRYING;
            Party party = make_party();
            party.count = count;
            auto& member = party.members[count - 1];
            if(id == SUPPLY_REVIVE)
                member.hp = 0;
            else if(id == SUPPLY_ETHER)
                member.ap = 0;
            else if(id == SUPPLY_FORTIFYING || id == SUPPLY_CLEARBELL) {
                // Only the last member is below the limit.
                for(auto& other : party.members) {
                    other.hp = party_hp_ceiling(other);
                    other.ap = party_ap_ceiling(other);
                }
                member.hp = party_max_hp(member);
                member.ap = party_max_ap(member);
            } else
                member.hp = 1;

            Party before = party;
            SuppliesUi ui{};
            auto press = [&](uint8_t pressed) {
                return supplies_press(ui, supplies, party, pressed);
            };
            CHECK(ui.page == SUPPLIES_LIST && ui.supply == SUPPLY_POTION);
            for(uint8_t step = 0; step < id; ++step)
                CHECK(press(BTN_DOWN) == SUPPLIES_MOVE);
            CHECK(ui.supply == id && press(BTN_A) == SUPPLIES_OPEN && ui.page == SUPPLIES_DETAILS);
            CHECK(press(0) == SUPPLIES_NONE && ui.page == SUPPLIES_DETAILS);
            ui.lines = SUPPLIES_DETAIL_LINES + 1;
            CHECK(press(BTN_DOWN) == SUPPLIES_MOVE && ui.scroll == 1);
            CHECK(press(BTN_DOWN) == SUPPLIES_EDGE);
            CHECK(press(BTN_UP) == SUPPLIES_MOVE && !ui.scroll);
            uint8_t owned = supply_count(supplies, ui.supply);
            CHECK(press(BTN_A) == SUPPLIES_OPEN);
            if(id == SUPPLY_ELIXIR)
                CHECK(ui.page == SUPPLIES_CONFIRM && ui.target == SUPPLY_NO_TARGET);
            else {
                CHECK(ui.page == SUPPLIES_TARGET && ui.target == count - 1);
                CHECK(press(BTN_UP) == SUPPLIES_EDGE && ui.target == count - 1);
            }
            CHECK(press(0) == SUPPLIES_NONE);
            CHECK(press(BTN_B) == SUPPLIES_BACK && ui.page == SUPPLIES_DETAILS);
            CHECK(!memcmp(&before, &party, sizeof(Party)));
            CHECK(supply_count(supplies, ui.supply) == owned);
            CHECK(press(BTN_B) == SUPPLIES_BACK && ui.page == SUPPLIES_LIST && ui.supply == id);
            CHECK(press(BTN_A) == SUPPLIES_OPEN);
            supplies.quantity[id] = 0;
            CHECK(press(BTN_A) == SUPPLIES_EDGE && ui.page == SUPPLIES_DETAILS);
            CHECK(!strcmp(ui.feedback, "None remaining"));
            supplies.quantity[id] = owned;
            CHECK(press(BTN_A) == SUPPLIES_OPEN);
            CHECK(press(BTN_A) == SUPPLIES_APPLY);
            CHECK(supply_use(supplies, party, ui.supply, ui.target));
            CHECK(supply_count(supplies, ui.supply) == owned - 1);
        }
    }

    SuppliesUi ui{};
    Party party = make_party();
    CHECK(supplies_press(ui, STOCK, party, BTN_A) == SUPPLIES_OPEN);
    CHECK(supplies_press(ui, STOCK, party, BTN_A) == SUPPLIES_EDGE);
    CHECK(ui.page == SUPPLIES_DETAILS);
    CHECK(supplies_press(ui, STOCK, party, BTN_B) == SUPPLIES_BACK);
    CHECK(supplies_press(ui, STOCK, party, BTN_B) == SUPPLIES_CLOSE);

    Supplies sparse{{0, 1, 0, 1, 0, 1}};
    ui = {};
    supplies_settle(ui, sparse);
    CHECK(supplies_listed(sparse) == 3 && ui.supply == SUPPLY_ELIXIR && !ui.first);
    CHECK(supplies_at_row(sparse, 1) == SUPPLY_ETHER);
    CHECK(supplies_press(ui, sparse, party, BTN_DOWN) == SUPPLIES_MOVE && ui.supply == SUPPLY_ETHER);
    CHECK(supplies_press(ui, sparse, party, BTN_DOWN) == SUPPLIES_MOVE &&
          ui.supply == SUPPLY_CLEARBELL);
    CHECK(supplies_press(ui, sparse, party, BTN_DOWN) == SUPPLIES_MOVE && ui.supply == SUPPLY_ELIXIR);
    CHECK(supplies_press(ui, sparse, party, BTN_UP) == SUPPLIES_MOVE && ui.supply == SUPPLY_CLEARBELL);
    sparse.quantity[SUPPLY_CLEARBELL] = 0;
    supplies_settle(ui, sparse);
    CHECK(supplies_listed(sparse) == 2 && ui.supply == SUPPLY_ELIXIR && !ui.first);

    sparse = {{0, 0, 0, 1}};
    party.members[0].ap = 0;
    supplies_settle(ui, sparse);
    CHECK(ui.supply == SUPPLY_ETHER);
    CHECK(supply_use(sparse, party, ui.supply, 0));
    supplies_settle(ui, sparse);
    CHECK(!supplies_listed(sparse) && !ui.first);
    CHECK(supplies_press(ui, sparse, party, BTN_A) == SUPPLIES_NONE && ui.page == SUPPLIES_LIST);
    CHECK(supplies_press(ui, sparse, party, BTN_UP) == SUPPLIES_NONE);
    CHECK(supplies_press(ui, sparse, party, BTN_DOWN) == SUPPLIES_NONE);
    CHECK(supplies_press(ui, sparse, party, BTN_B) == SUPPLIES_CLOSE);
}

static void pause_navigation() {
    auto battle = pause_open(PAUSE_SUPPLIES, false, true, true);
    CHECK(battle.count == 4 && !battle.selected && !battle.first);
    CHECK(pause_item(battle, 2) == PAUSE_PASS && pause_item(battle, 3) == PAUSE_NEW_GAME);
    auto saved_battle = pause_open(PAUSE_LOAD, true, true, false);
    CHECK(saved_battle.count == 5 && pause_item(saved_battle, saved_battle.selected) == PAUSE_LOAD);
    CHECK(pause_item(saved_battle, 2) == PAUSE_PASS && pause_item(saved_battle, 3) == PAUSE_LOAD &&
          pause_item(saved_battle, 4) == PAUSE_NEW_GAME);
    auto indoors = pause_open(PAUSE_RESUME, false, false, false);
    CHECK(indoors.count == PAUSE_ROWS + 1);
    CHECK(pause_item(indoors, indoors.count - 3) == PAUSE_JUKEBOX);
    CHECK(pause_item(indoors, indoors.count - 2) == PAUSE_AUDIO);
    CHECK(pause_item(indoors, indoors.count - 1) == PAUSE_NEW_GAME);
    CHECK(pause_open(PAUSE_RESUME, true, false, false).count == PAUSE_ROWS + 2);
    CHECK(pause_open(PAUSE_RESUME, false, false, true).count == PAUSE_ROWS + 2);
    auto dungeon = pause_open(PAUSE_LOAD, true, false, false, 1u << PAUSE_SAVE);
    CHECK(dungeon.count == PAUSE_ROWS + 1 && pause_item(dungeon, dungeon.selected) == PAUSE_LOAD);

    auto outdoor = pause_open(PAUSE_RESUME, true, false, true);
    CHECK(outdoor.count == PAUSE_ROWS + 3);
    pause_move(outdoor, false);
    CHECK(outdoor.first == 3 && pause_item(outdoor, outdoor.selected) == PAUSE_NEW_GAME);
    CHECK(pause_item(outdoor, outdoor.selected - 1) == PAUSE_LOAD);
    pause_move(outdoor, true);
    CHECK(!outdoor.first && pause_item(outdoor, outdoor.selected) == PAUSE_RESUME);
    for(uint8_t row = 1; row < outdoor.count; ++row) {
        pause_move(outdoor, true);
        CHECK(outdoor.selected == row && row >= outdoor.first && row < outdoor.first + PAUSE_ROWS);
    }
    CHECK(outdoor.first == 3);
    for(uint8_t row = outdoor.count - 1; row; --row) {
        pause_move(outdoor, false);
        CHECK(outdoor.selected == row - 1 && outdoor.selected >= outdoor.first);
    }
    CHECK(!outdoor.first);
    auto reopened = pause_open(PAUSE_SUPPLIES, true, false, true);
    CHECK(!reopened.first && pause_item(reopened, reopened.selected) == PAUSE_SUPPLIES);
    CHECK(menu_opens_screen(MENU_SUPPLIES) && menu_opens_screen(MENU_MAP));
    CHECK(menu_opens_screen(MENU_JUKEBOX) && !menu_opens_screen(MENU_PASS));
}

static void jukebox_navigation() {
    // The cursor opens on the playing song, scrolled into view.
    for(uint8_t row = 0; row < MUSIC_COUNT; ++row) {
        auto view = jukebox_open((MUSIC_TRACK)row);
        CHECK(view.selected == row && row >= view.first && row < view.first + JUKEBOX_ROWS);
    }
    auto view = jukebox_open(MUSIC_COUNT);
    CHECK(!view.selected && !view.first);

    // Both ends wrap, and the list never scrolls past its last song.
    jukebox_move(view, false);
    CHECK(view.selected == MUSIC_COUNT - 1 && view.first == MUSIC_COUNT - JUKEBOX_ROWS);
    jukebox_move(view, true);
    CHECK(!view.selected && !view.first);
    for(uint8_t row = 1; row < MUSIC_COUNT; ++row) {
        jukebox_move(view, true);
        CHECK(view.selected == row && row >= view.first && row < view.first + JUKEBOX_ROWS);
        CHECK(view.first + JUKEBOX_ROWS <= MUSIC_COUNT);
    }
}

static void shop_transactions() {
    constexpr uint8_t prices[] = {12, 22, 30, 18, 14, 12};
    for(uint8_t i = 0; i < SUPPLY_COUNT; ++i) {
        auto item = (SUPPLY_ID)i;
        Supplies supplies = STOCK;
        Supplies expected = supplies;
        uint16_t gold = prices[i] * 2;
        CHECK(shop_price(item) == prices[i]);
        CHECK(shop_can_buy(gold, supplies, item) == SHOP_SUCCESS);
        CHECK(shop_buy(gold, supplies, item) == SHOP_SUCCESS);
        ++expected.quantity[i];
        CHECK(gold == prices[i] && !memcmp(&supplies, &expected, sizeof(supplies)));
        CHECK(shop_buy(gold, supplies, item) == SHOP_SUCCESS);
        ++expected.quantity[i];
        CHECK(gold == 0 && !memcmp(&supplies, &expected, sizeof(supplies)));
        CHECK(shop_buy(gold, supplies, item) == SHOP_NOT_ENOUGH_GOLD);
        CHECK(gold == 0 && !memcmp(&supplies, &expected, sizeof(supplies)));

        supplies.quantity[i] = supply_limit(item) - 1;
        expected.quantity[i] = supply_limit(item);
        gold = UINT16_MAX;
        CHECK(shop_buy(gold, supplies, item) == SHOP_SUCCESS);
        CHECK(gold == UINT16_MAX - prices[i] && !memcmp(&supplies, &expected, sizeof(supplies)));
        CHECK(shop_buy(gold, supplies, item) == SHOP_STACK_FULL);
        CHECK(gold == UINT16_MAX - prices[i] && !memcmp(&supplies, &expected, sizeof(supplies)));
        CHECK(shop_buy(gold, supplies, SUPPLY_COUNT) == SHOP_INVALID_ITEM);
        CHECK(shop_buy(gold, supplies, (SUPPLY_ID)255) == SHOP_INVALID_ITEM);
        CHECK(gold == UINT16_MAX - prices[i] && !memcmp(&supplies, &expected, sizeof(supplies)));
    }
}

static void shop_navigation() {
    ShopUi ui{};
    CHECK(ui.page == SHOP_LIST && ui.item == SUPPLY_POTION);
    CHECK(shop_press(ui, 0) == SHOP_NONE);
    CHECK(shop_press(ui, BTN_UP) == SHOP_MOVE && ui.item == SUPPLY_ETHER);
    CHECK(shop_press(ui, BTN_DOWN) == SHOP_MOVE && ui.item == SUPPLY_POTION);
    CHECK(shop_press(ui, BTN_DOWN) == SHOP_MOVE && ui.item == SUPPLY_ELIXIR);
    CHECK(shop_press(ui, BTN_A) == SHOP_OPEN && ui.page == SHOP_DETAILS && ui.scroll == 0);
    ui.lines = SUPPLIES_DETAIL_LINES + 1;
    CHECK(shop_press(ui, BTN_DOWN) == SHOP_MOVE && ui.scroll == 1);
    CHECK(shop_press(ui, BTN_DOWN) == SHOP_EDGE && ui.scroll == 1);
    CHECK(shop_press(ui, BTN_UP) == SHOP_MOVE && ui.scroll == 0);
    CHECK(shop_press(ui, BTN_B) == SHOP_BACK && ui.page == SHOP_LIST);
    CHECK(shop_press(ui, BTN_A) == SHOP_OPEN && ui.page == SHOP_DETAILS);
    CHECK(shop_press(ui, BTN_A) == SHOP_OPEN && ui.page == SHOP_CONFIRM);
    CHECK(shop_press(ui, BTN_DOWN) == SHOP_NONE);
    CHECK(shop_press(ui, BTN_A | BTN_B) == SHOP_BACK && ui.page == SHOP_DETAILS);
    CHECK(shop_press(ui, BTN_A) == SHOP_OPEN && ui.page == SHOP_CONFIRM);
    CHECK(shop_press(ui, 0) == SHOP_NONE);
    CHECK(shop_press(ui, BTN_A) == SHOP_PURCHASE);
    shop_feedback(ui, SHOP_NOT_ENOUGH_GOLD);
    CHECK(ui.page == SHOP_CONFIRM && !strcmp(ui.feedback, "Not enough gold"));
    shop_feedback(ui, SHOP_STACK_FULL);
    CHECK(ui.page == SHOP_CONFIRM && !strcmp(ui.feedback, "Already carrying 15"));
    ui.item = SUPPLY_FORTIFYING;
    shop_feedback(ui, SHOP_STACK_FULL);
    CHECK(!strcmp(ui.feedback, "Already carrying 2"));
    ui.item = SUPPLY_ELIXIR;
    shop_feedback(ui, SHOP_SUCCESS);
    CHECK(ui.page == SHOP_LIST && ui.item == SUPPLY_ELIXIR && !strcmp(ui.feedback, "Purchased!"));
    CHECK(shop_press(ui, BTN_B) == SHOP_CLOSE);
}

// A shop that stocks fewer supplies opens on its first and skips the rest.
static void shop_stock_navigation() {
    ShopUi ui{};
    shop_stock(ui, SHOP_STOCK_APOTHECARY);
    CHECK(ui.page == SHOP_LIST && ui.item == SUPPLY_POTION && ui.stock == SHOP_STOCK_APOTHECARY);
    CHECK(shop_press(ui, BTN_DOWN) == SHOP_MOVE && ui.item == SUPPLY_REVIVE);
    CHECK(shop_press(ui, BTN_DOWN) == SHOP_MOVE && ui.item == SUPPLY_POTION);
    CHECK(shop_press(ui, BTN_UP) == SHOP_MOVE && ui.item == SUPPLY_REVIVE);
    CHECK(shop_press(ui, BTN_UP) == SHOP_MOVE && ui.item == SUPPLY_POTION);
    CHECK(shop_press(ui, BTN_A) == SHOP_OPEN && ui.page == SHOP_DETAILS);

    // A stock of one supply leaves the cursor where it is, and the general stock sells all four.
    ShopUi single{};
    shop_stock(single, 1 << SUPPLY_ETHER);
    CHECK(single.item == SUPPLY_ETHER && shop_press(single, BTN_DOWN) == SHOP_MOVE &&
          single.item == SUPPLY_ETHER);
    ShopUi general{};
    shop_stock(general, SHOP_STOCK_GENERAL);
    CHECK(general.item == SUPPLY_POTION && general.stock == 0x0F);

    // The drinks are each sold on their own, and the stock bits follow the supply ids.
    ShopUi drink{};
    shop_stock(drink, SHOP_STOCK_APOTHECARY | SHOP_STOCK_FORTIFYING);
    CHECK(shop_press(drink, BTN_DOWN) == SHOP_MOVE && drink.item == SUPPLY_REVIVE);
    CHECK(shop_press(drink, BTN_DOWN) == SHOP_MOVE && drink.item == SUPPLY_FORTIFYING);
    CHECK(shop_press(drink, BTN_DOWN) == SHOP_MOVE && drink.item == SUPPLY_POTION);
    CHECK(shop_press(drink, BTN_UP) == SHOP_MOVE && drink.item == SUPPLY_FORTIFYING);
    ShopUi tea{};
    shop_stock(tea, SHOP_STOCK_WORKSHOP | SHOP_STOCK_CLEARBELL);
    CHECK(tea.item == SUPPLY_ETHER && shop_press(tea, BTN_DOWN) == SHOP_MOVE &&
          tea.item == SUPPLY_CLEARBELL);
    CHECK(shop_press(tea, BTN_DOWN) == SHOP_MOVE && tea.item == SUPPLY_ETHER);
}

int main() {
    shop_transactions();
    shop_navigation();
    shop_stock_navigation();
    supplies_model();
    equipment_supply_modifiers();
    drinks();
    surplus();
    recovery();
    supplies_navigation();
    pause_navigation();
    jukebox_navigation();
}
