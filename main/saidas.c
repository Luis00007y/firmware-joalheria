#include "saidas.h"
#include "config.h"

void saidas_iniciar(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << PINO_SIRENE) | (1ULL << PINO_LED),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&cfg);
    sirene(false);
    led(false);
}

void sirene(bool ligar)
{
    gpio_set_level(PINO_SIRENE, ligar);
}

void led(bool ligar)
{
    gpio_set_level(PINO_LED, ligar);
}
