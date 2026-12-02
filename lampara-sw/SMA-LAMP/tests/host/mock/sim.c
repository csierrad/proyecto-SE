/**
 * @file sim.c
 * @brief Implementacion del modelo de hardware simulado para pruebas en host.
 * @layer Verificacion en host (no forma parte del firmware)
 *
 * Sustituye en la compilacion de host a lib/i2c-v2.c y lib/spi-master-v1.c
 * (modelos de bus con VEML7700, iAQ-Core y tira SK9822) y da cuerpo a los
 * registros SFR declarados en mock/xc.h. El resto de drivers (timer, uart,
 * adc, eeprom, pwm, i2c, spi) se compilan SIN cambios desde src/drivers.
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xc.h"
#include "sim.h"
#include "i2c-v2.h"
#include "spi-master-v1.h"

/* ------------------------------------------------------------------ */
/* Registros SFR                                                       */
/* ------------------------------------------------------------------ */
sfr_bits_t sim_OSCCONbits, sim_INTCONbits, sim_PIE1bits, sim_T1CONbits;
sfr_bits_t sim_TRISAbits, sim_TRISBbits, sim_TRISCbits;
sfr_bits_t sim_PORTAbits, sim_PORTBbits, sim_PORTCbits;
sfr_bits_t sim_CM1CON0bits, sim_CM2CON0bits, sim_VRCONbits, sim_ADCON1bits;
sfr_bits_t sim_SSPCON2bits, sim_SSPCONbits, sim_SSPSTATbits;
sfr_bits_t sim_CCP1CONbits, sim_PSTRCONbits;
sfr_bits_t sim_RCSTAbits, sim_TXSTAbits, sim_BAUDCTLbits;

static sfr_bits_t sim_PIR1bits_reg, sim_ADCON0bits_reg, sim_EECON1bits_reg;

volatile unsigned char sim_TMR1H, sim_TMR1L, sim_ANSEL, sim_ANSELH;
volatile unsigned char sim_ADRESH, sim_ADRESL, sim_ADCON0, sim_EEADR, sim_EECON2;
volatile unsigned char sim_SSPADD, sim_SSPCON2, sim_SSPCON, sim_SSPBUF;
volatile unsigned char sim_PR2, sim_CCP1CON, sim_CCPR1L, sim_T2CON;
volatile unsigned char sim_SPBRGH, sim_SPBRG;
volatile unsigned char sim_PORTA, sim_PORTB, sim_PORTC, sim_TRISA, sim_TRISB, sim_TRISC;
volatile unsigned char sim_OPTION_REG, sim_WPUB;

/* ------------------------------------------------------------------ */
/* Estado del modelo                                                   */
/* ------------------------------------------------------------------ */
uint32_t sim_ticks;
uint16_t sim_adc_valor[16];

uint8_t  sim_eeprom[256];
uint32_t sim_eeprom_escrituras;
uint8_t  sim_eeprom_sin_secuencia;
static uint8_t  ee_ocupada;
static uint32_t ee_fin_tick;
static uint8_t  ee_dir;
static uint8_t  ee_dato;
static unsigned char ee_dat_reg;

uint8_t  sim_tx[65536];
uint32_t sim_tx_n;
static unsigned char tx_descartar;
static unsigned char rcreg_reg;

uint8_t  sim_spi[4096];
uint32_t sim_spi_n;

uint8_t  sim_veml_presente;
uint8_t  sim_veml_conf_escrita;
uint16_t sim_veml_conf;
uint16_t sim_veml_cuentas;
uint8_t  sim_iaq_presente;
uint16_t sim_iaq_ppm;
uint8_t  sim_iaq_status;
uint8_t  sim_i2c_error_b4;
uint8_t  sim_i2c_forzar_timeout;
uint32_t sim_i2c_recuperaciones;

