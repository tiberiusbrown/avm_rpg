#include "rpg.h"

#include "sfx.h"

#include <avm.h>

static uint8_t previous_buttons;

void input_sync() {
    previous_buttons = avm_buttons();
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
    // Every loop that shows frames waits here, so a chained sound starts in any of them.
    sfx_update();
}
