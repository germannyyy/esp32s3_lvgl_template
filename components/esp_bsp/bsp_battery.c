#include "bsp_battery.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"


#include "esp_log.h"

static char *TAG = "bsp_battery";


static adc_oneshot_unit_handle_t adc1_handle;
static adc_cali_handle_t adc1_cali_chan0_handle = NULL;
static bool do_calibration1_chan0;


static bool example_adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle)
{
    adc_cali_handle_t handle = NULL;
    esp_err_t ret = ESP_FAIL;
    bool calibrated = false;

#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    if (!calibrated)
    {
        ESP_LOGI(TAG, "calibration scheme version is %s", "Curve Fitting");
        adc_cali_curve_fitting_config_t cali_config = {
            .unit_id = unit,
            .chan = channel,
            .atten = atten,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        ret = adc_cali_create_scheme_curve_fitting(&cali_config, &handle);
        if (ret == ESP_OK)
        {
            calibrated = true;
        }
    }
#endif

#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    if (!calibrated)
    {
        ESP_LOGI(TAG, "calibration scheme version is %s", "Line Fitting");
        adc_cali_line_fitting_config_t cali_config = {
            .unit_id = unit,
            .atten = atten,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        ret = adc_cali_create_scheme_line_fitting(&cali_config, &handle);
        if (ret == ESP_OK)
        {
            calibrated = true;
        }
    }
#endif

    *out_handle = handle;
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "Calibration Success");
    }
    else if (ret == ESP_ERR_NOT_SUPPORTED || !calibrated)
    {
        ESP_LOGW(TAG, "eFuse not burnt, skip software calibration");
    }
    else
    {
        ESP_LOGE(TAG, "Invalid arg or no memory");
    }

    return calibrated;
}


void bsp_battery_init(void)
{

    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = BSP_BATTERY_ADC_UNIT,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));
    //-------------ADC1 Config---------------//
    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = BSP_BATTERY_ADC_ATTEN,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, BSP_BATTERY_ADC_CHANNEL, &config));

    //-------------ADC1 Calibration Init---------------//

    do_calibration1_chan0 = example_adc_calibration_init(BSP_BATTERY_ADC_UNIT, BSP_BATTERY_ADC_CHANNEL, BSP_BATTERY_ADC_ATTEN, &adc1_cali_chan0_handle);
}


void bsp_battery_get_voltage(float *voltage, uint16_t *adc_value)
{
    int adc_raw;
    int voltage_int;
    
    ESP_ERROR_CHECK(adc_oneshot_read(adc1_handle, BSP_BATTERY_ADC_CHANNEL, &adc_raw));
    
    // ESP_LOGI(TAG, "ADC%d Channel[%d] Raw Data: %d", ADC_UNIT_1 + 1, BSP_BATTERY_ADC_CHANNEL, adc_raw);
    if (do_calibration1_chan0)
    {
        ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc1_cali_chan0_handle, adc_raw, &voltage_int));
        *voltage = (voltage_int / 1000.0f) * 3.0; 

        if (adc_value)
        {
            *adc_value = adc_raw;
        }   
    }
}

#define BATTERY_SAMPLES 8

/* Curva Li-ion por tramos, de mayor a menor voltaje */
static const struct { float v; int pct; } s_curve[] = {
    {4.20f, 100}, {4.10f, 90}, {4.00f, 79}, {3.90f, 65}, {3.80f, 50},
    {3.70f, 32},  {3.60f, 18}, {3.50f, 8},  {3.30f, 0},
};
#define CURVE_LEN (sizeof(s_curve) / sizeof(s_curve[0]))

int bsp_battery_get_percent(float *out_voltage)
{
    float sum = 0.0f;
    int n = 0;

    for (int i = 0; i < BATTERY_SAMPLES; i++) {
        float v = -1.0f;                  /* el BSP no escribe v si falló la calibración */
        bsp_battery_get_voltage(&v, NULL);
        if (v > 0.0f) {
            sum += v;
            n++;
        }
    }
    if (n == 0) {
        return -1;
    }

    float v = sum / n;
    if (out_voltage) {
        *out_voltage = v;
    }

    if (v >= s_curve[0].v) {
        return 100;
    }
    if (v <= s_curve[CURVE_LEN - 1].v) {
        return 0;
    }
    for (size_t i = 0; i + 1 < CURVE_LEN; i++) {
        if (v >= s_curve[i + 1].v) {
            float t = (v - s_curve[i + 1].v) / (s_curve[i].v - s_curve[i + 1].v);
            return (int)(s_curve[i + 1].pct + t * (s_curve[i].pct - s_curve[i + 1].pct) + 0.5f);
        }
    }
    return 0;
}