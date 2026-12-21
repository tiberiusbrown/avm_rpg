#include "rpg.h"
#include "npc.h"
#include "sfx.h"

#include <avm.h>
#include <string.h>

// Overlay geometry. Changing the visible line count recomputes every position below.
static constexpr uint8_t DISPLAY_WIDTH = 128, DISPLAY_HEIGHT = 64;
static constexpr uint8_t DIALOG_VISIBLE_LINES = 4;
static constexpr uint8_t BORDER = 1, PADDING = 1, GAP_ABOVE = 1;

// AVM_FONT_BR5D: seven-pixel line spacing, five pixels above the baseline, and
// descenders that reach the baseline row.
static constexpr uint8_t LINE_HEIGHT = 7, ASCENT = 5;
// Rows from the top of a letter to its baseline row, which descenders reach.
static constexpr uint8_t GLYPH_ROWS = ASCENT + 1;
static constexpr uint8_t NAME_HEIGHT = 2 * BORDER + 2 * PADDING + GLYPH_ROWS;

static constexpr uint8_t OVERLAY_HEIGHT =
    2 * BORDER + 2 * PADDING + (DIALOG_VISIBLE_LINES - 1) * LINE_HEIGHT + GLYPH_ROWS;
static constexpr uint8_t OVERLAY_TOP = DISPLAY_HEIGHT - OVERLAY_HEIGHT;

// A speaker with a portrait shows it in a tab above the left end of the panel, and the name panel
// moves beside it. The tab leaves the panel, the text width and the paging untouched. The name
// panel starts one pixel past the portrait, inside a black outline that joins the portrait's edge.
static constexpr uint8_t FACE_SIZE = 32;
static constexpr int8_t FACE_TOP = OVERLAY_TOP - GAP_ABOVE - FACE_SIZE;
static constexpr uint8_t NAME_LEFT_BESIDE_FACE = FACE_SIZE + 1;

// While a speaker types, the mouth flips between open and closed every few letters.
static constexpr uint8_t MOUTH_LETTERS = 5;

static constexpr uint8_t LEFT = BORDER + PADDING;
static constexpr uint8_t RIGHT = DISPLAY_WIDTH - BORDER - PADDING;
static constexpr uint8_t FIRST_LINE = OVERLAY_TOP + BORDER + PADDING + ASCENT;
static constexpr uint8_t LAST_LINE = FIRST_LINE + (DIALOG_VISIBLE_LINES - 1) * LINE_HEIGHT;

// The last line carries the prompt at its right end, so text on that line stops short of it. A page
// waiting for A shows a 7x7 indicator, and a question shows its answer buttons, which sit lower,
// on the bottom border. Easing in and out draws the indicator in its first frame.
static constexpr uint8_t PROMPT_GAP = 2;
static constexpr uint8_t PROMPT_X = RIGHT - PROMPT_SIZE;
static constexpr uint8_t PROMPT_Y = LAST_LINE - ASCENT - 1;
static constexpr uint8_t PROMPT_TEXT_RIGHT = PROMPT_X - PROMPT_GAP;
static constexpr uint8_t ANSWERS_BASELINE = DISPLAY_HEIGHT - 1;

// Frames run at 50 Hz. Each letter appears on its own frame and blips for that frame.
// A prompt ignores A and B for half a second so another press meant for typing cannot answer.
// The text advance indicator appears when the guard ends.
static constexpr uint8_t ADVANCE_GUARD_FRAMES = 25;
static constexpr uint8_t FAST_LETTERS_PER_FRAME = 12;
static constexpr uint8_t BLIP_AMPLITUDE = 15;
static constexpr int8_t BLIP_OFFSET = -12;
static uint8_t const PROGMEM BLIP_NOTES[8] = {
    BLIP_OFFSET + 67, BLIP_OFFSET + 69, BLIP_OFFSET + 71, BLIP_OFFSET + 74,
    BLIP_OFFSET + 76, BLIP_OFFSET + 79, BLIP_OFFSET + 81, BLIP_OFFSET + 83,
};

