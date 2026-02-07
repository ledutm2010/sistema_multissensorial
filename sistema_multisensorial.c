#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "pico/cyw43_arch.h"
#include "lwip/timeouts.h"
#include <stdio.h>
#include <string.h>

//#include "headers/led.h"
#include "headers/wifi_conn.h"
#include "headers/mqtt_comm.h"
#include "headers/sensors.h"
#include "headers/tinyml.h"
#include "headers/atuadores.h"

// ================= CONFIGURAÇÕES =================

// WiFi
#define WIFI_SSID "VIVOFIBRA" 
#define WIFI_PASSWORD "Eduardo1984"
//#define WIFI_SSID     "Infitech"
//#define WIFI_PASSWORD "infitech#dpm"

// MQTT
#define NOME_DO_DISPOSITIVO "bitdog1ab"
//#define IP_DO_BROKER       "192.168.1.136"
#define IP_DO_BROKER       "192.168.15.6"
#define USER_DO_BROKER     "sistema"
#define SENHA_DO_BROKER    "12345"
#define CANAL_DO_BROKER    "leituras"

// Fila MQTT
#define QUEUE_SIZE 20
QueueHandle_t mqttQueue;

// Flags
bool wifiConnected = false;
volatile bool sensorsReady = false;

// mqttConnected vem de mqtt_comm.c
extern volatile bool mqttConnected;

// machine learning
tinyml_input_t in;

// ================= TASKS =================
void vWifiTask(void *pvParameters) {
    (void) pvParameters;
    static uint32_t lastTry = 0;

    for (;;) {

        if (!wifiConnected) {
            printf("[WiFi Task] Conectando...\n");

            if (connect_to_wifi(WIFI_SSID, WIFI_PASSWORD)) {
                wifiConnected = true;
                printf("[WiFi Task] Conectado!\n");
            } else {
                printf("[WiFi Task] Falha, tentando novamente...\n");
            }
        }

        if (wifiConnected && !mqttConnected &&
            to_ms_since_boot(get_absolute_time()) - lastTry > 15000) {

            lastTry = to_ms_since_boot(get_absolute_time());

            printf("[WiFi Task] Conectando ao MQTT...\n");

            mqtt_setup(
                NOME_DO_DISPOSITIVO,
                IP_DO_BROKER,
                USER_DO_BROKER,
                SENHA_DO_BROKER
            );
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void vSensorsTask(void *pvParameters) {
    (void) pvParameters;
    sensors_data_t data;

    const TickType_t readInterval = pdMS_TO_TICKS(2000); // 2s entre leituras
    TickType_t lastRead = 0;

    // espera sensores prontos
    while (!sensorsReady) {
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    for (;;) {
        TickType_t now = xTaskGetTickCount();

        // 🔹 Leitura dos sensores a cada 2s
        if (now - lastRead >= readInterval) {
            lastRead = now;

            if (sensors_read(&data)) {
                if (wifiConnected) {
                    if (xQueueSend(mqttQueue, &data, 0) != pdPASS) {
                        printf("[Sensors Task] Fila MQTT cheia!\n");
                    }
                }
            } else {
                printf("[Sensors Task] Erro ao ler sensores!\n");
            }
        }

        // dentro do loop principal da task
        led_blink(LED_G, 500); // piscando a cada 500ms
        vTaskDelay(pdMS_TO_TICKS(10)); // curto delay para liberar CPU

        vTaskDelay(pdMS_TO_TICKS(10)); // delay curto para não travar
    }
}

void vMqttTask(void *pvParameters) {
    (void) pvParameters;
    sensors_data_t data;
    char payload[128];

    for (;;) {
        // 🔹 Consome a fila
        if (xQueueReceive(mqttQueue, &data, pdMS_TO_TICKS(500))) {

            if (!wifiConnected || !mqttConnected) {
                // descarta enquanto reconecta
                continue;
            }

            // prepara payload
            snprintf(payload, sizeof(payload),
                "{ \"temp\": %.1f, \"hum\": %.1f, \"lux\": %.0f }",
                data.aht_temperature,
                data.aht_humidity,
                data.lux
            );

            // classificação ML
            in.temperatura  = data.aht_temperature;
            in.umidade      = data.aht_humidity;
            in.luminosidade = data.lux;

            ambiente_t classe = tinyml_predict(&in);

            /*snprintf(payload, sizeof(payload),
                "{\"temp\":%.2f,\"umidade\":%.2f,\"lux\":%.2f,\"classe\":%d}",
                in.temperatura, in.umidade, in.luminosidade, classe);*/

            snprintf(payload, sizeof(payload), "{\"temp\":%.2f}", in.temperatura);

            // publica no broker
            if (!mqtt_comm_publish(
                    CANAL_DO_BROKER,
                    (uint8_t*)payload,
                    strlen(payload))) {
                printf("[MQTT Task] Erro ao publicar MQTT\n");
            } else {
                // 🔹 Toca buzzer por 50ms ao publicar
                tone(BUZZER_PIN, 1000, 50);
            }
        }

        // 🔹 LED piscando para indicar atividade MQTT (opcional)
        led_blink(LED_B, 300);  // pisca azul a cada 300ms

        vTaskDelay(pdMS_TO_TICKS(10)); // delay curto para não travar
    }
}

void vLwipTask(void *pvParameters) {
    (void) pvParameters;

    for (;;) {
        cyw43_arch_poll();
        sys_check_timeouts();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

// ================= MAIN =================
int main(void) {
    stdio_init_all();
    sleep_ms(2000);

    printf("[Main] Iniciando sistema...\n");

    if (cyw43_arch_init()) {
        printf("[Main] ERRO CYW43\n");
        while (1);
    }

    cyw43_arch_enable_sta_mode();
    printf("[Main] CYW43 pronto\n");

    sensors_init();
    inicializa_buzzer();
    setup_led();
    sensorsReady = true;

    mqttQueue = xQueueCreate(QUEUE_SIZE, sizeof(sensors_data_t));

    xTaskCreate(vSensorsTask, "Sensors", 1024, NULL, 1, NULL);
    xTaskCreate(vWifiTask,    "WiFi",    2048, NULL, 2, NULL);
    xTaskCreate(vMqttTask,    "MQTT",    4096, NULL, 2, NULL);
    xTaskCreate(vLwipTask,    "lwip",    1024, NULL, 3, NULL);

    vTaskStartScheduler();

    while (1);
}
