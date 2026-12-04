#ifndef BUTTON_H
#define BUTTON_H

#include "main.h"
#include <stdint.h>

/* Four external buttons */
#define NUMBER_OF_BUTTONS 4

/* Button indexes */
#define BTN_MODE       0
#define BTN_INCREMENT  1
#define BTN_SET        2
#define BTN_RESET      3

/* Active-low button logic */
#define BUTTON_IS_PRESSED  GPIO_PIN_RESET
#define BUTTON_IS_RELEASED GPIO_PIN_SET

/* TIM2 interrupt interval = 10 ms */
#define BUTTON_DEBOUNCE_TIME       3
#define DURATION_FOR_AUTO_INCREASING 100

void button_init(void);
void button_reading(void);

uint8_t is_button_pressed(uint8_t index);
uint8_t is_button_released(uint8_t index);
uint8_t is_button_pressed_1s(uint8_t index);
uint8_t is_button_pressed_event(uint8_t index);

#endif
