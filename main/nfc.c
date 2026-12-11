// PN532 via UART (HSU), 115200 bps
// Quadro: 00 00 FF | LEN | LCS | D4 | CMD | dados | DCS | 00

#include <string.h>
#include "nfc.h"
#include "config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "NFC";

#define CMD_SAM_CONFIG   0x14
#define CMD_RF_CONFIG    0x32
#define CMD_LER_CARTAO   0x4A   // InListPassiveTarget

static void enviar(uint8_t cmd, const uint8_t *dados, uint8_t n)
{
    uint8_t q[32];
    uint8_t i = 0, tam = n + 2, soma = 0xD4 + cmd;

    q[i++] = 0x00; q[i++] = 0x00; q[i++] = 0xFF;
    q[i++] = tam;
    q[i++] = (uint8_t)(0x100 - tam);
    q[i++] = 0xD4;
    q[i++] = cmd;
    for (uint8_t k = 0; k < n; k++) {
        q[i++] = dados[k];
        soma += dados[k];
    }
    q[i++] = (uint8_t)(0x100 - soma);
    q[i++] = 0x00;

    uart_flush_input(UART_NFC);
    uart_write_bytes(UART_NFC, q, i);
}

static bool ler_byte(uint8_t *b, int ms)
{
    return uart_read_bytes(UART_NFC, b, 1, pdMS_TO_TICKS(ms)) == 1;
}

// Retorna nº de bytes de dados, 0 se for ACK, -1 se erro
static int ler_quadro(uint8_t *dados, int max, int ms)
{
    uint8_t b, anterior = 0xAA;

    while (1) {   // procura 00 FF
        if (!ler_byte(&b, ms)) return -1;
        if (anterior == 0x00 && b == 0xFF) break;
        anterior = b;
    }

    uint8_t tam, check;
    if (!ler_byte(&tam, 20) || !ler_byte(&check, 20)) return -1;
    if (tam == 0x00 && check == 0xFF) {   // ACK
        ler_byte(&b, 20);
        return 0;
    }
    if ((uint8_t)(tam + check) != 0) return -1;

    uint8_t buf[64];
    if (tam > sizeof(buf)) return -1;
    if (uart_read_bytes(UART_NFC, buf, tam + 2, pdMS_TO_TICKS(50)) != tam + 2) return -1;

    int n = tam - 2;   // tira D5 e CMD+1
    if (buf[0] != 0xD5 || n < 0 || n > max) return -1;
    memcpy(dados, &buf[2], n);
    return n;
}

static int comando(uint8_t cmd, const uint8_t *dados, uint8_t qtd, uint8_t *resp, int max)
{
    enviar(cmd, dados, qtd);
    if (ler_quadro(resp, max, 50) != 0) return -1;   // espera ACK
    int n = ler_quadro(resp, max, 200);
    if (n < 0) {   // timeout: cancela o comando
        const uint8_t ack[] = {0x00, 0x00, 0xFF, 0x00, 0xFF, 0x00};
        uart_write_bytes(UART_NFC, ack, sizeof(ack));
    }
    return n;
}

bool nfc_iniciar(void)
{
    uart_config_t cfg = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_driver_install(UART_NFC, 256, 0, 0, NULL, 0);
    uart_param_config(UART_NFC, &cfg);
    uart_set_pin(UART_NFC, PINO_NFC_TX, PINO_NFC_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    // wakeup do HSU
    const uint8_t acordar[] = {0x55, 0x55, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uart_write_bytes(UART_NFC, acordar, sizeof(acordar));
    vTaskDelay(pdMS_TO_TICKS(50));

    uint8_t resp[16];
    const uint8_t sam[] = {0x01, 0x14, 0x01};   // modo normal
    if (comando(CMD_SAM_CONFIG, sam, sizeof(sam), resp, sizeof(resp)) < 0) {
        ESP_LOGE(TAG, "PN532 não respondeu");
        return false;
    }

    const uint8_t rf[] = {0x05, 0xFF, 0x01, 0x02};   // MaxRetries
    comando(CMD_RF_CONFIG, rf, sizeof(rf), resp, sizeof(resp));

    ESP_LOGI(TAG, "PN532 ok");
    return true;
}

bool nfc_ler_cartao(uint8_t *uid, uint8_t *tam)
{
    const uint8_t param[] = {0x01, 0x00};   // 1 cartão, ISO14443A
    uint8_t r[32];
    int n = comando(CMD_LER_CARTAO, param, sizeof(param), r, sizeof(r));

    // r[0] = nº de cartões, r[5] = tamanho do UID, r[6..] = UID
    if (n < 6 || r[0] == 0 || r[5] > 7 || n < 6 + r[5]) return false;

    *tam = r[5];
    memcpy(uid, &r[6], *tam);
    return true;
}
