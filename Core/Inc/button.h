#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_

#include <stdint.h>
#include "scheduler.h"

#define NUM_BUTTONS          4
#define LONG_PRESS_TICKS     (1000U / SCH_TICK_MS)
#define REPEAT_PRESS_TICKS   (500U  / SCH_TICK_MS)

/* Switch to GPIO_PIN_SET if hardware buttons are active-HIGH */
#define BUTTON_PRESSED_STATE GPIO_PIN_RESET

void    button_read_task(void);
uint8_t isButtonPressed(uint8_t idx);
uint8_t isButtonLongPressed(uint8_t idx);
void    clearAllButtonFlags(void);

#endif /* INC_BUTTON_H_ */
