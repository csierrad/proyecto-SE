/**
 * @file srv_luminosidad.c
 * @brief Implementacion del servicio del sensor de luminosidad I2C VEML7700.
 * @layer Servicios / Sensores (Capa 2)
 * @reqs ENC-20, MO-30, MO-40, PC-20
 *
 * @note Las funciones publicas invocan directamente a drv_i2c_* (profundidad 1 dentro
 *       de la capa de servicios) para respetar el presupuesto de pila del PIC16F886.
 * @note Tras el encendido el VEML7700 arranca APAGADO (ALS_CONF_0 = 0x0001, ALS_SD = 1,
 *       hoja tecnica "Command code 0 default value is 01"). Si la configuracion inicial
 *       falla (sensor aun no alimentado, conector suelto, bus ocupado), el servicio
 *       reintenta la configuracion en cada lectura periodica hasta conseguirla.
 */

#include <stdint.h>
#include "config/config_sistema.h"
#include "drivers/drv_i2c.h"
#include "servicios/sensores/srv_luminosidad.h"

/** Direcciones I2C de 8 bits (direccion 7 bits 0x10) y comandos del VEML7700 */
#define VEML7700_ADDR_ESCRITURA 0x20U
#define VEML7700_ADDR_LECTURA   0x21U
#define VEML7700_CMD_CONF       0x00U
#define VEML7700_CMD_ALS        0x04U

/**
 * Configuracion ALS_CONF_0 = 0x1800 (orden I2C: LSB primero, MSB despues):
 *   ALS_SM<12:11> = 11 (ganancia x1/4), ALS_IT<9:6> = 0000 (100 ms),
 *   ALS_PERS<5:4> = 00, ALS_INT_EN = 0, ALS_SD = 0 (encendido).
 * Resolucion resultante (nota de aplicacion Vishay 84323, tabla 1): 0.2304 lx/cuenta,
 * rango maximo 15099 lx. Con ganancia 1/4 la respuesta es lineal hasta ~1000 lx.
 */
#define VEML7700_CONF_LSB       0x00U
#define VEML7700_CONF_MSB       0x18U

/** Estado interno encapsulado del sensor VEML7700 */
static uint8_t  sensor_configurado = 0U;
static uint8_t  sensor_disponible  = 0U;
static uint16_t ultima_luminosidad = 0U;

void srv_luminosidad_inicializar(void)
{
    uint8_t ok = 1U;

    sensor_configurado = 0U;
    sensor_disponible  = 0U;
    ultima_luminosidad = 0U;

    /* Escritura I2C de ALS_CONF_0: START | 0x20 | 0x00 | LSB(0x00) | MSB(0x18) | STOP */
    drv_i2c_start();
    if (drv_i2c_escribirByte(VEML7700_ADDR_ESCRITURA) == 0U)
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_escribirByte(VEML7700_CMD_CONF) == 0U))
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_escribirByte(VEML7700_CONF_LSB) == 0U))
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_escribirByte(VEML7700_CONF_MSB) == 0U))
    {
        ok = 0U;
    }
    drv_i2c_stop();

    if (drv_i2c_huboTimeout() != 0U)
    {
        ok = 0U;
    }

    sensor_configurado = ok;
    sensor_disponible  = ok;
}

uint16_t srv_luminosidad_convertir(uint16_t cuentas)
{
    uint32_t x;
#if (VEML7700_CORRECCION_NO_LINEAL == 1)
    uint32_t x2;
    uint32_t t1;
    uint32_t t2;
    uint32_t t3;
    uint32_t t4;
#endif

    /* Conversion lineal con redondeo: lux = cuentas * 0.2304 (max 15099 lx) */
    x = (((uint32_t)cuentas * 2304UL) + 5000UL) / 10000UL;

#if (VEML7700_CORRECCION_NO_LINEAL == 1)
    /*
     * Correccion de no linealidad para ganancia 1/4 (nota de aplicacion Vishay
     * 84323, fig. 10, ajustada sobre medidas de 10 lx a 100 klx):
     *   y = 6.0135e-13 x^4 - 9.3924e-9 x^3 + 8.1488e-5 x^2 + 1.0023 x
     * Implementacion entera sin desbordar 32 bits para x <= 15099:
     *   x2 = x^2                    <= 2.28e8
     *   t1 = 1.0023 x               = x + x * 23 / 10000
     *   t2 = 8.1488e-5 x^2          = x2 / 12272
     *   t3 = 9.3924e-9 x^3          = (x2 / 1000) * x / 106470      ((x2/1000)*x <= 3.45e9)
     *   t4 = 6.0135e-13 x^4         = (x2 / 10000)^2 / 16629        ((x2/1e4)^2 <= 5.2e8)
     * Se aplica en todo el rango: por debajo de ~100 lx el resultado es
     * practicamente x (t2, t3 y t4 se anulan), por lo que la curva es continua
     * y la zona lineal (< 1000 lx) apenas se modifica (< 8 %).
     * Cada termino se redondea (se suma la mitad del divisor).
     * El polinomio es creciente en el rango, por lo que t1 + t2 + t4 > t3.
     */
    x2 = x * x;
    t1 = x + (((x * 23UL) + 5000UL) / 10000UL);
    t2 = (x2 + 6136UL) / 12272UL;
    t3 = (((x2 / 1000UL) * x) + 53235UL) / 106470UL;
    t4 = (x2 / 10000UL) * (x2 / 10000UL);
    t4 = (t4 + 8314UL) / 16629UL;
    x  = (t1 + t2 + t4) - t3;
#endif

    if (x > 65535UL)
    {
        x = 65535UL;
    }

    return (uint16_t)x;
}

