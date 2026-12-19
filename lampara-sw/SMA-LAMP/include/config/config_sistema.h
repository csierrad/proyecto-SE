/**
 * @file config_sistema.h
 * @brief Configuracion centralizada y parametros compilatorios del firmware SMA-LAMP.
 * @layer Configuracion (Capa 0)
 * @reqs ENC-20, ENC-30, MO-10, MO-20, MO-30, MO-40, AC-10, AC-29, PC-10, PC-20
 *
 * @note Este fichero NO incluye <xc.h> para permitir su uso en pruebas de host.
 *       Los macros simbolicos DEBUG_PIN_TRIS y DEBUG_PIN se expanden en las
 *       unidades .c que incluyen <xc.h>.
 */

#ifndef CONFIG_SISTEMA_H
#define CONFIG_SISTEMA_H

/* -------------------------------------------------------------------------- */
/* Reloj del sistema (cristal HS de 7.3728 MHz, Fcy = Fosc/4 = 1.8432 MHz)   */
/* -------------------------------------------------------------------------- */
#ifndef _XTAL_FREQ
#define _XTAL_FREQ                  7372800UL
#endif

/* -------------------------------------------------------------------------- */
/* UART EUSART y buffers circulares (tamanos potencia de 2, <= 128 bytes)     */
/* -------------------------------------------------------------------------- */
#ifndef UART_BAUDRATE
#define UART_BAUDRATE               9600
#endif

/*
 * Buffer RX: a 9600 bps llega ~1 byte/ms y la operacion mas larga del bucle
 * principal (refresco de la tira SK9822) dura pocos ms, por lo que 16 B bastan.
 * A 115200 bps llegan ~11.5 bytes/ms y, con Fcy = 1.8432 MHz, el refresco de
 * la tira tarda ~2.7 veces mas que a 20 MHz: se usan 64 B para absorber una
 * rafaga de varias tramas mientras se refresca la tira.
 */
#ifndef UART_RX_BUF_TAM
#if (UART_BAUDRATE == 115200)
#define UART_RX_BUF_TAM             64U
#else
#define UART_RX_BUF_TAM             16U
#endif
#endif

#ifndef UART_TX_BUF_TAM
#define UART_TX_BUF_TAM             64U
#endif

/* -------------------------------------------------------------------------- */
/* Protocolo UART SMA-LAMP <-> SMA-COMP                                       */
/* -------------------------------------------------------------------------- */
#ifndef PROTO_CABECERA
#define PROTO_CABECERA              0xAAU
#endif

#ifndef PROTO_TIMEOUT_RX_TICKS
#define PROTO_TIMEOUT_RX_TICKS      20U     /* 20 ticks * 10 ms = 200 ms      */
#endif

#define PROTO_LONG_SOLO_DATOS       0
#define PROTO_LONG_CMD_Y_DATOS      1
#define PROTO_LONG_TRAMA_COMPLETA   2
#define PROTO_LONG_SIN_VALIDAR      3
#ifndef PROTO_MODO_LONGITUD
#define PROTO_MODO_LONGITUD         PROTO_LONG_CMD_Y_DATOS  /* SMA-COMP: LONGITUD = CMD + DATOS (verificado en laboratorio 17-12-2026) */
#endif

#ifndef PROTO_BIG_ENDIAN
#define PROTO_BIG_ENDIAN            1
#endif

/*
 * ENC-20: el iAQ-Core necesita ~5 min de calentamiento (estado RUNIN, 0x10).
 * - ENVIAR_CENTINELA (por defecto): durante el calentamiento se envia la trama
 *   0x02 con el valor PROTO_CO2_CENTINELA (fuera del rango fisico 450..2000 ppm)
 *   para que SMA-COMP pueda mostrar "calentando", cumpliendo ENC-20.
 * - OMITIR_EN_WARMUP: no se envia 0x02 hasta disponer de la primera medida valida.
 */
#define PROTO_CO2_OMITIR_EN_WARMUP  0
#define PROTO_CO2_ENVIAR_CENTINELA  1
#ifndef PROTO_CO2_WARMUP_MODO
#define PROTO_CO2_WARMUP_MODO       PROTO_CO2_ENVIAR_CENTINELA
#endif

#ifndef PROTO_CO2_CENTINELA
#define PROTO_CO2_CENTINELA         0xFFFFU
#endif

#define PROTO_RANGO_RECHAZAR        0
#define PROTO_RANGO_SATURAR         1
/* CRC de las tramas recibidas: SMA-COMP envia un CRC real (p.ej. AA 05 05 00 00 00 1E D6 B9,
 * observado en laboratorio 17-12-2026), asi que por defecto no se valida. */
#ifndef PROTO_VALIDAR_CRC
#define PROTO_VALIDAR_CRC           0       /* 0 = ignorar CRC, 1 = exigir 0x0000 */
#endif

#ifndef PROTO_VALIDAR_RANGOS
#define PROTO_VALIDAR_RANGOS        PROTO_RANGO_RECHAZAR
#endif

#ifndef PROTO_HUMEDAD_DECIMAS
#define PROTO_HUMEDAD_DECIMAS       0
#endif

