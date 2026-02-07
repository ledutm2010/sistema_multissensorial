#include "headers/wifi_conn.h"
#include "pico/cyw43_arch.h"
#include <stdio.h>

bool connect_to_wifi(const char* ssid, const char* password) {
    printf("[WiFi] Conectando em %s...\n", ssid);

    int result = cyw43_arch_wifi_connect_timeout_ms(
        ssid,
        password,
        CYW43_AUTH_WPA2_AES_PSK,
        30000
    );

    printf("[WiFi] Resultado da conexão: %d\n", result);

    if (result == 0) {
        printf("[WiFi] Conectado com sucesso\n");
        return true;
    }

    printf("[WiFi] Falha ao conectar\n");
    return false;
}
