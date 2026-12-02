/**
 * @file xc.h (simulado)
 * @brief Sustituto de <xc.h> para compilar y ejecutar el firmware SMA-LAMP en un PC.
 * @layer Verificacion en host (no forma parte del firmware)
 *
 * @note Solo lo usa el banco de pruebas de tests/host (gcc). Cada registro SFR
 *       se modela como una variable; los registros de bits comparten una
 *       estructura generica con todos los nombres de bit usados por el firmware.
 *       Algunos registros (PIR1, ADCON0, EECON1, EEDAT, TXREG) se resuelven con
 *       funciones del simulador para reproducir el comportamiento del hardware
 *       (fin de conversion ADC, ciclo de escritura EEPROM, salida serie, etc.).
 */
#ifndef MOCK_XC_H
#define MOCK_XC_H

#include <stdint.h>

/* Palabras clave propias de XC8 */
#define __interrupt(...)
#define __bit               unsigned char
#define __delay_us(x)       ((void)0)
#define __delay_ms(x)       ((void)0)
#define _XTAL_FREQ_SIM      20000000UL

/** Estructura generica de bits: contiene todos los nombres usados por el firmware. */
typedef struct
{
    /* OSCCON, INTCON, PIR1, PIE1 */
    unsigned char SCS, GIE, PEIE, TMR1IF, TMR2IF, RCIF, TXIF, SSPIF;
    unsigned char TMR1IE, TMR2IE, RCIE, TXIE, SSPIE;
    /* T1CON */
    unsigned char TMR1ON, TMR1CS, T1CKPS1, T1CKPS0, T1OSCEN, TMR1GE;
    /* TRIS / PORT */
    unsigned char TRISA0, TRISA1, TRISA2, TRISA3, TRISA4, TRISA5;
    unsigned char TRISB0, TRISB1, TRISB2, TRISB3, TRISB4, TRISB5, TRISB6, TRISB7;
    unsigned char TRISC0, TRISC1, TRISC2, TRISC3, TRISC4, TRISC5, TRISC6, TRISC7;
    unsigned char RA0, RA1, RA2, RA3, RA4, RA5;
    unsigned char RB0, RB1, RB2, RB3, RB4, RB5, RB6, RB7;
    unsigned char RC0, RC1, RC2, RC3, RC4, RC5, RC6, RC7;
    /* Comparadores y CVREF */
    unsigned char C1ON, C2ON, VREN, VROE;
    /* ADC */
    unsigned char ADCS1, ADCS0, CHS3, CHS2, CHS1, CHS0, GO_nDONE, ADON;
    unsigned char ADFM, VCFG1, VCFG0;
    /* EEPROM */
    unsigned char EEPGD, RD, WR, WREN, WRERR;
    /* MSSP */
    unsigned char ACKDT, ACKEN, ACKSTAT, PEN, RCEN, RSEN, SEN, SSPEN, CKE, SMP;
    /* CCP / PWM */
    unsigned char DC1B, STRA;
    /* EUSART */
    unsigned char CREN, FERR, OERR, RX9, SPEN, BRGH, SYNC, TX9, TXEN, BRG16;
} sfr_bits_t;

/* Registros de bits "simples" */
extern sfr_bits_t sim_OSCCONbits, sim_INTCONbits, sim_PIE1bits, sim_T1CONbits;
extern sfr_bits_t sim_TRISAbits, sim_TRISBbits, sim_TRISCbits;
extern sfr_bits_t sim_PORTAbits, sim_PORTBbits, sim_PORTCbits;
extern sfr_bits_t sim_CM1CON0bits, sim_CM2CON0bits, sim_VRCONbits, sim_ADCON1bits;
extern sfr_bits_t sim_SSPCON2bits, sim_SSPCONbits, sim_SSPSTATbits;
extern sfr_bits_t sim_CCP1CONbits, sim_PSTRCONbits;
extern sfr_bits_t sim_RCSTAbits, sim_TXSTAbits, sim_BAUDCTLbits;

