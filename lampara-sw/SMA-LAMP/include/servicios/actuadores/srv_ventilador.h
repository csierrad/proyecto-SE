/**
 * @file srv_ventilador.h
 * @brief Servicio de control del ventilador mediante PWM a 25 kHz.
 * @layer Servicios - Actuadores (Capa 2)
 * @reqs AC-29, PC-20, ENC-30
 */

#ifndef SRV_VENTILADOR_H
#define SRV_VENTILADOR_H

#include <stdint.h>

/**
 * @brief Inicializa el driver PWM del ventilador en estado seguro (0 %).
 * @return Ninguno.
 * @note Deja el porcentaje cacheado en 0 % hasta que se aplique otra consigna.
 */
void srv_ventilador_inicializar(void);

/**
 * @brief Fija la velocidad del ventilador en porcentaje entero.
 * @param porcentaje Velocidad deseada en porcentaje (0..100 %; valores >100 se saturan a 100).
 * @return Ninguno.
 * @note Acota el valor a VENTILADOR_MAX_PCT, actualiza el hardware via drv_pwm y
 *       registra la velocidad efectiva en memoria.
 */
void srv_ventilador_fijarVelocidad(uint8_t porcentaje);

/**
 * @brief Obtiene la ultima velocidad aplicada al ventilador en porcentaje.
 * @return Porcentaje actual del ventilador (0..100).
 * @note No bloqueante; devuelve el valor almacenado en el servicio.
 */
uint8_t srv_ventilador_obtenerVelocidad(void);

#endif /* SRV_VENTILADOR_H */
