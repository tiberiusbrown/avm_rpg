#include "cutscene.h"
#include "encounter.h"
#include "hazard.h"
#ifdef RPG_ENABLE_DEBUG_START
#include "logic/debug_start.h"
#endif
#include "rpg.h"
#include "save_areas.h"
#include "battle_cursor.h"
#include "journal.h"
#include "class_choice.h"
#include "music_catalog.h"
#include "party_ui.h"
#include "pause_menu.h"
#include "jukebox.h"
#include "supplies_ui.h"
#include "shop_ui.h"
#include "quest.h"
#include "sfx.h"
#include "soundscape.h"
#include "title.h"
#include "world_map.h"
#include "world_assets.h"

#include <avm.h>

__attribute__((noinline)) void pre_title_screen() {
    input_sync();
    render_pre_title(0);
    avm_display(false);
    for(;;) {
        input_wait_frame();
        uint8_t pressed = input_pressed();
        if(pressed & BTN_A)
            break;
        if(pressed & BTN_B) {
            game.options.disabled ^= 1;
            render_pre_title(0);
            avm_display(false);
        }
    }

    for(uint8_t step = 1; step <= PRE_TITLE_MOVE_STEPS; ++step) {
        input_wait_frame();
        render_pre_title(step);
        avm_display(false);
    }
    for(uint8_t fade = FADE_STEPS; --fade;) {
        input_wait_frame();
        render_title(0, fade);
        avm_display(false);
    }
}

// A or B continues the saved game when there is one, and starts a new game otherwise.
__attribute__((noinline)) void title_screen() {
    uint16_t ticks = 0;
    input_sync();

    for(;;) {
        input_wait_frame();
        render_title(ticks);
        // The picture stays in the buffer; the next frame draws over all of it.
        avm_display(false);
        ticks = (uint16_t)(ticks + 1 == TITLE_CYCLE ? 0 : ticks + 1);

        if(input_pressed() & (BTN_A | BTN_B))
            break;
    }

    fade_to_black();

#ifdef RPG_ENABLE_DEBUG_START
    // A debug start takes the place of the saved game; see logic/debug_start.h.
    if constexpr(DEBUG_START != DEBUG_START_NONE) {
        debug_start(DEBUG_START);
        return;
    }
#endif

    // A load that fails prepares a new game itself.
    if(save_exists)
        game_load();
    else
        game_start();
}

// The Party panel is one loop over its pages, so a press changes the page without replaying the
// slide. Only a change to the picture is drawn and presented. The panel closes from the overview
// with B, and every other page returns to the page above it.
__attribute__((noinline)) void party_screen() {
    PartyUi ui;
    party_ui_open(ui);
    int16_t revealed = 0;
    bool closing = false;
    bool redraw = true;
    input_sync();

    for(;;) {
        input_wait_frame();
        int16_t pixel = cursor_pixel(revealed);
        revealed = cursor_ease(revealed, closing ? 0 : cursor_subpixel(PARTY_WIDTH));
        if(redraw || cursor_pixel(revealed) != pixel) {
            render_party((uint8_t)cursor_pixel(revealed), closing, ui);
            // A waiting page keeps its frame in RAM, as the title and battle do.
            avm_display(false);
            redraw = false;
        }
        if(closing) {
            if(!revealed)
                return;
            continue;
        }
        uint8_t pressed = input_menu_pressed();
        if(!pressed)
            continue;

        PARTY_PAGE before = ui.page;
        switch(party_ui_press(ui, game.party, pressed)) {
            case PARTY_EVENT_NONE:
                continue;
            case PARTY_EVENT_EDGE:
                if(!input_menu_repeated())
                    sfx_play(SFX_CURSOR_EDGE);
                continue;
            case PARTY_EVENT_TICK:
                sfx_menu_tick();
                break;
            case PARTY_EVENT_SELECT:
                sfx_play(SFX_SELECT);
                break;
            case PARTY_EVENT_CANCEL:
                sfx_play(SFX_CANCEL);
                break;
            case PARTY_EVENT_LEARN:
                if(!party_learn_perk(game.party.members[ui.member], party_ui_choice_track(ui))) {
                    sfx_play(SFX_CURSOR_EDGE);
                    continue;
                }
                party_ui_perk_learned(ui);
                sfx_play(SFX_SELECT);
                break;
            case PARTY_EVENT_EQUIP: {
                ITEM_ID item = (ITEM_ID)ui.entry;
                uint8_t wearer = equipment_wearer(item);
                if(!equipment_equip(ui.member, item)) {
                    sfx_play(SFX_CURSOR_EDGE);
                    continue;
                }
                ui.equipment_feedback = wearer == PARTY_CAPACITY ? PartyUi::EQUIPPED
                                                                : PartyUi::TRANSFERRED;
                sfx_play(SFX_SELECT);
                break;
            }
            case PARTY_EVENT_UNEQUIP:
                if(!equipment_unequip(ui.member, party_ui_slot(ui))) {
                    sfx_play(SFX_CURSOR_EDGE);
                    continue;
                }
                ui.equipment_feedback = PartyUi::UNEQUIPPED;
                sfx_play(SFX_SELECT);
                break;
            case PARTY_EVENT_DISMISS:
                if(!party_dismiss(ui.member)) {
                    sfx_play(SFX_CURSOR_EDGE);
                    continue;
                }
                party_ui_member_dismissed(ui, game.party);
                sfx_play(SFX_SELECT);
                break;
            case PARTY_EVENT_CLOSE:
                sfx_play(SFX_CANCEL);
                closing = true;
                break;
        }
        redraw = true;
        // A detail page needs its description measured before the scroll limits apply.
        if(ui.page != before && party_ui_describes(ui.page))
            party_layout(ui);
    }
}

