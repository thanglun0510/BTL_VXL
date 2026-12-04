#include "lcd.h"
#include <string.h>

extern I2C_HandleTypeDef hi2c1;

static uint8_t lcd_addr = (0x27 << 1);
#define LCD_TIMEOUT  10

/* PCF8574 pin map: P0=RS P1=RW P2=EN P3=BL P4..P7=D4..D7 */
#define LCD_RS  0x01
#define LCD_EN  0x04
#define LCD_BL  0x08

static void lcd_write_nibble(uint8_t nibble, uint8_t rs) {
    uint8_t b = (uint8_t)((nibble & 0xF0) | LCD_BL | rs);
    uint8_t buf[2] = { (uint8_t)(b | LCD_EN), b };   /* EN high, then EN low */
    HAL_I2C_Master_Transmit(&hi2c1, lcd_addr, buf, 2, LCD_TIMEOUT);
}

static void lcd_write_byte(uint8_t byte, uint8_t rs) {
    lcd_write_nibble(byte & 0xF0, rs);
    lcd_write_nibble((uint8_t)(byte << 4), rs);
}

static void lcd_cmd(uint8_t cmd)   { lcd_write_byte(cmd, 0); }
static void lcd_data(uint8_t data) { lcd_write_byte(data, LCD_RS); }

void lcd_init(void) {
    /* Auto-detect LCD I2C address (skip 0x38 of DHT20) */
    for (uint8_t addr = 1; addr < 128; addr++) {
        if (addr == 0x38) continue;
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(addr << 1), 1, 10) == HAL_OK) {
            lcd_addr = (uint8_t)(addr << 1);
            break;
        }
    }

    HAL_Delay(50);
    lcd_write_nibble(0x30, 0); HAL_Delay(5);
    lcd_write_nibble(0x30, 0); HAL_Delay(1);
    lcd_write_nibble(0x30, 0); HAL_Delay(1);
    lcd_write_nibble(0x20, 0); HAL_Delay(1);   /* switch to 4-bit mode */
    lcd_cmd(0x28);                             /* 4-bit, 2 lines, 5x8 font */
    lcd_cmd(0x0C);                             /* display on, cursor off   */
    lcd_cmd(0x06);                             /* entry mode: increment    */
    lcd_clear();
}

void lcd_clear(void) {
    lcd_cmd(0x01);
    HAL_Delay(2);
}

void lcd_set_cursor(uint8_t row, uint8_t col) {
    lcd_cmd((uint8_t)(0x80 | ((row ? 0x40 : 0x00) + col)));
}

void lcd_print(const char *str) {
    while (*str) lcd_data((uint8_t)*str++);
}

void lcd_print_line(uint8_t row, const char *str) {
    char line[17];
    size_t n = strlen(str);
    if (n > 16) n = 16;
    memset(line, ' ', 16);
    memcpy(line, str, n);
    line[16] = '\0';
    lcd_set_cursor(row, 0);
    lcd_print(line);
}
