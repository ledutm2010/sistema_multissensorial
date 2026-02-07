#ifndef ATUADORES_H
#define ATUADORES_H

#include "pico/stdlib.h"
#include "FreeRTOS.h"
#include "task.h"

// ================= LED =================
#define LED_G 11
#define LED_B 12
#define LED_R 13

void setup_led(void);
void led_set(uint led, bool state);            
void led_blink(uint led, uint interval_ms);     

// ================= Buzzer =================
#define BUZZER_PIN 21

void inicializa_buzzer(void);
void tone(uint buzzer, uint frequencia, uint duracao); 

#endif 