RPG_NOINLINE static void supplies_screen() {
    SuppliesUi ui{};
    supplies_settle(ui, game.supplies);
    int16_t revealed = 0;
    bool closing = false;
    bool redraw = true;
    input_sync();

    for(;;) {
        input_wait_frame();
        int16_t pixel = cursor_pixel(revealed);
        revealed = cursor_ease(revealed, closing ? 0 : cursor_subpixel(SUPPLIES_WIDTH));
        if(redraw || cursor_pixel(revealed) != pixel) {
            render_supplies((uint8_t)cursor_pixel(revealed), closing, ui);
            avm_display(false);
            redraw = false;
        }
        if(closing) {
            if(!revealed)
                return;
            continue;
        }

        auto previous_feedback = ui.feedback;
        switch(supplies_press(ui, game.supplies, game.party, input_menu_pressed())) {
            case SUPPLIES_NONE:
                continue;
            case SUPPLIES_EDGE:
                if(!input_menu_repeated())
                    sfx_play(SFX_CURSOR_EDGE);
                redraw = ui.feedback != previous_feedback;
                continue;
            case SUPPLIES_MOVE:
                sfx_menu_tick();
                break;
            case SUPPLIES_OPEN:
                if(ui.page == SUPPLIES_DETAILS)
                    supplies_layout(ui);
                sfx_play(SFX_SELECT);
                break;
            case SUPPLIES_CLOSE:
                closing = true;
                [[fallthrough]];
            case SUPPLIES_BACK:
                sfx_play(SFX_CANCEL);
                break;
            case SUPPLIES_APPLY:
                if(!supply_use(game.supplies, game.party, ui.supply, ui.target)) {
                    sfx_play(SFX_CURSOR_EDGE);
                    continue;
                }
                ui.page = SUPPLIES_LIST;
                supplies_settle(ui, game.supplies);
                ui.feedback = F("Used");
                sfx_play(SFX_SELECT);
                break;
        }
        redraw = true;
    }
}

