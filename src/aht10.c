#include "pico/stdlib.h"
#include "headers/aht10.h"
#include <stdio.h>

static i2c_inst_t *i2c_port;

bool aht10_init(i2c_inst_t *i2c) {
    i2c_port = i2c;
    uint8_t cmd[3] = {0xAC, 0x33, 0x00};  // Calibrar
    int ret = i2c_write_blocking(i2c_port, AHT10_I2C_ADDR, cmd, 3, false);
    sleep_ms(10);
    return ret >= 0;
}

bool aht10_read(float *temperature, float *humidity) {
    uint8_t cmd = 0xAC;
    uint8_t data[6];
    uint8_t trigger[3] = {0xAC, 0x33, 0x00};
    
    int ret = i2c_write_blocking(i2c_port, AHT10_I2C_ADDR, trigger, 3, false);
    if (ret < 0) return false;

    sleep_ms(80);

    ret = i2c_read_blocking(i2c_port, AHT10_I2C_ADDR, data, 6, false);
    if (ret < 0) return false;

    uint32_t raw_h = ((data[1] << 12) | (data[2] << 4) | (data[3] >> 4));
    uint32_t raw_t = (((data[3] & 0x0F) << 16) | (data[4] << 8) | data[5]);

    *humidity = ((float)raw_h * 100) / 1048576.0;
    *temperature = ((float)raw_t * 200 / 1048576.0) - 50.0;

    return true;
}
