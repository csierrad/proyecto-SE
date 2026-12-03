/**
 * @file drv_pwm.c
 * @brief Implementacion del driver PWM de 25 kHz sobre ECCP1/Timer2 (PIC16F886).
 * @layer Drivers / HAL (Capa 1)
 * @reqs AC-29, PC-20
 */

#include <xc.h>
#include "config/config_sistema.h"
#include "drivers/drv_pwm.h"

/** Cuentas de un periodo PWM completo con resolucion de 10 bits: 4 * (PR2 + 1). */
#define DRV_PWM_CUENTAS_PERIODO  (4U * ((uint16_t)VENTILADOR_PR2 + 1U))

/** Ultimo ciclo de trabajo fijado en porcentaje (0..VENTILADOR_MAX_PCT). */
static uint8_t duty_actual_pct = 0U;

void drv_pwm_inicializar(void)
{
    /* Procedimiento sin glitches (datasheet PIC16F886 §11.5.7):
     * 1. Deshabilitar driver de salida RC2/P1A (pin 13 en PCB) */
    TRISCbits.TRISC2 = 1;

    /* 2. Periodo PWM = (PR2 + 1) * 4 * Tosc * preescaler = 74 * 4 * 135.6 ns * 1 = 40.14 us (24.91 kHz) */
    PR2 = VENTILADOR_PR2;

    /* 3. ECCP1 en modo PWM salida simple activa alta en P1A (CCP1M=1100, P1M=00) */
    CCP1CON          = 0x0CU;
    PSTRCONbits.STRA = 1;

    /* 4. Estado seguro inicial: duty = 0 % antes de activar salida */
    CCPR1L          = 0U;
    duty_actual_pct = 0U;

    /* 5. Timer2 sin interrupcion, preescaler 1:1, encendido (T2CON = 0x04) */
    PIE1bits.TMR2IE = 0;
    PIR1bits.TMR2IF = 0;
    T2CON           = 0x04U;

    /* 6. Esperar el inicio del nuevo periodo PWM (40 us max) y habilitar RC2 */
    while (!PIR1bits.TMR2IF)
    {
    }
    TRISCbits.TRISC2 = 0;
}

void drv_pwm_fijarDuty(uint8_t porcentaje)
{
    uint16_t duty;

    if (porcentaje > VENTILADOR_MAX_PCT)
    {
        porcentaje = VENTILADOR_MAX_PCT;
    }

    /*
     * Resolucion para PR2 = 73 (~8.2 bits):
     *   Periodo completo = 4 * (PR2 + 1) = 296 cuentas
     *   duty = porcentaje * 296 / 100 (rango 0..296; maximo intermedio 29600
     *   cabe en uint16_t)
     */
    duty = (uint16_t)(((uint16_t)porcentaje * DRV_PWM_CUENTAS_PERIODO) / 100U);

    CCPR1L           = (uint8_t)(duty >> 2);
    CCP1CONbits.DC1B = (uint8_t)(duty & 0x03U);
    duty_actual_pct  = porcentaje;
}

uint8_t drv_pwm_obtenerDuty(void)
{
    return duty_actual_pct;
}
