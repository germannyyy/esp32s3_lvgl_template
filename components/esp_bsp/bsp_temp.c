#include "bsp_temp.h"

#include "driver/temperature_sensor.h"
#include "esp_check.h"
#include "esp_log.h"

static const char *TAG = "bsp_temp";
static temperature_sensor_handle_t s_tsens = NULL;

esp_err_t bsp_temp_init(void)
{
    if (s_tsens != NULL) {
        return ESP_OK;
    }
    temperature_sensor_config_t cfg = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    ESP_RETURN_ON_ERROR(temperature_sensor_install(&cfg, &s_tsens), TAG, "install failed");
    ESP_RETURN_ON_ERROR(temperature_sensor_enable(s_tsens), TAG, "enable failed");
    return ESP_OK;
}

esp_err_t bsp_temp_get_celsius(float *celsius)
{
    ESP_RETURN_ON_FALSE(celsius != NULL, ESP_ERR_INVALID_ARG, TAG, "null arg");
    ESP_RETURN_ON_FALSE(s_tsens != NULL, ESP_ERR_INVALID_STATE, TAG, "not initialized");
    return temperature_sensor_get_celsius(s_tsens, celsius);
}