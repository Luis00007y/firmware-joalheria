#pragma once
#include <stdint.h>
#include <stdbool.h>

bool cartao_autorizado(const uint8_t *uid, uint8_t tam);
