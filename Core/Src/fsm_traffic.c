#include "fsm_traffic.h"
#include "traffic_light.h"
#include "button.h"
#include "software_timer.h"
#include "lcd.h"
#include "sensor_task.h"
#include <stdio.h>

/* Software timer indexes (MAX_SOFTWARE_TIMERS = 10) */
#define TIMER_AUTO_1S       0
#define TIMER_TUNE_BLINK    1
#define TIMER_ERROR_SHOW    2

/* Default timing values (seconds) */
#define DEFAULT_RED_S       5
#define DEFAULT_GREEN_S     3
#define DEFAULT_AMBER_S     2

#define MIN_TIME_S          1
#define MAX_TIME_S          99

typedef enum {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_TUNING,
    MODE_TUNE_ERROR
} SystemMode;

typedef enum {
    TUNE_RED = 0,
    TUNE_GREEN,
    TUNE_AMBER
} TuneTarget;

/* System state */
static SystemMode sys_mode = MODE_AUTO;

/* Validated durations */
static uint8_t red_time   = DEFAULT_RED_S;
static uint8_t green_time = DEFAULT_GREEN_S;
static uint8_t amber_time = DEFAULT_AMBER_S;

/* AUTO mode variables */
static uint8_t auto_phase = 0;   /* 0: G1-R2, 1: Y1-R2, 2: R1-G2, 3: R1-Y2 */
static uint8_t rem_r1 = 0;
static uint8_t rem_r2 = 0;

/* MANUAL mode variable */
static uint8_t manual_phase = 0;

/* TUNING mode variables */
static TuneTarget tune_target = TUNE_RED;
static uint8_t temp_red   = DEFAULT_RED_S;
static uint8_t temp_green = DEFAULT_GREEN_S;
static uint8_t temp_amber = DEFAULT_AMBER_S;
static uint8_t blink_on   = 0;

/* ---------------- Helper functions ---------------- */

static char state_to_char(TrafficState s)
{
    switch (s) {
        case RED:   return 'R';
        case GREEN: return 'G';
        case AMBER: return 'Y';
        default:    return '-';
    }
}

static TrafficState tune_target_to_light(TuneTarget t)
{
    if (t == TUNE_RED)   return RED;
    if (t == TUNE_GREEN) return GREEN;
    return AMBER;
}

static void apply_phase_lights(uint8_t phase)
{
    switch (phase) {
        case 0:
            traffic_set(1, GREEN);
            traffic_set(2, RED);
            break;
        case 1:
            traffic_set(1, AMBER);
            traffic_set(2, RED);
            break;
        case 2:
            traffic_set(1, RED);
            traffic_set(2, GREEN);
            break;
        case 3:
        default:
            traffic_set(1, RED);
            traffic_set(2, AMBER);
            break;
    }
}

static void lcd_show_auto(void)
{
    char buf[17];
    char c1 = state_to_char(traffic_get(1));
    char c2 = state_to_char(traffic_get(2));
    snprintf(buf, sizeof(buf), "AUTO %c1:%02u %c2:%02u", c1, rem_r1, c2, rem_r2);
    lcd_print_line(0, buf);
}

static void lcd_show_manual(void)
{
    char buf[17];
    char c1 = state_to_char(traffic_get(1));
    char c2 = state_to_char(traffic_get(2));
    snprintf(buf, sizeof(buf), "MANU [R1:%c R2:%c]", c1, c2);
    lcd_print_line(0, buf);
}

static void lcd_show_tuning(void)
{
    char buf0[17];
    char buf1[17];

    if (tune_target == TUNE_RED) {
        snprintf(buf0, sizeof(buf0), "TUNE [RED] : %02us", temp_red);
    } else if (tune_target == TUNE_GREEN) {
        snprintf(buf0, sizeof(buf0), "TUNE [GRN] : %02us", temp_green);
    } else {
        snprintf(buf0, sizeof(buf0), "TUNE [AMB] : %02us", temp_amber);
    }

    snprintf(buf1, sizeof(buf1), "R:%02u  G:%02u  Y:%02u",
             temp_red, temp_green, temp_amber);

    lcd_print_line(0, buf0);
    lcd_print_line(1, buf1);
}

static void enter_auto_mode(void)
{
    sys_mode = MODE_AUTO;
    auto_phase = 0;
    rem_r1 = green_time;
    rem_r2 = red_time;

    apply_phase_lights(auto_phase);
    setTimer(TIMER_AUTO_1S, 1000);

    lcd_show_auto();
    sensor_set_display_enabled(1);
    sensor_force_display();
}

static void enter_manual_mode(void)
{
    sys_mode = MODE_MANUAL;
    manual_phase = auto_phase;

    apply_phase_lights(manual_phase);
    lcd_show_manual();
    sensor_set_display_enabled(1);
    sensor_force_display();
}