RPG_NOINLINE static void shop_screen(uint8_t stock) {
    ShopUi ui{};
    shop_stock(ui, stock);
    int16_t revealed = 0;
    bool closing = false;
    bool redraw = true;
    input_sync();

    for(;;) {
        input_wait_frame();
        int16_t pixel = cursor_pixel(revealed);
        revealed = cursor_ease(revealed, closing ? 0 : cursor_subpixel(SUPPLIES_WIDTH));
        if(redraw || cursor_pixel(revealed) != pixel) {
            render_shop((uint8_t)cursor_pixel(revealed), closing, ui);
            avm_display(false);
            redraw = false;
        }
        if(closing) {
            if(!revealed)
                return;
            continue;
        }

        switch(shop_press(ui, input_menu_pressed())) {
            case SHOP_NONE:
                continue;
            case SHOP_EDGE:
                if(!input_menu_repeated())
                    sfx_play(SFX_CURSOR_EDGE);
                continue;
            case SHOP_MOVE:
                sfx_menu_tick();
                break;
            case SHOP_OPEN:
                if(ui.page == SHOP_DETAILS)
                    shop_layout(ui);
                sfx_play(SFX_SELECT);
                break;
            case SHOP_CLOSE:
                closing = true;
                [[fallthrough]];
            case SHOP_BACK:
                sfx_play(SFX_CANCEL);
                break;
            case SHOP_PURCHASE: {
                auto previous_feedback = ui.feedback;
                SHOP_RESULT result = shop_buy(game.gold, game.supplies, ui.item);
                shop_feedback(ui, result);
                sfx_play(result == SHOP_SUCCESS ? SFX_SELECT : SFX_CURSOR_EDGE);
                redraw = result == SHOP_SUCCESS || ui.feedback != previous_feedback;
                continue;
            }
        }
        redraw = true;
    }
}

// Tracking A toggles the open quest. Only an active quest can be tracked, so any other quest
// answers with the cursor-edge sound instead.
static void journal_track(JournalView& view) {
    if(view.quests.status(view.open) != QUEST_ACTIVE) {
        sfx_play(SFX_CURSOR_EDGE);
        return;
    }
    sfx_play(SFX_SELECT);
    if(quest_selected() != view.open) {
        quest_select(view.open);
        view.selection = 0;
        return;
    }

    quest_deselect();
    view.selection = view.quests.active_row(view.open);
}

RPG_NOINLINE static void prepare_journal(QuestJournal& quests) {
    QuestJournal::Build build;
    while(!build.step(quests))
        input_wait_frame();
}

static void refresh_journal_window(JournalView& view) {
    // The window moves only when the selection leaves it.
    if(view.selection < view.first)
        view.first = view.selection;
    else if(view.selection >= view.first + JOURNAL_ROWS)
        view.first = view.selection - (JOURNAL_ROWS - 1);
    view.quests.rows(view.first, view.visible, JOURNAL_ROWS);
}

// The list highlights and opens quests. The detail view tracks, scrolls and goes back. The world
// does not simulate while the Journal is open, and the view lives only in this frame.
__attribute__((noinline)) void journal_screen() {
    // Menus do not nest. Keep the catalog-sized status cache out of the guest stack.
    static QuestJournal quests;
    prepare_journal(quests);
    JournalView view{quests};
    refresh_journal_window(view);
    int16_t revealed = 0;
    bool closing = false;
    // Only a changed panel is drawn and presented. While it slides, and after input changes the
    // view, a frame redraws it. Otherwise the frame waits for input and keeps the framebuffer, as the
    // dialog's waiting frames do.
    bool redraw = true;
    input_sync();

    for(;;) {
        input_wait_frame();
        int16_t pixel = cursor_pixel(revealed);
        revealed = cursor_ease(revealed, closing ? 0 : cursor_subpixel(JOURNAL_WIDTH));
        if(redraw || cursor_pixel(revealed) != pixel) {
            render_journal((uint8_t)cursor_pixel(revealed), closing, view);
            avm_display(false);
            redraw = false;
        }
        if(closing) {
            if(!revealed)
                return;
            continue;
        }
        uint8_t pressed = input_menu_pressed();
        if(view.open == QUEST_NONE) {
            uint8_t count = view.quests.count;
            if(pressed & BTN_B) {
                sfx_play(SFX_CANCEL);
                closing = true;
            } else if(count && (pressed & (BTN_UP | BTN_DOWN))) {
                sfx_menu_tick();
                view.selection =
                    (uint8_t)((view.selection + (pressed & BTN_DOWN ? 1 : count - 1)) % count);
                refresh_journal_window(view);
                redraw = true;
            } else if(count && (pressed & BTN_A)) {
                sfx_play(SFX_SELECT);
                journal_open(view, view.visible[view.selection - view.first]);
                redraw = true;
            }
        } else if(pressed & BTN_B) {
            sfx_play(SFX_CANCEL);
            view.open = QUEST_NONE;
            refresh_journal_window(view);
            redraw = true;
        } else if(pressed & BTN_A) {
            journal_track(view);
            redraw = true;
        } else if((pressed & BTN_UP) && view.scroll) {
            --view.scroll;
            sfx_menu_tick();
            redraw = true;
        } else if((pressed & BTN_DOWN) && view.scroll + JOURNAL_DETAIL_LINES < view.line_count) {
            ++view.scroll;
            sfx_menu_tick();
            redraw = true;
        }
    }
}

