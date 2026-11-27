#ifndef __BSP_BUTTON_H__
#define __BSP_BUTTON_H__

#include "esp_err.h"
#include "driver/gpio.h"

/* BOOT button of the Waveshare ESP32-S3-Touch-LCD-2. Change it here if the
 * schematic says otherwise. */
#define BSP_BUTTON_GPIO          GPIO_NUM_0
#define BSP_BUTTON_ACTIVE_LEVEL  0

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*bsp_button_cb_t)(void *arg);

esp_err_t bsp_button_init(void);

/**
 * Register a single-click callback.
 * WARNING: the callback runs in the esp_timer task, NOT in LVGL context.
 * Never call lv_* from it; hand the event to the UI with ui_update_cmd().
 */
esp_err_t bsp_button_register_click_cb(bsp_button_cb_t cb, void *arg);

#ifdef __cplusplus
}
#endif

#endif