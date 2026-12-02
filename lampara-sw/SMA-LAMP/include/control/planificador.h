/**
 * @file planificador.h
 * @brief Planificador cooperativo hibrido (Time-Triggered 10 ms + eventos UART RX).
 * @layer Control (Capa 3)
 * @reqs ENC-20, MO-20, MO-30, AP-10, AC-10, AC-29, PC-20, G-02, G-03
 *
 * @note Coordina en contexto main() sin bloqueos:
 *       1. Drenado continuo de bytes UART RX y despacho de comandos 0x04 / 0x05.
 *       2. Avance de la FSM no bloqueante de escritura en EEPROM.
 *       3. Tareas Time-Triggered cada 10 ms en ciclo [0..499] (5.00 s) con
 *          sensores lentos escalonados en ticks 490..493 y cierre de ruido cada 1 s.
 */

#ifndef PLANIFICADOR_H
#define PLANIFICADOR_H

/**
 * @brief Inicializa o reinicia el indice ciclico del planificador cooperativo.
 * @return Ninguno.
 * @note Fija indice_tick = PLANIF_TICK_INICIAL (400 por defecto) para que la primera
 *       ronda de sensores lentos se emita a los ~0.9 s del arranque (ENC-20).
 *       Llamar durante el arranque antes de entrar en RUNNING.
 */
void planificador_inicializar(void);

/**
 * @brief Ejecuta una iteracion no bloqueante del bucle cooperativo principal.
 * @return Ninguno.
 * @note Llamar continuamente dentro de while(1) en main().
 *       Implementada como funcion plana (sin subfunciones internas) para
 *       mantener la profundidad maxima de llamadas en 5 niveles desde main().
 */
void planificador_ejecutarTick(void);

#endif /* PLANIFICADOR_H */
