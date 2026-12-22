#include "rpg.h"

#include "music_catalog.h"
#include "sfx.h"

#include <avm.h>

static uint8_t previous_buttons;

// A held Up or Down repeats in menus: the frames left until the next repeat, with the top bit set
// during the frame that a repeat is reported.
static constexpr uint8_t MENU_REPEAT_FLAG = 0x80;
static constexpr uint8_t MENU_REPEAT_DELAY = 12; // 0.24 s before the first repeat.
static constexpr uint8_t MENU_REPEAT_PERIOD = 5; // 10 steps a second after that.
static uint8_t menu_repeat;

void input_sync() {
    previous_buttons = avm_buttons();
    menu_repeat = 0;
}

uint8_t input_held() {
    return avm_buttons();
}

uint8_t input_pressed() {
    uint8_t held = avm_buttons();
    uint8_t pressed = held & (uint8_t)~previous_buttons;
    previous_buttons = held;
    return pressed;
}

uint8_t input_menu_pressed() {
    uint8_t pressed = input_pressed();
    uint8_t vertical = previous_buttons & (BTN_UP | BTN_DOWN);
    uint8_t frames = menu_repeat & (uint8_t)~MENU_REPEAT_FLAG;
    menu_repeat = 0;
    if(pressed & (BTN_UP | BTN_DOWN)) {
        menu_repeat = MENU_REPEAT_DELAY;
    } else if(vertical == BTN_UP || vertical == BTN_DOWN) {
        // A repeat is only for one direction, held since its press.
        if(frames > 1) {
            menu_repeat = (uint8_t)(frames - 1);
        } else if(frames == 1) {
            pressed |= vertical;
            menu_repeat = MENU_REPEAT_FLAG | MENU_REPEAT_PERIOD;
        }
    }
    return pressed;
}

bool input_menu_repeated() {
    return (menu_repeat & MENU_REPEAT_FLAG) != 0;
}

void input_wait_release(uint8_t mask) {
    if(avm_buttons() & mask) {
        RPG_QA_MARK(rpg_qa_frame_wait());
        while(avm_buttons() & mask) {
            avm_idle();
            avm_idle();
            avm_idle();
            avm_idle();
        }
        RPG_QA_MARK(rpg_qa_frame_start());
    }
    input_sync();
}

uint8_t input_wait_press(uint8_t mask) {
    input_wait_release(mask);

    RPG_QA_MARK(rpg_qa_frame_wait());
    for(;;) {
        avm_idle();
        avm_idle();
        avm_idle();
        avm_idle();
        music_update();
        uint8_t pressed = input_pressed() & mask;
        if(pressed) {
            RPG_QA_MARK(rpg_qa_frame_start());
            return pressed;
        }
    }
}

void input_wait_frame() {
    RPG_QA_MARK(rpg_qa_frame_wait());
    avm_wait_frame();
    RPG_QA_MARK(rpg_qa_frame_start());
    // Every loop that shows frames waits here, so a chained sound and the next shuffled song start
    // in any of them.
    sfx_update();
    music_update();
}
