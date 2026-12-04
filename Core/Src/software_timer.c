
#include "software_timer.h"

static volatile uint32_t timer_count[MAX_SOFTWARE_TIMERS];
static volatile uint8_t timer_flag[MAX_SOFTWARE_TIMERS];

void software_timer_init(void)
{
    for (int i = 0; i < MAX_SOFTWARE_TIMERS; i++)
    {
        timer_count[i] = 0;
        timer_flag[i] = 0;
    }
}

/* Called every 10 ms by the scheduler */
void software_timer_run(void)
{
    for (int i = 0; i < MAX_SOFTWARE_TIMERS; i++)
    {
        if (timer_count[i] > 0)
        {
            timer_count[i]--;

            if (timer_count[i] == 0)
            {
                timer_flag[i] = 1;
            }
        }
    }
}

void setTimer(uint8_t index, uint32_t duration_ms)
{
    if (index >= MAX_SOFTWARE_TIMERS)
        return;

    uint32_t ticks = (duration_ms + TIMER_TICK_MS - 1)
                     / TIMER_TICK_MS;

    uint32_t pm = __get_PRIMASK();
    __disable_irq();

    timer_flag[index] = 0;
    timer_count[index] = ticks;

    if (ticks == 0)
        timer_flag[index] = 1;

    __set_PRIMASK(pm);
}

uint8_t isTimerExpired(uint8_t index)
{
    if (index >= MAX_SOFTWARE_TIMERS)
        return 0;

    return timer_flag[index];
}

void clearTimer(uint8_t index)
{
    if (index >= MAX_SOFTWARE_TIMERS)
        return;

    uint32_t pm = __get_PRIMASK();
    __disable_irq();

    timer_count[index] = 0;
    timer_flag[index] = 0;

    __set_PRIMASK(pm);
}
