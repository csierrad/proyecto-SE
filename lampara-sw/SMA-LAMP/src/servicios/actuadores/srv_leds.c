/**
 * @file srv_leds.c
 * @brief Implementacion del servicio de actuacion para la tira de LEDs SK9822.
 * @layer Servicios - Actuadores (Capa 2)
 * @reqs AC-10, PC-40, ENC-30
 */

#include <stdint.h>
#include "config/config_sistema.h"
#include "config/tipos_sistema.h"
#include "drivers/drv_spi_sw.h"
#include "servicios/actuadores/srv_leds.h"

/**
 * Bytes del end frame: LEDS_NUM / 2 bits redondeado a bytes completos
 * (ceil(LEDS_NUM / 16)). Con LEDS_NUM = 8 vale 1 byte.
 */
#define LEDS_BYTES_FIN  ((uint8_t)(((uint16_t)LEDS_NUM + 15U) / 16U))

/** Ultimo estado aplicado a la tira LED (para consulta y persistencia). */
static DatosLEDs_t estado_actual = {0U, 0U, 0U, 0U};

void srv_leds_inicializar(void)
{
    /* Configurar pines SPI software en reposo sin emitir trama inicial (evita flicker). */
    drv_spi_sw_inicializar();

    estado_actual.rojo   = 0U;
    estado_actual.verde  = 0U;
    estado_actual.azul   = 0U;
    estado_actual.brillo = 0U;
}

void srv_leds_fijarLEDs(const DatosLEDs_t *leds)
{
    uint8_t brillo;
    uint8_t i;

    if (leds == 0)
    {
        return;
    }

    /* Proteccion local: acotar el brillo de 5 bits al maximo permitido (0..31). */
    brillo = leds->brillo;
    if (brillo > LEDS_MAX_BRILLO)
    {
        brillo = LEDS_MAX_BRILLO;
    }

    /* Guardar copia del estado efectivo ya saturado antes de transmitir. */
    estado_actual.rojo   = leds->rojo;
    estado_actual.verde  = leds->verde;
    estado_actual.azul   = leds->azul;
    estado_actual.brillo = brillo;

    /*
     * Llamada directa a drv_spi_sw_enviarByte() (sin subfuncion auxiliar)
     * para mantener la profundidad de pila <= 5 niveles desde main():
     *   main -> planificador -> srv_leds_fijarLEDs -> drv_spi_sw_enviarByte -> spi_write_read
     *
     * Trama SK9822 (datasheet pag. 4-5):
     *   1) Start frame: 32 bits a 0 (4 bytes 0x00)
     *   2) LED frames (LEDS_NUM veces): [111 + brillo(5 bits), Azul, Verde, Rojo]
     *      Reordena RGB del protocolo UART al formato fisico BGR del SK9822.
     *   3) Reset frame: 32 bits a 0 (4 bytes 0x00). OBLIGATORIO en SK9822: a
     *      diferencia del APA102, el SK9822 solo vuelca los nuevos valores a sus
     *      registros PWM al detectar 32 ceros consecutivos. Sin este frame la tira
     *      mostraria el color de la orden ANTERIOR (retraso de una orden).
     *   4) End frame: al menos LEDS_NUM/2 flancos de reloj adicionales para que el
     *      dato atraviese toda la cadena (cada LED retrasa medio ciclo de reloj).
     *      Se envian ceros (compatible SK9822/APA102; 0xFF se interpretaria como
     *      un LED frame blanco extra). ceil(LEDS_NUM / 16) bytes = LEDS_NUM/2 bits.
     */
    for (i = 0U; i < 4U; i++)
    {
        (void)drv_spi_sw_enviarByte(0x00U);
    }

    for (i = 0U; i < LEDS_NUM; i++)
    {
        (void)drv_spi_sw_enviarByte((uint8_t)(0xE0U | brillo));
        (void)drv_spi_sw_enviarByte(leds->azul);
        (void)drv_spi_sw_enviarByte(leds->verde);
        (void)drv_spi_sw_enviarByte(leds->rojo);
    }

    /* Reset frame (32 ceros) + end frame (LEDS_NUM/2 bits a 0) en un unico bucle */
    for (i = 0U; i < (uint8_t)(4U + LEDS_BYTES_FIN); i++)
    {
        (void)drv_spi_sw_enviarByte(0x00U);
    }
}

DatosLEDs_t srv_leds_obtenerEstadoLEDs(void)
{
    return estado_actual;
}
