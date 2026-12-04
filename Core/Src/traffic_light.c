
#include "traffic_light.h"

/*
 * Signal encoding:
 * A = most significant bit
 * B = least significant bit
 *
 * IMPORTANT:
 * These are provisional combinations.
 * Replace them with your physical test results
 * from Step 3.2.
 */

#define SIGNAL_OFF     0b00
#define SIGNAL_AMBER   0b01
#define SIGNAL_GREEN   0b10
#define SIGNAL_RED     0b11

typedef struct
{
    uint16_t pinA;
    uint16_t pinB;
    TrafficState currentState;
} TrafficLight;

static TrafficLight lights[2] =
{
    {GPIO_PIN_3, GPIO_PIN_5, OFF},   // Road 1: PB3, PB5
    {GPIO_PIN_4, GPIO_PIN_10, OFF}   // Road 2: PB4, PB10
};

static uint8_t get_signal_code(TrafficState state)
{
    switch (state)
    {
        case RED:
            return SIGNAL_RED;

        case AMBER:
            return SIGNAL_AMBER;

        case GREEN:
            return SIGNAL_GREEN;

        case OFF:
        default:
            return SIGNAL_OFF;
    }
}

void traffic_init(void)
{
    for (int i = 0; i < 2; i++)
    {
        lights[i].currentState = OFF;

        HAL_GPIO_WritePin(GPIOB,
                          lights[i].pinA | lights[i].pinB,
                          GPIO_PIN_RESET);
    }
}

void traffic_set(uint8_t road, TrafficState state)
{
    if (road < 1 || road > 2)
        return;

    if (state != RED && state != AMBER &&
        state != GREEN && state != OFF)
        return;

    TrafficLight *light = &lights[road - 1];

    uint8_t code = get_signal_code(state);

    GPIO_PinState signalA =
        (code & 0b10) ? GPIO_PIN_SET : GPIO_PIN_RESET;

    GPIO_PinState signalB =
        (code & 0b01) ? GPIO_PIN_SET : GPIO_PIN_RESET;

    HAL_GPIO_WritePin(GPIOB, light->pinA, signalA);
    HAL_GPIO_WritePin(GPIOB, light->pinB, signalB);

    light->currentState = state;
}

TrafficState traffic_get(uint8_t road)
{
    if (road < 1 || road > 2)
        return OFF;

    return lights[road - 1].currentState;
}
