#include <string.h>
#include <stdio.h>
#include "cartoes.h"
#include "esp_log.h"

typedef struct {
    uint8_t tam;
    uint8_t uid[7];
} cartao_t;

static const cartao_t LISTA[] = {
    {4, {0xDE, 0xAD, 0xBE, 0xEF}},
};

#define QTD (sizeof(LISTA) / sizeof(LISTA[0]))

bool cartao_autorizado(const uint8_t *uid, uint8_t tam)
{
    for (int i = 0; i < (int)QTD; i++) {
        if (LISTA[i].tam == tam && memcmp(LISTA[i].uid, uid, tam) == 0) {
            return true;
        }
    }

    // imprime o UID no formato da LISTA para facilitar o cadastro
    char txt[64];
    int p = snprintf(txt, sizeof(txt), "{%d, {", tam);
    for (int i = 0; i < tam; i++) {
        p += snprintf(txt + p, sizeof(txt) - p, "0x%02X%s", uid[i], i < tam - 1 ? ", " : "");
    }
    snprintf(txt + p, sizeof(txt) - p, "}},");
    ESP_LOGW("CARTOES", "Não autorizado: %s", txt);
    return false;
}
