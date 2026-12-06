/**
 * @file drv_spi_sw.h
 * @brief Driver SPI por software para control de la tira de LEDs SK9822.
 * @layer Drivers / HAL (Capa 1)
 * @reqs AC-10, G-01
 */

#ifndef DRV_SPI_SW_H
#define DRV_SPI_SW_H

#include <stdint.h>

/**
 * @brief Configura los pines SPI por software segun la PCB lampara-hw y los deja en reposo bajo.
 * @return Ninguno.
 * @note PCB lampara-hw: RC0 (/SCK) salida, RC1 (/SDO) salida, RA5 (SDI sin conectar)
 *       salida a 0 para evitar una entrada flotante (el byte leido se descarta).
 *       Requiere drv_timer_inicializar() con T1OSCEN=0 y drv_adc_inicializar() con ANSEL=0x07.
 */
void drv_spi_sw_inicializar(void);

/**
 * @brief Transfiere un byte por el bus SPI software (MSB primero).
 * @param dato Byte a enviar por /SDO (RC1).
 * @return Byte leido simultaneamente por SDI (RA5; siempre 0 en esta PCB).
 * @note Ejecucion acotada a 8 ciclos de reloj por software.
 */
uint8_t drv_spi_sw_enviarByte(uint8_t dato);

/**
 * @brief Envia un buffer completo de bytes consecutivos por el bus SPI software.
 * @param datos Puntero al array de bytes a transmitir.
 * @param len Numero de bytes a transmitir.
 * @return Ninguno.
 * @note Ignora la llamada de forma segura si datos es nulo o len es 0.
 */
void drv_spi_sw_enviarTrama(const uint8_t *datos, uint8_t len);

#endif /* DRV_SPI_SW_H */
