#include "motor.h"
#include "entradas.h"
#include "config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"
#include "esp_log.h"

static const char *TAG = "MOTOR";

void motor_iniciar(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << PINO_STEP) | (1ULL << PINO_DIR) | (1ULL << PINO_EN_MOTOR),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&cfg);
    gpio_set_level(PINO_EN_MOTOR, 1);   // EN ativo em 0
}

// Gira até o fim de curso ou até PULSOS_MAXIMOS
static bool girar(int sentido, bool (*chegou)(void))
{
    gpio_set_level(PINO_DIR, sentido);
    gpio_set_level(PINO_EN_MOTOR, 0);
    esp_rom_delay_us(1000);

    bool ok = false;
    for (int i = 0; i < PULSOS_MAXIMOS; i++) {
        if (chegou()) {
            ok = true;
            break;
        }
        gpio_set_level(PINO_STEP, 1);
        esp_rom_delay_us(5);
        gpio_set_level(PINO_STEP, 0);
        esp_rom_delay_us(INTERVALO_PULSO_US);

        if (i % 1000 == 999) vTaskDelay(1);   // evita o watchdog
    }

    gpio_set_level(PINO_EN_MOTOR, 1);
    if (!ok) ESP_LOGE(TAG, "Fim de curso não acionado");
    return ok;
}

bool motor_destravar(void)
{
    ESP_LOGI(TAG, "Destravando");
    return girar(SENTIDO_DESTRAVAR, fim_destravado);
}

bool motor_travar(void)
{
    ESP_LOGI(TAG, "Travando");
    return girar(!SENTIDO_DESTRAVAR, fim_travado);
}