static uint8_t dialog_x, dialog_y;
static bool dialog_skip;
bool dialog_panel_open;

// Retain only flash pointers for the visible page, so it can move during closing.
// A second segment supports the recruitment name followed by its announcement.
static struct DialogPage {
    char const PROGMEM* first;
    char const PROGMEM* second;
    char const PROGMEM* end;
    char const PROGMEM* lines[DIALOG_VISIBLE_LINES - 1];
    NPC_ID speaker;
    DIALOG_PROMPT prompt;
} dialog_page;

static void animate_overlay(bool closing);

// Exposed for debugger/device QA; no dialog state lives in Game or its save.
volatile DIALOG_PROMPT dialog_prompt;

static bool separator(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static void draw_overlay(uint8_t offset) {
    avm_draw_filled_rect_black(0, OVERLAY_TOP + offset - GAP_ABOVE, DISPLAY_WIDTH, GAP_ABOVE);
    avm_draw_filled_rect_white(0, OVERLAY_TOP + offset, DISPLAY_WIDTH, OVERLAY_HEIGHT);
    avm_draw_filled_rect_black(BORDER, OVERLAY_TOP + offset + BORDER, DISPLAY_WIDTH - 2 * BORDER,
                               OVERLAY_HEIGHT - 2 * BORDER);
}

static void clear_overlay() {
    draw_overlay(0);
    dialog_page.first = dialog_page.second = dialog_page.end = nullptr;
    for(auto& line : dialog_page.lines)
        line = nullptr;
    dialog_page.prompt = DIALOG_CLOSED;
    dialog_x = LEFT;
    dialog_y = FIRST_LINE;
    dialog_skip = false;
    dialog_prompt = DIALOG_TYPING;
}

static bool has_face(NPC_ID id) {
    return id < FACE_ROW_COUNT && FACE_PRESENT[id];
}

// The portrait tab sits above the panel and moves with it, so it takes the same offset.
__attribute__((noinline)) static void draw_face(NPC_ID id, bool open, uint8_t offset = 0) {
    if(!has_face(id))
        return;
    int16_t top = FACE_TOP + offset;
    if(top >= DISPLAY_HEIGHT)
        return;
    avm_draw_sprite_overwrite(0, top, FACE_SPRITES, id * 2 + open);
}

// What typing keeps on its caller's stack. last_right is where the last line stops, which leaves
// room for the prompt. While a speaker with a portrait types, the mouth flips between open and
// closed every few letters. The caller closes the mouth before waiting for input and tells
// wait_for_input whether the portrait needs to be displayed again. Easing in and out always
// draws the mouth closed.
struct Typing {
    bool face;
    bool mouth_open;
    uint8_t mouth_letters;
    uint8_t last_right;
    uint8_t fast_letters = 0;
};

__attribute__((noinline)) static bool set_mouth(Typing& typing, bool open) {
    if(!typing.face || open == typing.mouth_open)
        return false;
    typing.mouth_open = open;
    draw_face(dialog_page.speaker, open);
    return true;
}

__attribute__((noinline)) static void tick_mouth(Typing& typing) {
    if(!typing.face || ++typing.mouth_letters < MOUTH_LETTERS)
        return;
    typing.mouth_letters = 0;
    set_mouth(typing, !typing.mouth_open);
}

static uint8_t right_edge(Typing const& typing) {
    return dialog_y == LAST_LINE ? typing.last_right : RIGHT;
}

__attribute__((noinline)) static void draw_name(NPC_ID id, uint8_t offset = 0) {
    char const PROGMEM* name = npc_name(id);
    if(!name || !*name)
        return;

    uint8_t top = OVERLAY_TOP - GAP_ABOVE - NAME_HEIGHT + offset;
    if(top >= DISPLAY_HEIGHT)
        return;
    uint8_t left = has_face(id) ? NAME_LEFT_BESIDE_FACE : 0;
    uint8_t outline = left ? left - 1 : 0;
    uint16_t width = avm_text_width(name) + 2 * LEFT;
    if(left + width > DISPLAY_WIDTH)
        width = DISPLAY_WIDTH - left;
    avm_draw_filled_rect_black(outline, top - GAP_ABOVE,
                               left - outline + width + (left + width < DISPLAY_WIDTH),
                               NAME_HEIGHT + GAP_ABOVE);
    avm_draw_filled_rect_white(left, top, width, NAME_HEIGHT);
    avm_draw_filled_rect_black(left + BORDER, top + BORDER, width - 2 * BORDER,
                               NAME_HEIGHT - 2 * BORDER);
    avm_draw_text(left + LEFT, top + BORDER + PADDING + ASCENT, name);
}

// The background behind the panel: the battlefield while a battle runs, the scene while a cutscene
// plays, and otherwise the world. The checks live here, so exploration's own world renderer pays
// nothing for battles and cutscenes. Returns whether it drew a cutscene's scene.
static inline __attribute__((always_inline)) bool draw_background(uint8_t covered) {
    if(battle_render_background())
        return false;
    if(cutscene_render_background(covered))
        return true;
    rpg_render_world(covered);
    return false;
}

// Opening can draw the world from inside a tile handler. Share its caller’s stack frame.
static inline __attribute__((always_inline)) void open_overlay(NPC_ID id = NPC_NONE) {
    // The press that opened the dialog must not finish or advance its first page.
    input_wait_release(BTN_A | BTN_B);
    avm_set_text_font(AVM_FONT_BR5D);
    avm_set_text_mode(AVM_TEXT_WHITE_TRANSPARENT);
    dialog_page = {};
    dialog_page.speaker = id;
    dialog_prompt = DIALOG_TYPING;
    if(!dialog_panel_open) {
        dialog_panel_open = true;
        // The last step of the opening leaves the uncovered background in the buffer.
        animate_overlay(false);
    } else {
        // Rebuild the uncovered background, removing the previous speaker's name if it changed.
        avm_draw_filled_rect_black(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        draw_background(OVERLAY_HEIGHT);
    }
    clear_overlay();
    draw_name(id);
    if(has_face(id))
        draw_face(id, false);
}

// A question shows its answer buttons. The other prompts show an arrow that bobs while more text
// follows, or the A button, which blinks, after the last page. The phase picks the arrow's height
// or the button's fill.
__attribute__((noinline)) static void draw_prompt(DIALOG_PROMPT prompt, uint8_t offset = 0,
                                                  bool phase = false) {
    if(prompt == DIALOG_CHOICE) {
        render_dialog_answers(ANSWERS_BASELINE + offset);
        return;
    }
    avm_draw_sprite_overwrite(PROMPT_X, PROMPT_Y + offset, PROMPT_SPRITES,
                              (prompt == DIALOG_MORE ? 2 : 0) + phase);
}

static bool wait_for_input(DIALOG_PROMPT prompt, bool portrait_changed = false) {
    dialog_page.prompt = prompt;
    bool indicator = prompt != DIALOG_CHOICE;
    // Present any text filled in at once and the closed mouth before the advance guard.
    if(!indicator)
        draw_prompt(prompt);
    if(!indicator || portrait_changed || dialog_skip)
        avm_display(false);
    dialog_prompt = prompt;

    input_wait_release(BTN_A | BTN_B);
    uint8_t guard = ADVANCE_GUARD_FRAMES, blink = 0;
    bool accepted, phase = false;
    for(;;) {
        input_wait_frame();
        uint8_t pressed = input_pressed();
        if(!guard && (pressed & (BTN_A | BTN_B))) {
            accepted = indicator || !(pressed & BTN_B);
            break;
        }
        if(guard) {
            if(!--guard && indicator) {
                draw_prompt(prompt);
                avm_display(false);
            }
        } else if(indicator && ++blink == PROMPT_BLINK_FRAMES) {
            blink = 0;
            phase = !phase;
            draw_prompt(prompt, 0, phase);
            avm_display(false);
        }
    }
    dialog_prompt = DIALOG_CLOSED;
    return accepted;
}

static void next_line(Typing& typing) {
    if(dialog_y + LINE_HEIGHT <= LAST_LINE) {
        dialog_x = LEFT;
        dialog_y += LINE_HEIGHT;
        return;
    }

    wait_for_input(DIALOG_MORE, set_mouth(typing, false));
    clear_overlay();
    // The first letter of the next page opens the mouth.
    typing.mouth_letters = MOUTH_LETTERS - 1;
    typing.fast_letters = 0;
}

// Scratch belongs to shallow helpers and is gone before paging/input/redrawing.
// Measure with the actual runtime font; do not duplicate or cache glyph metrics.
__attribute__((noinline)) static uint8_t word_width(char const PROGMEM* word) {
    char chunk[5];
    uint16_t width = 0;

    while(*word && !separator(*word)) {
        uint8_t count = 0;
        while(count < 4 && *word && !separator(*word))
            chunk[count++] = *word++;
        chunk[count] = 0;
        width += avm_text_width(chunk);
        if(width > RIGHT - LEFT)
            return RIGHT - LEFT + 1;
    }

    return (uint8_t)width;
}

// One typing frame. A or B finishes the current page without blips.
static void type_frame() {
    input_wait_frame();
    if(input_pressed() & (BTN_A | BTN_B))
        dialog_skip = true;
}

// Draws one letter at the pen with its blip. A letter that would pass the right
// edge starts a new line first, so oversized words still break at glyph boundaries.
__attribute__((noinline)) static void reveal_letter(char const PROGMEM* words, bool blips,
                                                    Typing& typing) {
    char c = *words;
    char letter[2] = {c, 0};
    if(dialog_x + avm_text_width(letter) > right_edge(typing))
        next_line(typing);

    if(!dialog_page.first)
        dialog_page.first = words;
    if(dialog_x == LEFT && dialog_y != FIRST_LINE)
        dialog_page.lines[(dialog_y - FIRST_LINE) / LINE_HEIGHT - 1] = words;
    dialog_page.end = words + 1;
    dialog_x = (uint8_t)avm_draw_text(dialog_x, dialog_y, letter).x;
    if(dialog_skip) {
        // Keep a full page within the frame budget and present it together at the prompt.
        if(++typing.fast_letters == FAST_LETTERS_PER_FRAME) {
            input_wait_frame();
            typing.fast_letters = 0;
        }
        return;
    }

    tick_mouth(typing);
    avm_display(false);
    // Each letter blips for its own frame, with a pitch chosen from its character
    // code. Zero duration latches until the explicit stop after that frame. A tone starts the
    // audio hardware, so it stays silent when the player has turned the sound off or its volume to
    // zero, as every effect does (sfx_play).
    if(blips && (c & 1) && !game.options.disabled && game.options.sfx)
        avm_audio_tone(BLIP_NOTES[((uint8_t)c >> 1) & 7], BLIP_AMPLITUDE, 32);
    type_frame();
}

static void stream_text(char const PROGMEM* words, bool blips, Typing& typing) {
    if(dialog_page.first)
        dialog_page.second = words;
    while(*words) {
        if(separator(*words)) {
            char c = *words++;
            if(dialog_page.first)
                dialog_page.end = words;
            if(c == '\n') {
                char const PROGMEM* next = words;
                while(separator(*next))
                    ++next;
                if(!*next)
                    return;
                next_line(typing);
            }
            continue;
        }

        if(dialog_x != LEFT) {
            uint8_t space = (uint8_t)avm_text_width(F(" "));
            if(dialog_x + space + word_width(words) > right_edge(typing))
                next_line(typing);
            else
                dialog_x += space;
        }

        // Word placement above has already decided this word's line.
        while(*words && !separator(*words))
            reveal_letter(words++, blips, typing);
    }
}

// Draws one segment of the page with the line breaks that typing recorded, without measuring it
// again. Each piece of a line is read from program memory at once and its words are compacted in
// place, with every run of separators drawn as one space. Reading character by character would not
// keep the close animation within its frame budget.
static void draw_segment(char const PROGMEM* words, char const PROGMEM* end, uint8_t offset,
                         uint8_t& x, uint8_t& y) {
    static constexpr uint8_t PIECE = 24;
    bool space = x != LEFT;
    while(*words && words != end) {
        // The piece runs to the next recorded line start or `end`, at most PIECE characters.
        uint8_t length = PIECE;
        if(end && end - words < length)
            length = (uint8_t)(end - words);
        for(uint8_t line = 0; line < DIALOG_VISIBLE_LINES - 1; ++line) {
            char const PROGMEM* start = dialog_page.lines[line];
            if(start == words) {
                x = LEFT;
                y = (uint8_t)(FIRST_LINE + (line + 1) * LINE_HEIGHT);
                space = false;
            } else if(start > words && start - words < length) {
                length = (uint8_t)(start - words);
            }
        }
        if(y + offset >= DISPLAY_HEIGHT + ASCENT)
            return;

        // The text is read one byte ahead of where it is written, which leaves room for a
        // leading space. A NUL ends the piece, and whatever follows the text's own is ignored.
        // memcpy_P masks interrupts for less time than strncpy_P, which the audio needs.
        char chunk[PIECE + 2];
        memcpy_P(chunk + 1, words, length);
        chunk[length + 1] = 0;
        char const* read = chunk + 1;
        char* write = chunk;
        bool const follows = x != LEFT;
        for(char c = *read; c;) {
            if(separator(c)) {
                space = true;
                c = *++read;
                continue;
            }
            if(space) {
                if(follows || write != chunk)
                    *write++ = ' ';
                space = false;
            }
            // Letters sort above the space, so a word is copied with one test for each.
            do {
                *write++ = c;
                c = *++read;
            } while((uint8_t)c > ' ');
        }
        words += read - (chunk + 1);
        *write = 0;
        if(write != chunk)
            x = (uint8_t)avm_draw_text(x, y + offset, chunk).x;
    }
}

static void draw_transition(uint8_t offset) {
    uint8_t covered = offset < OVERLAY_HEIGHT ? OVERLAY_HEIGHT - offset : 0;
    // The panel paints every row that it covers, so only the background's rows need clearing.
    avm_draw_filled_rect_black(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT - covered);
    // A cutscene's scene and a panel of text are more than one frame's work, so while the text
    // still shows, the panel is drawn in the frame after the scene.
    if(draw_background(covered) && covered && dialog_page.first)
        input_wait_frame();
    if(has_face(dialog_page.speaker))
        draw_face(dialog_page.speaker, false, offset);
    draw_name(dialog_page.speaker, offset);
    if(offset < OVERLAY_HEIGHT) {
        draw_overlay(offset);
        uint8_t x = LEFT, y = FIRST_LINE;
        if(dialog_page.first)
            draw_segment(dialog_page.first, dialog_page.second ? nullptr : dialog_page.end, offset,
                         x, y);
        if(dialog_page.second)
            draw_segment(dialog_page.second, dialog_page.end, offset, x, y);
        if(dialog_page.prompt != DIALOG_CLOSED)
            draw_prompt(dialog_page.prompt, offset);
    }
}

static void animate_overlay(bool closing) {
    uint8_t travel = OVERLAY_HEIGHT;
    if(has_face(dialog_page.speaker))
        travel += GAP_ABOVE + FACE_SIZE;
    else if(npc_name(dialog_page.speaker))
        travel += GAP_ABOVE + NAME_HEIGHT;
    // Use the same normalized smoothstep and frame count in both directions,
    // including panels with names. Only the total travel distance varies.
    static constexpr uint16_t PROGMEM PROGRESS[] = {19, 66, 128, 190, 237, 256};
    for(uint16_t progress : PROGRESS) {
        input_wait_frame();
        uint8_t position = (uint8_t)((travel * progress + 128) >> 8);
        draw_transition(closing ? position : travel - position);
        avm_display(false);
    }
}

void dialog_close() {
    if(!dialog_panel_open)
        return;
    animate_overlay(true);
    dialog_panel_open = false;
    dialog_page = {};
    dialog_prompt = DIALOG_CLOSED;
    input_sync();
}

bool dialog_show(char const PROGMEM* words) {
    return dialog_show(NPC_NONE, words);
}

bool dialog_show(NPC_ID id, char const PROGMEM* words) {
    if(!words)
        return true;
    while(separator(*words))
        ++words;
    if(!*words)
        return true;

    open_overlay(id);
    // The mouth starts closed, and the first letter opens it.
    Typing typing = {has_face(id), false, MOUTH_LETTERS - 1, PROMPT_TEXT_RIGHT};
    stream_text(words, true, typing);
    return wait_for_input(DIALOG_DONE, set_mouth(typing, false));
}

bool dialog_ask(char const PROGMEM* question) {
    return dialog_ask(NPC_NONE, question);
}

bool dialog_ask(NPC_ID id, char const PROGMEM* question) {
    open_overlay(id);
    // The answer buttons reach into the last line, so the question stops short of them.
    Typing typing = {has_face(id), false, MOUTH_LETTERS - 1,
                     (uint8_t)(dialog_answers_left() - PROMPT_GAP)};
    if(question)
        stream_text(question, true, typing);
    return wait_for_input(DIALOG_CHOICE, set_mouth(typing, false));
}

// Keep menu row storage off the stack while opening or animating the overlay.
static RPG_NOINLINE uint8_t choose_dialog_option(char const PROGMEM* const PROGMEM* options,
                                                 uint8_t count, bool allow_back) {
    input_wait_release(BTN_A | BTN_B);
    dialog_prompt = DIALOG_OPTIONS;
    uint8_t guard = ADVANCE_GUARD_FRAMES;
    uint8_t selected = 0, first = 0;
    for(;;) {
        char const PROGMEM* rows[DIALOG_OPTION_ROWS];
        uint8_t visible = 0;
        while(visible < DIALOG_OPTION_ROWS && first + visible < count) {
            rows[visible] = options[first + visible];
            ++visible;
        }
        draw_overlay(0);
        render_dialog_options(rows, visible, selected - first, FIRST_LINE + 1, first != 0,
                              first + visible < count, allow_back);
        avm_display(false);

        for(;;) {
            input_wait_frame();
            uint8_t pressed = input_menu_pressed();
            if(guard) {
                --guard;
                pressed &= (uint8_t)~(BTN_A | BTN_B);
            }
            if(allow_back && (pressed & BTN_B)) {
                sfx_play(SFX_CANCEL);
                dialog_prompt = DIALOG_CLOSED;
                return 255;
            }
            if(pressed & (BTN_UP | BTN_DOWN)) {
                if(pressed & BTN_DOWN)
                    selected = selected + 1 < count ? selected + 1 : 0;
                else
                    selected = selected ? selected - 1 : count - 1;
                if(selected < first)
                    first = selected;
                else if(selected >= first + DIALOG_OPTION_ROWS)
                    first = selected - (DIALOG_OPTION_ROWS - 1);
                sfx_menu_tick();
                break;
            }
            if(pressed & BTN_A) {
                sfx_play(SFX_SELECT);
                dialog_prompt = DIALOG_CLOSED;
                return selected;
            }
        }
    }
}

uint8_t dialog_options_ex(NPC_ID speaker, char const PROGMEM* const PROGMEM* options,
                          uint8_t count, bool allow_back) {
    open_overlay(speaker);
    return choose_dialog_option(options, count, allow_back);
}

uint8_t dialog_options_ex(char const PROGMEM* const PROGMEM* options, uint8_t count,
                          bool allow_back) {
    return dialog_options_ex(NPC_NONE, options, count, allow_back);
}

void party_joined(NPC_ID id) {
    char const PROGMEM* name = npc_name(id);
    if(!name)
        return;

    open_overlay();
    sfx_play(SFX_PARTY_JOIN);
    // Typing blips share the jingle's voice, so let the jingle play uninterrupted.
    Typing typing = {false, false, 0, PROMPT_TEXT_RIGHT};
    stream_text(name, false, typing);
    stream_text(F("has joined the party!"), false, typing);
    wait_for_input(DIALOG_DONE);
}
