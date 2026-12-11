#pragma once
#include <stdint.h>
#include <stdbool.h>

bool nfc_iniciar(void);
bool nfc_ler_cartao(uint8_t *uid, uint8_t *tam);
