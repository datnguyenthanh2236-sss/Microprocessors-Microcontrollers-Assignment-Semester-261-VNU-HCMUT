#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_

#include <stdint.h>
#include "scheduler.h"

#define NUM_TIMERS  4
#define TIMER_CYCLE SCH_TICK_MS

void    setTimer(uint8_t idx, uint32_t duration_ms);
uint8_t isTimerExpired(uint8_t idx);
void    clearTimer(uint8_t idx);
void    timerRun(void);

#endif /* INC_SOFTWARE_TIMER_H_ */
