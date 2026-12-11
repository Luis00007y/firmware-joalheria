#include "energia.h"
#include "config.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t calibracao;

void energia_iniciar(void)
{
    adc_oneshot_unit_init_cfg_t unidade = {.unit_id = ADC_UNIT_1};
    adc_oneshot_new_unit(&unidade, &adc);

    adc_oneshot_chan_cfg_t canal = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    adc_oneshot_config_channel(adc, CANAL_FONTE, &canal);

    adc_cali_line_fitting_config_t cali = {
        .unit_id = ADC_UNIT_1,
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    adc_cali_create_scheme_line_fitting(&cali, &calibracao);
}

int energia_ler_mv(void)
{
    int mv_pino = 0;
    adc_oneshot_get_calibrated_result(adc, calibracao, CANAL_FONTE, &mv_pino);
    return mv_pino * 49 / 10;   // (39k + 10k) / 10k
}

bool energia_na_bateria(void)
{
    return energia_ler_mv() < LIMITE_BATERIA_MV;
}