void sim_reset_hw(void)
{
    /* Reinicio "en frio" del MCU: la EEPROM se conserva, el resto no */
    uint8_t ee[256];
    memcpy(ee, sim_eeprom, sizeof ee);

    memset(&sim_OSCCONbits, 0, sizeof(sfr_bits_t) * 1);
    sim_OSCCONbits = sim_INTCONbits = sim_PIE1bits = sim_T1CONbits = (sfr_bits_t){0};
    sim_TRISAbits = sim_TRISBbits = sim_TRISCbits = (sfr_bits_t){0};
    sim_PORTAbits = sim_PORTBbits = sim_PORTCbits = (sfr_bits_t){0};
    sim_CM1CON0bits = sim_CM2CON0bits = sim_VRCONbits = sim_ADCON1bits = (sfr_bits_t){0};
    sim_SSPCON2bits = sim_SSPCONbits = sim_SSPSTATbits = (sfr_bits_t){0};
    sim_CCP1CONbits = sim_PSTRCONbits = (sfr_bits_t){0};
    sim_RCSTAbits = sim_TXSTAbits = sim_BAUDCTLbits = (sfr_bits_t){0};
    sim_PIR1bits_reg = sim_ADCON0bits_reg = sim_EECON1bits_reg = (sfr_bits_t){0};
    /* Lineas I2C en reposo (pull-ups): SDA y SCL leen 1 */
    sim_PORTCbits.RC3 = 1;
    sim_PORTCbits.RC4 = 1;

    ee_ocupada = 0U;
    sim_tx_n = 0U;
    sim_spi_n = 0U;
    sim_veml_conf_escrita = 0U;
    sim_veml_conf = 0x0001U;    /* Valor tras power-on: ALS_SD = 1 (apagado) */
    memcpy(sim_eeprom, ee, sizeof ee);
}

/* ------------------------------------------------------------------ */
/* Registros con comportamiento                                       */
/* ------------------------------------------------------------------ */
sfr_bits_t *sim_pir1(void)
{
    /* Timer2 desborda continuamente (PWM en marcha): TMR2IF se ve a 1 */
    sim_PIR1bits_reg.TMR2IF = 1U;
    return &sim_PIR1bits_reg;
}

sfr_bits_t *sim_adcon0bits(void)
{
    if (sim_ADCON0bits_reg.GO_nDONE != 0U)
    {
        /* Conversion instantanea del canal seleccionado en ADCON0<5:2> */
        uint8_t  canal = (uint8_t)((sim_ADCON0 >> 2) & 0x0FU);
        uint16_t v = sim_adc_valor[canal] & 0x3FFU;
        sim_ADRESH = (unsigned char)(v >> 8);
        sim_ADRESL = (unsigned char)(v & 0xFFU);
        sim_ADCON0bits_reg.GO_nDONE = 0U;
    }
    return &sim_ADCON0bits_reg;
}

sfr_bits_t *sim_eecon1(void)
{
    /* Arranque de un ciclo de escritura recien solicitado (WR=1) */
    if ((sim_EECON1bits_reg.WR != 0U) && (ee_ocupada == 0U))
    {
        if (sim_EECON1bits_reg.WREN == 0U)
        {
            sim_eeprom_sin_secuencia = 1U;
        }
        ee_ocupada  = 1U;
        ee_dir      = sim_EEADR;
        ee_dato     = ee_dat_reg;
        ee_fin_tick = sim_ticks + 1U;   /* >= 4 ms reales: 1 tick de 10 ms */
    }
    /* Fin del ciclo fisico */
    if ((ee_ocupada != 0U) && (sim_ticks >= ee_fin_tick))
    {
        sim_eeprom[ee_dir] = ee_dato;
        sim_eeprom_escrituras++;
        ee_ocupada = 0U;
        sim_EECON1bits_reg.WR = 0U;
    }
    return &sim_EECON1bits_reg;
}

unsigned char *sim_eedat(void)
{
    if (sim_EECON1bits_reg.RD != 0U)
    {
        ee_dat_reg = sim_eeprom[sim_EEADR];
        sim_EECON1bits_reg.RD = 0U;
    }
    return &ee_dat_reg;
}

unsigned char *sim_tx_sink(void)
{
    if (sim_tx_n < sizeof sim_tx)
    {
        return &sim_tx[sim_tx_n++];
    }
    return &tx_descartar;
}

