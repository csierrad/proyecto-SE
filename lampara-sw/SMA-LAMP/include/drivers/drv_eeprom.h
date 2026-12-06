/**
 * @file drv_eeprom.h
 * @brief Driver de acceso no bloqueante a la memoria EEPROM interna de datos.
 * @layer Drivers / HAL (Capa 1)
 * @reqs ENC-30, G-07
 */

#ifndef DRV_EEPROM_H
#define DRV_EEPROM_H

#include <stdint.h>

/**
 * @brief Lee un byte de la direccion especificada de la EEPROM interna.
 * @param direccion Direccion logica en EEPROM (0x00..0xFF).
 * @return Byte almacenado en esa posicion.
 * @note Operacion de lectura inmediata; llamar solo cuando drv_eeprom_estaLista() == 1.
 */
uint8_t drv_eeprom_leerByte(uint8_t direccion);

/**
 * @brief Comprueba si el hardware EEPROM esta libre para iniciar una operacion.
 * @return 1 si no hay escritura fisica en curso (WR == 0), 0 si esta ocupada.
 * @note No bloqueante; permite avanzar maquinas de estado de persistencia sin esperas.
 */
uint8_t drv_eeprom_estaLista(void);

/**
 * @brief Inicia de forma no bloqueante la escritura de un byte en EEPROM.
 * @param direccion Direccion destino en EEPROM (0x00..0xFF).
 * @param dato Byte a escribir.
 * @return 1 si el ciclo de escritura se disparo correctamente, 0 si la EEPROM estaba ocupada.
 * @note Ejecuta la secuencia obligatoria 0x55/0xAA dentro de seccion critica AN576
 *       (GIE=0/1) y retorna inmediatamente mientras el hardware completa el grabado (~4-8 ms).
 */
uint8_t drv_eeprom_escribirByte(uint8_t direccion, uint8_t dato);

/**
 * @brief Lee y limpia el indicador hardware de error de escritura (EECON1bits.WRERR).
 * @return 1 si ocurrio un error o interrupcion prematura de escritura, 0 si no hubo error.
 * @note Limpia WRERR al leerlo para preparar la siguiente comprobacion.
 */
uint8_t drv_eeprom_errorEscritura(void);

#endif /* DRV_EEPROM_H */
