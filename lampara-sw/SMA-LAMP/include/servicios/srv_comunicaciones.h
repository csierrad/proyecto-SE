/**
 * @file srv_comunicaciones.h
 * @brief Servicio de protocolo de comunicaciones UART SMA-LAMP <-> SMA-COMP.
 * @layer Servicios (Capa 2)
 * @reqs PC-10, PC-20, PC-30, PC-40, PC-50, AP-10, G-04, G-05
 *
 * @note Implementa la maquina de estados finita (FSM) de recepcion de 7 estados
 *       con timeout inter-byte, validacion configurable de longitud y rangos,
 *       y el codec atomico de transmision para las 5 tramas de telemetria.
 *       No accede directamente a registros hardware ni incluye <xc.h>.
 */

#ifndef SRV_COMUNICACIONES_H
#define SRV_COMUNICACIONES_H

#include <stdint.h>
#include "config/tipos_sistema.h"

/**
 * @brief Inicializa la FSM de recepcion del protocolo UART y sus contadores internos.
 * @return Ninguno.
 * @note Deja la FSM en estado FSM_ESPERA_CABECERA sin timeout activo.
 *       Llamar durante el arranque despues de drv_uart_inicializar().
 */
void srv_com_inicializar(void);

/**
 * @brief Procesa un byte entrante en la FSM de recepcion del protocolo UART.
 * @param byte Byte leido desde el driver UART (drv_uart_leerByteRX()).
 * @return 1 si se ha completado y validado una trama ejecutable lista para leer
 *         (o si ya existe una trama pendiente en FSM_TRAMA_VALIDA), 0 en caso contrario.
 * @note Cada byte valido recibido dentro de una trama en curso recarga el contador
 *       de timeout a PROTO_TIMEOUT_RX_TICKS (200 ms). Las tramas en sentido inverso
 *       (0x00..0x03, 0x06) se consumen completas para mantener sincronismo y se descartan.
 */
uint8_t srv_com_procesarByteRX(uint8_t byte);

/**
 * @brief Actualiza el temporizador de timeout de recepcion entre bytes (base 10 ms).
 * @return Ninguno.
 * @note Debe invocarse periodicamente cada tick de 10 ms desde el planificador.
 *       Solo descuenta cuando hay una recepcion parcial en curso (estado distinto de
 *       FSM_ESPERA_CABECERA y FSM_TRAMA_VALIDA). Al expirar, descarta la trama
 *       incompleta, incrementa el contador interno err_timeout_rx y reinicia la FSM.
 */
void srv_com_actualizarTimeout(void);

/**
 * @brief Extrae la trama valida recibida y reinicia la FSM para la siguiente trama.
 * @param trama_out Puntero a la estructura destino donde copiar la trama validada.
 * @return 1 si habia una trama en estado FSM_TRAMA_VALIDA y trama_out no es nulo,
 *         0 en caso contrario.
 * @note Tras copiar la trama, reinicia la FSM a FSM_ESPERA_CABECERA.
 */
uint8_t srv_com_obtenerTramaRX(TramaUART_t *trama_out);

/**
 * @brief Empaqueta una trama completa (cabecera, longitud, comando, datos y CRC)
 *        y la encola de forma atomica en el buffer TX (operacion enviarTrama del modelo SysML).
 * @param cmd Codigo de comando de la trama (CodigoComando_t).
 * @param datos Puntero al buffer de carga util.
 * @param n_datos Numero de bytes de carga util (1..4).
 * @return 1 si la trama entera (n_datos + 5 bytes) entro en el buffer TX, 0 en caso contrario.
 */
uint8_t srv_com_enviarTrama(CodigoComando_t cmd, const uint8_t *datos, uint8_t n_datos);

/**
 * @brief Codifica y encola de forma atomica una trama de nivel de ruido (CMD_RUIDO).
 * @param nivel Nivel discreto de ruido clasificado (RUIDO_BAJO, RUIDO_INTERMEDIO, RUIDO_ALTO).
 * @return 1 si la trama completa se encolo en el buffer TX, 0 si no habia espacio suficiente.
 * @note Comando 0x00, carga util de 1 byte (trama total de 6 bytes).
 */
uint8_t srv_com_enviarRuido(NivelRuido_t nivel);

/**
 * @brief Codifica y encola de forma atomica una trama de luminosidad (CMD_LUMINOSIDAD).
 * @param lux Luminosidad medida en lux (16 bits sin signo).
 * @return 1 si la trama completa se encolo en el buffer TX, 0 si no habia espacio suficiente.
 * @note Comando 0x01, carga util de 2 bytes segun PROTO_BIG_ENDIAN (trama total de 7 bytes).
 */
uint8_t srv_com_enviarLuminosidad(uint16_t lux);

/**
 * @brief Codifica y encola de forma atomica una trama de concentracion de CO2 (CMD_CO2).
 * @param ppm Concentracion de CO2 equivalente en ppm (16 bits sin signo).
 * @return 1 si la trama completa se encolo en el buffer TX, 0 si no habia espacio suficiente.
 * @note Comando 0x02, carga util de 2 bytes segun PROTO_BIG_ENDIAN (trama total de 7 bytes).
 */
uint8_t srv_com_enviarCO2(uint16_t ppm);

/**
 * @brief Codifica y encola de forma atomica una trama de humedad relativa (CMD_HUMEDAD).
 * @param humedad Valor de humedad ya formateado (0..100 % o 0..1000 decimas de %).
 * @return 1 si la trama completa se encolo en el buffer TX, 0 si no habia espacio suficiente.
 * @note Comando 0x03, carga util de 2 bytes segun PROTO_BIG_ENDIAN (trama total de 7 bytes).
 */
uint8_t srv_com_enviarHumedad(uint16_t humedad);

/**
 * @brief Codifica y encola de forma atomica una trama de temperatura (CMD_TEMPERATURA).
 * @param temp_c Temperatura ambiente en grados Celsius (1 byte).
 * @return 1 si la trama completa se encolo en el buffer TX, 0 si no habia espacio suficiente.
 * @note Comando 0x06, carga util de 1 byte (trama total de 6 bytes).
 */
uint8_t srv_com_enviarTemperatura(uint8_t temp_c);

#endif /* SRV_COMUNICACIONES_H */
