#include "software_timer.h"

static uint32_t timer_counter[NUM_TIMERS] = {0};
static uint8_t  timer_flag[NUM_TIMERS]    = {0};

void setTimer(uint8_t idx, uint32_t duration_ms) {
    if (idx >= NUM_TIMERS) return;
    timer_counter[idx] = (duration_ms + TIMER_CYCLE - 1) / TIMER_CYCLE;
    timer_flag[idx] = (timer_counter[idx] == 0) ? 1 : 0;
}

uint8_t isTimerExpired(uint8_t idx) {
    if (idx >= NUM_TIMERS) return 0;
    if (timer_flag[idx]) {
        timer_flag[idx] = 0;
        return 1;
    }
    return 0;
}

void clearTimer(uint8_t idx) {
    if (idx >= NUM_TIMERS) return;
    timer_counter[idx] = 0;
    timer_flag[idx] = 0;
}

void timerRun(void) {
    for (uint8_t i = 0; i < NUM_TIMERS; i++) {
        if (timer_counter[i] > 0) {
            timer_counter[i]--;
            if (timer_counter[i] == 0) {
                timer_flag[i] = 1;
            }
        }
    }
}