static void enter_tuning_mode(void)
{
    sys_mode = MODE_TUNING;
    tune_target = TUNE_RED;

    temp_red   = red_time;
    temp_green = green_time;
    temp_amber = amber_time;

    blink_on = 1;
    traffic_set(1, RED);
    traffic_set(2, RED);
    setTimer(TIMER_TUNE_BLINK, 500);

    sensor_set_display_enabled(0);
    lcd_show_tuning();
}

/* ---------------- Public API ---------------- */

void fsm_traffic_init(void)
{
    red_time   = DEFAULT_RED_S;
    green_time = DEFAULT_GREEN_S;
    amber_time = DEFAULT_AMBER_S;

    enter_auto_mode();
}

void fsm_traffic_run(void)
{
    uint8_t ev_mode = is_button_pressed_event(BTN_MODE);
    uint8_t ev_inc  = is_button_pressed_event(BTN_INCREMENT);
    uint8_t ev_set  = is_button_pressed_event(BTN_SET);
    uint8_t ev_rst  = is_button_pressed_event(BTN_RESET);

    switch (sys_mode)
    {
        case MODE_AUTO:
            if (ev_mode) {
                enter_manual_mode();
                return;
            }

            if (isTimerExpired(TIMER_AUTO_1S)) {
                setTimer(TIMER_AUTO_1S, 1000);

                if (rem_r1 > 0) rem_r1--;
                if (rem_r2 > 0) rem_r2--;

                if (auto_phase == 0 && rem_r1 == 0) {
                    auto_phase = 1;
                    rem_r1 = amber_time;
                    apply_phase_lights(auto_phase);
                } else if (auto_phase == 1 && rem_r1 == 0) {
                    auto_phase = 2;
                    rem_r1 = red_time;
                    rem_r2 = green_time;
                    apply_phase_lights(auto_phase);
                } else if (auto_phase == 2 && rem_r2 == 0) {
                    auto_phase = 3;
                    rem_r2 = amber_time;
                    apply_phase_lights(auto_phase);
                } else if (auto_phase == 3 && rem_r2 == 0) {
                    auto_phase = 0;
                    rem_r1 = green_time;
                    rem_r2 = red_time;
                    apply_phase_lights(auto_phase);
                }

                lcd_show_auto();
            }
            break;

        case MODE_MANUAL:
            if (ev_mode) {
                enter_tuning_mode();
                return;
            }
            if (ev_set) {
                enter_auto_mode();
                return;
            }
            if (ev_inc) {
                manual_phase = (uint8_t)((manual_phase + 1) % 4);
                apply_phase_lights(manual_phase);
                lcd_show_manual();
            }
            break;

        case MODE_TUNING:
            /* Blink both traffic lights in the selected color every 500 ms */
            if (isTimerExpired(TIMER_TUNE_BLINK)) {
                setTimer(TIMER_TUNE_BLINK, 500);
                blink_on = !blink_on;
                TrafficState s = blink_on ? tune_target_to_light(tune_target) : OFF;
                traffic_set(1, s);
                traffic_set(2, s);
            }

            /* Switch target: RED -> GREEN -> AMBER -> RED */
            if (ev_mode) {
                tune_target = (TuneTarget)((tune_target + 1) % 3);
                blink_on = 1;
                TrafficState s = tune_target_to_light(tune_target);
                traffic_set(1, s);
                traffic_set(2, s);
                setTimer(TIMER_TUNE_BLINK, 500);
                lcd_show_tuning();
            }

            /* Increment (+1s) */
            if (ev_inc) {
                if (tune_target == TUNE_RED && temp_red < MAX_TIME_S) temp_red++;
                else if (tune_target == TUNE_GREEN && temp_green < MAX_TIME_S) temp_green++;
                else if (tune_target == TUNE_AMBER && temp_amber < MAX_TIME_S) temp_amber++;
                lcd_show_tuning();
            }

            /* Decrement (-1s) */
            if (ev_rst) {
                if (tune_target == TUNE_RED && temp_red > MIN_TIME_S) temp_red--;
                else if (tune_target == TUNE_GREEN && temp_green > MIN_TIME_S) temp_green--;
                else if (tune_target == TUNE_AMBER && temp_amber > MIN_TIME_S) temp_amber--;
                lcd_show_tuning();
            }

            /* Save and validate RED == GREEN + AMBER */
            if (ev_set) {
                if (temp_red == (uint8_t)(temp_green + temp_amber)) {
                    red_time   = temp_red;
                    green_time = temp_green;
                    amber_time = temp_amber;
                    enter_auto_mode();
                } else {
                    sys_mode = MODE_TUNE_ERROR;
                    traffic_set(1, OFF);
                    traffic_set(2, OFF);
                    lcd_print_line(0, "INVALID TIMING!");
                    lcd_print_line(1, "R MUST = G + Y");
                    setTimer(TIMER_ERROR_SHOW, 1500);
                }
            }
            break;

        case MODE_TUNE_ERROR:
            if (isTimerExpired(TIMER_ERROR_SHOW)) {
                enter_auto_mode();
            }
            break;

        default:
            enter_auto_mode();
            break;
    }
}
