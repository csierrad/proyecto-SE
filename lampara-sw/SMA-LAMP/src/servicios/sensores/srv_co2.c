/**
 * @file srv_co2.c
 * @brief Implementacion del servicio del sensor de CO2 iAQ-Core (solo lectura I2C 0xB5).
 * @layer Servicios / Sensores (Capa 2)
 * @reqs ENC-20, MO-30, MO-40, PC-20
 *
 * @note REGLA CRITICA DE HARDWARE: el sensor iAQ-Core (7 bits 0x5A) se direcciona
 *       EXCLUSIVAMENTE en modo lectura (0xB5). Nunca debe emitirse direccionamiento
 *       en modo escritura para evitar desincronizacion interna del modulo.
 * @note srv_co2_leerCO2() invoca directamente a drv_i2c_* (profundidad 1 dentro de la
 *       capa de servicios) para respetar el presupuesto de pila del PIC16F886.
 */

#include <stdint.h>
#include "config/tipos_sistema.h"
#include "drivers/drv_i2c.h"
#include "servicios/sensores/srv_co2.h"

/** Direccion I2C de solo lectura del sensor iAQ-Core: (0x5A << 1) | 1 = 0xB5 */
#define IAQ_CORE_ADDR_LECTURA       0xB5U

/** Codigos del byte de estado devuelto por el protocolo iAQ-Core */
#define IAQ_CORE_STATUS_OK          0x00U
#define IAQ_CORE_STATUS_OCUPADO     0x01U
#define IAQ_CORE_STATUS_CALENTANDO  0x10U
#define IAQ_CORE_STATUS_ERROR       0x80U

/** Estado interno encapsulado del servicio CO2 */
static EstadoCO2_t estado_co2 = CO2_SIN_LEER;
static uint16_t    ultimo_ppm = 0U;
static uint8_t     co2_valido = 0U;

void srv_co2_inicializar(void)
{
    /* No realiza transacciones I2C durante el arranque */
    estado_co2 = CO2_SIN_LEER;
    ultimo_ppm = 0U;
    co2_valido = 0U;
}

EstadoCO2_t srv_co2_leerCO2(void)
{
    uint8_t msb    = 0U;
    uint8_t lsb    = 0U;
    uint8_t status = 0U;
    uint8_t ok     = 1U;

    /* Lectura I2C de 3 bytes: START | 0xB5 | MSB(ACK) | LSB(ACK) | STATUS(NACK) | STOP */
    drv_i2c_start();
    if (drv_i2c_escribirByte(IAQ_CORE_ADDR_LECTURA) == 0U)
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_leerByte(1U, &msb) == 0U))
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_leerByte(1U, &lsb) == 0U))
    {
        ok = 0U;
    }
    if ((ok != 0U) && (drv_i2c_leerByte(0U, &status) == 0U))
    {
        ok = 0U;
    }
    drv_i2c_stop();

    /* Ante NACK o timeout I2C, actualizar estado conservando ultimo_ppm y co2_valido */
    if ((ok == 0U) || (drv_i2c_huboTimeout() != 0U))
    {
        estado_co2 = CO2_NO_RESPONDE;
        return estado_co2;
    }

    /* Maquina de estados segun el tercer byte (status) de la trama iAQ-Core */
    switch (status)
    {
        case IAQ_CORE_STATUS_OK:
            ultimo_ppm = (uint16_t)(((uint16_t)msb << 8) | (uint16_t)lsb);
            co2_valido = 1U;
            estado_co2 = CO2_DISPONIBLE;
            break;

        case IAQ_CORE_STATUS_CALENTANDO:
            estado_co2 = CO2_CALENTANDO;
            break;

        case IAQ_CORE_STATUS_OCUPADO:
            estado_co2 = CO2_OCUPADO;
            break;

        case IAQ_CORE_STATUS_ERROR:
        default:
            estado_co2 = CO2_ERROR;
            break;
    }

    return estado_co2;
}

uint16_t srv_co2_obtenerPPM(void)
{
    return ultimo_ppm;
}

EstadoCO2_t srv_co2_obtenerEstado(void)
{
    return estado_co2;
}

uint8_t srv_co2_estaListo(void)
{
    return co2_valido;
}
