#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H

#include "main.h"
#include <stdint.h>

#define MAX_SOFTWARE_TIMERS 10
#define TIMER_TICK_MS       10

void software_timer_init(void);
void software_timer_run(void);

void setTimer(uint8_t index, uint32_t duration_ms);
uint8_t isTimerExpired(uint8_t index);
void clearTimer(uint8_t index);

#endif
