/**
 * @file test_firmware.c
 * @brief Banco de pruebas en host del firmware SMA-LAMP completo (produccion).
 * @layer Verificacion en host (no forma parte del firmware)
 *
 * Compila el firmware real (src/ + drivers reales) contra el modelo de hardware
 * de mock/ y lo ejecuta en tiempo simulado: ticks de Timer1 de 10 ms, EUSART a
 * ~9600 bps (10 bytes por tick), EEPROM con ciclo de escritura, ADC, bus I2C
 * con VEML7700 + iAQ-Core y tira SK9822. Comprueba los requisitos ENC/MO/AC/PC/AP.
 */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "xc.h"
#include "sim.h"
#include "config/config_sistema.h"
#include "config/tipos_sistema.h"

/* Valor del campo LONGITUD para n bytes de datos segun PROTO_MODO_LONGITUD */
#if (PROTO_MODO_LONGITUD == PROTO_LONG_CMD_Y_DATOS)
#define L(n) ((uint8_t)((n) + 1))
#elif (PROTO_MODO_LONGITUD == PROTO_LONG_TRAMA_COMPLETA)
#define L(n) ((uint8_t)((n) + 5))
#else
#define L(n) ((uint8_t)(n))
#endif
#include "drivers/drv_uart.h"
#include "drivers/drv_pwm.h"
#include "control/gestor_arranque.h"
#include "control/planificador.h"
#include "servicios/sensores/srv_temperatura.h"
#include "servicios/sensores/srv_humedad.h"
#include "servicios/sensores/srv_ruido.h"
#include "servicios/sensores/srv_luminosidad.h"

#ifndef TEMP_GANANCIA_CA_X10
#define TEMP_GANANCIA_CA_X10 10
#endif
uint16_t srv_luminosidad_convertir(uint16_t cuentas);
__attribute__((weak)) uint16_t srv_luminosidad_convertir(uint16_t c) { return (uint16_t)((c * 2304UL + 5000UL) / 10000UL); }

void isr(void);
void sim_uart_inyectar(uint8_t b);