__attribute__((noinline)) void map_screen() {
    int16_t x = world_map_pixel((game.player.x + FOOT_CENTER_X) / TILE);
    int16_t y = world_map_pixel((game.player.y + FOOT_CENTER_Y) / TILE);
    WorldMapView view = open_world_map(x, y, WORLD_MAP_WIDTH, WORLD_MAP_HEIGHT);
    uint8_t ticks = 0;
    MapPopup popup;
    transition_world_map(view, ticks, false);
    input_sync();
    for(;;) {
        input_wait_frame();
        uint8_t const pressed = input_pressed();
        if(popup.rows) {
            uint8_t const previous = popup.choice;
            switch(map_popup_press(popup, pressed)) {
                case MAP_PLACE:
                    sfx_play(SFX_SELECT);
                    place_custom_marker((uint8_t)(map_pixel(view.x) / WORLD_MAP_SCALE),
                                        (uint8_t)(map_pixel(view.y) / WORLD_MAP_SCALE));
                    // Start the blink on the marker's half, so that it shows at once.
                    ticks = 16;
                    break;
                case MAP_DELETE:
                    sfx_play(SFX_SELECT);
                    remove_custom_marker();
                    break;
                case MAP_CANCEL:
                    sfx_play(SFX_CANCEL);
                    break;
                case MAP_NO_CHOICE:
                    if(popup.choice != previous)
                        sfx_menu_tick();
            }
        } else if(pressed & BTN_B) {
            sfx_play(SFX_CANCEL);
            transition_world_map(view, (uint8_t)(ticks - 1), true);
            return;
        } else if(pressed & BTN_A) {
            sfx_play(SFX_SELECT);
            popup = open_map_popup(game.custom_marker != 0);
        }
        // The popup owns the D-pad, so the cursor rests while it is open.
        update_world_map(view, popup.rows ? 0 : input_held(), WORLD_MAP_WIDTH, WORLD_MAP_HEIGHT);
        render_world_map(view, ticks++);
        // The popup takes the half of the display that the cursor leaves clear.
        if(popup.rows)
            render_map_popup(popup.rows, popup.choice,
                             map_pixel(view.y) - view.camera_y < MAP_DISPLAY_HEIGHT / 2);
        avm_display(true);
    }
}

