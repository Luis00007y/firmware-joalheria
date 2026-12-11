#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"

#include "config.h"
#include "entradas.h"
#include "saidas.h"
#include "motor.h"
#include "energia.h"
#include "nfc.h"
#include "cartoes.h"

static const char *TAG = "SISTEMA";

typedef enum { TRANCADA, DESTRAVADA, ALARME } estado_t;

static estado_t estado;
static int64_t aberta_desde;
static int64_t fechada_desde;
static int64_t destravou_em;
static bool ja_abriu;
static bool alarme_violacao;   // true: porta forçada / false: 15 s aberta

static int64_t agora(void)
{
    return esp_timer_get_time() / 1000;   // ms
}

static void ir_para_trancada(void)
{
    motor_travar();
    sirene(false);
    estado = TRANCADA;
    ESP_LOGI(TAG, "TRANCADA");
}

static void ir_para_destravada(void)
{
    motor_destravar();
    sirene(false);
    destravou_em = agora();
    ja_abriu = false;
    aberta_desde = 0;
    fechada_desde = 0;
    estado = DESTRAVADA;
    ESP_LOGI(TAG, "DESTRAVADA");
}

static void ir_para_alarme(bool violacao)
{
    alarme_violacao = violacao;
    sirene(true);
    estado = ALARME;
    ESP_LOGW(TAG, "ALARME (%s)", violacao ? "porta forçada" : "porta aberta há 15 s");
}

static void estado_trancada(bool cartao, bool botao)
{
    led(energia_na_bateria() && (agora() % 2000) < 100);   // pisca se estiver na bateria

    if (porta_aberta()) {
        ir_para_alarme(true);
    } else if (cartao || botao) {
        ir_para_destravada();
    }
}

static void estado_destravada(void)
{
    led(true);

    if (porta_aberta()) {
        ja_abriu = true;
        fechada_desde = 0;
        if (aberta_desde == 0) aberta_desde = agora();

        if (agora() - aberta_desde > TEMPO_ALARME_MS) {
            ir_para_alarme(false);
        }
    } else {
        aberta_desde = 0;
        if (fechada_desde == 0) fechada_desde = agora();

        bool fechou = ja_abriu && (agora() - fechada_desde > TEMPO_FECHADA_MS);
        bool nao_abriu = !ja_abriu && (agora() - destravou_em > TEMPO_PARA_ABRIR_MS);

        if (fechou || nao_abriu) {
            ir_para_trancada();
        }
    }
}

static void estado_alarme(bool cartao)
{
    led((agora() / 150) % 2);

    if (cartao) {
        ir_para_destravada();
    } else if (!alarme_violacao && !porta_aberta()) {
        ir_para_trancada();
    }
}

void app_main(void)
{
    entradas_iniciar();
    saidas_iniciar();
    motor_iniciar();
    energia_iniciar();
    bool tem_nfc = nfc_iniciar();

    ESP_LOGI(TAG, "Fonte: %d mV", energia_ler_mv());

    if (porta_aberta()) {
        ir_para_destravada();
    } else {
        ir_para_trancada();
    }

    int voltas = 0;
    while (1) {
        bool botao = botao_apertado();

        // lê o NFC a cada 250 ms
        bool cartao = false;
        if (tem_nfc && ++voltas >= 5) {
            voltas = 0;
            uint8_t uid[7], tam;
            static int64_t ultimo_cartao = -5000;
            if (agora() - ultimo_cartao > 3000 && nfc_ler_cartao(uid, &tam)) {
                cartao = cartao_autorizado(uid, tam);
                if (cartao) ultimo_cartao = agora();
            }
        }

        switch (estado) {
        case TRANCADA:   estado_trancada(cartao, botao); break;
        case DESTRAVADA: estado_destravada();            break;
        case ALARME:     estado_alarme(cartao);          break;
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
