/**
 * @file drv_spi_sw.c
 * @brief Implementacion del driver SPI software sobre lib/spi-master-v1 (RC0/RC1/RA5).
 * @layer Drivers / HAL (Capa 1)
 * @reqs AC-10, G-01
 */

#include <xc.h>
#include "spi-master-v1.h"
#include "drivers/drv_spi_sw.h"

void drv_spi_sw_inicializar(void)
{
    /*
     * Mapeo fisico en PCB lampara-hw.kicad_pcb:
     * - Pad 11 (RC0): /SCK -> salida digital en reposo bajo (CPOL=0)
     * - Pad 12 (RC1): /SDO -> salida digital en reposo bajo
     * - Pad 7  (RA5): sin conectar en PCB (net "unconnected-...RA5-Pad7") ->
     *   salida digital a 0 para no dejar una entrada CMOS flotante. La libreria
     *   lo muestrea como SDI; el valor leido (0) se descarta (SK9822 no responde).
     */
    TRISCbits.TRISC0 = 0;
    TRISCbits.TRISC1 = 0;
    TRISAbits.TRISA5 = 0;

    spi_clk     = 0;
    spi_dat_out = 0;
    PORTAbits.RA5 = 0;
}

uint8_t drv_spi_sw_enviarByte(uint8_t dato)
{
    return (uint8_t)spi_write_read((char)dato);
}

void drv_spi_sw_enviarTrama(const uint8_t *datos, uint8_t len)
{
    uint8_t i;

    if ((datos == 0) || (len == 0U))
    {
        return;
    }

    for (i = 0U; i < len; i++)
    {
        (void)spi_write_read((char)datos[i]);
    }
}
