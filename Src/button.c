#include "button.h"
#include "main.h"

static GPIO_TypeDef *const btn_ports[NUM_BUTTONS] = {
    BTN_1_GPIO_Port, BTN_2_GPIO_Port, BTN_3_GPIO_Port, BTN_4_GPIO_Port
};
static const uint16_t btn_pins[NUM_BUTTONS] = {
    BTN_1_Pin, BTN_2_Pin, BTN_3_Pin, BTN_4_Pin
};

static uint8_t  keyReg0[NUM_BUTTONS]      = {0};
static uint8_t  keyReg1[NUM_BUTTONS]      = {0};
static uint8_t  keyReg2[NUM_BUTTONS]      = {0};
static uint8_t  keyStable[NUM_BUTTONS]    = {0};
static uint16_t hold_counter[NUM_BUTTONS] = {0};
static uint8_t  press_flag[NUM_BUTTONS]   = {0};
static uint8_t  long_flag[NUM_BUTTONS]    = {0};

/* 3-sample debounce with long-press auto-repeat */
void button_read_task(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        uint8_t raw = (HAL_GPIO_ReadPin(btn_ports[i], btn_pins[i]) == BUTTON_PRESSED_STATE) ? 1 : 0;

        keyReg0[i] = keyReg1[i];
        keyReg1[i] = keyReg2[i];
        keyReg2[i] = raw;

        if (keyReg0[i] == keyReg1[i] && keyReg1[i] == keyReg2[i]) {
            if (keyStable[i] != keyReg2[i]) {
                keyStable[i] = keyReg2[i];
                if (keyStable[i] == 1) {
                    press_flag[i] = 1;
                    hold_counter[i] = LONG_PRESS_TICKS;
                }
            } else if (keyStable[i] == 1) {
                if (hold_counter[i] > 0) {
                    hold_counter[i]--;
                    if (hold_counter[i] == 0) {
                        long_flag[i] = 1;
                        hold_counter[i] = REPEAT_PRESS_TICKS;
                    }
                }
            }
        }
    }
}

uint8_t isButtonPressed(uint8_t idx) {
    if (idx >= NUM_BUTTONS) return 0;
    if (press_flag[idx]) {
        press_flag[idx] = 0;
        return 1;
    }
    return 0;
}

uint8_t isButtonLongPressed(uint8_t idx) {
    if (idx >= NUM_BUTTONS) return 0;
    if (long_flag[idx]) {
        long_flag[idx] = 0;
        return 1;
    }
    return 0;
}

void clearAllButtonFlags(void) {
    for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
        press_flag[i] = 0;
        long_flag[i]  = 0;
    }
}
