/**
 * @file srv_persistencia.h
 * @brief Servicio de persistencia diferida y no bloqueante en EEPROM interna.
 * @layer Servicios (Capa 2)
 * @reqs ENC-30, AP-10, G-07
 *
 * @note Gestiona el bloque de 8 bytes en EEPROM interna [0..7]:
 *       [0: MAGIC=0xA5] [1: VERSION=0x01] [2: ROJO] [3: VERDE] [4: AZUL]
 *       [5: BRILLO] [6: VENTILADOR] [7: CHECKSUM XOR(1..6)].
 *       Incluye retardo de debounce encapsulado (PERS_RETARDO_TICKS * 10 ms)
 *       y maquina de estados de 9 etapas que minimiza el desgaste de EEPROM
 *       escribiendo unicamente los bytes modificados.
 */

#ifndef SRV_PERSISTENCIA_H
#define SRV_PERSISTENCIA_H

#include <stdint.h>
#include "config/tipos_sistema.h"

/**
 * @brief Carga y valida la configuracion persistida desde la EEPROM interna.
 * @param leds_out Puntero donde depositar los valores RGB y brillo cargados o por defecto.
 * @param vel_out  Puntero donde depositar la velocidad del ventilador (%) cargada o por defecto.
 * @return 1 si la EEPROM contenia una configuracion valida (MAGIC, version,
 *         checksum XOR y rangos validos); 0 si se aplicaron los valores por defecto
 *         (primer encendido, EEPROM borrada, escritura interrumpida o corrupta) o
 *         si alguno de los punteros de salida es nulo.
 * @note Reinicia el estado interno de la FSM de persistencia y lee/limpia el
 *       indicador hardware WRERR mediante drv_eeprom_errorEscritura().
 *       Llamar exclusivamente en fase de arranque desde main().
 */
uint8_t srv_persistencia_cargarConfiguracion(DatosLEDs_t *leds_out, uint8_t *vel_out);

/**
 * @brief Solicita el guardado diferido de una nueva configuracion de actuadores.
 * @param leds Configuracion de color RGB y brillo deseada (brillo se satura a LEDS_MAX_BRILLO).
 * @param vel  Velocidad del ventilador deseada en porcentaje (se satura a VENTILADOR_MAX_PCT).
 * @return Ninguno.
 * @note Copia la configuracion deseada y reinicia el temporizador de debounce a
 *       PERS_RETARDO_TICKS (200 ticks = 2.0 s). No aborta un ciclo de escritura
 *       en curso (etapas 1..9) para evitar dejar MAGIC=0x00 sin cerrar.
 */
void srv_persistencia_solicitarGuardado(const DatosLEDs_t *leds, uint8_t vel);

/**
 * @brief Actualiza el temporizador interno de debounce cada tick de 10 ms.
 * @return Ninguno.
 * @note Debe llamarse cada 10 ms desde el planificador en contexto main().
 *       Cuando el contador alcanza 0, activa la solicitud de escritura pendiente.
 */
void srv_persistencia_actualizarTemporizador(void);

/**
 * @brief Avanza un paso como maximo de la FSM no bloqueante de escritura en EEPROM.
 * @return Ninguno.
 * @note Debe llamarse en cada iteracion del bucle principal. Retorna inmediatamente
 *       si drv_eeprom_estaLista() == 0. Inicia como maximo 1 escritura de byte por llamada.
 */
void srv_persistencia_procesarGuardado(void);

#endif /* SRV_PERSISTENCIA_H */
