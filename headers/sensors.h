#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "hardware/i2c.h"

typedef struct {
    float aht_temperature;
    float aht_humidity;
    float lux;
} sensors_data_t;

// Inicializa todos os sensores e display
bool sensors_init(void);

// Lê todos os sensores e preenche a struct
bool sensors_read(sensors_data_t* data);

// Atualiza o display SSD1306
void sensors_display(const sensors_data_t* data);

// Configura qual I2C será usada pelo display (internamente no sensors.c)
extern i2c_inst_t* i2c_default_instance;