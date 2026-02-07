#include "lwip/apps/mqtt.h"
#include "pico/cyw43_arch.h"
#include "headers/mqtt_comm.h"
#include "lwipopts.h"
#include <stdbool.h>
#include <stdio.h>

volatile bool mqttConnected  = false;
volatile bool mqttConnecting = false;

static mqtt_client_t *client = NULL;
static bool clientDead = false; 

static void mqtt_connection_cb(mqtt_client_t *c,
                               void *arg,
                               mqtt_connection_status_t status) {

    mqttConnecting = false;

    if (status == MQTT_CONNECT_ACCEPTED) {
        mqttConnected = true;
        printf("[MQTT] Conectado ao broker\n");
    } else {
        mqttConnected = false;
        clientDead = true; 
        printf("[MQTT] Desconectado (status=%d)\n", status);
    }
}

void mqtt_setup(const char *client_id,
                const char *broker_ip,
                const char *user,
                const char *pass) {

    if (mqttConnected || mqttConnecting) return;

    if (clientDead && client) {
        cyw43_arch_lwip_begin();
        mqtt_client_free(client);
        cyw43_arch_lwip_end();
        client = NULL;
        clientDead = false;
    }

    if (!client) {
        client = mqtt_client_new();
        if (!client) {
            printf("[MQTT] Falha ao criar client\n");
            return;
        }
    }

    mqttConnecting = true;

    ip_addr_t broker_addr;
    if (!ip4addr_aton(broker_ip, &broker_addr)) {
        mqttConnecting = false;
        return;
    }

    struct mqtt_connect_client_info_t ci = {
        .client_id   = client_id,
        .client_user = user,
        .client_pass = pass,
        .keep_alive  = 30
    };

    printf("[MQTT] Tentando conectar em %s...\n", broker_ip);

    cyw43_arch_lwip_begin();
    err_t err = mqtt_client_connect(
        client,
        &broker_addr,
        1883,
        mqtt_connection_cb,
        NULL,
        &ci
    );
    cyw43_arch_lwip_end();

    if (err != ERR_OK) {
        mqttConnecting = false;
        clientDead = true;
        printf("[MQTT] mqtt_client_connect erro=%d\n", err);
    }
}

bool mqtt_comm_publish(const char *topic,
                       const uint8_t *data,
                       size_t len) {

    if (!mqttConnected || !client) return false;

    cyw43_arch_lwip_begin();
    err_t status = mqtt_publish(
        client,
        topic,
        data,
        len,
        0,
        0,
        NULL,
        NULL
    );
    cyw43_arch_lwip_end();

    if (status != ERR_OK) {
        printf("[MQTT] Publish erro=%d\n", status);
        mqttConnected = false;
        clientDead = true;
        return false;
    }

    return true;
}