__attribute__((noinline)) MENU_EXIT menu_screen(BattleScreen const* battle, PAUSE_ITEM initial) {
    PauseMenuView view = pause_open(initial, save_exists, battle != nullptr,
                                    game.area == AREA_OUTDOOR, hidden_menu_items());
    uint8_t width = menu_width(view);
    int16_t revealed = 0;
    bool closing = false;
    MENU_EXIT action = MENU_RESUME;
    // Zero is closed. One accepts a fresh press, and larger values guard the first 240 ms.
    uint8_t confirmation = 0;
    constexpr uint8_t CONFIRM_GUARD_FRAMES = 12;
    input_sync();
    sfx_menu_tick();

    for(;;) {
        input_wait_frame();
        revealed = cursor_ease(revealed, closing ? 0 : cursor_subpixel(width));
        render_menu((uint8_t)cursor_pixel(revealed), width, view, action, battle);
        PAUSE_ITEM selection = pause_item(view, view.selected);
        if(confirmation) {
            if(selection == PAUSE_SAVE)
                render_confirmation(F("Game saved"), false);
            else
                render_confirmation(selection == PAUSE_PASS ? F("Pass turn?") : F("New Game?"));
        }
        avm_display(true);
        uint8_t pressed = input_menu_pressed();

        if(closing) {
            if(!revealed || (menu_opens_screen(action) && !cursor_pixel(revealed)))
                return action;
            continue;
        }
        if(confirmation) {
            if(selection == PAUSE_SAVE) {
                if(pressed & (BTN_A | BTN_B)) {
                    sfx_play(SFX_SELECT);
                    confirmation = 0;
                    closing = true;
                }
            } else if(pressed & BTN_B) {
                sfx_play(SFX_CANCEL);
                confirmation = 0;
            } else if(confirmation == 1 && (pressed & BTN_A)) {
                sfx_play(SFX_SELECT);
                confirmation = 0;
                action = selection == PAUSE_PASS ? MENU_PASS : MENU_NEW_GAME;
                closing = true;
            } else if(confirmation > 1)
                --confirmation;
            continue;
        }
        if(pressed & BTN_B) {
            sfx_play(SFX_CANCEL);
            closing = true;
        } else if(pressed & (BTN_DOWN | BTN_UP)) {
            sfx_menu_tick();
            pause_move(view, pressed & BTN_DOWN);
        } else if(pressed & BTN_A) {
            sfx_play(SFX_SELECT);
            switch(selection) {
                case PAUSE_RESUME:
                    closing = true;
                    break;
                case PAUSE_SAVE:
                    // This frame has drawn the menu, so the save gets the next.
                    input_wait_frame();
                    game_save();
                    input_sync();
                    confirmation = 1;
                    break;
                case PAUSE_PARTY:
                    action = MENU_PARTY;
                    closing = true;
                    break;
                case PAUSE_SUPPLIES:
                    action = MENU_SUPPLIES;
                    closing = true;
                    break;
                case PAUSE_JOURNAL:
                    action = MENU_JOURNAL;
                    closing = true;
                    break;
                case PAUSE_MAP:
                    action = MENU_MAP;
                    closing = true;
                    break;
                case PAUSE_PASS:
                case PAUSE_NEW_GAME:
                    confirmation = CONFIRM_GUARD_FRAMES + 1;
                    break;
                case PAUSE_LOAD:
                    action = MENU_LOAD;
                    closing = true;
                    break;
                case PAUSE_AUDIO:
                    action = MENU_AUDIO;
                    closing = true;
                    break;
                case PAUSE_JUKEBOX:
                    action = MENU_JUKEBOX;
                    closing = true;
                    break;
                default:
                    break;
            }
        }
    }
}

__attribute__((noinline)) void audio_screen(BattleScreen const* battle) {
    OPTION_ITEM selection = OPTION_ENABLE;
    int16_t revealed = 0;
    bool closing = false;
    uint8_t horizontal = 0, repeat = 0;
    input_sync();

    for(;;) {
        input_wait_frame();
        revealed = cursor_ease(revealed, closing ? 0 : cursor_subpixel(AUDIO_WIDTH));
        render_audio((uint8_t)cursor_pixel(revealed), selection, closing, battle);
        avm_display(true);
        uint8_t pressed = input_pressed();
        if(closing) {
            if(!revealed)
                return;
            continue;
        }
        if(pressed & BTN_B) {
            sfx_play(SFX_CANCEL);
            closing = true;
            continue;
        }
        if(pressed & (BTN_UP | BTN_DOWN)) {
            sfx_menu_tick();
            selection =
                (OPTION_ITEM)((selection + (pressed & BTN_DOWN ? 1 : OPTION_ITEM_COUNT - 1)) %
                              OPTION_ITEM_COUNT);
            horizontal = 0;
        }

        if(selection == OPTION_ENABLE) {
            if(pressed & BTN_A) {
                option_toggle_audio();
                sfx_menu_tick();
            }
            continue;
        }

        uint8_t held = input_held() & (BTN_LEFT | BTN_RIGHT);
        if(held == (BTN_LEFT | BTN_RIGHT))
            held = 0;
        bool adjust = false, fresh = false;
        if(held != horizontal || !held) {
            horizontal = held;
            repeat = 12;
            adjust = fresh = held != 0;
        } else if(repeat && !--repeat) {
            adjust = true;
            repeat = 3;
        }
        if(adjust) {
            uint8_t before = option_level(selection);
            option_adjust(selection, held == BTN_RIGHT);
            // The tick plays at the new SFX level. A slider at its end bumps once per press, so a
            // held direction does not buzz.
            if(option_level(selection) != before)
                sfx_menu_tick();
            else if(fresh)
                sfx_play(SFX_CURSOR_EDGE);
        }
    }
}

