#ifndef SENSOR_TASK_H
#define SENSOR_TASK_H

#include <stdint.h>

void sensor_task_run(void);                 /* add to scheduler with a 100 ms period (10 ticks) */
void sensor_set_display_enabled(uint8_t en);/* 1: allow writing row 1, 0: pause writing row 1 */
void sensor_force_display(void);            /* immediately refresh row 1 with latest reading */

#endif
