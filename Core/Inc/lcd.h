#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>

void    lcd_init(void);
void    lcd_print_line(uint8_t row, const char *text);
void    lcd_update_task(void);
uint8_t lcd_get_detected_addr(void);

#endif /* INC_LCD_H_ */