#define OSCCONbits   sim_OSCCONbits
#define INTCONbits   sim_INTCONbits
#define PIE1bits     sim_PIE1bits
#define T1CONbits    sim_T1CONbits
#define TRISAbits    sim_TRISAbits
#define TRISBbits    sim_TRISBbits
#define TRISCbits    sim_TRISCbits
#define PORTAbits    sim_PORTAbits
#define PORTBbits    sim_PORTBbits
#define PORTCbits    sim_PORTCbits
#define CM1CON0bits  sim_CM1CON0bits
#define CM2CON0bits  sim_CM2CON0bits
#define VRCONbits    sim_VRCONbits
#define ADCON1bits   sim_ADCON1bits
#define SSPCON2bits  sim_SSPCON2bits
#define SSPCONbits   sim_SSPCONbits
#define SSPSTATbits  sim_SSPSTATbits
#define CCP1CONbits  sim_CCP1CONbits
#define PSTRCONbits  sim_PSTRCONbits
#define RCSTAbits    sim_RCSTAbits
#define TXSTAbits    sim_TXSTAbits
#define BAUDCTLbits  sim_BAUDCTLbits

/* Registros de bits con comportamiento simulado */
sfr_bits_t *sim_pir1(void);
sfr_bits_t *sim_adcon0bits(void);
sfr_bits_t *sim_eecon1(void);
unsigned char *sim_eedat(void);
unsigned char *sim_tx_sink(void);
unsigned char *sim_rcreg(void);

#define PIR1bits     (*sim_pir1())
#define ADCON0bits   (*sim_adcon0bits())
#define EECON1bits   (*sim_eecon1())
#define EEDAT        (*sim_eedat())
#define TXREG        (*sim_tx_sink())
#define RCREG        (*sim_rcreg())

/* Registros de byte */
extern volatile unsigned char sim_TMR1H, sim_TMR1L, sim_ANSEL, sim_ANSELH;
extern volatile unsigned char sim_ADRESH, sim_ADRESL, sim_ADCON0, sim_EEADR, sim_EECON2;
extern volatile unsigned char sim_SSPADD, sim_SSPCON2, sim_SSPCON, sim_SSPBUF;
extern volatile unsigned char sim_PR2, sim_CCP1CON, sim_CCPR1L, sim_T2CON;
extern volatile unsigned char sim_SPBRGH, sim_SPBRG;
extern volatile unsigned char sim_PORTA, sim_PORTB, sim_PORTC, sim_TRISA, sim_TRISB, sim_TRISC;
extern volatile unsigned char sim_OPTION_REG, sim_WPUB;

#define TMR1H     sim_TMR1H
#define TMR1L     sim_TMR1L
#define ANSEL     sim_ANSEL
#define ANSELH    sim_ANSELH
#define ADRESH    sim_ADRESH
#define ADRESL    sim_ADRESL
#define ADCON0    sim_ADCON0
#define EEADR     sim_EEADR
#define EECON2    sim_EECON2
#define SSPADD    sim_SSPADD
#define SSPCON2   sim_SSPCON2
#define SSPCON    sim_SSPCON
#define SSPBUF    sim_SSPBUF
#define PR2       sim_PR2
#define CCP1CON   sim_CCP1CON
#define CCPR1L    sim_CCPR1L
#define T2CON     sim_T2CON
#define SPBRGH    sim_SPBRGH
#define SPBRG     sim_SPBRG
#define PORTA     sim_PORTA
#define PORTB     sim_PORTB
#define PORTC     sim_PORTC
#define TRISA     sim_TRISA
#define TRISB     sim_TRISB
#define TRISC     sim_TRISC
#define OPTION_REG sim_OPTION_REG
#define WPUB      sim_WPUB

#endif /* MOCK_XC_H */
