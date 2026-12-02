/**
 * @file srv_luminosidad.h
 * @brief Servicio de configuracion y lectura del sensor de luminosidad I2C VEML7700.
 * @layer Servicios / Sensores (Capa 2)
 * @reqs ENC-20, MO-30, MO-40, PC-20
 */

#ifndef SRV_LUMINOSIDAD_H
#define SRV_LUMINOSIDAD_H

#include <stdint.h>

/**
 * @brief Inicializa el sensor VEML7700 (0x10) configurando ALS_CONF_0 = 0x1800.
 * @return Ninguno.
 * @note Ganancia x1/4 y tiempo de integracion 100 ms (resolucion 0.2304 lx/cuenta).
 */
void srv_luminosidad_inicializar(void);

/**
 * @brief Convierte cuentas ALS del VEML7700 (ganancia 1/4, IT 100 ms) a lux.
 * @param cuentas Valor crudo de 16 bits del registro ALS (0x04).
 * @return Iluminancia en lux (0..65535), redondeada al entero mas proximo.
 * @note Funcion pura sin acceso a hardware. Aplica lux = cuentas * 0.2304 y, si
 *       VEML7700_CORRECCION_NO_LINEAL == 1, la correccion polinomica de la nota
 *       de aplicacion Vishay 84323 (fig. 10), en aritmetica entera de 32 bits.
 */
uint16_t srv_luminosidad_convertir(uint16_t cuentas);

/**
 * @brief Lee el registro ALS (0x04) del VEML7700 y calcula la iluminancia en lux.
 * @param lux_out Puntero de salida donde depositar la lectura valida en lux.
 * @return 1 si la lectura y configuracion son validas, 0 ante NACK, timeout,
 *         puntero nulo o sensor no configurado.
 * @note Si falla la transaccion, conserva la ultima lectura valida interna y no
 *       modifica *lux_out. Si el sensor no esta configurado (fallo en el arranque o
 *       tras dejar de responder), reescribe ALS_CONF_0 y devuelve 0 en ese ciclo.
 */
uint8_t srv_luminosidad_leerLuminosidad(uint16_t *lux_out);

/**
 * @brief Devuelve el ultimo valor valido de luminosidad obtenido.
 * @return Iluminancia en lux (0 si aun no hay lecturas validas).
 */
uint16_t srv_luminosidad_obtenerUltima(void);

/**
 * @brief Indica si el sensor VEML7700 respondio correctamente en la ultima operacion.
 * @return 1 si el sensor esta disponible en el bus I2C, 0 en caso contrario.
 */
uint8_t srv_luminosidad_estaDisponible(void);

#endif /* SRV_LUMINOSIDAD_H */
