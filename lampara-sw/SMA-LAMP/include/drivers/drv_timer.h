/**
 * @file drv_timer.h
 * @brief Driver del temporizador Timer1 para generacion de tick base de 10 ms.
 * @layer Drivers / HAL (Capa 1)
 * @reqs MO-20, MO-30, G-03
 */

#ifndef DRV_TIMER_H
#define DRV_TIMER_H

#include <stdint.h>

/**
 * @brief Configura e inicia Timer1 para generar interrupciones cada 10 ms.
 * @return Ninguno.
 * @note Llamar desde contexto main() en arranque; no habilita PEIE ni GIE.
 *       Fija T1OSCEN=0 para mantener RC0 y RC1 como pines digitales para SPI SW.
 */
void drv_timer_inicializar(void);

/**
 * @brief Atiende la interrupcion de desbordamiento de Timer1 (TMR1IF).
 * @return Ninguno.
 * @note Ejecutar exclusivamente dentro de la ISR cuando TMR1IE && TMR1IF.
 *       Recarga 0x3CB0, limpia TMR1IF y acumula ticks_pendientes (saturado a 255).
 */
void drv_timer_atenderISR(void);

/**
 * @brief Consume de forma atomica un tick pendiente de 10 ms.
 * @return 1 si habia al menos un tick pendiente (decrementado), 0 si no.
 * @note Llamar exclusivamente desde contexto main(). Protege la lectura-modificacion
 *       mediante seccion critica AN576 (GIE=0/1).
 */
uint8_t drv_timer_consumirTick(void);

/**
 * @brief Consulta el contador acumulado de desbordamientos de cola de ticks.
 * @return Numero de ticks descartados por saturacion de ticks_pendientes (0..255).
 * @note Lectura atomica de 8 bits en arquitectura PIC16; llamar desde main().
 */
uint8_t drv_timer_obtenerDesbordes(void);

#endif /* DRV_TIMER_H */
