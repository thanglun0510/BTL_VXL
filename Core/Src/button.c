#include "button.h"

/* Button GPIO ports */
static GPIO_TypeDef *buttonPort[NUMBER_OF_BUTTONS] =
{
    GPIOA,   // BTN_MODE: PA8
    GPIOA,   // BTN_INCREMENT: PA9
    GPIOC,   // BTN_SET: PC7
    GPIOB    // BTN_RESET: PB6
};

/* Button GPIO pins */
static const uint16_t buttonPin[NUMBER_OF_BUTTONS] =
{
    GPIO_PIN_8,
    GPIO_PIN_9,
    GPIO_PIN_7,
    GPIO_PIN_6
};

/* Debouncing variables */
static GPIO_PinState buttonBuffer[NUMBER_OF_BUTTONS];
static GPIO_PinState previousBuffer[NUMBER_OF_BUTTONS];
static uint8_t debounceCounter[NUMBER_OF_BUTTONS];

/* Long-press detection */
static uint8_t flagForButtonPress1s[NUMBER_OF_BUTTONS];
static uint16_t counterForButtonPress1s[NUMBER_OF_BUTTONS];

/* One-shot press event */
static uint8_t buttonPressEvent[NUMBER_OF_BUTTONS];

/**
 * @brief Initialize button variables
 */
void button_init(void)
{
    for (uint8_t i = 0; i < NUMBER_OF_BUTTONS; i++)
    {
        buttonBuffer[i] = BUTTON_IS_RELEASED;
        previousBuffer[i] = BUTTON_IS_RELEASED;

        debounceCounter[i] = 0;

        flagForButtonPress1s[i] = 0;
        counterForButtonPress1s[i] = 0;

        buttonPressEvent[i] = 0;
    }
}

/**
 * @brief Read and process all buttons
 *
 * Call this function every 10 ms.
 */
void button_reading(void)
{
    for (uint8_t i = 0; i < NUMBER_OF_BUTTONS; i++)
    {
        GPIO_PinState currentReading;

        currentReading = HAL_GPIO_ReadPin(
            buttonPort[i],
            buttonPin[i]
        );

        /* Check whether the reading is stable */
        if (currentReading == previousBuffer[i])
        {
            if (debounceCounter[i] < BUTTON_DEBOUNCE_TIME)
            {
                debounceCounter[i]++;
            }
        }
        else
        {
            debounceCounter[i] = 0;
        }

        previousBuffer[i] = currentReading;

        /* Accept the reading after 3 stable samples */
        if (debounceCounter[i] >= BUTTON_DEBOUNCE_TIME)
        {
            if (buttonBuffer[i] != currentReading)
            {
                buttonBuffer[i] = currentReading;

                /* Detect a new press */
                if (currentReading == BUTTON_IS_PRESSED)
                {
                    buttonPressEvent[i] = 1;

                    counterForButtonPress1s[i] = 0;
                    flagForButtonPress1s[i] = 0;
                }
                else
                {
                    /* Button released */
                    counterForButtonPress1s[i] = 0;
                    flagForButtonPress1s[i] = 0;
                }
            }
        }

        /* Long-press detection */
        if (buttonBuffer[i] == BUTTON_IS_PRESSED)
        {
            if (counterForButtonPress1s[i] <
                DURATION_FOR_AUTO_INCREASING)
            {
                counterForButtonPress1s[i]++;
            }
            else
            {
                flagForButtonPress1s[i] = 1;
            }
        }
    }
}

/**
 * @brief Check whether a button is currently pressed
 */
uint8_t is_button_pressed(uint8_t index)
{
    if (index >= NUMBER_OF_BUTTONS)
    {
        return 0;
    }

    return (buttonBuffer[index] == BUTTON_IS_PRESSED);
}

/**
 * @brief Check whether a button is currently released
 */
uint8_t is_button_released(uint8_t index)
{
    if (index >= NUMBER_OF_BUTTONS)
    {
        return 0;
    }

    return (buttonBuffer[index] == BUTTON_IS_RELEASED);
}

/**
 * @brief Check whether a button has been held for approximately 1 second
 */
uint8_t is_button_pressed_1s(uint8_t index)
{
    if (index >= NUMBER_OF_BUTTONS)
    {
        return 0;
    }

    return flagForButtonPress1s[index];
}

/**
 * @brief Detect a new press event.
 *
 * Returns 1 only once for each press.
 */
uint8_t is_button_pressed_event(uint8_t index)
{
    if (index >= NUMBER_OF_BUTTONS)
    {
        return 0;
    }

    if (buttonPressEvent[index] == 1)
    {
        buttonPressEvent[index] = 0;
        return 1;
    }

    return 0;
}
