/**
 * @file drv_uart.h
 * @brief Driver EUSART por interrupciones con buffers circulares RX y TX.
 * @layer Drivers / HAL (Capa 1)
 * @reqs PC-10, PC-20, G-05
 */

#ifndef DRV_UART_H
#define DRV_UART_H

#include <stdint.h>

/**
 * @brief Inicializa el modulo EUSART en modo asincrono 8N1 al baudrate configurado.
 * @return Ninguno.
 * @note Llamar desde contexto main() antes de activar PEIE/GIE.
 *       Configura RC6 (TX) y RC7 (RX) segun datasheet §12.1.1 y activa RCIE.
 */
void drv_uart_inicializar(void);

/**
 * @brief Atiende la interrupcion de recepcion UART (RCIF).
 * @return Ninguno.
 * @note Ejecutar exclusivamente desde isr(). Comprueba FERR antes de leer RCREG
 *       y recupera errores OERR mediante pulso en CREN.
 */
void drv_uart_atenderISR_RX(void);

/**
 * @brief Atiende la interrupcion de transmision UART (TXIE && TXIF).
 * @return Ninguno.
 * @note Ejecutar exclusivamente desde isr(). Desactiva TXIE al vaciar el buffer.
 */
void drv_uart_atenderISR_TX(void);

/**
 * @brief Indica si hay al menos un byte disponible en el buffer circular RX.
 * @return 1 si hay datos disponibles, 0 si el buffer RX esta vacio.
 * @note No bloqueante; seguro desde contexto main().
 */
uint8_t drv_uart_hayByteRX(void);

/**
 * @brief Extrae y devuelve el byte mas antiguo del buffer circular RX.
 * @return Byte leido, o 0 si el buffer RX estaba vacio.
 * @note No bloqueante; llamar desde main() tras comprobar drv_uart_hayByteRX().
 */
uint8_t drv_uart_leerByteRX(void);

/**
 * @brief Devuelve el numero de bytes libres disponibles en el buffer circular TX.
 * @return Espacio libre en bytes (0 .. UART_TX_BUF_TAM - 1).
 * @note No bloqueante; seguro desde contexto main().
 */
uint8_t drv_uart_txLibre(void);

/**
 * @brief Encola un byte para su transmision asincrona por interrupcion.
 * @param byte Byte a transmitir.
 * @return 1 si se encolo correctamente, 0 si el buffer TX esta lleno.
 * @note No bloqueante; llamar exclusivamente desde contexto main().
 */
uint8_t drv_uart_enviarByte(uint8_t byte);

/**
 * @brief Encola de forma atomica un bloque completo de bytes en el buffer TX.
 * @param datos Puntero al bloque de bytes a transmitir.
 * @param len Longitud del bloque en bytes.
 * @return 1 si todo el bloque se encolo, 0 si no habia espacio suficiente o puntero nulo.
 * @note Todo-o-nada (G-05): deshabilita brevemente TXIE antes de comprobar espacio
 *       y copiar, evitando tramas parciales o desplazamientos de tx_cola.
 */
uint8_t drv_uart_encolarTX(const uint8_t *datos, uint8_t len);

/**
 * @brief Devuelve el contador saturado de desbordamientos del buffer circular RX.
 * @return Numero de bytes descartados por buffer RX lleno (0..255).
 * @note Lectura atomica de 8 bits desde contexto main().
 */
uint8_t drv_uart_errRxLleno(void);

/**
 * @brief Devuelve el contador saturado de errores hardware Overrun (OERR).
 * @return Numero de eventos OERR detectados y recuperados (0..255).
 * @note Lectura atomica de 8 bits desde contexto main().
 */
uint8_t drv_uart_errOERR(void);

/**
 * @brief Devuelve el contador saturado de errores de trama hardware (FERR).
 * @return Numero de bytes descartados por error de bit de stop (0..255).
 * @note Lectura atomica de 8 bits desde contexto main().
 */
uint8_t drv_uart_errFERR(void);

/**
 * @brief Devuelve el contador saturado de intentos fallidos por buffer TX lleno.
 * @return Numero de rechazos por falta de espacio en TX (0..255).
 * @note Lectura desde contexto main().
 */
uint8_t drv_uart_errTxLleno(void);

#endif /* DRV_UART_H */