// The jukebox. A plays or stops the song under the cursor, and leaving restores the area's song.
RPG_NOINLINE static void jukebox_screen() {
    // The song that plays stays for as long as the list is open.
    music_hold();
    JukeboxView view = jukebox_open(music_current());
    int16_t revealed = 0;
    bool closing = false;
    bool redraw = true;
    input_sync();

    for(;;) {
        input_wait_frame();
        int16_t pixel = cursor_pixel(revealed);
        revealed = cursor_ease(revealed, closing ? 0 : cursor_subpixel(JUKEBOX_WIDTH));
        if(redraw || cursor_pixel(revealed) != pixel) {
            render_jukebox((uint8_t)cursor_pixel(revealed), closing, view);
            avm_display(false);
            redraw = false;
        }
        if(closing) {
            if(!revealed)
                return;
            continue;
        }

        uint8_t pressed = input_menu_pressed();
        if(pressed & BTN_B) {
            sfx_play(SFX_CANCEL);
            music_play_area();
            closing = true;
        } else if(pressed & (BTN_UP | BTN_DOWN)) {
            sfx_menu_tick();
            jukebox_move(view, pressed & BTN_DOWN);
            redraw = true;
        } else if(pressed & BTN_A) {
            auto song = (MUSIC_TRACK)view.selected;
            if(game.options.disabled) {
                // While sound is off, music_play only remembers the song that turning it on starts.
                music_play(song);
                option_toggle_audio();
            } else if(music_current() == song)
                music_stop();
            else
                music_play(song);
            sfx_play(SFX_SELECT);
            redraw = true;
        }
    }
}

// The traveler picks a movement and an attack class. The world fades out to the panel and back,
// and the choice cannot be abandoned.
__attribute__((noinline)) void class_choice_screen() {
    ClassChoiceUi ui;
    class_choice_open(ui);
    fade_world_out();
    for(uint8_t step = FADE_STEPS; step--;) {
        render_class_choice(ui);
        show_fade(step);
    }
    input_sync();

    bool redraw = false;
    for(;;) {
        input_wait_frame();
        if(redraw) {
            render_class_choice(ui);
            // A waiting page keeps its frame in RAM, as Party does.
            avm_display(false);
            redraw = false;
        }
        CLASS_CHOICE_PAGE before = ui.page;
        CLASS_CHOICE_EVENT event = class_choice_press(ui, input_menu_pressed());
        if(event == CLASS_CHOICE_NONE)
            continue;
        if(event == CLASS_CHOICE_EDGE) {
            sfx_play(SFX_CURSOR_EDGE);
            continue;
        }
        if(event == CLASS_CHOICE_CONFIRM) {
            sfx_play(SFX_SELECT);
            break;
        }
        if(event == CLASS_CHOICE_TICK)
            sfx_menu_tick();
        else
            sfx_play(event == CLASS_CHOICE_SELECT ? SFX_SELECT : SFX_CANCEL);
        if(ui.page != before && class_choice_describes(ui.page))
            class_choice_layout(ui);
        redraw = true;
    }

    render_class_choice(ui);
    fade_to_black();
    story_choose_classes(class_choice_movement(ui), class_choice_attack(ui));
    // The panel left the world's tile cache and actors as they were.
    fade_world_in();
}

RPG_NOINLINE static void show_quest_notices() {
    QuestNotice notice;
    while(quest_take_notice(notice)) {
        // The panel lies over the world, which a hidden one first fades in.
        if(world_hidden())
            fade_world_in();
        input_wait_frame();
        rpg_render_world();
        render_quest_notice(notice);
        avm_display(false);
        sfx_play(notice.started ? SFX_QUEST_START : SFX_QUEST_COMPLETE);
        uint8_t pressed = input_wait_press(notice.started ? BTN_A | BTN_B : BTN_A);
        if(notice.started && (pressed & BTN_A))
            quest_select(notice.quest);
        input_sync();
    }
}

