#ifndef __BSP_BATTERY_H__
#define __BSP_BATTERY_H__
#include <stdio.h>
#include <stdint.h>

#define BSP_BATTERY_ADC_CHANNEL   ADC_CHANNEL_4
#define BSP_BATTERY_ADC_ATTEN     ADC_ATTEN_DB_12
#define BSP_BATTERY_ADC_UNIT      ADC_UNIT_1

#ifdef __cplusplus
extern "C" {
#endif

void bsp_battery_init(void);
void bsp_battery_get_voltage(float *voltage, uint16_t *adc_value);
/**
 * Porcentaje de batería (0-100), promediando 8 lecturas.
 * Devuelve -1 si no hay lectura válida (ADC sin calibrar).
 * Si out_voltage no es NULL, recibe el voltaje promedio.
 */
int bsp_battery_get_percent(float *out_voltage);
#ifdef __cplusplus
}
#endif


#endif