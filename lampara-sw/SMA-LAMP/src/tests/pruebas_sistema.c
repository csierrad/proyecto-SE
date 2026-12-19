/**
 * @file    pruebas_sistema.c
 * @brief   Implementacion del arnes de las 9 pruebas hardware/SW (-DTEST_*).
 * @layer   Verificacion (Pruebas de Sistema)
 * @reqs    PB-04, PU-01..PU-07, PI-01, G-08
 *
 * @note    Todas las pruebas reutilizan los drivers (drv_*) y servicios (srv_*)
 *          reales de produccion invocandolos directamente desde prueba_ejecutar()
 *          para respetar la cota de profundidad <= 5 niveles en la pila de 8
 *          niveles del PIC16F886. No utiliza printf/sprintf/float/malloc.
 */

#include "tests/pruebas_sistema.h"

#if (PRUEBA_SISTEMA_ACTIVA == 0)

/*
 * Compilacion de produccion (default): 0 bytes de Flash y 0 bytes de RAM.
 * El typedef evita una unidad de traduccion vacia bajo -std=c99 -mwarn=-3 -Werror.
 */
typedef int pruebas_sistema_no_usado_t;

#else /* PRUEBA_SISTEMA_ACTIVA == 1 */

#include <xc.h>
#include <stdint.h>
#include "config/config_sistema.h"
#include "config/tipos_sistema.h"

#if defined(TEST_BLINK)
    #include "drivers/drv_adc.h"
#elif defined(TEST_TIMER)
    #include "drivers/drv_adc.h"
    #include "drivers/drv_timer.h"
#elif defined(TEST_UART)
    #include "drivers/drv_timer.h"
    #include "drivers/drv_uart.h"
    #include "servicios/srv_comunicaciones.h"
#elif defined(TEST_PWM)
    #include "servicios/actuadores/srv_ventilador.h"
#elif defined(TEST_SPI)
    #include "drivers/drv_adc.h"
    #include "drivers/drv_timer.h"
    #include "servicios/actuadores/srv_leds.h"
#elif defined(TEST_ADC)
    #include "drivers/drv_adc.h"
    #include "drivers/drv_timer.h"
    #include "drivers/drv_uart.h"
    #include "servicios/sensores/srv_humedad.h"
    #include "servicios/sensores/srv_ruido.h"
    #include "servicios/sensores/srv_temperatura.h"
#elif defined(TEST_I2C)
    #include "drivers/drv_i2c.h"
    #include "drivers/drv_timer.h"
    #include "drivers/drv_uart.h"
    #include "servicios/sensores/srv_co2.h"
    #include "servicios/sensores/srv_luminosidad.h"
#elif defined(TEST_EEPROM)
    #include "drivers/drv_eeprom.h"
    #include "drivers/drv_timer.h"
    #include "drivers/drv_uart.h"
    #include "servicios/srv_persistencia.h"
#elif defined(TEST_PROTOCOL)
    #include "drivers/drv_adc.h"
    #include "drivers/drv_timer.h"
    #include "drivers/drv_uart.h"
    #include "servicios/actuadores/srv_leds.h"
    #include "servicios/actuadores/srv_ventilador.h"
    #include "servicios/srv_comunicaciones.h"
#endif

/* -------------------------------------------------------------------------- */
/* Funciones hoja auxiliares de salida ASCII por UART (profundidad <= 3)      */
/* -------------------------------------------------------------------------- */
#if defined(TEST_ADC) || defined(TEST_I2C) || defined(TEST_EEPROM)
/**
 * @brief Envia una cadena ASCII terminada en nulo por UART usando drv_uart.
 * @param str Puntero a la cadena constante a transmitir.
 * @note Funcion hoja (main -> prueba_ejecutar -> test_enviar_str -> drv_uart_enviarByte).
 */
static void test_enviar_str(const char *str)
{
    if (str == 0)
    {
        return;
    }

    while (*str != '\0')
    {
        (void)drv_uart_enviarByte((uint8_t)(*str));
        str++;
    }
}

/**
 * @brief Convierte un entero sin signo de 16 bits a ASCII decimal y lo envia por UART.
 * @param valor Numero entero (0..65535) a formatear en base 10.
 * @note Sin printf/sprintf; profundidad maxima de 3 niveles desde main().
 */
