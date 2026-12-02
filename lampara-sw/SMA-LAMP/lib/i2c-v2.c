/**
 * @file i2c-v2.c
 * @brief Implementacion de primitivas I2C sobre el periferico MSSP del PIC16F886
 *        con proteccion frente a bloqueo del bus mediante timeout acotado.
 * @layer Libreria de Bajo Nivel (Capa 1)
 * @reqs ENC-20, MO-30, G-06
 */

#include <xc.h>
#include <stdint.h>
#include "i2c-v2.h"
#include "config/config_sistema.h"

#ifndef I2C_TIMEOUT_HABILITADO
#define I2C_TIMEOUT_HABILITADO 1
#endif

#ifndef I2C_TIMEOUT_CICLOS
#define I2C_TIMEOUT_CICLOS 5000U
#endif

#define i2c_ack  1
#define i2c_nack 0

/** Indicador enclavado de timeout en el periferico MSSP (0 = OK, 1 = timeout). */
static uint8_t i2c_timeout_flag = 0U;

/**
 * @brief Espera a que el periferico MSSP complete la operacion en curso (SSPIF=1)
 *        con limite de ciclos configurable cuando I2C_TIMEOUT_HABILITADO == 1.
 */
static void wait_MSSP(void)
{
#if (I2C_TIMEOUT_HABILITADO == 1)
    uint16_t ciclos = I2C_TIMEOUT_CICLOS;
#endif

    /* Salida rapida si ya hubo timeout en la transaccion actual */
    if (i2c_timeout_flag != 0U)
    {
        return;
    }

    while (!PIR1bits.SSPIF)
    {
#if (I2C_TIMEOUT_HABILITADO == 1)
        if (ciclos == 0U)
        {
            i2c_timeout_flag = 1U;
            return;
        }
        ciclos--;
#endif
    }

    PIR1bits.SSPIF = 0;
}

void i2c_start(void)
{
    /* Al iniciar una nueva transaccion START se limpia cualquier timeout previo */
    i2c_limpiar_timeout();
    SSPCON2bits.SEN = 1;
    wait_MSSP();
}

void i2c_stop(void)
{
    if (i2c_hubo_timeout() != 0U)
    {
        return;
    }
    SSPCON2bits.PEN = 1;
    wait_MSSP();
}

void i2c_rstart(void)
{
    if (i2c_hubo_timeout() != 0U)
    {
        return;
    }
    SSPCON2bits.RSEN = 1;
    wait_MSSP();
}

unsigned char i2c_write(unsigned char I2C_data)
{
    if (i2c_hubo_timeout() != 0U)
    {
        return 0U;
    }
    SSPBUF = I2C_data;
    wait_MSSP();
    if (i2c_hubo_timeout() != 0U)
    {
        return 0U;
    }
    /* ACKSTAT == 0 indica ACK del esclavo */
    return (unsigned char)(!SSPCON2bits.ACKSTAT);
}

unsigned char i2c_read(char master_ack)
{
    unsigned char I2C_data;

    if (i2c_hubo_timeout() != 0U)
    {
        return 0U;
    }

    SSPCON2bits.RCEN = 1;
    wait_MSSP();
    if (i2c_hubo_timeout() != 0U)
    {
        return 0U;
    }

    /* Lectura obligatoria de SSPBUF antes de generar secuencia ACK/NACK */
    I2C_data = SSPBUF;

    if (master_ack != 0)
    {
        SSPCON2bits.ACKDT = 0;
    }
    else
    {
        SSPCON2bits.ACKDT = 1;
    }

    SSPCON2bits.ACKEN = 1;
    wait_MSSP();
    if (i2c_hubo_timeout() != 0U)
    {
        return 0U;
    }

    return I2C_data;
}

uint8_t i2c_hubo_timeout(void)
{
    return i2c_timeout_flag;
}

void i2c_limpiar_timeout(void)
{
    i2c_timeout_flag = 0U;
}
