#include "sensor_task.h"
#include "dht20.h"
#include "lcd.h"
#include <stdio.h>
#include <stdlib.h>

#define SENSOR_PERIOD_TICKS   20   /* 20 x 100 ms = read every 2 s */

typedef enum { SENS_IDLE, SENS_WAIT_CONV } sensor_state_t;

static sensor_state_t state = SENS_IDLE;
static uint8_t        counter = 0;
static uint8_t        display_enabled = 1;

static void sensor_show(void) {
    if (!display_enabled) return;

    char buf[20];
    if (dht20_get_status() != DHT20_OK) {
        lcd_print_line(1, "Sensor error");
        return;
    }
    int16_t t = dht20_get_temp_x10();
    int16_t h = dht20_get_humi_x10();
    const char *sign = (t < 0) ? "-" : "";
    int n = snprintf(buf, sizeof(buf), "T:%s%d.%dC H:%d.%d%%",
                     sign, abs(t) / 10, abs(t) % 10, h / 10, h % 10);
    if (n > 16)
        snprintf(buf, sizeof(buf), "T:%s%d.%dC H:%d%%",
                 sign, abs(t) / 10, abs(t) % 10, h / 10);
    lcd_print_line(1, buf);
}

void sensor_set_display_enabled(uint8_t en) {
    display_enabled = en ? 1 : 0;
}

void sensor_force_display(void) {
    sensor_show();
}

void sensor_task_run(void) {
    switch (state) {
    case SENS_IDLE:
        if (++counter >= SENSOR_PERIOD_TICKS) {
            counter = 0;
            if (dht20_trigger() == DHT20_OK) state = SENS_WAIT_CONV;
            else                              sensor_show();
        }
        break;
    case SENS_WAIT_CONV:
        dht20_read();
        sensor_show();
        state = SENS_IDLE;
        break;
    }
}