/* ------------------------------------------------------------------ */
static int fallos = 0, comprobaciones = 0;
#define CHECK(c, ...) do { comprobaciones++; if (!(c)) { fallos++; \
    printf("  FALLO %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ------------------------------------------------------------------ */
/* Registro de tramas emitidas por SMA-LAMP                            */
/* ------------------------------------------------------------------ */
typedef struct { uint32_t tick; uint8_t cmd; uint8_t n; uint8_t d[4]; uint8_t len; } trama_t;
static trama_t tramas[20000];
static int     n_tramas = 0;
static uint32_t parse_pos = 0;
static int     errores_formato = 0;

static uint8_t n_datos(uint8_t cmd)
{
    switch (cmd) { case 0: return 1; case 1: case 2: case 3: return 2;
                   case 4: return 1; case 5: return 4; case 6: return 1; default: return 0; }
}

static void parsear_tx(void)
{
    while (parse_pos < sim_tx_n)
    {
        uint8_t n;
        if (sim_tx[parse_pos] != 0xAA) { errores_formato++; parse_pos++; continue; }
        if (parse_pos + 3 > sim_tx_n) { return; }
        n = n_datos(sim_tx[parse_pos + 2]);
        if (n == 0) { errores_formato++; parse_pos++; continue; }
        if (parse_pos + 5 + n > sim_tx_n) { return; }
        if (sim_tx[parse_pos + 3 + n] != 0 || sim_tx[parse_pos + 4 + n] != 0) { errores_formato++; }
        tramas[n_tramas].tick = sim_ticks;
        tramas[n_tramas].len  = sim_tx[parse_pos + 1];
        tramas[n_tramas].cmd  = sim_tx[parse_pos + 2];
        tramas[n_tramas].n    = n;
        memcpy(tramas[n_tramas].d, &sim_tx[parse_pos + 3], n);
        n_tramas++;
        parse_pos += 5U + n;
    }
}

static void reset_registro(void) { n_tramas = 0; parse_pos = sim_tx_n; errores_formato = 0; }

/* ------------------------------------------------------------------ */
/* Motor de simulacion                                                 */
/* ------------------------------------------------------------------ */
static void bucle(int n) { for (int i = 0; i < n; i++) { planificador_ejecutarTick(); } }

static void drenar_uart(int max_bytes)
{
    for (int k = 0; k < max_bytes; k++)
    {
        if (!PIE1bits.TXIE) { break; }
        PIR1bits.TXIF = 1;
        isr();
    }
}

/** Avanza un tick de 10 ms: ISR de Timer1, bucle principal y ~10 bytes UART TX. */
static void tick(void)
{
    sim_ticks++;
    PIR1bits.TMR1IF = 1;
    isr();
    bucle(3);
    drenar_uart(10);
    parsear_tx();
}

static void ticks(int n) { for (int i = 0; i < n; i++) { tick(); } }

/** Envio de bytes desde SMA-COMP (cada byte pasa por la ISR RX). */
static void enviar(const uint8_t *b, int n)
{
    for (int i = 0; i < n; i++) { sim_uart_inyectar(b[i]); isr(); if ((i & 7) == 7) { bucle(1); } }
    bucle(3);
}

static void arrancar(void)
{
    sim_reset_hw();
    sim_ticks = 0;
    gestor_arranque_iniciarSistema();
    reset_registro();
}

/* ------------------------------------------------------------------ */
/* Utilidades de verificacion de la tira SK9822                        */
/* ------------------------------------------------------------------ */
/** Decodifica la ultima trama SPI y comprueba formato SK9822 (start, LEDs, reset, end). */
static int ultima_trama_leds(uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *br, uint32_t desde)
{
    uint32_t p = desde, inicio = 0; int hallada = 0;
    /* Buscar el ultimo start frame (4 x 0x00 seguido de byte 111xxxxx) */
    for (p = desde; p + 4 < sim_spi_n; p++)
    {
        if (sim_spi[p] == 0 && sim_spi[p+1] == 0 && sim_spi[p+2] == 0 && sim_spi[p+3] == 0 &&
            (sim_spi[p+4] & 0xE0) == 0xE0) { inicio = p; hallada = 1; p += 3; }
    }
    if (!hallada) { return 0; }
    p = inicio + 4;
    *br = sim_spi[p] & 0x1F; *b = sim_spi[p+1]; *g = sim_spi[p+2]; *r = sim_spi[p+3];
    for (uint32_t i = 0; i < LEDS_NUM; i++)
    {
        if (sim_spi[p + 4*i] != (0xE0 | *br) || sim_spi[p + 4*i + 1] != *b ||
            sim_spi[p + 4*i + 2] != *g || sim_spi[p + 4*i + 3] != *r) { return -1; }
    }
    return (int)(sim_spi_n - (p + 4 * LEDS_NUM));   /* bytes de cola tras los LEDs */
}

/* ------------------------------------------------------------------ */
/* Pruebas                                                             */
/* ------------------------------------------------------------------ */
static void valores_ambiente_por_defecto(void)
{
    sim_adc_valor[0] = 100;   /* ruido bajo */
    sim_adc_valor[1] = 512;   /* HIH-4000: 2.5 V */
    sim_adc_valor[2] = 51;    /* LM35: 0.249 V -> 25 C */
    sim_veml_presente = 1; sim_veml_cuentas = 1480;  /* 341 lx (ejemplo nota de aplicacion) */
    sim_iaq_presente = 1;  sim_iaq_status = 0x10; sim_iaq_ppm = 450;
}

static void prueba_primer_arranque(void)
{
    uint8_t r, g, b, br;
    int cola;
    printf("[ENC-30/PG-01] Primer arranque con EEPROM borrada\n");
    memset(sim_eeprom, 0xFF, sizeof sim_eeprom);
    sim_eeprom_escrituras = 0;
    valores_ambiente_por_defecto();
    arrancar();
    cola = ultima_trama_leds(&r, &g, &b, &br, 0);
    CHECK(cola >= 0, "trama SK9822 de arranque mal formada (%d)", cola);
    CHECK(r == PERS_DEF_ROJO && g == PERS_DEF_VERDE && b == PERS_DEF_AZUL && br == PERS_DEF_BRILLO,
          "LEDs por defecto incorrectos: %u %u %u br %u", r, g, b, br);
    CHECK(drv_pwm_obtenerDuty() == 0 && CCPR1L == 0, "ventilador no arranca a 0 %%");
    CHECK(INTCONbits.GIE == 1 && INTCONbits.PEIE == 1, "interrupciones no habilitadas al final");
    CHECK(sim_veml_conf_escrita == 1 && sim_veml_conf == 0x1800, "VEML7700 no configurado (0x%04X)", sim_veml_conf);
    ticks(300);
    CHECK(sim_eeprom[0] == PERS_MAGIC && sim_eeprom[2] == 255 && sim_eeprom[5] == PERS_DEF_BRILLO && sim_eeprom[6] == 0,
          "valores por defecto no persistidos tras 3 s");
    CHECK(sim_eeprom_sin_secuencia == 0, "escritura EEPROM sin WREN");
}

static void prueba_telemetria(void)
{
    int primeros[7]; int cuenta[7] = {0};
    printf("[ENC-20/MO-20/MO-30/PC-10..50] Calendario y formato de telemetria (12 s)\n");
    memset(sim_eeprom, 0xFF, sizeof sim_eeprom);
    valores_ambiente_por_defecto();
    arrancar();
    for (int i = 0; i < 7; i++) { primeros[i] = -1; }
    ticks(1200);
    CHECK(errores_formato == 0, "%d errores de formato en tramas TX", errores_formato);
    CHECK(drv_uart_errTxLleno() == 0, "desbordamiento del buffer TX (%u)", drv_uart_errTxLleno());
    for (int i = 0; i < n_tramas; i++)
    {
        uint8_t c = tramas[i].cmd;
        if (c < 7) { cuenta[c]++; if (primeros[c] < 0) { primeros[c] = (int)tramas[i].tick; } }
        CHECK(tramas[i].len == L(tramas[i].n), "LONGITUD %u != esperada %u (cmd %u)", tramas[i].len, L(tramas[i].n), c);
    }
    printf("    tramas: ruido=%d lux=%d co2=%d hum=%d temp=%d ; primera temp en tick %d, primer ruido en tick %d\n",
           cuenta[0], cuenta[1], cuenta[2], cuenta[3], cuenta[6], primeros[6], primeros[0]);
    CHECK(cuenta[0] >= 11 && cuenta[0] <= 12, "ruido: %d tramas en 12 s", cuenta[0]);
    CHECK(cuenta[6] >= 2 && cuenta[3] >= 2 && cuenta[1] >= 2, "faltan tramas lentas");
    CHECK(primeros[6] >= 0 && primeros[6] <= 100, "ENC-20: primera temperatura tarda %d ticks (> 1 s)", primeros[6]);
    CHECK(cuenta[2] >= 2, "ENC-20: no se informa del estado del CO2 durante el calentamiento (%d tramas 0x02)", cuenta[2]);
    /* Periodo exacto de 5 s y 1 s */
    {
        int prev = -1, ok5 = 1, prev0 = -1, ok1 = 1;
        for (int i = 0; i < n_tramas; i++)
        {
            if (tramas[i].cmd == 6) { if (prev >= 0 && (int)tramas[i].tick - prev != 500) { ok5 = 0; } prev = (int)tramas[i].tick; }
            if (tramas[i].cmd == 0) { if (prev0 >= 0 && (int)tramas[i].tick - prev0 != 100) { ok1 = 0; } prev0 = (int)tramas[i].tick; }
        }
        CHECK(ok5, "periodo de temperatura distinto de 5,00 s");
        CHECK(ok1, "periodo de ruido distinto de 1,00 s");
    }
    for (int i = 0; i < n_tramas; i++)
    {
        if (tramas[i].cmd == 6) { CHECK(tramas[i].d[0] == 25, "temperatura %u != 25", tramas[i].d[0]); break; }
    }
    for (int i = 0; i < n_tramas; i++)
    {
        if (tramas[i].cmd == 1)
        {
            unsigned lx = (unsigned)(tramas[i].d[0] << 8 | tramas[i].d[1]);
            CHECK(lx == 351, "lux %u != 351 (341 lx lineales -> 350,9 lx corregidos)", lx);
            break;
        }
    }
}

static void prueba_ruido(void)
{
    int idx_alto = -1;
    printf("[MO-10/MO-20/PC-30] Retencion del pico de ruido durante 1 s\n");
    valores_ambiente_por_defecto();
    arrancar();
    ticks(250);
    reset_registro();
    /* Palmada de 30 ms (3 muestras altas) y despues silencio */
    sim_adc_valor[0] = 950; ticks(3);
    sim_adc_valor[0] = 100; ticks(300);
    for (int i = 0; i < n_tramas; i++) { if (tramas[i].cmd == 0 && tramas[i].d[0] == 2) { idx_alto = i; break; } }
    CHECK(idx_alto >= 0, "no se notifica ruido alto tras palmada");
    if (idx_alto >= 0)
    {
        int siguiente = -1;
        for (int i = idx_alto + 1; i < n_tramas; i++) { if (tramas[i].cmd == 0) { siguiente = tramas[i].d[0]; break; } }
        CHECK(siguiente == 0, "el pico no se reinicia en el segundo siguiente (%d)", siguiente);
    }
    CHECK(srv_ruido_clasificar(400) == RUIDO_BAJO && srv_ruido_clasificar(401) == RUIDO_INTERMEDIO &&
          srv_ruido_clasificar(900) == RUIDO_INTERMEDIO && srv_ruido_clasificar(901) == RUIDO_ALTO,
          "umbrales MO-10 incorrectos");
}

static void prueba_comandos_y_persistencia(void)
{
    uint8_t r, g, b, br; uint32_t marca; int cola;
    const uint8_t leds[]  = {0xAA, L(4), 0x05, 0x12, 0x34, 0x56, 0x0F, 0x00, 0x00};
    const uint8_t vent[]  = {0xAA, L(1), 0x04, 0x3C, 0x00, 0x00};
    printf("[AC-10/AC-29/PC-40/ENC-30/PG-03] Ordenes de actuacion, SK9822 y persistencia\n");
    memset(sim_eeprom, 0xFF, sizeof sim_eeprom);
    valores_ambiente_por_defecto();
    arrancar();
    ticks(10);
    marca = sim_spi_n;
    enviar(leds, sizeof leds);
    cola = ultima_trama_leds(&r, &g, &b, &br, marca);
    CHECK(cola >= 0 && r == 0x12 && g == 0x34 && b == 0x56 && br == 15,
          "LEDs no aplicados (cola=%d %02X %02X %02X br %u)", cola, r, g, b, br);
    /* SK9822: la tira solo vuelca el PWM al recibir 32 bits a 0 tras los LED frames (reset frame) */
    if (cola >= 4)
    {
        uint32_t p = sim_spi_n - (uint32_t)cola;
        CHECK(sim_spi[p] == 0 && sim_spi[p+1] == 0 && sim_spi[p+2] == 0 && sim_spi[p+3] == 0,
              "SK9822: falta el reset frame de 32 ceros tras los LEDs (el color quedaria retrasado una orden)");
        CHECK((uint32_t)cola * 8U >= 32U + (LEDS_NUM / 2U), "SK9822: cola de reloj insuficiente");
    }
    else
    {
        CHECK(0, "SK9822: cola de %d bytes tras los LEDs", cola);
    }
    enviar(vent, sizeof vent);
    CHECK(drv_pwm_obtenerDuty() == 60, "ventilador no al 60 %%");
    CHECK(CCPR1L == (60 * 296 / 100) >> 2 && CCP1CONbits.DC1B == ((60 * 296 / 100) & 3), "registros PWM incorrectos");
    ticks(150);
    CHECK(sim_eeprom[6] != 60, "se escribio la EEPROM antes de vencer el debounce de 2 s");
    ticks(150);
    CHECK(sim_eeprom[0] == PERS_MAGIC && sim_eeprom[2] == 0x12 && sim_eeprom[3] == 0x34 &&
          sim_eeprom[4] == 0x56 && sim_eeprom[5] == 15 && sim_eeprom[6] == 60, "bloque EEPROM no actualizado");
    /* Corte de alimentacion y nuevo arranque */
    arrancar();
    cola = ultima_trama_leds(&r, &g, &b, &br, 0);
    CHECK(cola >= 0 && r == 0x12 && g == 0x34 && b == 0x56 && br == 15, "ENC-30: LEDs no restaurados");
    CHECK(drv_pwm_obtenerDuty() == 60, "ENC-30: ventilador no restaurado");
    /* Rafaga de 20 ordenes en < 2 s: solo se persiste la ultima y con pocas escrituras */
    {
        uint32_t esc0 = sim_eeprom_escrituras;
        for (int i = 0; i < 20; i++)
        {
            uint8_t t[] = {0xAA, L(4), 0x05, (uint8_t)i, 0x10, 0x20, 0x1F, 0x00, 0x00};
            enviar(t, sizeof t); ticks(5);
        }
        ticks(300);
        CHECK(sim_eeprom[2] == 19 && sim_eeprom[5] == 31, "PI-03: no se persiste la ultima orden");
        CHECK(sim_eeprom_escrituras - esc0 <= 8, "PI-03: demasiadas escrituras EEPROM (%u)",
              (unsigned)(sim_eeprom_escrituras - esc0));
    }
}

static void prueba_robustez_protocolo(void)
{
    printf("[PI-01/AP-10] Robustez del protocolo de recepcion\n");
    valores_ambiente_por_defecto();
    arrancar();
    ticks(5);
    {
        const uint8_t basura[] = {0x00, 0x13, 0xFF, 0x55};
        const uint8_t mala_long[] = {0xAA, L(2), 0x04, 0x10, 0x00, 0x00, 0x00};
        const uint8_t mal_crc[] = {0xAA, L(1), 0x04, 0x20, 0x00, 0x01};
        const uint8_t fuera_rango[] = {0xAA, L(1), 0x04, 120, 0x00, 0x00};
        const uint8_t brillo_40[] = {0xAA, L(4), 0x05, 1, 2, 3, 40, 0x00, 0x00};
        uint8_t antes = drv_pwm_obtenerDuty();
        enviar(basura, sizeof basura);
        enviar(mala_long, sizeof mala_long);
#if (PROTO_VALIDAR_CRC == 1)
        enviar(mal_crc, sizeof mal_crc);
#else
        (void)mal_crc;
#endif
        enviar(fuera_rango, sizeof fuera_rango);
        CHECK(drv_pwm_obtenerDuty() == antes, "trama erronea altero el ventilador");
        {
            uint32_t m = sim_spi_n;
            enviar(brillo_40, sizeof brillo_40);
            CHECK(sim_spi_n == m, "trama LEDs con brillo 40 aplicada");
        }
    }
    {
        /* Trama cortada + pausa > 200 ms + trama valida */
        const uint8_t cortada[] = {0xAA, L(4), 0x05, 0x10};
        const uint8_t valida[]  = {0xAA, L(1), 0x04, 0x21, 0x00, 0x00};
        enviar(cortada, sizeof cortada);
        ticks(25);
        enviar(valida, sizeof valida);
        CHECK(drv_pwm_obtenerDuty() == 0x21, "no se recupera tras trama truncada + timeout");
    }
    {
        /* Resincronizacion: 0xAA en lugar de LONGITUD abre una nueva trama */
        const uint8_t resync[] = {0xAA, 0xAA, L(1), 0x04, 0x07, 0x00, 0x00};
        enviar(resync, sizeof resync);
        CHECK(drv_pwm_obtenerDuty() == 7, "no se resincroniza ante 0xAA");
    }
    {
        /* Byte de datos 0xAA dentro de una trama de LEDs es un dato valido */
        const uint8_t aa_dato[] = {0xAA, L(4), 0x05, 0xAA, 0xAA, 0xAA, 0x05, 0x00, 0x00};
        uint8_t r, g, b, br; uint32_t m = sim_spi_n;
        enviar(aa_dato, sizeof aa_dato);
        CHECK(ultima_trama_leds(&r, &g, &b, &br, m) >= 0 && r == 0xAA && b == 0xAA && br == 5,
              "dato 0xAA dentro de la carga util mal tratado");
    }
    {
        /* Telemetria recibida en sentido inverso: se consume sin efectos */
        const uint8_t inv[] = {0xAA, L(2), 0x02, 0x01, 0xF4, 0x00, 0x00, 0xAA, L(1), 0x04, 0x09, 0x00, 0x00};
        enviar(inv, sizeof inv);
        CHECK(drv_pwm_obtenerDuty() == 9, "trama inversa rompe la sincronizacion");
    }
    {
        /* AP-10: sin SMA-COMP durante 60 s el sistema sigue emitiendo y sin bloquearse */
        int antes = n_tramas;
        ticks(6000);
        CHECK(n_tramas - antes >= 59 + 4 * 11, "AP-10: el envio se detiene sin SMA-COMP");
        CHECK(drv_pwm_obtenerDuty() == 9, "AP-10: la configuracion cambia sola");
    }
}

static void prueba_i2c(void)
{
    int lux_frames = 0, co2_ok = 0, co2_centinela = 0;
    printf("[ENC-20/MO-30/R-I2C] Sensores I2C: ausencia, reintento, timeout y regla 0xB4\n");
    valores_ambiente_por_defecto();
    sim_veml_presente = 0;               /* VEML7700 no responde durante el arranque */
    sim_iaq_status = 0x10;
    arrancar();
    ticks(600);
    for (int i = 0; i < n_tramas; i++) { if (tramas[i].cmd == 1) { lux_frames++; } }
    CHECK(lux_frames == 0, "se envian lux sin sensor");
    sim_veml_presente = 1;               /* El sensor aparece (conexion tardia) */
    reset_registro();
    ticks(1100);
    for (int i = 0; i < n_tramas; i++) { if (tramas[i].cmd == 1) { lux_frames++; } }
    CHECK(lux_frames >= 1, "VEML7700 no se reconfigura cuando aparece tras el arranque");
    CHECK(sim_veml_conf == 0x1800, "configuracion VEML7700 final 0x%04X", sim_veml_conf);
    /* Fin de calentamiento del iAQ-Core */
    sim_iaq_status = 0x00; sim_iaq_ppm = 812;
    reset_registro();
    ticks(600);
    for (int i = 0; i < n_tramas; i++)
    {
        if (tramas[i].cmd == 2)
        {
            unsigned v = (unsigned)(tramas[i].d[0] << 8 | tramas[i].d[1]);
            if (v == 812) { co2_ok++; } if (v == 0xFFFF) { co2_centinela++; }
        }
    }
    CHECK(co2_ok >= 1 && co2_centinela == 0, "CO2 tras calentamiento: ok=%d centinela=%d", co2_ok, co2_centinela);
    /* Sensor CO2 desconectado: no deben enviarse valores antiguos como si fueran nuevos */
    sim_iaq_presente = 0;
    reset_registro();
    ticks(1000);
    co2_ok = 0;
    for (int i = 0; i < n_tramas; i++) { if (tramas[i].cmd == 2) { co2_ok++; } }
    CHECK(co2_ok == 0, "se reenvia un CO2 obsoleto con el sensor desconectado (%d tramas)", co2_ok);
    sim_iaq_presente = 1;
    /* Timeout del bus: el sistema no se bloquea y sigue emitiendo ruido */
    reset_registro();
    sim_i2c_forzar_timeout = 50;
    ticks(1000);
    {
        int ruido = 0;
        for (int i = 0; i < n_tramas; i++) { if (tramas[i].cmd == 0) { ruido++; } }
        CHECK(ruido >= 9, "el sistema deja de emitir durante fallos I2C (%d)", ruido);
    }
    CHECK(sim_i2c_error_b4 == 0, "se direcciono el iAQ-Core en escritura (0xB4)");
}

static void prueba_conversiones(void)
{
    double peor_t = 0, peor_h = 0;
    printf("[MO-40] Conversiones enteras frente a referencia en coma flotante\n");
    for (unsigned adc = 0; adc < 1024; adc++)
    {
        double t = adc * 5.0 / 1024.0 / 0.010 * 10.0 / TEMP_GANANCIA_CA_X10;
        double e = fabs(srv_temperatura_convertir((uint16_t)adc) - (t > 255 ? 255 : t));
        if (e > peor_t) { peor_t = e; }
        for (unsigned tc = 0; tc <= 50; tc += 5)
        {
            double rh = (adc / 1024.0 - 0.16) / 0.0062;
            double rhc = rh / (1.0546 - 0.00216 * tc);
            double ref = rhc < 0 ? 0 : (rhc > 100 ? 100 : rhc);
            double got = srv_humedad_convertir((uint16_t)adc, (uint8_t)tc) / 10.0;
            if (fabs(got - ref) > peor_h) { peor_h = fabs(got - ref); }
        }
    }
    printf("    error maximo: temperatura %.2f C, humedad %.2f %%RH\n", peor_t, peor_h);
    CHECK(peor_t <= 0.51, "error de temperatura %.2f C", peor_t);
    CHECK(peor_h <= 0.11, "error de humedad %.2f %%", peor_h);
    {
        double peor_l = 0;
        for (uint32_t c = 0; c <= 65535; c += 7)
        {
            double x = c * 0.2304;
            double ref = 6.0135e-13*x*x*x*x - 9.3924e-9*x*x*x + 8.1488e-5*x*x + 1.0023*x;
            double got = srv_luminosidad_convertir((uint16_t)c);
            double err = fabs(got - (ref > 65535 ? 65535 : ref));
            /* Tolerancia: 2 lx de redondeo entero o 0,5 % del valor */
            double rel = (err <= 2.0) ? 0.0 : err / ref;
            if (rel > peor_l) { peor_l = rel; }
        }
        printf("    error relativo maximo luminosidad (con correccion, tolerancia 2 lx): %.3f %%\n", peor_l * 100);
        CHECK(peor_l < 0.005, "error de luminosidad %.3f %%", peor_l * 100);
    }
}

static void prueba_corte_alimentacion(void)
{
    printf("[ENC-30] Corte de alimentacion en cada etapa de la escritura EEPROM\n");
    int mezclas = 0, viejas = 0, nuevas = 0, defecto = 0;
    for (int k = 0; k < 14; k++)
    {
        const uint8_t a[] = {0xAA, L(4), 0x05, 10, 20, 30, 7, 0x00, 0x00};
        const uint8_t b[] = {0xAA, L(4), 0x05, 200, 100, 50, 25, 0x00, 0x00};
        uint8_t r, g, bl, br;
        memset(sim_eeprom, 0xFF, sizeof sim_eeprom);
        valores_ambiente_por_defecto();
        arrancar(); ticks(5);
        enviar(a, sizeof a); ticks(260);          /* A queda grabado */
        enviar(b, sizeof b); ticks(199 + k);      /* corte durante la grabacion de B */
        arrancar();                               /* reinicio en frio */
        if (ultima_trama_leds(&r, &g, &bl, &br, 0) < 0) { mezclas++; continue; }
        if (r == 10 && g == 20 && bl == 30 && br == 7) { viejas++; }
        else if (r == 200 && g == 100 && bl == 50 && br == 25) { nuevas++; }
        else if (r == 255 && g == 255 && bl == 255 && br == PERS_DEF_BRILLO) { defecto++; }
        else { mezclas++; }
    }
    printf("    restaurado: anterior=%d nuevo=%d por_defecto=%d mezcla=%d\n", viejas, nuevas, defecto, mezclas);
    CHECK(mezclas == 0, "se restauro una configuracion mezclada tras un corte");
}

int main(void)
{
    prueba_primer_arranque();
    prueba_telemetria();
    prueba_ruido();
    prueba_comandos_y_persistencia();
    prueba_robustez_protocolo();
    prueba_corte_alimentacion();
    prueba_i2c();
    prueba_conversiones();
    printf("\nRESULTADO: %d comprobaciones, %d fallos\n", comprobaciones, fallos);
    return fallos ? 1 : 0;
}
