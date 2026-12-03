/**
 * @file drv_timer.c
 * @brief Implementacion del driver Timer1 a 10 ms sobre PIC16F886 (7.3728 MHz).
 * @layer Drivers / HAL (Capa 1)
 * @reqs MO-20, MO-30, G-03
 */

#include <xc.h>
#include "drivers/drv_timer.h"

/*
 * Calculo de recarga de Timer1 a 7.3728 MHz:
 *   Fcy = Fosc / 4 = 7.3728 MHz / 4 = 1.8432 MHz -> Tcy = 0.5425 us
 *   Con preescaler 1:1, 10 ms = 0.010 s * 1843200 Hz = 18432 cuentas (exacto)
 *   Valor inicial = 65536 - 18432 = 47104 = 0xB800
 */
#define DRV_TIMER_RECARGA_H  0xB8U
#define DRV_TIMER_RECARGA_L  0x00U

/** Numero de ticks de 10 ms pendientes de procesar en main() (saturado a 255). */
static volatile uint8_t ticks_pendientes = 0U;

/** Contador saturado de desbordamientos si ticks_pendientes alcanza 255. */
static volatile uint8_t err_desborde = 0U;

void drv_timer_inicializar(void)
{
    ticks_pendientes = 0U;
    err_desborde = 0U;

    /* T1CON: reloj interno Fosc/4 (TMR1CS=0), preescaler 1:1 (T1CKPS=00),
     * oscilador secundario apagado (T1OSCEN=0 para liberar RC0/RC1 SPI SW),
     * puerta deshabilitada (TMR1GE=0). */
    T1CONbits.TMR1ON  = 0;
    T1CONbits.TMR1CS  = 0;
    T1CONbits.T1CKPS1 = 0;
    T1CONbits.T1CKPS0 = 0;
    T1CONbits.T1OSCEN = 0;
    T1CONbits.TMR1GE  = 0;

    /* Carga inicial para el primer periodo de 10 ms */
    TMR1H = DRV_TIMER_RECARGA_H;
    TMR1L = DRV_TIMER_RECARGA_L;

    /* Habilita interrupcion de Timer1; PEIE y GIE se activan al final del arranque */
    PIR1bits.TMR1IF = 0;
    PIE1bits.TMR1IE = 1;
    T1CONbits.TMR1ON = 1;
}

void drv_timer_atenderISR(void)
{
    /* Recarga inmediata de 0x3CB0 para minimizar deriva temporal */
    TMR1H = DRV_TIMER_RECARGA_H;
    TMR1L = DRV_TIMER_RECARGA_L;
    PIR1bits.TMR1IF = 0;

    if (ticks_pendientes < 255U)
    {
        ticks_pendientes++;
    }
    else
    {
        if (err_desborde < 255U)
        {
            err_desborde++;
        }
    }
}

uint8_t drv_timer_consumirTick(void)
{
    uint8_t hay_tick = 0U;
    uint8_t gie_previo = INTCONbits.GIE;

    /* Seccion critica AN576: repetir GIE=0 hasta confirmar deshabilitacion */
    while (INTCONbits.GIE)
    {
        INTCONbits.GIE = 0;
    }

    if (ticks_pendientes > 0U)
    {
        ticks_pendientes--;
        hay_tick = 1U;
    }

    if (gie_previo != 0U)
    {
        INTCONbits.GIE = 1;
    }

    return hay_tick;
}

uint8_t drv_timer_obtenerDesbordes(void)
{
    /* Lectura atomica de 1 byte en PIC16 */
    return err_desborde;
}