RPG_NOINLINE static void show_quest_level_ups(LevelUpNotice notice) {
    if(world_hidden())
        fade_world_in();
    rpg_render_world();
    render_level_up_notice(F("LEVEL UP"), notice);
    avm_display(false);
    sfx_play(SFX_LEVEL_UP);
    input_wait_press(BTN_A);
    input_sync();
}

void show_quest_updates() {
    show_quest_notices();
    if(LevelUpNotice notice = quest_take_level_ups(); notice.members)
        show_quest_level_ups(notice);
}

static RPG_NOINLINE void world_remembers() {
    constexpr uint8_t MESSAGE_FRAME = 70;
    fade_world_out();
    avm_audio_pause();
    avm_audio_stop_sfx();
    avm_set_sprite(ACTOR_SPRITES);
    for(uint8_t frame = 0; frame <= MESSAGE_FRAME; ++frame) {
        input_wait_frame();
        avm_draw_filled_rect_black(0, 0, 128, 64);
        for(uint8_t echo = 0; echo < 3; ++echo) {
            if(frame == MESSAGE_FRAME || ((frame + echo * 7) & 15) < (frame >> 3)) {
                Actor impression{0, 0, SOUTH, 0};
                uint8_t drift = frame == MESSAGE_FRAME ? 0 : ((frame + echo * 9) & 15) / 4;
                avm_draw_plus_mask(24 + echo * 32, 20 - drift,
                                   actor_frame(impression, echo == 1 ? 25 : 17, 0));
            }
        }
        if(frame == MESSAGE_FRAME) {
            sfx_play(SFX_ORB_LIGHT);
            auto message = F("The world remembers.");
            avm_draw_text((128 - avm_text_width(message)) / 2, 50, message);
            cutscene_draw_prompt(0);
        }
        avm_display(false);
    }

    input_sync();
    uint8_t blink = 0, prompt_frame = 0;
    for(;;) {
        input_wait_frame();
        if(input_pressed() & BTN_A)
            break;
        if(++blink == PROMPT_BLINK_FRAMES) {
            blink = 0;
            prompt_frame ^= 1;
            cutscene_draw_prompt(prompt_frame);
            avm_display(false);
        }
    }
    fade_to_black();
    remember_reset();
    avm_audio_resume();
    fade_world_in();
}

// The defeated traveler blinks this many times, DEFEAT_BLINK_FRAMES shown and then hidden, and
// stays gone until the sequence ends: 1.8 seconds in all.
static constexpr uint8_t DEFEAT_BLINK_FRAMES = 6, DEFEAT_BLINKS = 5, DEFEAT_FRAMES = 90;

// A map obstacle struck the traveler (hazard.h). The world stands as it struck, with no update,
// while the traveler blinks and is gone. The game then ends as a lost battle does, with the same
// Game Over panel and sound, and the title comes next.
static RPG_NOINLINE void environment_defeat() {
    dialog_close();
    sfx_play(SFX_PERISH);
    uint16_t const y = game.player.y;
    for(uint8_t frame = 0; frame < DEFEAT_FRAMES; ++frame) {
        input_wait_frame();
        bool const shown =
            frame < 2 * DEFEAT_BLINKS * DEFEAT_BLINK_FRAMES && !(frame / DEFEAT_BLINK_FRAMES & 1);
        // An unseen traveler stands a screen's height lower, below the view, which the frozen
        // camera holds still. Hiding them so costs the renderer of every other frame nothing.
        game.player.y = shown ? y : (uint16_t)(y + 64);
        rpg_render_world();
        // The last frame stays in the buffer for the panel to lie over.
        avm_display(frame + 1 < DEFEAT_FRAMES);
    }
    game.player.y = y;
    input_wait_frame();
    render_battle_result(false, 0);
    avm_display(false);
    sfx_play(SFX_DEFEAT);
    input_wait_press(BTN_A);
    fade_to_black();
    defeat_reset();
}

__attribute__((noinline)) void reveal_exploration() {
    // Preparing the revealed world takes more than one frame's work.
    RPG_QA_MARK(rpg_qa_frame_transition());
    bool teleported = update_visible_world(0, false);
    // The world just prepared fills the frame, so the music changes on the next one.
    input_wait_frame();
    music_play_area();
    // A teleport reveals its own scene. A battle or a scene that follows at once begins from the
    // black that the scene left, and the exploration loop reveals the world if nothing takes it.
    if(!teleported && !encounter_pending() && !game.get_flag(FLAG_CUTSCENE_PENDING))
        fade_world_in();
}

