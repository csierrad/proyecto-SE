/**
 * @file gestor_arranque.h
 * @brief Gestor determinista de arranque e inicializacion del sistema (INIT -> RUNNING).
 * @layer Control (Capa 3)
 * @reqs ENC-10, ENC-20, ENC-30, AP-10, G-02, G-07
 *
 * @note Ejecuta la secuencia de inicializacion en orden estricto antes de
 *       habilitar las interrupciones globales (PEIE/GIE), garantizando que
 *       los actuadores queden en su estado seguro o restaurado antes de iniciar
 *       cualquier transaccion por el bus I2C.
 */

#ifndef GESTOR_ARRANQUE_H
#define GESTOR_ARRANQUE_H

/**
 * @brief Ejecuta la secuencia determinista de arranque del sistema (INIT -> RUNNING).
 * @return Ninguno.
 * @note Configura reloj HS (7.3728 MHz), inicializa drivers base y protocolo, carga
 *       la configuracion persistida en EEPROM (programando guardado inicial si es
 *       primer encendido), aplica actuadores ANTES de inicializar I2C, configura
 *       sensores y planificador, y habilita PEIE y GIE al final.
 *       Debe llamarse una unica vez al inicio de main().
 *       Implementada como funcion plana (sin subfunciones internas) para
 *       mantener la profundidad de pila hardware <= 5 niveles desde main().
 */
void gestor_arranque_iniciarSistema(void);

#endif /* GESTOR_ARRANQUE_H */
