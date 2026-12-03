/**
 * @file drv_i2c.c
 * @brief Implementacion del driver I2C maestro (100 kHz) sobre lib/i2c-v2 y MSSP.
 * @layer Drivers / HAL (Capa 1)
 * @reqs ENC-20, MO-30, G-06
 */

#include <xc.h>
#include "config/config_sistema.h"
#include "i2c-v2.h"
#include "drivers/drv_i2c.h"

/** Numero maximo de pulsos de SCL para liberar a un esclavo que retiene SDA */
#define I2C_PULSOS_LIBERACION   9U

/** Semiperiodo de los pulsos manuales de SCL (5 us -> 100 kHz) */
#define I2C_SEMIPERIODO_US      5U

void drv_i2c_inicializar(void)
{
    /* PCB lampara-hw: RC3 (pin 14) = /SCL, RC4 (pin 15) = /SDA en drenador abierto */
    TRISCbits.TRISC3 = 1;
    TRISCbits.TRISC4 = 1;

    /*
     * Liberacion del bus antes de habilitar el MSSP: si el PIC se reinicio en mitad
     * de una lectura, un esclavo (p. ej. iAQ-Core) puede seguir reteniendo SDA a 0
     * y bloquear cualquier START posterior. drv_i2c_recuperarBus() genera hasta 9
     * pulsos de SCL y una condicion STOP y deja el MSSP habilitado; la configuracion
     * definitiva del modulo se aplica a continuacion.
     */
    drv_i2c_recuperarBus();

    /* Fscl = Fosc / (4 * (SSPADD + 1)) = 7.3728 MHz / (4 * 19) = 97.0 kHz (<= 100 kHz) */
    SSPADD = I2C_SSPADD_100KHZ;

    /* SMP=1 (slew rate desactivado para 100 kHz), CKE=0 (niveles I2C estandar) */
    SSPSTATbits.SMP = 1;
    SSPSTATbits.CKE = 0;

    /* SSPCON2=0x00 sin condiciones pendientes; SSPCON=0x28 -> SSPEN=1, I2C maestro */
    SSPCON2 = 0x00U;
    SSPCON  = 0x28U;

    /* Operacion por sondeo acotado sobre SSPIF (sin interrupcion MSSP) */
    PIE1bits.SSPIE = 0;
    PIR1bits.SSPIF = 0;

    i2c_limpiar_timeout();
}

void drv_i2c_start(void)
{
    i2c_limpiar_timeout();
    i2c_start();
    if (i2c_hubo_timeout() != 0U)
    {
        drv_i2c_recuperarBus();
    }
}

void drv_i2c_rstart(void)
{
    if (i2c_hubo_timeout() == 0U)
    {
        i2c_rstart();
        if (i2c_hubo_timeout() != 0U)
        {
            drv_i2c_recuperarBus();
        }
    }
}

void drv_i2c_stop(void)
{
    if (i2c_hubo_timeout() == 0U)
    {
        i2c_stop();
        if (i2c_hubo_timeout() != 0U)
        {
            drv_i2c_recuperarBus();
        }
    }
}

uint8_t drv_i2c_escribirByte(uint8_t dato)
{
    unsigned char ack;

    if (i2c_hubo_timeout() != 0U)
    {
        return 0U;
    }

    ack = i2c_write((unsigned char)dato);
    if (i2c_hubo_timeout() != 0U)
    {
        drv_i2c_recuperarBus();
        return 0U;
    }

    return (ack != 0U) ? 1U : 0U;
}

uint8_t drv_i2c_leerByte(uint8_t ack, uint8_t *dato_out)
{
    unsigned char val;

    if ((i2c_hubo_timeout() != 0U) || (dato_out == 0))
    {
        return 0U;
    }

    val = i2c_read((ack != 0U) ? 1 : 0);
    if (i2c_hubo_timeout() != 0U)
    {
        drv_i2c_recuperarBus();
        return 0U;
    }

    *dato_out = (uint8_t)val;
    return 1U;
}

uint8_t drv_i2c_huboTimeout(void)
{
    return i2c_hubo_timeout();
}

void drv_i2c_recuperarBus(void)
{
    uint8_t i;

    /*
     * Procedimiento de liberacion del bus (UM10204 NXP, sec. 3.1.16 "Bus clear"):
     * 1. Deshabilitar el MSSP para tomar control manual de RC3/RC4.
     * 2. Emular drenador abierto: el latch se deja a 0 y la linea se "suelta"
     *    con TRIS=1 (la sube el pull-up) o se fuerza a 0 con TRIS=0.
     * 3. Mientras SDA siga a 0 (esclavo atascado), generar pulsos de SCL (max. 9)
     *    para que el esclavo termine de desplazar su byte y libere SDA.
     * 4. Generar una condicion STOP (SDA 0 -> 1 con SCL a 1).
     * 5. Rehabilitar el MSSP sin borrar el flag de timeout enclavado.
     * Duracion maxima ~100 us: no compromete el tick de 10 ms.
     */
    SSPCONbits.SSPEN = 0;
    PORTCbits.RC3    = 0;
    PORTCbits.RC4    = 0;
    TRISCbits.TRISC3 = 1;
    TRISCbits.TRISC4 = 1;

    for (i = 0U; (i < I2C_PULSOS_LIBERACION) && (PORTCbits.RC4 == 0U); i++)
    {
        TRISCbits.TRISC3 = 0;           /* SCL = 0 */
        __delay_us(I2C_SEMIPERIODO_US);
        TRISCbits.TRISC3 = 1;           /* SCL = 1 (pull-up) */
        __delay_us(I2C_SEMIPERIODO_US);
    }

    /* Condicion STOP: con SCL en reposo alto, SDA pasa de 0 a 1 */
    TRISCbits.TRISC4 = 0;               /* SDA = 0 */
    __delay_us(I2C_SEMIPERIODO_US);
    TRISCbits.TRISC4 = 1;               /* SDA = 1 -> STOP */
    __delay_us(I2C_SEMIPERIODO_US);

    SSPCON2          = 0x00U;
    SSPCONbits.SSPEN = 1;
    PIR1bits.SSPIF   = 0;
}

uint8_t drv_i2c_sondearDireccion(uint8_t dir_7b)
{
    uint8_t ack;
    uint8_t dummy = 0U;

    drv_i2c_start();

    /*
     * REGLA CRITICA DE HARDWARE (iAQ-Core, direccion 7b = 0x5A):
     * NUNCA sondear 0x5A en modo escritura (0xB4), pues el sensor iAQ-Core es de
     * solo lectura y una transaccion 0xB4 sin trama valida puede desincronizarlo.
     * Si dir_7b == 0x5A se sondea exclusivamente con 0xB5 (modo lectura) y se lee
     * 1 byte ficticio con NACK para liberar SDA limpiamente antes de STOP.
     */
    if (dir_7b == 0x5AU)
    {
        ack = drv_i2c_escribirByte((uint8_t)(((uint8_t)(dir_7b << 1)) | 0x01U));
        if (ack != 0U)
        {
            (void)drv_i2c_leerByte(0U, &dummy);
        }
    }
    else
    {
        ack = drv_i2c_escribirByte((uint8_t)(dir_7b << 1));
    }

    drv_i2c_stop();

    return ((ack != 0U) && (drv_i2c_huboTimeout() == 0U)) ? 1U : 0U;
}
