/**
 * @file spi-master-v1.h
 * @brief Rutinas de bajo nivel para SPI maestro por bit-banging.
 * @layer Libreria de Bajo Nivel (Capa 1)
 * @reqs AC-10, G-01
 *
 * Mapeo de pines verificado contra PCB lampara-hw.kicad_pcb:
 * - RC0 (pin 11): /SCK (reloj SPI salida)
 * - RC1 (pin 12): /SDO (datos SPI salida hacia SK9822)
 * - RA5 (pin 7):  libre en PCB; SDI sin uso (drv_spi_sw_inicializar lo deja como salida a 0)
 */

#ifndef SPI_MASTER_V1_H
#define SPI_MASTER_V1_H

#define spi_clk     PORTCbits.RC0   /**< Pin 11: /SCK en PCB lampara-hw */
#define spi_dat_out PORTCbits.RC1   /**< Pin 12: /SDO en PCB lampara-hw */
#define spi_dat_in  PORTAbits.RA5   /**< Pin 7: entrada digital libre en PCB */

/**
 * @brief Transfiere un byte por SPI maestro por software (MSB primero).
 * @param one_byte Byte a transmitir por spi_dat_out.
 * @return Byte muestreado simultaneamente por spi_dat_in.
 * @note Requiere configuracion previa de pines TRISC0=0, TRISC1=0 (drv_spi_sw_inicializar)
 *       y reloj Timer1 con T1OSCEN=0 para mantener RC0/RC1 como E/S digitales.
 */
char spi_write_read(char one_byte);

#endif /* SPI_MASTER_V1_H */

