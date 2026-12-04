#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "main.h"
#include <stdint.h>

#define SCH_MAX_TASKS   20
#define SCH_TICK_MS     10      /* must match the TIM2 interrupt period */

typedef struct {
    void (*pTask)(void);   /* pointer to the task function            */
    uint32_t Delay;        /* ticks left, RELATIVE to the task before */
    uint32_t Period;       /* in ticks, 0 = one-shot task             */
    uint8_t  RunMe;        /* flag: task is ready to run              */
    uint32_t TaskID;
} sTask;

void     SCH_Init(void);
/* Returns the task ID (>= 1), or 0 if the task list is full. */
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
/* Returns 1 if the task was found and deleted, 0 otherwise. */
uint8_t  SCH_Delete_Task(uint32_t taskID);
void     SCH_Update(void);          /* call in the timer interrupt, O(1) */
void     SCH_Dispatch_Tasks(void);  /* call in while(1)                  */

#endif
