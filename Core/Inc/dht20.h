#ifndef DHT20_H
#define DHT20_H

#include "main.h"

typedef enum {
    DHT20_OK = 0,
    DHT20_ERR_I2C,
    DHT20_ERR_BUSY,
    DHT20_ERR_CRC
} dht20_status_t;

void           dht20_init(void);          /* call once, before scheduler starts */
dht20_status_t dht20_trigger(void);       /* step 1: start a measurement        */
dht20_status_t dht20_read(void);          /* step 2: >= 80 ms after trigger     */
int16_t        dht20_get_temp_x10(void);  /* temperature in 0.1 C (253 = 25.3)  */
int16_t        dht20_get_humi_x10(void);  /* humidity in 0.1 %RH                */
dht20_status_t dht20_get_status(void);    /* status of the last read            */

#endif
