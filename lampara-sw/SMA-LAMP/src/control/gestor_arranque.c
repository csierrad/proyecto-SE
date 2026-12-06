/**
 * @file gestor_arranque.c
 * @brief Implementacion del gestor determinista de arranque del sistema SMA-LAMP.
 * @layer Control (Capa 3)
 * @reqs ENC-10, ENC-20, ENC-30, AP-10, G-02, G-07
 *
 * @note Implementado en una unica funcion plana (gestor_arranque_iniciarSistema)
 *       sin funciones auxiliares internas para respetar la pila hardware fija
 *       de 8 niveles del PIC16F886:
 *         main -> gestor_arranque_iniciarSistema (1) -> srv_luminosidad_inicializar (2)
 *         -> drv_i2c_escribirByte (3) -> i2c_write (4) -> wait_MSSP (5).
 */

#include <xc.h>
#include <stdint.h>
#include "config/config_sistema.h"
#include "config/tipos_sistema.h"
#include "drivers/drv_uart.h"
#include "drivers/drv_timer.h"
#include "drivers/drv_adc.h"
#include "drivers/drv_i2c.h"
#include "servicios/srv_comunicaciones.h"
#include "servicios/srv_persistencia.h"
#include "servicios/actuadores/srv_ventilador.h"
#include "servicios/actuadores/srv_leds.h"
#include "servicios/sensores/srv_ruido.h"
#include "servicios/sensores/srv_luminosidad.h"
#include "servicios/sensores/srv_co2.h"
#include "control/planificador.h"
#include "control/gestor_arranque.h"

void gestor_arranque_iniciarSistema(void)
{
    DatosLEDs_t leds_cfg;
    uint8_t     vel_cfg;

    /*
     * Paso 1: Seleccion de reloj principal.
     * FOSC = HS fija el cristal externo de 7.3728 MHz; SCS = 0 selecciona el reloj
     * primario definido por FOSC. No se escribe OSTS (bit de solo lectura).
     */
    OSCCONbits.SCS = 0;

    /*
     * Paso 1b: pines sin conectar en la PCB lampara-hw (nets "unconnected-*":
     * RA3, RA4, RA5, RC5 y RB0..RB5) como salidas digitales a 0, para no dejar
     * entradas CMOS flotantes (consumo y ruido). RB0 sigue disponible como pin de
     * medida WCET. RB6/RB7 (ICSPCLK/ICSPDAT) se dejan como entradas para no
     * interferir con el PICkit. RA5 lo configura drv_spi_sw_inicializar() (paso 4).
     */
    PORTAbits.RA3    = 0;
    PORTAbits.RA4    = 0;
    TRISAbits.TRISA3 = 0;
    TRISAbits.TRISA4 = 0;
    PORTCbits.RC5    = 0;
    TRISCbits.TRISC5 = 0;
    PORTB            = 0x00U;
    TRISB            = 0xC0U;

    /*
     * Paso 2: Inicializacion de drivers base y FSM de protocolo UART.
     * drv_adc_inicializar() deja ANSELH = 0x00, manteniendo RB0 digital para WCET/test.
     * Las interrupciones globales siguen deshabilitadas hasta el paso 7.
     */
    drv_uart_inicializar();
    srv_com_inicializar();
    drv_timer_inicializar();
    drv_adc_inicializar();

#if (DEBUG_WCET_HABILITADO == 1)
    /* Pin libre RB0 como salida digital a nivel bajo para medicion WCET (PI-02) */
    DEBUG_PIN_TRIS = 0;
    DEBUG_PIN      = 0;
#endif

    /*
     * Paso 3: Carga de configuracion persistida en EEPROM (ENC-30, G-07).
     * Si la EEPROM no contiene un bloque valido (primer encendido o corrupcion),
     * srv_persistencia_cargarConfiguracion() entrega los valores por defecto y se programa
     * su escritura diferida no bloqueante para la primera ejecucion en RUNNING.
     */
    if (srv_persistencia_cargarConfiguracion(&leds_cfg, &vel_cfg) == 0U)
    {
        srv_persistencia_solicitarGuardado(&leds_cfg, vel_cfg);
    }

    /*
     * Paso 4: Inicializacion y aplicacion de actuadores ANTES del bus I2C
     * (arranque defensivo DD-66, DD-71, DD-76). Asi ventilador y tira SK9822
     * quedan en su estado objetivo incluso ante anomalias fisicas en I2C.
     */
    srv_ventilador_inicializar();
    srv_leds_inicializar();
    srv_ventilador_fijarVelocidad(vel_cfg);
    srv_leds_fijarLEDs(&leds_cfg);

    /*
     * Paso 5: Inicializacion de servicios de sensores y bus I2C (ENC-20).
     * srv_co2_inicializar() no genera transacciones I2C (solo estado CO2_SIN_LEER);
     * el iAQ-Core se leera exclusivamente en solo lectura (0xB5) en RUNNING.
     */
    srv_ruido_inicializar();
    drv_i2c_inicializar();
    srv_luminosidad_inicializar();
    srv_co2_inicializar();

    /* Paso 6: Reinicio del indice ciclico del planificador cooperativo */
    planificador_inicializar();

    /*
     * Paso 7 (estrictamente final): Habilitacion de interrupciones perifericas
     * y globales para transicionar al estado RUNNING.
     */
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;
}
