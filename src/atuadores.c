#include "headers/atuadores.h"

// ================= LED =================
void setup_led(void) {
    gpio_init(LED_G);
    gpio_init(LED_B);
    gpio_init(LED_R);

    gpio_set_dir(LED_G, GPIO_OUT);
    gpio_set_dir(LED_B, GPIO_OUT);
    gpio_set_dir(LED_R, GPIO_OUT);

    gpio_put(LED_G, 0);
    gpio_put(LED_B, 0);
    gpio_put(LED_R, 0);
}

void led_set(uint led, bool state) {
    gpio_put(led, state ? 1 : 0);
}

void led_blink(uint led, uint interval_ms) {
    static TickType_t lastBlink = 0;
    static bool state = false;

    TickType_t now = xTaskGetTickCount();
    if (now - lastBlink >= pdMS_TO_TICKS(interval_ms)) {
        lastBlink = now;
        state = !state;
        gpio_put(led, state);
    }
}

// ================= Buzzer =================
void inicializa_buzzer(void) {
    gpio_init(BUZZER_PIN);
    gpio_set_dir(BUZZER_PIN, GPIO_OUT);
    gpio_put(BUZZER_PIN, 0);
}

void tone(uint buzzer, uint frequencia, uint duracao) {
    uint32_t periodo = 1000000 / frequencia; 
    uint32_t meio_periodo = periodo / 2;    
    uint32_t ciclos = frequencia * duracao / 1000;

    for (uint32_t i = 0; i < ciclos; i++) {
        gpio_put(buzzer, 1); 
        sleep_us(meio_periodo);
        gpio_put(buzzer, 0); 
        sleep_us(meio_periodo);
    }
}
