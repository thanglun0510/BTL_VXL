#include "scheduler.h"

/* Array implementation: tasks are kept SORTED by run time. Each task stores
 * the delay relative to the task before it, so SCH_Update only touches
 * element [0]. The sorting work is done in insert (Add), not in the ISR. */

static sTask    SCH_tasks_G[SCH_MAX_TASKS];
static uint32_t SCH_count = 0;
static uint32_t SCH_next_id = 1;

/* Insert a task keeping the list sorted. Caller must hold the critical section. */
static uint32_t sch_insert(void (*pFunc)(void), uint32_t delay, uint32_t period, uint32_t id) {
    if (SCH_count >= SCH_MAX_TASKS) return 0;

    uint32_t sum = 0, i = 0;
    while (i < SCH_count && delay >= sum + SCH_tasks_G[i].Delay) {
        sum += SCH_tasks_G[i].Delay;
        i++;
    }
    uint32_t rel = delay - sum;

    if (i < SCH_count)                     /* task after us keeps its absolute time */
        SCH_tasks_G[i].Delay -= rel;

    for (uint32_t j = SCH_count; j > i; j--)
        SCH_tasks_G[j] = SCH_tasks_G[j - 1];

    SCH_tasks_G[i].pTask  = pFunc;
    SCH_tasks_G[i].Delay  = rel;
    SCH_tasks_G[i].Period = period;
    SCH_tasks_G[i].RunMe  = (i == 0 && rel == 0) ? 1 : 0;
    SCH_tasks_G[i].TaskID = id;
    SCH_count++;
    return id;
}

/* Remove element at index idx. Caller must hold the critical section. */
static void sch_remove_at(uint32_t idx) {
    if (idx + 1 < SCH_count)               /* next task inherits our delay */
        SCH_tasks_G[idx + 1].Delay += SCH_tasks_G[idx].Delay;

    for (uint32_t j = idx; j + 1 < SCH_count; j++)
        SCH_tasks_G[j] = SCH_tasks_G[j + 1];
    SCH_count--;

    if (idx == 0 && SCH_count > 0 && SCH_tasks_G[0].Delay == 0)
        SCH_tasks_G[0].RunMe = 1;          /* new head is already due */
}

void SCH_Init(void) {
    uint32_t pm = __get_PRIMASK();
    __disable_irq();
    SCH_count = 0;
    SCH_next_id = 1;
    __set_PRIMASK(pm);
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD) {
    uint32_t pm = __get_PRIMASK();
    __disable_irq();
    uint32_t id = SCH_next_id;
    uint32_t r = sch_insert(pFunc, DELAY, PERIOD, id);
    if (r != 0) {
        SCH_next_id++;
        if (SCH_next_id == 0) SCH_next_id = 1;   /* 0 is reserved = invalid */
    }
    __set_PRIMASK(pm);
    return r;
}

uint8_t SCH_Delete_Task(uint32_t taskID) {
    uint8_t found = 0;
    if (taskID == 0) return 0;
    uint32_t pm = __get_PRIMASK();
    __disable_irq();
    for (uint32_t i = 0; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID == taskID) {
            sch_remove_at(i);
            found = 1;
            break;
        }
    }
    __set_PRIMASK(pm);
    return found;
}

/* O(1): only looks at the head of the list. */
void SCH_Update(void) {
    if (SCH_count == 0) return;
    if (SCH_tasks_G[0].Delay > 0) SCH_tasks_G[0].Delay--;
    if (SCH_tasks_G[0].Delay == 0) SCH_tasks_G[0].RunMe = 1;
}

void SCH_Dispatch_Tasks(void) {
    for (;;) {
        sTask t;
        uint32_t pm = __get_PRIMASK();
        __disable_irq();
        if (SCH_count == 0 || SCH_tasks_G[0].RunMe == 0) {
            __set_PRIMASK(pm);
            return;
        }
        t = SCH_tasks_G[0];
        sch_remove_at(0);
        /* Periodic task: re-insert BEFORE running it, with the same ID, so the
         * task itself may call SCH_Delete_Task / SCH_Add_Task safely. */
        if (t.Period > 0)
            sch_insert(t.pTask, t.Period, t.Period, t.TaskID);
        __set_PRIMASK(pm);

        (t.pTask)();                       /* run with interrupts enabled */
    }
}
