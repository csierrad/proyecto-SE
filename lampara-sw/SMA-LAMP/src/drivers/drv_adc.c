/**
 * @file drv_adc.c
 * @brief Implementacion del driver ADC de 10 bits por sondeo sobre PIC16F886.
 * @layer Drivers / HAL (Capa 1)
 * @reqs MO-10, MO-30, MO-40
 */

#include <xc.h>
#include "config/config_sistema.h"
#include "drivers/drv_adc.h"

void drv_adc_inicializar(void)
{
    /* Deshabilitar comparadores analogicos y CVREF que comparten RA0..RA2 */
    CM1CON0bits.C1ON = 0;
    CM2CON0bits.C2ON = 0;
    VRCONbits.VREN   = 0;
    VRCONbits.VROE   = 0;

    /* PCB lampara-hw: RA0=AN0 (ruido), RA1=AN1 (humedad), RA2=AN2 (temperatura) */
    TRISAbits.TRISA0 = 1;
    TRISAbits.TRISA1 = 1;
    TRISAbits.TRISA2 = 1;

    /* ANSEL: AN0..AN2 analogicos; AN3 y AN4 (RA5, pin 7 SPI SDI) digitales */
    ANSEL  = 0x07U;
    /* ANSELH: AN8..AN13 digitales (incluye RB0/AN12 usado como DEBUG_PIN) */
    ANSELH = 0x00U;

    /* ADCON1: justificacion derecha (ADFM=1), referencias VDD (5V) y VSS (0V) */
    ADCON1bits.ADFM  = 1;
    ADCON1bits.VCFG1 = 0;
    ADCON1bits.VCFG0 = 0;

    /* ADCON0: reloj Fosc/16 -> TAD = 16 / 7.3728 MHz = 2.17 us (valido >= 1.6 us;
     * Fosc/8 daria 1.09 us, fuera de especificacion), canal inicial AN0,
     * modulo encendido */
    ADCON0bits.ADCS1 = 0;
    ADCON0bits.ADCS0 = 1;
    ADCON0bits.CHS3  = 0;
    ADCON0bits.CHS2  = 0;
    ADCON0bits.CHS1  = 0;
    ADCON0bits.CHS0  = 0;
    ADCON0bits.ADON  = 1;
}

uint16_t drv_adc_leerCanal(uint8_t canal)
{
    /* Seleccionar bits CHS<3:0> preservando ADCS<1:0> y ADON */
    ADCON0 = (uint8_t)((ADCON0 & 0xC3U) | (uint8_t)((canal & 0x0FU) << 2));

    /* Tiempo de adquisicion para carga del condensador S/H (datasheet §9.3) */
    __delay_us(ADC_TACQ_US);

    /* Iniciar conversion y esperar por sondeo (11 TAD = 23.9 us a 7.3728 MHz) */
    ADCON0bits.GO_nDONE = 1;
    while (ADCON0bits.GO_nDONE)
    {
    }

    return (uint16_t)(((uint16_t)ADRESH << 8) | (uint16_t)ADRESL);
}
