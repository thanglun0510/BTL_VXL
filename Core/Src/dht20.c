#include "dht20.h"

extern I2C_HandleTypeDef hi2c1;

#define DHT20_ADDR      (0x38 << 1)   /* 7-bit 0x38 shifted left by 1 */
#define DHT20_TIMEOUT   20

static int16_t        temp_x10 = 0;
static int16_t        humi_x10 = 0;
static dht20_status_t last_status = DHT20_OK;

static uint8_t dht20_crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++)
            crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
    return crc;
}

/* Register re-init procedure from the DHT20 datasheet:
   write {reg,0,0} -> wait 5 ms -> read 3 bytes -> wait 10 ms ->
   write {0xB0|reg, byte2, byte3}. */
static void dht20_reset_register(uint8_t reg) {
    uint8_t cmd[3] = {reg, 0x00, 0x00};
    uint8_t rx[3]  = {0, 0, 0};

    HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, cmd, 3, DHT20_TIMEOUT);
    HAL_Delay(5);
    HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, rx, 3, DHT20_TIMEOUT);
    HAL_Delay(10);

    cmd[0] = (uint8_t)(0xB0 | reg);
    cmd[1] = rx[1];
    cmd[2] = rx[2];
    HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, cmd, 3, DHT20_TIMEOUT);
}

/* Blocking waits are OK here: only called in main() before the scheduler runs. */
void dht20_init(void) {
    uint8_t status = 0;
    uint8_t req = 0x71;

    HAL_Delay(100);                                   /* power-on wait >= 100 ms */
    HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, &req, 1, DHT20_TIMEOUT);
    HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, &status, 1, DHT20_TIMEOUT);

    if ((status & 0x18) != 0x18) {                    /* calibration not loaded */
        dht20_reset_register(0x1B);
        dht20_reset_register(0x1C);
        dht20_reset_register(0x1E);
    }
    HAL_Delay(10);
}

dht20_status_t dht20_trigger(void) {
    uint8_t cmd[3] = {0xAC, 0x33, 0x00};
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, cmd, 3, DHT20_TIMEOUT) != HAL_OK) {
        last_status = DHT20_ERR_I2C;
        return last_status;
    }
    return DHT20_OK;
}

dht20_status_t dht20_read(void) {
    uint8_t d[7];

    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, d, 7, DHT20_TIMEOUT) != HAL_OK)
        return last_status = DHT20_ERR_I2C;

    if (d[0] & 0x80)                         /* bit 7 = busy */
        return last_status = DHT20_ERR_BUSY;

    if (dht20_crc8(d, 6) != d[6])
        return last_status = DHT20_ERR_CRC;

    uint32_t raw_h = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
    uint32_t raw_t = ((uint32_t)(d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];

    /* RH = raw/2^20*100 ; T = raw/2^20*200 - 50   (x10 integer math, no float) */
    humi_x10 = (int16_t)(((uint64_t)raw_h * 1000) >> 20);
    temp_x10 = (int16_t)((((uint64_t)raw_t * 2000) >> 20) - 500);

    return last_status = DHT20_OK;
}

int16_t dht20_get_temp_x10(void)      { return temp_x10; }
int16_t dht20_get_humi_x10(void)      { return humi_x10; }
dht20_status_t dht20_get_status(void) { return last_status; }