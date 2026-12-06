/**
 * @file i2c-v2.h
 * @brief Rutinas de bajo nivel para comunicacion I2C MSSP con timeout acotado.
 * @layer Libreria de Bajo Nivel (Capa 1)
 * @reqs ENC-20, MO-30, G-06
 */

#ifndef I2C_V2_H
#define I2C_V2_H

#include <stdint.h>

/**
 * @brief Genera una condicion START en el bus I2C.
 * @return Ninguno.
 * @note Espera acotada por I2C_TIMEOUT_CICLOS si I2C_TIMEOUT_HABILITADO == 1.
 */
void i2c_start(void);

/**
 * @brief Genera una condicion STOP en el bus I2C.
 * @return Ninguno.
 * @note Espera acotada por I2C_TIMEOUT_CICLOS si I2C_TIMEOUT_HABILITADO == 1.
 */
void i2c_stop(void);

/**
 * @brief Genera una condicion REPEATED START en el bus I2C.
 * @return Ninguno.
 * @note Espera acotada por I2C_TIMEOUT_CICLOS si I2C_TIMEOUT_HABILITADO == 1.
 */
void i2c_rstart(void);

/**
 * @brief Transmite un byte por el bus I2C y lee el bit ACK recibido.
 * @param I2C_data Byte de 8 bits a transmitir por SSPBUF.
 * @return 1 si el esclavo respondio ACK, 0 si respondio NACK o hubo timeout.
 * @note Espera acotada por I2C_TIMEOUT_CICLOS.
 */
unsigned char i2c_write(unsigned char I2C_data);

/**
 * @brief Lee un byte desde el bus I2C y envia ACK o NACK al esclavo.
 * @param master_ack 1 para responder ACK (continuar lectura), 0 para NACK (ultimo byte).
 * @return Byte leido desde SSPBUF, o 0 si se produjo timeout en el bus.
 * @note Espera acotada por I2C_TIMEOUT_CICLOS.
 */
unsigned char i2c_read(char master_ack);

/**
 * @brief Consulta si se ha producido un timeout en las operaciones I2C recientes.
 * @return 1 si ocurrio timeout, 0 en caso contrario.
 * @note El indicador permanece enclavado hasta llamar a i2c_limpiar_timeout().
 */
uint8_t i2c_hubo_timeout(void);

/**
 * @brief Limpia el indicador interno de timeout I2C.
 * @return Ninguno.
 * @note Llamar antes de iniciar una nueva transaccion I2C.
 */
void i2c_limpiar_timeout(void);

#endif /* I2C_V2_H */

