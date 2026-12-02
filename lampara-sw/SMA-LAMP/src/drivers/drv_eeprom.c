/**
 * @file drv_eeprom.c
 * @brief Implementacion del driver EEPROM no bloqueante del PIC16F886 (cap. 10).
 * @layer Drivers / HAL (Capa 1)
 * @reqs ENC-30, G-07
 */

#include <xc.h>
#include "drivers/drv_eeprom.h"

uint8_t drv_eeprom_leerByte(uint8_t direccion)
{
    /* Datasheet PIC16F886 Ejemplo 10-1: seleccionar EEPROM de datos (EEPGD=0) */
    EEADR            = direccion;
    EECON1bits.EEPGD = 0;
    EECON1bits.RD    = 1;
    return EEDAT;
}

uint8_t drv_eeprom_estaLista(void)
{
    return (EECON1bits.WR == 0U) ? 1U : 0U;
}

uint8_t drv_eeprom_escribirByte(uint8_t direccion, uint8_t dato)
{
    uint8_t gie_previo;

    /* No iniciar si hay un ciclo hardware de escritura activo */
    if (EECON1bits.WR)
    {
        return 0U;
    }

    EEADR            = direccion;
    EEDAT            = dato;
    EECON1bits.EEPGD = 0;   /* Memoria EEPROM de datos */
    EECON1bits.WREN  = 1;   /* Habilitar ciclo de escritura */

    /* Seccion critica AN576 (Datasheet Ejemplo 10-2): garantizar GIE=0 durante
     * la secuencia atomica de desbloqueo 0x55 -> 0xAA -> WR=1 */
    gie_previo = INTCONbits.GIE;
    while (INTCONbits.GIE)
    {
        INTCONbits.GIE = 0;
    }

    EECON2        = 0x55U;
    EECON2        = 0xAAU;
    EECON1bits.WR = 1;

    if (gie_previo != 0U)
    {
        INTCONbits.GIE = 1;
    }

    /* Deshabilitar WREN; el ciclo fisico en curso continua de forma autonoma */
    EECON1bits.WREN = 0;
    return 1U;
}

uint8_t drv_eeprom_errorEscritura(void)
{
    uint8_t wrerr = (EECON1bits.WRERR != 0U) ? 1U : 0U;
    EECON1bits.WRERR = 0;
    return wrerr;
}