/* -------------------------------------------------------------------------- */
/* Sensores analogicos y VEML7700                                             */
/* -------------------------------------------------------------------------- */
/*
 * Ganancia (x10) que el circuito de acondicionamiento CA aplica a la salida del
 * LM35 antes de AN2. 10 = x1.0 (LM35 directo, 10 mV/C). Si el CA amplifica, p. ej.
 * x5, fijar 50. Se ajusta en laboratorio comparando con un termometro de referencia.
 */
#ifndef TEMP_GANANCIA_CA_X10
#define TEMP_GANANCIA_CA_X10        10U
#endif

/* 1 = aplica la correccion polinomica de no linealidad del VEML7700 (nota Vishay
 *     84323, fig. 10); relevante por encima de ~1000 lx con ganancia 1/4 */
#ifndef VEML7700_CORRECCION_NO_LINEAL
#define VEML7700_CORRECCION_NO_LINEAL 1
#endif

/* -------------------------------------------------------------------------- */
/* Actuador LEDs SK9822 (SPI por software: RC0=/SCK, RC1=/SDO, RA5=SDI libre) */
/* -------------------------------------------------------------------------- */
#ifndef LEDS_NUM
#define LEDS_NUM                    10U
#endif

#ifndef LEDS_MAX_BRILLO
#define LEDS_MAX_BRILLO             31U
#endif

/* -------------------------------------------------------------------------- */
/* Actuador Ventilador PWM (ECCP1 en RC2/P1A, Timer2 a 25 kHz)                */
/* -------------------------------------------------------------------------- */
#ifndef VENTILADOR_PR2
#define VENTILADOR_PR2              73U     /* 24.91 kHz a 7.3728 MHz        */
#endif

#ifndef VENTILADOR_MAX_PCT
#define VENTILADOR_MAX_PCT          100U
#endif

/* -------------------------------------------------------------------------- */
/* Bus I2C MSSP (RC3=SCL, RC4=SDA, 100 kHz estandar)                          */
/* -------------------------------------------------------------------------- */
#ifndef I2C_SSPADD_100KHZ
#define I2C_SSPADD_100KHZ           18U     /* 97.0 kHz (17 daria 102.4 kHz) */
#endif

#ifndef I2C_TIMEOUT_HABILITADO
#define I2C_TIMEOUT_HABILITADO      1
#endif

#ifndef I2C_TIMEOUT_CICLOS
#define I2C_TIMEOUT_CICLOS          5000U
#endif

/* -------------------------------------------------------------------------- */
/* Persistencia en EEPROM interna (mapa de 8 bytes con checksum XOR)          */
/* -------------------------------------------------------------------------- */
#ifndef PERS_MAGIC
#define PERS_MAGIC                  0xA5U
#endif

#ifndef PERS_MAGIC_INVALIDO
#define PERS_MAGIC_INVALIDO         0x00U
#endif

#ifndef PERS_VERSION
#define PERS_VERSION                0x01U
#endif

#ifndef PERS_RETARDO_TICKS
#define PERS_RETARDO_TICKS          200U    /* 200 ticks * 10 ms = 2.0 s      */
#endif

#ifndef PERS_DEF_ROJO
#define PERS_DEF_ROJO               255U
#endif

#ifndef PERS_DEF_VERDE
#define PERS_DEF_VERDE              255U
#endif

#ifndef PERS_DEF_AZUL
#define PERS_DEF_AZUL               255U
#endif

#ifndef PERS_DEF_BRILLO
#define PERS_DEF_BRILLO             16U
#endif

#ifndef PERS_DEF_VENTILADOR
#define PERS_DEF_VENTILADOR         0U
#endif

/* -------------------------------------------------------------------------- */
/* Temporizacion base y planificador ciclico Time-Triggered (ciclo de 5 s)    */
/* -------------------------------------------------------------------------- */
#ifndef TICK_PERIODO_MS
#define TICK_PERIODO_MS             10U
#endif

#ifndef PLANIF_TICKS_CICLO
#define PLANIF_TICKS_CICLO          500U
#endif

#ifndef PLANIF_TICKS_SEGUNDO
#define PLANIF_TICKS_SEGUNDO        100U
#endif

/*
 * Indice con el que arranca el superciclo tras el reset. Con 400 la primera
 * ventana de ruido dura exactamente 1 s (ticks 400..499) y las lecturas lentas
 * (ticks 490..493) se producen a los ~0.9 s del arranque en lugar de a los ~4.9 s,
 * de modo que SMA-COMP recibe todos los sensores casi de inmediato (ENC-20).
 * Debe ser multiplo de PLANIF_TICKS_SEGUNDO y menor que TICK_TEMP.
 */
#ifndef PLANIF_TICK_INICIAL
#define PLANIF_TICK_INICIAL         400U
#endif

#ifndef TICK_TEMP
#define TICK_TEMP                   490U
#endif

#ifndef TICK_HUM
#define TICK_HUM                    491U
#endif

#ifndef TICK_LUZ
#define TICK_LUZ                    492U
#endif

