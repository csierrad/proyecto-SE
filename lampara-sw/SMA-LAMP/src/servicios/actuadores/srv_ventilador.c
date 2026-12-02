/**
 * @file srv_ventilador.c
 * @brief Implementacion del servicio de control de velocidad del ventilador.
 * @layer Servicios - Actuadores (Capa 2)
 * @reqs AC-29, PC-20, ENC-30
 */

#include <stdint.h>
#include "config/config_sistema.h"
#include "drivers/drv_pwm.h"
#include "servicios/actuadores/srv_ventilador.h"

/** Ultima velocidad aplicada al ventilador en porcentaje (0..VENTILADOR_MAX_PCT). */
static uint8_t velocidad_actual = 0U;

void srv_ventilador_inicializar(void)
{
    /* Inicializar PWM en 0 % de ciclo de trabajo sin glitches. */
    drv_pwm_inicializar();
    velocidad_actual = 0U;
}

void srv_ventilador_fijarVelocidad(uint8_t porcentaje)
{
    /* Proteccion local: acotar porcentaje al maximo permitido (100 %). */
    if (porcentaje > VENTILADOR_MAX_PCT)
    {
        porcentaje = VENTILADOR_MAX_PCT;
    }

    drv_pwm_fijarDuty(porcentaje);
    velocidad_actual = porcentaje;
}

uint8_t srv_ventilador_obtenerVelocidad(void)
{
    return velocidad_actual;
}
