/**
 * @file drv_adc.h
 * @brief Driver del conversor A/D de 10 bits por sondeo para canales AN0..AN2.
 * @layer Drivers / HAL (Capa 1)
 * @reqs MO-10, MO-30, MO-40
 */

#ifndef DRV_ADC_H
#define DRV_ADC_H

#include <stdint.h>

/**
 * @brief Inicializa el modulo ADC en modo 10 bits justificado a la derecha.
 * @return Ninguno.
 * @note Desactiva comparadores C1/C2 y CVREF, configura AN0..AN2 (RA0..RA2) como
 *       entradas analogicas y deja ANSELH=0x00 (RB0 digital para depuracion).
 */
void drv_adc_inicializar(void);

/**
 * @brief Realiza una conversion A/D de 10 bits en el canal indicado.
 * @param canal Numero de canal analogico (0 = AN0 ruido, 1 = AN1 humedad, 2 = AN2 temperatura).
 * @return Resultado de 10 bits justificado a la derecha (0..1023).
 * @note Espera acotada en hardware (~20 us adquisicion + 11 TAD = 23.9 us conversion).
 */
uint16_t drv_adc_leerCanal(uint8_t canal);

#endif /* DRV_ADC_H */