uint8_t srv_luminosidad_leerLuminosidad(uint16_t *lux_out)
{
    uint8_t  lsb = 0U;
    uint8_t  msb = 0U;
    uint8_t  ok  = 1U;

    if (lux_out == 0)
    {
        return 0U;
    }

    /*
     * Reintento de configuracion (ENC-20): si el sensor no quedo configurado en el
     * arranque se reescribe ALS_CONF_0 y se omite la lectura de este ciclo, porque
     * el primer resultado valido solo esta disponible tras un tiempo de integracion
     * completo (100 ms). La medida se enviara en el siguiente periodo de 5 s.
     * Secuencia inline (sin llamar a srv_luminosidad_inicializar) para no anadir un
     * nivel de pila: planificador -> leer -> drv_i2c_escribirByte -> i2c_write.
     */
    if (sensor_configurado == 0U)
    {
        drv_i2c_start();
        if (drv_i2c_escribirByte(VEML7700_ADDR_ESCRITURA) == 0U)
        {
            ok = 0U;
        }
        if ((ok != 0U) && (drv_i2c_escribirByte(VEML7700_CMD_CONF) == 0U))
        {
            ok = 0U;
        }
        if ((ok != 0U) && (drv_i2c_escribirByte(VEML7700_CONF_LSB) == 0U))
        {
            ok = 0U;
        }
        if ((ok != 0U) && (drv_i2c_escribirByte(VEML7700_CONF_MSB) == 0U))
        {
            ok = 0U;
        }
        drv_i2c_stop();

        if (drv_i2c_huboTimeout() != 0U)
        {
            ok = 0U;
        }

        sensor_configurado = ok;
        sensor_disponible  = ok;
        return 0U;
    }

    /* Lectura I2C de registro 0x04: START | 0x20 | 0x04 | RSTART | 0x21 | LSB(ACK) | MSB(NACK) | STOP */
    drv_i2c_start();
    if (drv_i2c_escribirByte(VEML7700_ADDR_ESCRITURA) == 0U)
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_escribirByte(VEML7700_CMD_ALS) == 0U))
    {
        ok = 0U;
    }
    if (ok != 0U)
    {
        drv_i2c_rstart();
        if (drv_i2c_escribirByte(VEML7700_ADDR_LECTURA) == 0U)
        {
            ok = 0U;
        }
    }
    if ((ok != 0U) && (drv_i2c_leerByte(1U, &lsb) == 0U))
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_leerByte(0U, &msb) == 0U))
    {
        ok = 0U;
    }
    drv_i2c_stop();

    if (drv_i2c_huboTimeout() != 0U)
    {
        ok = 0U;
    }

    sensor_disponible = ok;

    /*
     * Si el sensor deja de responder (NACK o timeout) se asume que pudo perder la
     * alimentacion y volver a su estado por defecto (apagado): se marca como no
     * configurado para reconfigurarlo en el proximo ciclo. Se conserva la cache.
     */
    if (ok == 0U)
    {
        sensor_configurado = 0U;
        return 0U;
    }

    ultima_luminosidad = srv_luminosidad_convertir((uint16_t)(((uint16_t)msb << 8) | (uint16_t)lsb));
    *lux_out           = ultima_luminosidad;

    return 1U;
}

uint16_t srv_luminosidad_obtenerUltima(void)
{
    return ultima_luminosidad;
}

uint8_t srv_luminosidad_estaDisponible(void)
{
    return sensor_disponible;
}
