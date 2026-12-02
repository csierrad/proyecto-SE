/**
 * @file    pruebas_sistema.h
 * @brief   Interfaz del arnes de pruebas unitarias e integracion (-DTEST_*).
 * @layer   Verificacion (Pruebas de Sistema)
 * @reqs    PB-04, PU-01..PU-07, PI-01, G-08
 *
 * @note    En compilacion de produccion (sin macros TEST_* definidas),
 *          PRUEBA_SISTEMA_ACTIVA vale 0 y el modulo aporta 0 bytes de Flash/RAM.
 *          Si se define mas de una macro TEST_* simultaneamente, se aborta la
 *          compilacion mediante #error.
 */

#ifndef PRUEBAS_SISTEMA_H
#define PRUEBAS_SISTEMA_H

/* -------------------------------------------------------------------------- */
/* Comprobacion de exclusion mutua entre las 9 configuraciones de prueba      */
/* -------------------------------------------------------------------------- */
#if (defined(TEST_BLINK)    + defined(TEST_TIMER) + defined(TEST_UART)   + \
     defined(TEST_PWM)      + defined(TEST_SPI)   + defined(TEST_ADC)    + \
     defined(TEST_I2C)      + defined(TEST_EEPROM)+ defined(TEST_PROTOCOL)) > 1
    #error "Solo puede definirse una macro TEST_* simultaneamente"
#endif

/* -------------------------------------------------------------------------- */
/* Indicador compilatorio de modo de prueba activo (1 = test, 0 = produccion) */
/* -------------------------------------------------------------------------- */
#if defined(TEST_BLINK) || defined(TEST_TIMER)  || defined(TEST_UART)   || \
    defined(TEST_PWM)   || defined(TEST_SPI)    || defined(TEST_ADC)    || \
    defined(TEST_I2C)   || defined(TEST_EEPROM) || defined(TEST_PROTOCOL)
    #define PRUEBA_SISTEMA_ACTIVA   1
#else
    #define PRUEBA_SISTEMA_ACTIVA   0
#endif

#if (PRUEBA_SISTEMA_ACTIVA == 1)
/**
 * @brief  Ejecuta la prueba de sistema seleccionada en tiempo de compilacion (-DTEST_*).
 * @return Ninguno (bucle infinito de prueba sobre los drivers y servicios reales).
 * @note   Invocar exclusivamente desde main() cuando PRUEBA_SISTEMA_ACTIVA == 1.
 *         Llama directamente a los drivers y servicios sin capas intermedias para
 *         mantener la profundidad de pila <= 5 niveles desde main().
 */
void prueba_ejecutar(void);
#endif

#endif /* PRUEBAS_SISTEMA_H */
