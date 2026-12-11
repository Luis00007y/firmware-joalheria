#pragma once
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_adc/adc_oneshot.h"

// NFC (PN532 em modo HSU)
#define PINO_NFC_TX     GPIO_NUM_17
#define PINO_NFC_RX     GPIO_NUM_16
#define UART_NFC        UART_NUM_2

// Entradas (acionado = 0)
#define PINO_PORTA          GPIO_NUM_18
#define PINO_BOTAO          GPIO_NUM_23
#define PINO_FIM_TRAVADO    GPIO_NUM_34
#define PINO_FIM_DESTRAVADO GPIO_NUM_35

// Motor (A4988)
#define PINO_STEP       GPIO_NUM_25
#define PINO_DIR        GPIO_NUM_26
#define PINO_EN_MOTOR   GPIO_NUM_27

// Saídas
#define PINO_SIRENE     GPIO_NUM_13
#define PINO_LED        GPIO_NUM_2

// Medição da fonte (GPIO33 = ADC1 canal 5)
#define CANAL_FONTE     ADC_CHANNEL_5

// Tempos em ms
#define TEMPO_ALARME_MS     15000
#define TEMPO_PARA_ABRIR_MS 10000
#define TEMPO_FECHADA_MS     1000

// Motor: 1/8 de passo -> 1600 pulsos por volta, fuso de 2 mm por volta
#define PULSOS_MAXIMOS      16000   // 20 mm
#define INTERVALO_PULSO_US    300
#define SENTIDO_DESTRAVAR       1

// Fonte: divisor 39k/10k
#define LIMITE_BATERIA_MV   13200
