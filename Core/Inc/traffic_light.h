#ifndef TRAFFIC_LIGHT_H
#define TRAFFIC_LIGHT_H

#include "main.h"
#include <stdint.h>

typedef enum
{
    OFF = 0,
    RED,
    AMBER,
    GREEN
} TrafficState;

void traffic_init(void);
void traffic_set(uint8_t road, TrafficState state);
TrafficState traffic_get(uint8_t road);

#endif