unsigned char *sim_rcreg(void)
{
    sim_PIR1bits_reg.RCIF = 0U;
    return &rcreg_reg;
}

/** Inyecta un byte recibido por la EUSART (lo usa el banco de pruebas). */
void sim_uart_inyectar(uint8_t b)
{
    rcreg_reg = b;
    sim_PIR1bits_reg.RCIF = 1U;
}

/* ------------------------------------------------------------------ */
/* Modelo de lib/spi-master-v1 (captura la trama hacia la tira)        */
/* ------------------------------------------------------------------ */
char spi_write_read(char one_byte)
{
    if (sim_spi_n < sizeof sim_spi)
    {
        sim_spi[sim_spi_n++] = (uint8_t)one_byte;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Modelo de lib/i2c-v2 (bus con VEML7700 @0x10 e iAQ-Core @0x5A)      */
/* ------------------------------------------------------------------ */
typedef enum { B_IDLE, B_ADDR, B_REG, B_DATA, B_READ, B_NACKED } bus_t;
static bus_t   bus = B_IDLE;
static uint8_t dev, reg, idx;
static uint8_t conf_lsb;
static uint8_t to_flag;

static int consumir_timeout(void)
{
    if (sim_i2c_forzar_timeout > 0U)
    {
        sim_i2c_forzar_timeout--;
        to_flag = 1U;
        return 1;
    }
    return 0;
}

void i2c_start(void)
{
    to_flag = 0U;
    if (consumir_timeout()) { return; }
    bus = B_ADDR;
}

void i2c_rstart(void)
{
    if (to_flag) { return; }
    if (consumir_timeout()) { return; }
    bus = B_ADDR;
}

void i2c_stop(void)
{
    if (to_flag) { return; }
    bus = B_IDLE;
}

unsigned char i2c_write(unsigned char d)
{
    if (to_flag) { return 0U; }
    if (consumir_timeout()) { return 0U; }

    switch (bus)
    {
        case B_ADDR:
            if (d == 0xB4U) { sim_i2c_error_b4 = 1U; }
            dev = (uint8_t)(d >> 1);
            if (((dev == 0x10U) && sim_veml_presente) || ((dev == 0x5AU) && sim_iaq_presente))
            {
                idx = 0U;
                bus = (d & 1U) ? B_READ : B_REG;
                return 1U;
            }
            bus = B_NACKED;
            return 0U;
        case B_REG:
            reg = d; idx = 0U; bus = B_DATA;
            return 1U;
        case B_DATA:
            if ((dev == 0x10U) && (reg == 0x00U))
            {
                if (idx == 0U) { conf_lsb = d; }
                else if (idx == 1U)
                {
                    sim_veml_conf = (uint16_t)(((uint16_t)d << 8) | conf_lsb);
                    sim_veml_conf_escrita = 1U;
                }
            }
            idx++;
            return 1U;
        default:
            return 0U;
    }
}

unsigned char i2c_read(char master_ack)
{
    uint8_t v = 0U;
    (void)master_ack;
    if (to_flag) { return 0U; }
    if (consumir_timeout()) { return 0U; }
    if (bus != B_READ) { return 0xFFU; }

    if (dev == 0x10U)
    {
        uint16_t c = ((sim_veml_conf & 0x0001U) == 0U) ? sim_veml_cuentas : 0U;
        if (reg == 0x04U) { v = (idx == 0U) ? (uint8_t)(c & 0xFFU) : (uint8_t)(c >> 8); }
    }
    else if (dev == 0x5AU)
    {
        uint8_t trama[9] = { (uint8_t)(sim_iaq_ppm >> 8), (uint8_t)sim_iaq_ppm,
                             sim_iaq_status, 0, 1, 2, 3, 0, 125 };
        v = (idx < 9U) ? trama[idx] : 0xFFU;
    }
    idx++;
    return v;
}

uint8_t i2c_hubo_timeout(void) { return to_flag; }
void    i2c_limpiar_timeout(void) { to_flag = 0U; }
