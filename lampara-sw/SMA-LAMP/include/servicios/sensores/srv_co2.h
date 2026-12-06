/**
 * @file srv_co2.h
 * @brief Servicio de lectura en modo solo lectura (0xB5) del sensor iAQ-Core (CO2).
 * @layer Servicios / Sensores (Capa 2)
 * @reqs ENC-20, MO-30, MO-40, PC-20
 */

#ifndef SRV_CO2_H
#define SRV_CO2_H

#include <stdint.h>
#include "config/tipos_sistema.h"

/**
 * @brief Inicializa el estado interno del servicio CO2 sin acceder al bus I2C.
 * @return Ninguno.
 * @note El iAQ-Core requiere hasta 5 minutos de calentamiento tras el encendido.
 */
void srv_co2_inicializar(void);

/**
 * @brief Lee 3 bytes (MSB, LSB, status) del sensor iAQ-Core usando exclusivamente 0xB5.
 * @return Estado operativo resultante (EstadoCO2_t) de la transaccion.
 * @note Conserva el ultimo valor valido de ppm cuando el estado no es CO2_DISPONIBLE.
 */
EstadoCO2_t srv_co2_leerCO2(void);

/**
 * @brief Devuelve la ultima concentracion valida de CO2 registrada.
 * @return Concentracion en ppm (0 antes de la primera lectura valida).
 */
uint16_t srv_co2_obtenerPPM(void);

/**
 * @brief Devuelve el estado operativo obtenido en la ultima lectura de CO2.
 * @return EstadoCO2_t actual del servicio.
 */
EstadoCO2_t srv_co2_obtenerEstado(void);

/**
 * @brief Indica si existe al menos una lectura valida de CO2 desde el arranque.
 * @return 1 si el sensor ha proporcionado una lectura valida (status 0x00), 0 si no.
 */
uint8_t srv_co2_estaListo(void);

#endif /* SRV_CO2_H */
