#ifndef FSM_TRAFFIC_H
#define FSM_TRAFFIC_H

#include "main.h"
#include <stdint.h>

void fsm_traffic_init(void);
void fsm_traffic_run(void);   /* Call every 10 ms via scheduler */

#endif
