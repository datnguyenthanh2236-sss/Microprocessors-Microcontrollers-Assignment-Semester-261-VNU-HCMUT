#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "dht20.h"

static void enter_auto_phase(SystemState_t next_state,
                             TrafficColor_t c1, TrafficColor_t c2,
                             uint8_t sec1, uint8_t sec2, uint8_t phase_sec) {
    status = next_state;
    traffic_set_both(c1, c2);
    cnt_road1 = sec1;
    cnt_road2 = sec2;
    setTimer(TIMER_TRAFFIC, (uint32_t)phase_sec * 1000U);
    setTimer(TIMER_1S, 1000U);
}

static void update_countdown_1s(void) {
    if (isTimerExpired(TIMER_1S)) {
        setTimer(TIMER_1S, 1000U);
        if (cnt_road1 > 1) cnt_road1--;
        if (cnt_road2 > 1) cnt_road2--;
    }
}

void fsm_automatic_run(void) {
    if (status == AUTO_INIT) {
        clearAllButtonFlags();
        enter_auto_phase(AUTO_RED1_GREEN2, TL_RED, TL_GREEN,
                         time_red, time_green, time_green);
        return;
    }

    if (status < AUTO_RED1_GREEN2 || status > AUTO_YELLOW1_RED2) {
        return;
    }

    /* Mode 1 -> Mode 2 (Modify RED per Lab 3) */
    if (isButtonPressed(BTN_MODE)) {
        clearTimer(TIMER_TRAFFIC);
        clearTimer(TIMER_1S);
        status = TUNE_INIT;
        return;
    }

    /* Sensor display controls in AUTO mode */
    if (isButtonPressed(BTN_INC)) {
        env_unit_f = !env_unit_f;
    }
    if (isButtonPressed(BTN_DEC)) {
        line2_show_cfg = !line2_show_cfg;
    }
    if (isButtonPressed(BTN_CONF)) {
        dht20_trigger_task();
    }

    if (isTimerExpired(TIMER_TRAFFIC)) {
        switch (status) {
            case AUTO_RED1_GREEN2:
                enter_auto_phase(AUTO_RED1_YELLOW2, TL_RED, TL_AMBER,
                                 time_yellow, time_yellow, time_yellow);
                break;
            case AUTO_RED1_YELLOW2:
                enter_auto_phase(AUTO_GREEN1_RED2, TL_GREEN, TL_RED,
                                 time_green, time_red, time_green);
                break;
            case AUTO_GREEN1_RED2:
                enter_auto_phase(AUTO_YELLOW1_RED2, TL_AMBER, TL_RED,
                                 time_yellow, time_yellow, time_yellow);
                break;
            case AUTO_YELLOW1_RED2:
            default:
                enter_auto_phase(AUTO_RED1_GREEN2, TL_RED, TL_GREEN,
                                 time_red, time_green, time_green);
                break;
        }
        return;
    }

    update_countdown_1s();
}