// A cutscene that comes due during play takes the screen between frames.
static RPG_NOINLINE void play_cutscene_from_exploration(CUTSCENE scene) {
    // The frame that found the scene is over. Its world work and the fade out together come close
    // to a frame's budget, so the fade out starts on the next one.
    input_wait_frame();
    // Waiting quest panels show now: the cutscene takes over the workspace that holds them.
    dialog_close();
    show_quest_updates();
    fade_world_out();
    cutscene_play(scene);
    reveal_exploration();
}

// A scene that comes due, the battle that it starts, and the scene that follows that battle go on
// one after another. Each begins from the black that the last one left, so the world fades back in
// only when none is left. Inlined, because the stack below explore is at its limit.
static inline __attribute__((always_inline)) PLAY_EXIT play_due_scenes() {
    while(CUTSCENE scene = story_cutscene_due()) {
        play_cutscene_from_exploration(scene);
        if(PLAY_EXIT exit = encounter_run(); exit != PLAY_CONTINUE)
            return exit;
    }
    return PLAY_CONTINUE;
}

__attribute__((noinline)) PLAY_EXIT explore() {
    input_sync();

    for(;;) {
        dialog_close();
        if(story_class_choice_due())
            class_choice_screen();
        // A world kept hidden for a scene or a battle that did not come is revealed now.
        if(world_hidden())
            fade_world_in();
        show_quest_updates();
        input_wait_frame();
        uint8_t pressed = input_pressed();

        if(pressed & BTN_B) {
            // Refresh after the menu's locals have left the stack: the world can run chunk dialog.
            MENU_EXIT action = menu_screen();
            if(action == MENU_PARTY)
                party_screen();
            else if(action == MENU_SUPPLIES)
                supplies_screen();
            else if(action == MENU_JOURNAL)
                journal_screen();
            else if(action == MENU_MAP)
                map_screen();
            else if(action == MENU_AUDIO)
                audio_screen();
            else if(action == MENU_JUKEBOX)
                jukebox_screen();
            else if(PLAY_EXIT exit = menu_play_exit(action); exit != PLAY_CONTINUE)
                return exit;
            input_sync();
            continue;
        }
        if(pressed & BTN_A) {
            // A teleport takes the player to an area with its own song.
            if(game_update(0, pressed))
                music_play_area();
            if(player_defeated()) {
                environment_defeat();
                return PLAY_GAME_OVER;
            }
            if(shop_requested) {
                uint8_t const stock = shop_requested;
                shop_requested = 0;
                dialog_close();
                shop_screen(stock);
            }
            // A battle that a handler started is fought before another frame shows.
            if(PLAY_EXIT exit = encounter_run(); exit != PLAY_CONTINUE)
                return exit;
            // A conversation may ask for a scene, which follows at once, before the next press.
            if(PLAY_EXIT exit = play_due_scenes(); exit != PLAY_CONTINUE)
                return exit;
            input_sync();
            continue;
        }

        RPG_QA_MARK(rpg_frame_begin());
        if(game_update(input_held()))
            music_play_area();
        // The music and the soundscape judge the player's surroundings every eighth tick. The
        // soundscape is silent on almost all of those, and never cuts off another effect.
        if(sound_listening(game.ticks)) {
            music_follow();
            sfx_ambient(ambient_sound_now());
        }
        dialog_close();
        RPG_QA_MARK(rpg_render_begin());
        rpg_present_exploration();
        RPG_QA_MARK(rpg_render_end());
        // The frame shows the strike that defeated the traveler, and nothing more happens in it.
        if(player_defeated()) {
            RPG_QA_MARK(rpg_frame_end());
            environment_defeat();
            return PLAY_GAME_OVER;
        }
        bool remember = remember_tick();
        RPG_QA_MARK(rpg_frame_end());
        if(PLAY_EXIT exit = encounter_run(); exit != PLAY_CONTINUE)
            return exit;
        if(remember && !game.remember_timer)
            world_remembers();
        if(PLAY_EXIT exit = play_due_scenes(); exit != PLAY_CONTINUE)
            return exit;
    }
}
