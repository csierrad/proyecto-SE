/**
 * @file main.c
 * @brief Punto de entrada, bits de configuracion e ISR unica de SMA-LAMP (PIC16F886).
 * @layer Aplicacion / Control (Capa 3)
 * @reqs ENC-10, MO-20, AP-10, G-02, G-08
 *
 * @note Llama directamente a gestor_arranque_iniciarSistema() y planificador_ejecutarTick()
 *       sin envoltorio intermedio para respetar la cota de profundidad de pila <= 5
 *       desde main() y <= 2 desde isr().
 */

#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config MCLRE = ON
#pragma config CP = OFF
#pragma config CPD = OFF
#pragma config BOREN = OFF
#pragma config IESO = OFF
#pragma config FCMEN = OFF
#pragma config LVP = OFF
#pragma config BOR4V = BOR21V
#pragma config WRT = OFF

#include <xc.h>
#include "drivers/drv_timer.h"
#include "drivers/drv_uart.h"

#if defined(TEST_BLINK) || defined(TEST_TIMER) || defined(TEST_UART) || \
    defined(TEST_PWM)   || defined(TEST_SPI)   || defined(TEST_ADC)  || \
    defined(TEST_I2C)   || defined(TEST_EEPROM) || defined(TEST_PROTOCOL)
#define MODO_TEST_ACTIVO 1
#include "tests/pruebas_sistema.h"
#else
#define MODO_TEST_ACTIVO 0
#include "control/gestor_arranque.h"
#include "control/planificador.h"
#endif

/**
 * @brief Rutina unica de servicio de interrupciones (Timer1, UART RX y UART TX).
 * @return Ninguno.
 * @note Profundidad maxima: 1 nivel interno (<= 2 niveles totales sobre pila).
 */
void __interrupt() isr(void)
{
    if (PIE1bits.TMR1IE && PIR1bits.TMR1IF)
    {
        drv_timer_atenderISR();
    }
    if (PIE1bits.RCIE && PIR1bits.RCIF)
    {
        drv_uart_atenderISR_RX();
    }
    if (PIE1bits.TXIE && PIR1bits.TXIF)
    {
        drv_uart_atenderISR_TX();
    }
}

/**
 * @brief Punto de entrada principal del firmware (modo produccion o arnes -DTEST_*).
 * @return Ninguno.
 */
void main(void)
{
#if (MODO_TEST_ACTIVO == 1)
    prueba_ejecutar();
#else
    gestor_arranque_iniciarSistema();
    while (1)
    {
        planificador_ejecutarTick();
    }
#endif
}
