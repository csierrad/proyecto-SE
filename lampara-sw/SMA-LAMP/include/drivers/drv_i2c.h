/**
 * @file drv_i2c.h
 * @brief Driver I2C maestro (100 kHz) sobre MSSP con timeout acotado y recuperacion de bus.
 * @layer Drivers / HAL (Capa 1)
 * @reqs ENC-20, MO-30, G-06
 */

#ifndef DRV_I2C_H
#define DRV_I2C_H

#include <stdint.h>

/**
 * @brief Inicializa el periferico MSSP en modo I2C maestro a 100 kHz (RC3=SCL, RC4=SDA).
 * @return Ninguno.
 * @note Configura TRISC3=1, TRISC4=1, libera el bus (drv_i2c_recuperarBus) por si
 *       un esclavo quedo reteniendo SDA tras un reset, y fija SSPADD=18 (7.3728 MHz),
 *       SMP=1, CKE=0, SSPCON=0x28. Limpia el indicador de timeout.
 */
void drv_i2c_inicializar(void);

/**
 * @brief Limpia el estado de timeout previo y genera una condicion START en el bus I2C.
 * @return Ninguno.
 * @note Si ocurre timeout, ejecuta drv_i2c_recuperarBus() manteniendo el fallo enclavado.
 */
void drv_i2c_start(void);

/**
 * @brief Genera una condicion REPEATED START en el bus I2C si no hay timeout activo.
 * @return Ninguno.
 * @note Si ocurre timeout, ejecuta drv_i2c_recuperarBus() manteniendo el fallo enclavado.
 */
void drv_i2c_rstart(void);

/**
 * @brief Genera una condicion STOP en el bus I2C si no hay timeout activo.
 * @return Ninguno.
 * @note Si ocurre timeout, ejecuta drv_i2c_recuperarBus() manteniendo el fallo enclavado.
 */
void drv_i2c_stop(void);

/**
 * @brief Escribe un byte en el bus I2C y verifica ACK/NACK con proteccion de timeout.
 * @param dato Byte a transmitir (direccion I2C+R/W, registro o dato).
 * @return 1 si el esclavo respondio ACK sin timeout, 0 en caso de NACK o timeout.
 * @note Si hubo timeout previo o durante el envio, recupera el MSSP y devuelve 0.
 */
uint8_t drv_i2c_escribirByte(uint8_t dato);

/**
 * @brief Lee un byte desde el bus I2C generando ACK o NACK al finalizar.
 * @param ack 1 para enviar ACK tras la lectura, 0 para enviar NACK.
 * @param dato_out Puntero donde almacenar el byte leido.
 * @return 1 si la lectura tuvo exito sin timeout, 0 si hubo timeout o puntero nulo.
 * @note Si ocurre timeout, no modifica *dato_out, recupera el MSSP y devuelve 0.
 */
uint8_t drv_i2c_leerByte(uint8_t ack, uint8_t *dato_out);

/**
 * @brief Consulta si la transaccion I2C actual o reciente sufrio timeout.
 * @return 1 si se detecto timeout del bus I2C, 0 en caso contrario.
 * @note El estado permanece enclavado hasta el siguiente drv_i2c_start() o drv_i2c_inicializar().
 */
uint8_t drv_i2c_huboTimeout(void);

/**
 * @brief Libera el bus I2C (hasta 9 pulsos de SCL + STOP) y reinicia el MSSP.
 * @return Ninguno.
 * @note Recupera el caso en que un esclavo retiene SDA a 0 (reset del maestro a
 *       mitad de lectura, timeout por clock stretching). Mantiene enclavado el
 *       flag de timeout para que la transaccion en curso se aborte limpiamente.
 *       Duracion maxima aproximada: 100 us.
 */
void drv_i2c_recuperarBus(void);

/**
 * @brief Sondea si un dispositivo I2C responde ACK en la direccion de 7 bits indicada.
 * @param dir_7b Direccion I2C de 7 bits (p. ej. 0x10 para VEML7700, 0x5A para iAQ-Core).
 * @return 1 si el dispositivo respondio ACK sin timeout, 0 en caso contrario.
 * @note ADVERTENCIA CRITICA: NUNCA sondear en modo escritura (0xB4) al sensor iAQ-Core
 *       (0x5A), ya que puede provocar fallo de comunicacion/bloqueo en dicho sensor.
 *       Para dir_7b == 0x5A esta funcion sondea exclusivamente en modo lectura (0xB5)
 *       leyendo 1 byte ficticio con NACK antes de emitir STOP.
 */
uint8_t drv_i2c_sondearDireccion(uint8_t dir_7b);

#endif /* DRV_I2C_H */
