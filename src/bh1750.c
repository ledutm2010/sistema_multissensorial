#include "headers/bh1750.h"
#include "pico/stdlib.h"

static i2c_inst_t *i2c_port = NULL;

void bh1750_init(i2c_inst_t *i2c) {
    i2c_port = i2c;
 
    uint8_t cmd = BH1750_CONT_HIGH_RES_MODE;
    i2c_write_blocking(i2c_port, BH1750_ADDR, &cmd, 1, false);
}

float bh1750_read_lux() {
    uint8_t data[2];
    int result = i2c_read_blocking(i2c_port, BH1750_ADDR, data, 2, false);
    if (result != 2) return -1;

    uint16_t raw = (data[0] << 8) | data[1];
    return raw / 1.2;  // Conversão para lux
}
