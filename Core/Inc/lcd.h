#ifndef LCD_H
#define LCD_H

#include "main.h"

/* HD44780 16x2 LCD behind a PCF8574 I2C backpack */
void lcd_init(void);                              /* main() only: uses HAL_Delay */
void lcd_clear(void);                             /* blocks ~2 ms; avoid in tasks */
void lcd_set_cursor(uint8_t row, uint8_t col);
void lcd_print(const char *str);
void lcd_print_line(uint8_t row, const char *str);/* pads to 16 chars, no clear needed */

#endif
