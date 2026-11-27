#include "bsp_button.h"

#include "iot_button.h"
#include "button_gpio.h"
#include "esp_check.h"
#include "esp_log.h"

static const char *TAG = "bsp_button";

static button_handle_t s_btn = NULL;
static bsp_button_cb_t s_user_cb = NULL;
static void *s_user_arg = NULL;

static void on_single_click(void *btn_handle, void *usr_data)
{
    (void)btn_handle;
    (void)usr_data;
    if (s_user_cb) {
        s_user_cb(s_user_arg);
    }
}

esp_err_t bsp_button_init(void)
{
    if (s_btn != NULL) {
        return ESP_OK;
    }
    const button_config_t btn_cfg = { 0 };   /* default press timings */
    const button_gpio_config_t gpio_cfg = {
        .gpio_num = BSP_BUTTON_GPIO,
        .active_level = BSP_BUTTON_ACTIVE_LEVEL,
    };
    ESP_RETURN_ON_ERROR(iot_button_new_gpio_device(&btn_cfg, &gpio_cfg, &s_btn),
                        TAG, "button create failed");
    return ESP_OK;
}

esp_err_t bsp_button_register_click_cb(bsp_button_cb_t cb, void *arg)
{
    ESP_RETURN_ON_FALSE(s_btn != NULL, ESP_ERR_INVALID_STATE, TAG, "not initialized");
    ESP_RETURN_ON_FALSE(cb != NULL, ESP_ERR_INVALID_ARG, TAG, "null callback");
    s_user_cb = cb;
    s_user_arg = arg;
    return iot_button_register_cb(s_btn, BUTTON_SINGLE_CLICK, NULL, on_single_click, NULL);
}