static void test_enviar_u16(uint16_t valor)
{
    char    digitos[5];
    uint8_t n = 0U;

    if (valor == 0U)
    {
        (void)drv_uart_enviarByte((uint8_t)'0');
        return;
    }

    while (valor > 0U)
    {
        digitos[n] = (char)('0' + (uint8_t)(valor % 10U));
        valor = (uint16_t)(valor / 10U);
        n++;
    }

    while (n > 0U)
    {
        n--;
        (void)drv_uart_enviarByte((uint8_t)digitos[n]);
    }
}
#endif

/* -------------------------------------------------------------------------- */
/* Punto de entrada unico de pruebas llamado desde main()                     */
/* -------------------------------------------------------------------------- */
void prueba_ejecutar(void)
{
#if defined(TEST_BLINK)
    /*
     * PB-04: Signo de vida y verificacion del reloj HS de 7.3728 MHz.
     * Conmuta RB0 cada 500 ms (onda cuadrada de 1 Hz).
     * drv_adc_inicializar() fija ANSELH=0x00 para dejar RB0 como pin digital.
     */
    OSCCONbits.SCS = 0;
    drv_adc_inicializar();
    DEBUG_PIN_TRIS = 0;
    DEBUG_PIN      = 0;

    while (1)
    {
        if (DEBUG_PIN != 0U)
        {
            DEBUG_PIN = 0;
        }
        else
        {
            DEBUG_PIN = 1;
        }
        __delay_ms(500);
    }

#elif defined(TEST_TIMER)
    /*
     * PU-01: Base de tiempos Timer1 de 10 ms.
     * Invierte RB0 en cada tick consumido (onda cuadrada de 50 Hz, semiperiodo 10 ms).
     */
    OSCCONbits.SCS = 0;
    drv_adc_inicializar();
    DEBUG_PIN_TRIS = 0;
    DEBUG_PIN      = 0;
    drv_timer_inicializar();
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;

    while (1)
    {
        if (drv_timer_consumirTick() != 0U)
        {
            if (DEBUG_PIN != 0U)
            {
                DEBUG_PIN = 0;
            }
            else
            {
                DEBUG_PIN = 1;
            }
        }
    }

#elif defined(TEST_UART)
    /*
     * PU-02: Validacion EUSART (9600 8N1) con eco inmediato de RX y
     * transmision periodica cada 1 s de una trama conocida de temperatura (25 C).
     */
    /*
     * TEST_UART_SOLO_TX = 1 (configuracion Test_UART_Temp): prueba de enlace con
     * SMA-COMP. Sin eco (los bytes recibidos se leen y se descartan para no
     * desbordar el buffer RX) y la temperatura enviada recorre 20..29 C, un
     * grado por segundo, para que se vea que SMA-COMP actualiza el valor.
     */
#ifndef TEST_UART_SOLO_TX
#define TEST_UART_SOLO_TX 0
#endif
    uint8_t ticks = 0U;
#if (TEST_UART_SOLO_TX == 1)
    uint8_t temp_c = 20U;
#endif

    OSCCONbits.SCS = 0;
    drv_uart_inicializar();
    drv_timer_inicializar();
    srv_com_inicializar();
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;

    while (1)
    {
        while (drv_uart_hayByteRX() != 0U)
        {
#if (TEST_UART_SOLO_TX == 1)
            (void)drv_uart_leerByteRX();
#else
            /* Eco inmediato para comprobar rafagas RX y recuperacion de OERR/FERR */
            (void)drv_uart_enviarByte(drv_uart_leerByteRX());
#endif
        }

        if (drv_timer_consumirTick() != 0U)
        {
            ticks++;
            if (ticks >= PLANIF_TICKS_SEGUNDO)
            {
                ticks = 0U;
#if (TEST_UART_SOLO_TX == 1)
                (void)srv_com_enviarTemperatura(temp_c);
                temp_c++;
                if (temp_c > 29U)
                {
                    temp_c = 20U;
                }
#else
                (void)srv_com_enviarTemperatura(25U);
#endif
            }
        }
    }

#elif defined(TEST_PWM)
    /*
     * PU-03: Barrido de ciclo de trabajo PWM (25 kHz) sobre el ventilador.
     * Escala 0 % -> 25 % -> 50 % -> 75 % -> 100 % cada 3 s.
     */
    static const uint8_t pasos_pwm[5] = {0U, 25U, 50U, 75U, 100U};
    uint8_t indice = 0U;

    OSCCONbits.SCS = 0;
    srv_ventilador_inicializar();

    while (1)
    {
        srv_ventilador_fijarVelocidad(pasos_pwm[indice]);
        __delay_ms(3000);

        indice++;
        if (indice >= 5U)
        {
            indice = 0U;
        }
    }

#elif defined(TEST_SPI)
    /*
     * PU-04: Secuencia de color y brillo sobre tira SK9822 (SPI software RC0/RC1).
     * drv_adc_inicializar() mantiene RA5 (SDI) digital y drv_timer_inicializar() fija T1OSCEN=0.
     */
    static const DatosLEDs_t patrones_led[7] = {
        {255U,   0U,   0U, 16U},
        {  0U, 255U,   0U, 16U},
        {  0U,   0U, 255U, 16U},
        {255U, 255U, 255U,  5U},
        {255U, 255U, 255U, 15U},
        {255U, 255U, 255U, 31U},
        {  0U,   0U,   0U,  0U}
    };
    uint8_t indice = 0U;

    OSCCONbits.SCS = 0;
    drv_adc_inicializar();
    drv_timer_inicializar();
    srv_leds_inicializar();

    while (1)
    {
        srv_leds_fijarLEDs(&patrones_led[indice]);
        __delay_ms(1000);

        indice++;
        if (indice >= 7U)
        {
            indice = 0U;
        }
    }

#elif defined(TEST_ADC)
    /*
     * PU-05: Muestreo periodico cada 1 s de los canales analogicos (AN0..AN2)
     * e impresion ASCII por UART de valor crudo (0..1023) y convertido.
     *
     * TEST_ADC_CANAL selecciona que canales se leen (definir en Define macros):
     *   0 (por defecto) = los 3 canales, formato "R:<adc>(<nivel>) T:<adc>(<C>C) H:<adc>(<d>d%)"
     *   1 = solo AN0 ruido        -> "AN0 adc:<n> mV:<mV> nivel:<0..2>"
     *   2 = solo AN2 temperatura  -> "AN2 adc:<n> mV:<mV> T:<C>C"
     *   3 = solo AN1 humedad      -> "AN1 adc:<n> mV:<mV> H:<d>d%" (compensada a 25 C fijos)
     * En los modos 1..3 solo se convierte un canal, lo que descarta diafonia
     * entre canales y permite comparar mV directamente con el multimetro.
     */
#ifndef TEST_ADC_CANAL
#define TEST_ADC_CANAL 0
#endif
#if (TEST_ADC_CANAL < 0) || (TEST_ADC_CANAL > 3)
    #error "TEST_ADC_CANAL debe ser 0, 1, 2 o 3"
#endif
    uint8_t      ticks = 0U;
#if (TEST_ADC_CANAL == 0)
    uint16_t     adc_ruido;
    uint16_t     adc_temp;
    uint16_t     adc_hum;
    NivelRuido_t nivel_ruido;
    uint8_t      temp_c;
    uint16_t     hum_dec;
#else
    uint16_t     adc_val;
    uint16_t     mv;
#endif

    OSCCONbits.SCS = 0;
    drv_uart_inicializar();
    drv_timer_inicializar();
    drv_adc_inicializar();
    srv_ruido_inicializar();
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;

    while (1)
    {
        if (drv_timer_consumirTick() != 0U)
        {
            ticks++;
            if (ticks >= PLANIF_TICKS_SEGUNDO)
            {
                ticks = 0U;

#if (TEST_ADC_CANAL == 0)
                adc_ruido   = drv_adc_leerCanal(ADC_CANAL_RUIDO);
                nivel_ruido = srv_ruido_clasificar(adc_ruido);

                adc_temp = drv_adc_leerCanal(ADC_CANAL_TEMPERATURA);
                temp_c   = srv_temperatura_convertir(adc_temp);

                adc_hum = drv_adc_leerCanal(ADC_CANAL_HUMEDAD);
                hum_dec = srv_humedad_convertir(adc_hum, temp_c);

                test_enviar_str("R:");
                test_enviar_u16(adc_ruido);
                test_enviar_str("(");
                test_enviar_u16((uint16_t)nivel_ruido);
                test_enviar_str(") T:");
                test_enviar_u16(adc_temp);
                test_enviar_str("(");
                test_enviar_u16((uint16_t)temp_c);
                test_enviar_str("C) H:");
                test_enviar_u16(adc_hum);
                test_enviar_str("(");
                test_enviar_u16(hum_dec);
                test_enviar_str("d%)\r\n");
#else
  #if (TEST_ADC_CANAL == 1)
                adc_val = drv_adc_leerCanal(ADC_CANAL_RUIDO);
                test_enviar_str("AN0 adc:");
  #elif (TEST_ADC_CANAL == 2)
                adc_val = drv_adc_leerCanal(ADC_CANAL_TEMPERATURA);
                test_enviar_str("AN2 adc:");
  #else
                adc_val = drv_adc_leerCanal(ADC_CANAL_HUMEDAD);
                test_enviar_str("AN1 adc:");
  #endif
                /* mV = adc * 5000 / 1024 (Vref = VDD = 5 V) */
                mv = (uint16_t)(((uint32_t)adc_val * 5000UL) >> 10);
                test_enviar_u16(adc_val);
                test_enviar_str(" mV:");
                test_enviar_u16(mv);
  #if (TEST_ADC_CANAL == 1)
                test_enviar_str(" nivel:");
                test_enviar_u16((uint16_t)srv_ruido_clasificar(adc_val));
                test_enviar_str("\r\n");
  #elif (TEST_ADC_CANAL == 2)
                test_enviar_str(" T:");
                test_enviar_u16((uint16_t)srv_temperatura_convertir(adc_val));
                test_enviar_str("C\r\n");
  #else
                test_enviar_str(" H:");
                test_enviar_u16(srv_humedad_convertir(adc_val, 25U));
                test_enviar_str("d%\r\n");
  #endif
#endif
            }
        }
    }
#elif defined(TEST_I2C)
    /*
     * PU-06: Sondeo I2C (100 kHz) de VEML7700 (0x10) e iAQ-Core (0x5A en modo
     * solo lectura 0xB5; nunca modo escritura) y lectura periodica de lx, ppm y estado.
     */
    uint8_t     ticks = 0U;
    uint8_t     ack_luz;
    uint8_t     ack_co2;
    uint16_t    lux = 0U;
    uint8_t     lux_ok;
    EstadoCO2_t co2_est;
    uint16_t    co2_ppm;

    OSCCONbits.SCS = 0;
    drv_uart_inicializar();
    drv_timer_inicializar();
    drv_i2c_inicializar();
    srv_luminosidad_inicializar();
    srv_co2_inicializar();
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;

    /* Sondeo inicial de direcciones (0x5A usa exclusivamente lectura 0xB5) */
    ack_luz = drv_i2c_sondearDireccion(0x10U);
    ack_co2 = drv_i2c_sondearDireccion(0x5AU);

    test_enviar_str("I2C 0x10:");
    test_enviar_u16((uint16_t)ack_luz);
    test_enviar_str(" 0x5A:");
    test_enviar_u16((uint16_t)ack_co2);
    test_enviar_str("\r\n");

    while (1)
    {
        if (drv_timer_consumirTick() != 0U)
        {
            ticks++;
            if (ticks >= PLANIF_TICKS_SEGUNDO)
            {
                ticks = 0U;

                lux_ok  = srv_luminosidad_leerLuminosidad(&lux);
                co2_est = srv_co2_leerCO2();
                co2_ppm = srv_co2_obtenerPPM();

                test_enviar_str("LX:");
                test_enviar_u16((lux_ok != 0U) ? lux : srv_luminosidad_obtenerUltima());
                test_enviar_str((lux_ok != 0U) ? " OK CO2:" : " ERR CO2:");
                test_enviar_u16(co2_ppm);
                test_enviar_str(" ST:");

                switch (co2_est)
                {
                    case CO2_DISPONIBLE:  test_enviar_str("OK");    break;
                    case CO2_CALENTANDO:  test_enviar_str("RUNIN"); break;
                    case CO2_OCUPADO:     test_enviar_str("BUSY");  break;
                    case CO2_ERROR:       test_enviar_str("ERR");   break;
                    case CO2_NO_RESPONDE: test_enviar_str("NACK");  break;
                    case CO2_SIN_LEER:
                    default:              test_enviar_str("INIT");  break;
                }
                test_enviar_str("\r\n");
            }
        }
    }

#elif defined(TEST_EEPROM)
    /*
     * PU-07: Lectura inicial de EEPROM e informe por UART; a continuacion
     * solicita guardado de una configuracion de prueba y avanza la FSM de 9
     * etapas tras el debounce de 2 s hasta completar y verificar el grabado.
     */
    DatosLEDs_t cfg_actual;
    DatosLEDs_t cfg_prueba;
    DatosLEDs_t cfg_verif;
    uint8_t     vel_actual = 0U;
    uint8_t     vel_verif  = 0U;
    uint8_t     cargado;
    uint8_t     verif_ok;
    uint16_t    ticks = 0U;
    uint8_t     guardado_reportado = 0U;

    OSCCONbits.SCS = 0;
    drv_uart_inicializar();
    drv_timer_inicializar();
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;

    cargado = srv_persistencia_cargarConfiguracion(&cfg_actual, &vel_actual);

    test_enviar_str("EEP:");
    test_enviar_str((cargado != 0U) ? "VAL" : "DEF");
    test_enviar_str(" R");
    test_enviar_u16((uint16_t)cfg_actual.rojo);
    test_enviar_str(" G");
    test_enviar_u16((uint16_t)cfg_actual.verde);
    test_enviar_str(" B");
    test_enviar_u16((uint16_t)cfg_actual.azul);
    test_enviar_str(" L");
    test_enviar_u16((uint16_t)cfg_actual.brillo);
    test_enviar_str(" V");
    test_enviar_u16((uint16_t)vel_actual);
    test_enviar_str("\r\n");

    /* Solicitar guardado de patron conocido para comprobar persistencia tras reinicio */
    cfg_prueba.rojo   = 10U;
    cfg_prueba.verde  = 20U;
    cfg_prueba.azul   = 30U;
    cfg_prueba.brillo = 25U;
    srv_persistencia_solicitarGuardado(&cfg_prueba, 60U);

    while (1)
    {
        srv_persistencia_procesarGuardado();

        if (drv_timer_consumirTick() != 0U)
        {
            srv_persistencia_actualizarTemporizador();
            if (ticks < (uint16_t)(PERS_RETARDO_TICKS + 50U))
            {
                ticks++;
            }
        }

        /*
         * Tras vencer debounce (PERS_RETARDO_TICKS) + margen suficiente para las
         * 9 etapas de escritura (~4-8 ms/byte) y con EEPROM libre, verificar bloque.
         */
        if ((guardado_reportado == 0U) &&
            (ticks >= (uint16_t)(PERS_RETARDO_TICKS + 50U)) &&
            (drv_eeprom_estaLista() != 0U))
        {
            guardado_reportado = 1U;
            verif_ok = srv_persistencia_cargarConfiguracion(&cfg_verif, &vel_verif);

            test_enviar_str("SAVE:");
            test_enviar_str((verif_ok != 0U) ? "OK" : "ERR");
            test_enviar_str(" R");
            test_enviar_u16((uint16_t)cfg_verif.rojo);
            test_enviar_str(" G");
            test_enviar_u16((uint16_t)cfg_verif.verde);
            test_enviar_str(" B");
            test_enviar_u16((uint16_t)cfg_verif.azul);
            test_enviar_str(" L");
            test_enviar_u16((uint16_t)cfg_verif.brillo);
            test_enviar_str(" V");
            test_enviar_u16((uint16_t)vel_verif);
            test_enviar_str("\r\n");
        }
    }

#elif defined(TEST_PROTOCOL)
    /*
     * PI-01: Integracion aislada de FSM RX UART + timeout de 200 ms +
     * actuadores reales (SK9822 y ventilador PWM) sin planificador de sensores.
     */
    TramaUART_t trama;
    DatosLEDs_t leds;

    OSCCONbits.SCS = 0;
    drv_uart_inicializar();
    srv_com_inicializar();
    drv_timer_inicializar();
    drv_adc_inicializar();
    srv_ventilador_inicializar();
    srv_leds_inicializar();
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;

    while (1)
    {
        while (drv_uart_hayByteRX() != 0U)
        {
            if (srv_com_procesarByteRX(drv_uart_leerByteRX()) != 0U)
            {
                if (srv_com_obtenerTramaRX(&trama) != 0U)
                {
                    if (trama.comando == CMD_LEDS)
                    {
                        leds.rojo   = trama.datos[0];
                        leds.verde  = trama.datos[1];
                        leds.azul   = trama.datos[2];
                        leds.brillo = trama.datos[3];
                        srv_leds_fijarLEDs(&leds);
                    }
                    else if (trama.comando == CMD_VENTILADOR)
                    {
                        srv_ventilador_fijarVelocidad(trama.datos[0]);
                    }
                }
            }
        }

        if (drv_timer_consumirTick() != 0U)
        {
            srv_com_actualizarTimeout();
        }
    }
#endif
}

#endif /* PRUEBA_SISTEMA_ACTIVA */