#ifndef TICK_CO2
#define TICK_CO2                    493U
#endif

/* -------------------------------------------------------------------------- */
/* Canales ADC de 10 bits y tiempo de adquisicion                             */
/* -------------------------------------------------------------------------- */
#ifndef ADC_CANAL_RUIDO
#define ADC_CANAL_RUIDO             0U      /* AN0 / RA0                      */
#endif

#ifndef ADC_CANAL_HUMEDAD
#define ADC_CANAL_HUMEDAD           1U      /* AN1 / RA1                      */
#endif

#ifndef ADC_CANAL_TEMPERATURA
#define ADC_CANAL_TEMPERATURA       2U      /* AN2 / RA2                      */
#endif

#ifndef ADC_TACQ_US
#define ADC_TACQ_US                 20U     /* Tiempo de adquisicion >= 5 us  */
#endif

/* -------------------------------------------------------------------------- */
/* Instrumentacion de depuracion / WCET en RB0 (pin 21 libre en PCB)          */
/* -------------------------------------------------------------------------- */
#ifndef DEBUG_WCET_HABILITADO
#define DEBUG_WCET_HABILITADO       0
#endif

#ifndef DEBUG_PIN_TRIS
#define DEBUG_PIN_TRIS              TRISBbits.TRISB0
#endif

#ifndef DEBUG_PIN
#define DEBUG_PIN                   PORTBbits.RB0
#endif

/* -------------------------------------------------------------------------- */
/* Guardas de coherencia en tiempo de compilacion                             */
/* -------------------------------------------------------------------------- */
#if (UART_BAUDRATE != 9600) && (UART_BAUDRATE != 115200)
    #error "UART_BAUDRATE debe ser 9600 o 115200 bps"
#endif

#if (UART_RX_BUF_TAM < 2U) || ((UART_RX_BUF_TAM & (UART_RX_BUF_TAM - 1U)) != 0U) || (UART_RX_BUF_TAM > 128U)
    #error "UART_RX_BUF_TAM debe ser potencia de 2 entre 2 y 128"
#endif

#if (UART_TX_BUF_TAM < 2U) || ((UART_TX_BUF_TAM & (UART_TX_BUF_TAM - 1U)) != 0U) || (UART_TX_BUF_TAM > 128U)
    #error "UART_TX_BUF_TAM debe ser potencia de 2 entre 2 y 128"
#endif

#if (PROTO_MODO_LONGITUD < 0) || (PROTO_MODO_LONGITUD > 3)
    #error "PROTO_MODO_LONGITUD fuera de rango (0..3)"
#endif

#if (PROTO_BIG_ENDIAN != 0) && (PROTO_BIG_ENDIAN != 1)
    #error "PROTO_BIG_ENDIAN debe ser 0 o 1"
#endif

#if (PROTO_CO2_WARMUP_MODO != 0) && (PROTO_CO2_WARMUP_MODO != 1)
    #error "PROTO_CO2_WARMUP_MODO debe ser 0 o 1"
#endif

#if (PROTO_VALIDAR_CRC != 0) && (PROTO_VALIDAR_CRC != 1)
    #error "PROTO_VALIDAR_CRC debe ser 0 o 1"
#endif

#if (PROTO_VALIDAR_RANGOS != 0) && (PROTO_VALIDAR_RANGOS != 1)
    #error "PROTO_VALIDAR_RANGOS debe ser 0 o 1"
#endif

#if (PROTO_HUMEDAD_DECIMAS != 0) && (PROTO_HUMEDAD_DECIMAS != 1)
    #error "PROTO_HUMEDAD_DECIMAS debe ser 0 o 1"
#endif

#if (LEDS_NUM < 1U) || (LEDS_NUM > 60U)
    #error "LEDS_NUM debe estar entre 1 y 60"
#endif

#if (TEMP_GANANCIA_CA_X10 < 1U) || (TEMP_GANANCIA_CA_X10 > 200U)
    #error "TEMP_GANANCIA_CA_X10 debe estar entre 1 y 200"
#endif

#if (VEML7700_CORRECCION_NO_LINEAL != 0) && (VEML7700_CORRECCION_NO_LINEAL != 1)
    #error "VEML7700_CORRECCION_NO_LINEAL debe ser 0 o 1"
#endif

#if ((PLANIF_TICK_INICIAL % PLANIF_TICKS_SEGUNDO) != 0U) || (PLANIF_TICK_INICIAL >= TICK_TEMP)
    #error "PLANIF_TICK_INICIAL debe ser multiplo de PLANIF_TICKS_SEGUNDO y menor que TICK_TEMP"
#endif

#if (I2C_TIMEOUT_HABILITADO != 0) && (I2C_TIMEOUT_HABILITADO != 1)
    #error "I2C_TIMEOUT_HABILITADO debe ser 0 o 1"
#endif

#if (DEBUG_WCET_HABILITADO != 0) && (DEBUG_WCET_HABILITADO != 1)
    #error "DEBUG_WCET_HABILITADO debe ser 0 o 1"
#endif

#endif /* CONFIG_SISTEMA_H */
