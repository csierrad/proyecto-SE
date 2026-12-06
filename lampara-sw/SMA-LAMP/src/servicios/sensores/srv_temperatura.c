/**
 * @file srv_temperatura.c
 * @brief Implementacion del servicio de temperatura LM35 (AN2) en aritmetica entera.
 * @layer Servicios / Sensores (Capa 2)
 * @reqs MO-30, MO-40, PC-20, PC-50
 */

#include <stdint.h>
#include "config/config_sistema.h"
#include "drivers/drv_adc.h"
#include "servicios/sensores/srv_temperatura.h"

/** Ultima temperatura valida calculada en grados Celsius */
static uint8_t ultima_temperatura = 0U;

uint8_t srv_temperatura_convertir(uint16_t adc)
{
    uint32_t temp;

    /*
     * LM35: Vout = 10 mV / degC, amplificada por el CA con ganancia G = G10 / 10.
     * Con Vref = 5.00 V y ADC de 10 bits (1024 pasos):
     *   V_AN2 [mV] = adc * 5000 / 1024
     *   T [degC]   = V_AN2 / (10 mV * G) = (adc * 5000) / (1024 * G10)
     * Con G10 = 10 (LM35 directo) se reduce a (adc * 500) / 1024.
     * Se suma la mitad del divisor para redondear al entero mas proximo (PC-50).
     */
    temp = (((uint32_t)adc * 5000UL) + (512UL * (uint32_t)TEMP_GANANCIA_CA_X10)) /
           (1024UL * (uint32_t)TEMP_GANANCIA_CA_X10);

    /* Saturar a 255 degC para ajustar al rango de uint8_t del protocolo */
    if (temp > 255UL)
    {
        temp = 255UL;
    }

    return (uint8_t)temp;
}

uint8_t srv_temperatura_leerTemperatura(void)
{
    uint16_t adc = drv_adc_leerCanal(ADC_CANAL_TEMPERATURA);

    ultima_temperatura = srv_temperatura_convertir(adc);

    return ultima_temperatura;
}

uint8_t srv_temperatura_obtenerUltima(void)
{
    return ultima_temperatura;
}
