/**
 * @file srv_ruido.h
 * @brief Servicio de muestreo y clasificacion del sensor de ruido ambiental (AN0).
 * @layer Servicios / Sensores (Capa 2)
 * @reqs MO-10, MO-20, PC-30
 */

#ifndef SRV_RUIDO_H
#define SRV_RUIDO_H

#include <stdint.h>
#include "config/tipos_sistema.h"

/**
 * @brief Inicializa el servicio de ruido reiniciando el maximo de la ventana de 1 s.
 * @return Ninguno.
 */
void srv_ruido_inicializar(void);

/**
 * @brief Clasifica una lectura ADC de 10 bits en nivel discreto de ruido.
 * @param adc Valor crudo del ADC (0..1023 cuentas).
 * @return RUIDO_BAJO (<=400), RUIDO_INTERMEDIO (401..900) o RUIDO_ALTO (>900).
 * @note Funcion pura sin acceso a hardware para facilitar pruebas unitarias.
 */
NivelRuido_t srv_ruido_clasificar(uint16_t adc);

/**
 * @brief Toma una muestra del canal AN0 y actualiza el pico de la ventana de 1 s.
 * @return Ninguno.
 * @note Debe invocarse periodicamente cada 10 ms desde el planificador.
 */
void srv_ruido_muestrearRuido(void);

/**
 * @brief Cierra la ventana de 1 s, devuelve el nivel maximo registrado y lo reinicia.
 * @return Nivel maximo de ruido observado durante la ventana de 1 s.
 * @note Reinicia el acumulador interno a RUIDO_BAJO tras leerlo.
 */
NivelRuido_t srv_ruido_obtenerYResetearMaximo(void);

#endif /* SRV_RUIDO_H */
