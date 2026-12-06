/**
 * @file srv_humedad.c
 * @brief Implementacion del servicio de humedad HIH-4000 (AN1) con compensacion termica entera.
 * @layer Servicios / Sensores (Capa 2)
 * @reqs MO-30, MO-40, PC-20
 */

#include <stdint.h>
#include "config/config_sistema.h"
#include "drivers/drv_adc.h"
#include "servicios/sensores/srv_humedad.h"

/** Limite inferior de cuentas ADC correspondiente a Vout <= 0.16 * Vdd (0 %RH) */
#define HUMEDAD_ADC_MIN     163U

/** Valor maximo valido del ADC de 10 bits y tope de humedad en decimas (100.0 %RH) */
#define HUMEDAD_ADC_MAX     1023U
#define HUMEDAD_DECIMAS_MAX 1000U

uint16_t srv_humedad_convertir(uint16_t adc, uint8_t temp_c)
{
    uint32_t rh_decimas;
    uint32_t divisor_temp;

    /* Por debajo de 0.16 * 1024 = 163.84 el sensor indica 0 %RH (evita subdesbordamiento) */
    if (adc <= HUMEDAD_ADC_MIN)
    {
        return 0U;
    }

    /* Acotar al rango fisico de 10 bits para evitar desbordamiento de 32 bits */
    if (adc > HUMEDAD_ADC_MAX)
    {
        adc = HUMEDAD_ADC_MAX;
    }

    /*
     * HIH-4000 (Vdd = 5 V, Vout/Vdd = 0.0062 * RH + 0.16):
     *   RH_sensor [%]       = (adc / 1024 - 0.16) / 0.0062
     *   RH_sensor [decimas] = (adc * 6250 - 1024000) / 3968
     */
    rh_decimas = ((((uint32_t)adc * 6250UL) - 1024000UL) + 1984UL) / 3968UL;

    /*
     * Compensacion termica HIH-4000:
     *   RH_real = RH_sensor / (1.0546 - 0.00216 * T)
     * Escala entera x100000: divisor en [50380, 105460] para temp_c en [0, 255].
     * Ambas divisiones redondean al entero mas proximo (sumando divisor / 2).
     */
    divisor_temp = 105460UL - (216UL * (uint32_t)temp_c);
    rh_decimas   = ((rh_decimas * 100000UL) + (divisor_temp / 2UL)) / divisor_temp;

    if (rh_decimas > (uint32_t)HUMEDAD_DECIMAS_MAX)
    {
        rh_decimas = (uint32_t)HUMEDAD_DECIMAS_MAX;
    }

    return (uint16_t)rh_decimas;
}

uint16_t srv_humedad_leerHumedad(uint8_t temp_c)
{
    uint16_t adc = drv_adc_leerCanal(ADC_CANAL_HUMEDAD);

    return srv_humedad_convertir(adc, temp_c);
}

uint16_t srv_humedad_formatearProtocolo(uint16_t decimas)
{
    if (decimas > HUMEDAD_DECIMAS_MAX)
    {
        decimas = HUMEDAD_DECIMAS_MAX;
    }

#if (PROTO_HUMEDAD_DECIMAS == 1)
    return decimas;
#else
    /* Redondeo al porcentaje entero mas proximo (0..100 %RH) */
    return (uint16_t)((decimas + 5U) / 10U);
#endif
}
