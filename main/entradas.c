#include "entradas.h"
#include "config.h"

void entradas_iniciar(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << PINO_PORTA) | (1ULL << PINO_BOTAO) |
                        (1ULL << PINO_FIM_TRAVADO) | (1ULL << PINO_FIM_DESTRAVADO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,   // 34 e 35 não têm pull-up interno
    };
    gpio_config(&cfg);
}

bool porta_aberta(void)
{
    return gpio_get_level(PINO_PORTA) == 1;
}

// true só na borda de descida (quando o botão é apertado)
bool botao_apertado(void)
{
    static int anterior = 1;
    int atual = gpio_get_level(PINO_BOTAO);
    bool apertou = (anterior == 1 && atual == 0);
    anterior = atual;
    return apertou;
}

bool fim_travado(void)
{
    return gpio_get_level(PINO_FIM_TRAVADO) == 0;
}

bool fim_destravado(void)
{
    return gpio_get_level(PINO_FIM_DESTRAVADO) == 0;
}
