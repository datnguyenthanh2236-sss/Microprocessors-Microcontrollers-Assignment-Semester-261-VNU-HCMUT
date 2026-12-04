#include "fsm_tuning.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"

static uint8_t blink_on = 0;

/* 2 Hz blinking (toggle every 250 ms); alternating GREEN prevents dual-GREEN */
static void update_tuning_lights(void) {
    if (status == TUNE_RED) {
        traffic_set_both(blink_on ? TL_RED : TL_OFF, blink_on ? TL_RED : TL_OFF);
    } else if (status == TUNE_YELLOW) {
        traffic_set_both(blink_on ? TL_AMBER : TL_OFF, blink_on ? TL_AMBER : TL_OFF);
    } else if (status == TUNE_GREEN) {
        traffic_set_both(blink_on ? TL_GREEN : TL_OFF, blink_on ? TL_OFF : TL_GREEN);
    }
}

static void adjust_value(uint8_t *val, int8_t delta) {
    if (delta > 0) {
        *val = (*val >= TIME_MAX_SEC) ? TIME_MIN_SEC : (uint8_t)(*val + 1);
    } else {
        *val = (*val <= TIME_MIN_SEC) ? TIME_MAX_SEC : (uint8_t)(*val - 1);
    }
}

void fsm_tuning_run(void) {
    if (status == TUNE_INIT) {
        clearAllButtonFlags();
        temp_red    = time_red;
        temp_yellow = time_yellow;
        temp_green  = time_green;
        tune_msg    = TUNE_MSG_NONE;
        blink_on    = 1;
        status      = TUNE_RED;
        update_tuning_lights();
        setTimer(TIMER_BLINK, 250U);
        clearTimer(TIMER_MSG);
        return;
    }

    if (status != TUNE_RED && status != TUNE_YELLOW && status != TUNE_GREEN) {
        return;
    }

    if (isTimerExpired(TIMER_BLINK)) {
        blink_on = !blink_on;
        update_tuning_lights();
        setTimer(TIMER_BLINK, 250U);
    }

    if (isTimerExpired(TIMER_MSG)) {
        tune_msg = TUNE_MSG_NONE;
    }

    uint8_t *target = (status == TUNE_RED)    ? &temp_red :
                      (status == TUNE_YELLOW) ? &temp_yellow : &temp_green;

    if (isButtonPressed(BTN_INC) || isButtonLongPressed(BTN_INC)) {
        adjust_value(target, +1);
        tune_msg = TUNE_MSG_NONE;
    }
    if (isButtonPressed(BTN_DEC) || isButtonLongPressed(BTN_DEC)) {
        adjust_value(target, -1);
        tune_msg = TUNE_MSG_NONE;
    }

    if (isButtonPressed(BTN_CONF)) {
        if (temp_red == (uint8_t)(temp_green + temp_yellow) &&
            temp_green >= TIME_MIN_SEC &&
            temp_yellow >= TIME_MIN_SEC &&
            temp_red <= TIME_MAX_SEC) {
            time_red    = temp_red;
            time_yellow = temp_yellow;
            time_green  = temp_green;
            tune_msg    = TUNE_MSG_SAVED;
            setTimer(TIMER_MSG, 1500U);
        } else {
            tune_msg = TUNE_MSG_ERROR;
            setTimer(TIMER_MSG, 2000U);
        }
        return;
    }

    if (isButtonPressed(BTN_MODE)) {
        tune_msg = TUNE_MSG_NONE;
        clearTimer(TIMER_MSG);
        if (status == TUNE_RED) {
            status = TUNE_YELLOW;
            update_tuning_lights();
        } else if (status == TUNE_YELLOW) {
            status = TUNE_GREEN;
            update_tuning_lights();
        } else {
            clearTimer(TIMER_BLINK);
            status = MAN_INIT;
        }
    }
}
