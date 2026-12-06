/**
 * @file srv_temperatura.h
 * @brief Servicio de lectura y conversion entera para el sensor de temperatura LM35 (AN2).
 * @layer Servicios / Sensores (Capa 2)
 * @reqs MO-30, MO-40, PC-20, PC-50
 */

#ifndef SRV_TEMPERATURA_H
#define SRV_TEMPERATURA_H

#include <stdint.h>

/**
 * @brief Convierte cuentas ADC de 10 bits (Vref=5 V) del sensor LM35 a grados Celsius.
 * @param adc Valor crudo del ADC (0..1023 cuentas).
 * @return Temperatura entera redondeada en grados Celsius, saturada a 255.
 * @note Aplica T = (adc * 5000 + 512 * G10) / (1024 * G10) en aritmetica entera de
 *       32 bits, con G10 = TEMP_GANANCIA_CA_X10 (10 = LM35 conectado sin ganancia).
 */
uint8_t srv_temperatura_convertir(uint16_t adc);

/**
 * @brief Lee el canal AN2 mediante drv_adc, actualiza la cache y devuelve la temperatura.
 * @return Temperatura actual en grados Celsius (0..255).
 */
uint8_t srv_temperatura_leerTemperatura(void);

/**
 * @brief Devuelve la ultima temperatura valida medida sin realizar conversion ADC.
 * @return Ultima temperatura almacenada en grados Celsius (0 antes de la primera lectura).
 */
uint8_t srv_temperatura_obtenerUltima(void);

#endif /* SRV_TEMPERATURA_H */
