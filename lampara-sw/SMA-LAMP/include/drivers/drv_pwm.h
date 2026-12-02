/**
 * @file drv_pwm.h
 * @brief Driver PWM de 25 kHz sobre ECCP1 (RC2/P1A) y Timer2 para el ventilador.
 * @layer Drivers / HAL (Capa 1)
 * @reqs AC-29, PC-20
 */

#ifndef DRV_PWM_H
#define DRV_PWM_H

#include <stdint.h>

/**
 * @brief Inicializa ECCP1 y Timer2 para generar PWM a 25 kHz con duty inicial 0 %.
 * @return Ninguno.
 * @note Sigue el procedimiento sin glitches del datasheet §11.5.7 esperando un
 *       desbordamiento completo de Timer2 (TMR2IF) antes de habilitar RC2 como salida.
 */
void drv_pwm_inicializar(void);

/**
 * @brief Fija el ciclo de trabajo del PWM en porcentaje entero.
 * @param porcentaje Ciclo de trabajo deseado (0..100 %; valores >100 se saturan a 100).
 * @return Ninguno.
 * @note No bloqueante; actualiza los 10 bits de resolucion (CCPR1L + DC1B).
 */
void drv_pwm_fijarDuty(uint8_t porcentaje);

/**
 * @brief Obtiene el ultimo ciclo de trabajo aplicado en porcentaje.
 * @return Porcentaje actual del ventilador (0..100).
 * @note No bloqueante.
 */
uint8_t drv_pwm_obtenerDuty(void);

#endif /* DRV_PWM_H */
