/**
 * @file srv_humedad.h
 * @brief Servicio de lectura y compensacion termica del sensor de humedad HIH-4000 (AN1).
 * @layer Servicios / Sensores (Capa 2)
 * @reqs MO-30, MO-40, PC-20
 */

#ifndef SRV_HUMEDAD_H
#define SRV_HUMEDAD_H

#include <stdint.h>

/**
 * @brief Convierte cuentas ADC de 10 bits del HIH-4000 a decimas de %RH compensadas.
 * @param adc Valor crudo del ADC (0..1023 cuentas).
 * @param temp_c Temperatura ambiente actual en grados Celsius (0..255).
 * @return Humedad relativa compensada en decimas de porcentaje (0..1000 = 0.0..100.0 %RH).
 * @note Para adc <= 163 devuelve 0; satura a 1000 decimas (100.0 %RH).
 */
uint16_t srv_humedad_convertir(uint16_t adc, uint8_t temp_c);

/**
 * @brief Lee el canal AN1 mediante drv_adc y devuelve la humedad en decimas de %RH.
 * @param temp_c Temperatura ambiente actual en grados Celsius para compensacion termica.
 * @return Humedad relativa compensada en decimas de porcentaje (0..1000).
 */
uint16_t srv_humedad_leerHumedad(uint8_t temp_c);

/**
 * @brief Formatea las decimas de %RH al valor esperado por el protocolo UART.
 * @param decimas Humedad relativa en decimas de %RH (se acota a 0..1000).
 * @return Decimas (0..1000) si PROTO_HUMEDAD_DECIMAS == 1, o porcentaje entero
 *         redondeado (0..100) si PROTO_HUMEDAD_DECIMAS == 0.
 */
uint16_t srv_humedad_formatearProtocolo(uint16_t decimas);

#endif /* SRV_HUMEDAD_H */
