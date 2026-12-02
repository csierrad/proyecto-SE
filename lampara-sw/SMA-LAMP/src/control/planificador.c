/**
 * @file planificador.c
 * @brief Implementacion del planificador cooperativo Time-Triggered + eventos UART.
 * @layer Control (Capa 3)
 * @reqs ENC-20, MO-20, MO-30, AP-10, AC-10, AC-29, PC-20, G-02, G-03
 *
 * @note Diseno de pila y temporizacion (PIC16F886):
 *       - Sin accesos directos a registros SFR (solo toggle opcional de DEBUG_PIN
 *         bajo DEBUG_WCET_HABILITADO == 1).
 *       - Sin subfunciones internas en planificador_ejecutarTick() para garantizar
 *         profundidad maxima <= 5 niveles desde main():
 *         main -> planificador_ejecutarTick (1) -> srv_luminosidad_leerLuminosidad / srv_co2_leerCO2 (2)
 *         -> drv_i2c_leerByte (3) -> i2c_read (4) -> wait_MSSP (5).
 *       - Ciclo de 500 ticks x 10 ms = 5.00 s:
 *         * Cada tick (10 ms): muestreo de ruido AN0, timeout RX y debounce EEPROM.
 *         * Ticks 99, 199, 299, 399, 499 (1 s): cierre ventana ruido y envio 0x00.
 *         * Tick 490 (5 s): temperatura LM35 (0x06).
 *         * Tick 491 (5 s): humedad HIH-4000 compensada con ultima temp (0x03).
 *         * Tick 492 (5 s): luminosidad VEML7700 por I2C (0x01).
 *         * Tick 493 (5 s): CO2 iAQ-Core por I2C solo lectura 0xB5 (0x02).
 *       - Tras el reset el indice arranca en PLANIF_TICK_INICIAL (400): la primera
 *         ronda de sensores lentos sale a los ~0.9 s (ENC-20) y las ventanas de
 *         ruido siguen alineadas a 1 s exacto.
 */

#include <stdint.h>
#include "config/config_sistema.h"
#if (DEBUG_WCET_HABILITADO == 1)
#include <xc.h>
#endif
#include "config/tipos_sistema.h"
#include "drivers/drv_uart.h"
#include "drivers/drv_timer.h"
#include "servicios/srv_comunicaciones.h"
#include "servicios/srv_persistencia.h"
#include "servicios/actuadores/srv_leds.h"
#include "servicios/actuadores/srv_ventilador.h"
#include "servicios/sensores/srv_ruido.h"
#include "servicios/sensores/srv_temperatura.h"
#include "servicios/sensores/srv_humedad.h"
#include "servicios/sensores/srv_luminosidad.h"
#include "servicios/sensores/srv_co2.h"
#include "control/planificador.h"

/** Indice ciclico actual dentro del superciclo de 5 s [0 .. PLANIF_TICKS_CICLO - 1]. */
static uint16_t indice_tick = 0U;

void planificador_inicializar(void)
{
    indice_tick = (uint16_t)PLANIF_TICK_INICIAL;
}

