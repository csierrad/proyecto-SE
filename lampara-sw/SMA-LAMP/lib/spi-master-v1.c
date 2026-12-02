/**
 * @file spi-master-v1.c
 * @brief Implementacion SPI maestro por bit-banging sobre pines RC0/RC1/RA5.
 * @layer Libreria de Bajo Nivel (Capa 1)
 * @reqs AC-10, G-01
 */

#include "spi-master-v1.h"
#include <xc.h>

#define _XTAL_FREQ 20000000UL /* Frecuencia de oscilador para macros de retardo */

char spi_write_read(char one_byte)
{
    char answer;
    char x;

    answer = 0;

    /* Transmision y muestreo bit a bit, comenzando por el MSB (bit 7) */
    for (x = 8; x > 0; x--)
    {
        spi_dat_out = (__bit)((one_byte >> (x - 1)) & 0x01);
        spi_clk = 1;
        answer |= (char)spi_dat_in;
        spi_clk = 0;
        if (x > 1)
        {
            /* Cast explicito a char para evitar aviso -Wimplicit-int-conversion */
            answer = (char)(answer << 1);
        }
    }

    return answer;
}
