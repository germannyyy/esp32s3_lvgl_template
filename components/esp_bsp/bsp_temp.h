#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Instala y habilita el sensor de temperatura interno del chip. */
esp_err_t bsp_temp_init(void);

/** Lee la temperatura en °C. ESP_ERR_INVALID_STATE si no se inicializó. */
esp_err_t bsp_temp_get_celsius(float *celsius);

#ifdef __cplusplus
}
#endif