void planificador_ejecutarTick(void)
{
    TramaUART_t trama;
    DatosLEDs_t leds_nuevo;
    DatosLEDs_t leds_actual;
    uint16_t    hum_dec;
    uint16_t    lux;
    uint8_t     temp_c;
    EstadoCO2_t estado_co2;

    /*
     * 1. Atencion asincrona de UART RX (maxima reactividad ante comandos).
     *    Vacia el buffer circular de recepcion, alimenta la FSM de protocolo y,
     *    cuando se valida una orden de actuacion (0x04 o 0x05), aplica el cambio
     *    al hardware y reinicia el retardo de debounce para guardar en EEPROM.
     */
    while (drv_uart_hayByteRX() != 0U)
    {
        if (srv_com_procesarByteRX(drv_uart_leerByteRX()) != 0U)
        {
            if (srv_com_obtenerTramaRX(&trama) != 0U)
            {
                if (trama.comando == CMD_VENTILADOR)
                {
                    srv_ventilador_fijarVelocidad(trama.datos[0]);
                    leds_actual = srv_leds_obtenerEstadoLEDs();
                    srv_persistencia_solicitarGuardado(&leds_actual,
                                                        srv_ventilador_obtenerVelocidad());
                }
                else if (trama.comando == CMD_LEDS)
                {
                    leds_nuevo.rojo   = trama.datos[0];
                    leds_nuevo.verde  = trama.datos[1];
                    leds_nuevo.azul   = trama.datos[2];
                    leds_nuevo.brillo = trama.datos[3];
                    srv_leds_fijarLEDs(&leds_nuevo);
                    leds_actual = srv_leds_obtenerEstadoLEDs();
                    srv_persistencia_solicitarGuardado(&leds_actual,
                                                        srv_ventilador_obtenerVelocidad());
                }
                else
                {
                    /* Otros codigos no corresponden a ordenes de actuacion */
                }
            }
        }
    }

    /*
     * 2. Avance no bloqueante de la FSM de persistencia en EEPROM.
     *    Ejecuta como maximo la escritura de 1 byte si el modulo EEPROM esta libre.
     */
    srv_persistencia_procesarGuardado();

    /*
     * 3. Planificacion Time-Triggered cada tick de 10 ms consumido atomicamente.
     */
    if (drv_timer_consumirTick() != 0U)
    {
#if (DEBUG_WCET_HABILITADO == 1)
        DEBUG_PIN = 1;
#endif

        /* Tareas fijas de 10 ms: muestreo de ruido y temporizadores internos */
        srv_ruido_muestrearRuido();
        srv_com_actualizarTimeout();
        srv_persistencia_actualizarTemporizador();

        /* Escalonamiento de sensores lentos de 5 s para acotar el WCET por tick */
        switch (indice_tick)
        {
            case TICK_TEMP:
                temp_c = srv_temperatura_leerTemperatura();
                (void)srv_com_enviarTemperatura(temp_c);
                break;

            case TICK_HUM:
                /* Compensa termicamente usando la temperatura medida en TICK_TEMP */
                hum_dec = srv_humedad_leerHumedad(srv_temperatura_obtenerUltima());
                (void)srv_com_enviarHumedad(srv_humedad_formatearProtocolo(hum_dec));
                break;

            case TICK_LUZ:
                if (srv_luminosidad_leerLuminosidad(&lux) != 0U)
                {
                    (void)srv_com_enviarLuminosidad(lux);
                }
                break;

            case TICK_CO2:
                /*
                 * Solo se transmite una concentracion recien medida (status OK).
                 * Si el sensor esta ocupado, en error o no responde no se reenvia
                 * el ultimo valor: SMA-COMP conserva el anterior (como en AP-20).
                 * Durante el calentamiento (RUNIN) se informa del estado con el
                 * centinela si PROTO_CO2_WARMUP_MODO == ENVIAR_CENTINELA (ENC-20).
                 */
                estado_co2 = srv_co2_leerCO2();
                if (estado_co2 == CO2_DISPONIBLE)
                {
                    (void)srv_com_enviarCO2(srv_co2_obtenerPPM());
                }
#if (PROTO_CO2_WARMUP_MODO == PROTO_CO2_ENVIAR_CENTINELA)
                else if (estado_co2 == CO2_CALENTANDO)
                {
                    (void)srv_com_enviarCO2((uint16_t)PROTO_CO2_CENTINELA);
                }
#endif
                else
                {
                    /* Sin medida nueva: no se envia trama 0x02 en este ciclo */
                }
                break;

            default:
                break;
        }

        /*
         * Cierre de ventana de 1 s (ticks 99, 199, 299, 399, 499):
         * Se ejecuta despues de srv_ruido_muestrearRuido() para incluir la muestra
         * numero 100 dentro del segundo que finaliza, y nunca coincide con 490..493.
         */
        if ((indice_tick % PLANIF_TICKS_SEGUNDO) == (PLANIF_TICKS_SEGUNDO - 1U))
        {
            (void)srv_com_enviarRuido(srv_ruido_obtenerYResetearMaximo());
        }

        /* Avance modular del indice ciclico en [0 .. PLANIF_TICKS_CICLO - 1] */
        indice_tick++;
        if (indice_tick >= PLANIF_TICKS_CICLO)
        {
            indice_tick = 0U;
        }

#if (DEBUG_WCET_HABILITADO == 1)
        DEBUG_PIN = 0;
#endif
    }
}
