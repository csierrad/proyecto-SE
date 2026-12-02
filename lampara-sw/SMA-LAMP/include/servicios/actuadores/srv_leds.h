/**
 * @file srv_leds.h
 * @brief Servicio de control de la tira de LEDs RGB SK9822 sobre SPI software.
 * @layer Servicios - Actuadores (Capa 2)
 * @reqs AC-10, PC-40, ENC-30
 */

#ifndef SRV_LEDS_H
#define SRV_LEDS_H

#include "config/tipos_sistema.h"

/**
 * @brief Inicializa el bus SPI software y deja en cero el estado interno de los LEDs.
 * @return Ninguno.
 * @note No transmite ninguna trama por SPI para evitar parpadeos antes de aplicar
 *       la configuracion restaurada desde EEPROM (DD-76).
 */
void srv_leds_inicializar(void);

/**
 * @brief Aplica color RGB y brillo global a todos los LEDs SK9822 de la tira.
 * @param leds Puntero a la estructura DatosLEDs_t con rojo, verde, azul y brillo (0..31).
 * @return Ninguno.
 * @note Ignora de forma segura la llamada si leds es nulo. El brillo superior a
 *       LEDS_MAX_BRILLO (31) se satura a 31 y se actualiza la cache de estado.
 */
void srv_leds_fijarLEDs(const DatosLEDs_t *leds);

/**
 * @brief Devuelve el ultimo estado RGB y brillo aplicado a los LEDs.
 * @return Copia de DatosLEDs_t con los valores actuales (brillo ya acotado a 0..31).
 * @note No realiza transferencias por SPI.
 */
DatosLEDs_t srv_leds_obtenerEstadoLEDs(void);

#endif /* SRV_LEDS_H */
