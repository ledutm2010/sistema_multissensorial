#ifndef BH1750_H
#define BH1750_H

#include "hardware/i2c.h"
#include <stdint.h>

#define BH1750_ADDR 0x23
#define BH1750_CONT_HIGH_RES_MODE 0x10

void bh1750_init(i2c_inst_t *i2c);
float bh1750_read_lux();

#endif
