#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "headers/sensors.h"
#include "headers/aht10.h"
#include "headers/bh1750.h"
#include "headers/ssd1306.h"
#include "headers/tinyml.h"

static bool sensors_initialized = false;

#define I2C_PORT i2c0
#define SDA_PIN 0
#define SCL_PIN 1

#define BUZZER_PIN 21

const uint I2C_SDA = 14;
const uint I2C_SCL = 15;

const char* classe_to_string(ambiente_t c)
{
    switch (c) {
        case DIA_QUENTE_SECO:  return "Dia quente seco";
        case DIA_QUENTE_UMIDO: return "Dia quente umido";
        case DIA_FRIO_SECO:    return "Dia frio seco";
        case DIA_FRIO_UMIDO:   return "Dia frio umido";
        case NOITE_FRIA_SECA:  return "Noite fria seca";
        case NOITE_FRIA_UMIDA: return "Noite fria umida";
        case NOITE_QUENTE_SECA: return "Noite quente seca";
        case NOITE_QUENTE_UMIDA: return "Noite quente umida";
    }
}

void inicializa_display(){
    // Inicialização do i2c
    i2c_init(i2c1, ssd1306_i2c_clock * 1000);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    printf("[Sensors] Inicializando SSD1306...\n");
    ssd1306_init();
}

void inicializa_pinos(){
    i2c_init(I2C_PORT, 100 * 1000);
    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);
}

void mostra_mensagem_display(const char *msg, float temperature, float humidity, float lux) {
    struct render_area frame_area = {
        .start_column = 0,
        .end_column = ssd1306_width - 1,
        .start_page = 0,
        .end_page = ssd1306_n_pages - 1
    };

    calculate_render_area_buffer_length(&frame_area);

    // Limpar o buffer do display
    uint8_t ssd[ssd1306_buffer_length];
    memset(ssd, 0, ssd1306_buffer_length);

    // Montar texto para exibição
    char linha1[22];  
    char linha2[22];  
    char linha3[22];  
    char linha4[22];  

    snprintf(linha1, sizeof(linha1), "%s", msg);
    snprintf(linha2, sizeof(linha1), "Temp: %.2f C", temperature);
    snprintf(linha3, sizeof(linha2), "Umid: %.2f %%", humidity);
    snprintf(linha4, sizeof(linha3), "Lux: %.2f", lux);

    // Escrever no display
    ssd1306_draw_string(ssd, 0, 0, linha1);
    ssd1306_draw_string(ssd, 0, 10, linha2);
    ssd1306_draw_string(ssd, 0, 20, linha3);
    ssd1306_draw_string(ssd, 0, 30, linha4);

    render_on_display(ssd, &frame_area);
}

bool sensors_init(void) {
    if (sensors_initialized) {
        printf("[Sensors] Já inicializado, pulando...\n");
        return true;
    }

    printf("[Sensors] Inicializando display...\n");
    inicializa_display();
    printf("[Sensors] Inicializando pinos...\n");
    inicializa_pinos();

    sleep_ms(1000);

    if (!aht10_init(I2C_PORT)) {
        printf("Erro ao iniciar o AHT10\n");
        return 1;
    }
    sleep_ms(200);

    printf("[Sensors] Inicializando BH1750...\n");
    bh1750_init(I2C_PORT);

    sensors_initialized = true;
    printf("[Sensors] Inicialização concluída ✅\n");

    return true;
}

bool sensors_read(sensors_data_t* data) {
    if (!data) return false;

    float lux, temperature, humidity;

    if (!aht10_read(&temperature, &humidity)) {
        temperature = 0.0f;
        humidity = 0.0f;
    }

    lux = bh1750_read_lux();

    data->aht_temperature = temperature;
    data->aht_humidity    = humidity;
    data->lux             = lux;

    printf("[Sensors] AHT10: %.1fC %.1f%%\n", data->aht_temperature, data->aht_humidity);
    printf("[Sensors] BH1750: %.0f lux\n", data->lux);

    tinyml_input_t in;
    ambiente_t classe;

    in.temperatura  = data->aht_temperature;
    in.umidade      = data->aht_humidity;
    in.luminosidade = data->lux;

    classe = tinyml_predict(&in);

    const char *classe_str = classe_to_string(classe);

    printf("[TinyML] Classe = %s (%d)\n", classe_str, classe);

    mostra_mensagem_display(classe_str, in.temperatura, in.umidade, in.luminosidade);

    return true;
}

