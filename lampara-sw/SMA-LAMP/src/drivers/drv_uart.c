/**
 * @file drv_uart.c
 * @brief Implementacion del driver EUSART por interrupciones para PIC16F886.
 * @layer Drivers / HAL (Capa 1)
 * @reqs PC-10, PC-20, G-05
 */

#include <xc.h>
#include "config/config_sistema.h"
#include "drivers/drv_uart.h"

/* Buffers circulares con tamano potencia de 2 (mascara & (TAM - 1)) */
static volatile uint8_t rx_buf[UART_RX_BUF_TAM];
static volatile uint8_t rx_cabeza = 0U;   /* Escrita por isr(), leida por main() */
static volatile uint8_t rx_cola   = 0U;   /* Escrita por main(), leida por isr() */

static volatile uint8_t tx_buf[UART_TX_BUF_TAM];
static volatile uint8_t tx_cabeza = 0U;   /* Escrita por main(), leida por isr() */
static volatile uint8_t tx_cola   = 0U;   /* Escrita por isr(), leida por main() */

/* Contadores saturados de diagnostico UART */
static volatile uint8_t err_rx_lleno = 0U;
static volatile uint8_t err_oerr     = 0U;
static volatile uint8_t err_ferr     = 0U;
static uint8_t          err_tx_lleno = 0U;

void drv_uart_inicializar(void)
{
    rx_cabeza = 0U;
    rx_cola   = 0U;
    tx_cabeza = 0U;
    tx_cola   = 0U;

    err_rx_lleno = 0U;
    err_oerr     = 0U;
    err_ferr     = 0U;
    err_tx_lleno = 0U;

    /* Datasheet PIC16F886 §12.1.1: RC6 (TX) y RC7 (RX) como entradas antes de SPEN */
    TRISCbits.TRISC6 = 1;
    TRISCbits.TRISC7 = 1;

    /* Modo asincrono 8N1 */
    TXSTAbits.SYNC = 0;
    TXSTAbits.TX9  = 0;
    RCSTAbits.RX9  = 0;

    /*
     * Calculo de generador de baudios a Fosc = 7.3728 MHz (cristal de baudios):
     * - 9600 bps:   BRGH=1, BRG16=0 -> Baud = Fosc / (16 * (SPBRG + 1))
     *               SPBRG = 47 -> 7372800 / (16 * 48) = 9600 bps (0.00%)
     * - 115200 bps: BRGH=1, BRG16=1 -> Baud = Fosc / (4 * (SPBRG + 1))
     *               SPBRG = 15 -> 7372800 / (4 * 16)  = 115200 bps (0.00%)
     */
#if (UART_BAUDRATE == 9600)
    TXSTAbits.BRGH    = 1;
    BAUDCTLbits.BRG16 = 0;
    SPBRGH            = 0U;
    SPBRG             = 47U;
#elif (UART_BAUDRATE == 115200)
    TXSTAbits.BRGH    = 1;
    BAUDCTLbits.BRG16 = 1;
    SPBRGH            = 0U;
    SPBRG             = 15U;
#endif

    /* Habilita puerto serie, transmisor, receptor continuo e interrupcion RX */
    RCSTAbits.SPEN = 1;
    TXSTAbits.TXEN = 1;
    RCSTAbits.CREN = 1;

    PIE1bits.TXIE  = 0;
    PIE1bits.RCIE  = 1;
}

void drv_uart_atenderISR_RX(void)
{
    uint8_t ferr;
    uint8_t dato;
    uint8_t siguiente;

    /* FERR corresponde al byte en cabeza del FIFO; debe leerse ANTES que RCREG */
    ferr = (RCSTAbits.FERR != 0U) ? 1U : 0U;

    /* Lectura obligatoria de RCREG: extrae el byte del FIFO y despeja RCIF */
    dato = RCREG;

    /* Si hubo overrun (OERR), reiniciar receptor continuo para desbloquear FIFO */
    if (RCSTAbits.OERR)
    {
        RCSTAbits.CREN = 0;
        RCSTAbits.CREN = 1;
        if (err_oerr < 255U)
        {
            err_oerr++;
        }
    }

    /* Descartar byte corrupto si presento Framing Error */
    if (ferr != 0U)
    {
        if (err_ferr < 255U)
        {
            err_ferr++;
        }
        return;
    }

    siguiente = (uint8_t)((rx_cabeza + 1U) & (UART_RX_BUF_TAM - 1U));
    if (siguiente != rx_cola)
    {
        rx_buf[rx_cabeza] = dato;
        rx_cabeza = siguiente;
    }
    else
    {
        if (err_rx_lleno < 255U)
        {
            err_rx_lleno++;
        }
    }
}

void drv_uart_atenderISR_TX(void)
{
    if (tx_cola != tx_cabeza)
    {
        TXREG = tx_buf[tx_cola];
        tx_cola = (uint8_t)((tx_cola + 1U) & (UART_TX_BUF_TAM - 1U));
    }

    /* Deshabilitar TXIE cuando no queden bytes pendientes por transmitir */
    if (tx_cola == tx_cabeza)
    {
        PIE1bits.TXIE = 0;
    }
}

uint8_t drv_uart_hayByteRX(void)
{
    return (rx_cabeza != rx_cola) ? 1U : 0U;
}

uint8_t drv_uart_leerByteRX(void)
{
    uint8_t dato;

    if (rx_cabeza == rx_cola)
    {
        return 0U;
    }

    /* Leer dato antes de actualizar rx_cola para evitar sobreescritura por la ISR */
    dato = rx_buf[rx_cola];
    rx_cola = (uint8_t)((rx_cola + 1U) & (UART_RX_BUF_TAM - 1U));
    return dato;
}

uint8_t drv_uart_txLibre(void)
{
    uint8_t cola = tx_cola;
    return (uint8_t)((UART_TX_BUF_TAM - 1U) - ((uint8_t)(tx_cabeza - cola) & (UART_TX_BUF_TAM - 1U)));
}

uint8_t drv_uart_enviarByte(uint8_t byte)
{
    uint8_t siguiente = (uint8_t)((tx_cabeza + 1U) & (UART_TX_BUF_TAM - 1U));

    if (siguiente == tx_cola)
    {
        if (err_tx_lleno < 255U)
        {
            err_tx_lleno++;
        }
        return 0U;
    }

    tx_buf[tx_cabeza] = byte;
    tx_cabeza = siguiente;
    PIE1bits.TXIE = 1;
    return 1U;
}

uint8_t drv_uart_encolarTX(const uint8_t *datos, uint8_t len)
{
    uint8_t i;
    uint8_t libre;

    if (len == 0U)
    {
        return 1U;
    }
    if (datos == 0)
    {
        return 0U;
    }

    /* Desactivar TXIE ANTES de consultar el espacio libre para que la ISR
     * no avance tx_cola entre la comprobacion y la copia atomica del bloque */
    PIE1bits.TXIE = 0;
    libre = (uint8_t)((UART_TX_BUF_TAM - 1U) - ((uint8_t)(tx_cabeza - tx_cola) & (UART_TX_BUF_TAM - 1U)));

    if (libre < len)
    {
        if (err_tx_lleno < 255U)
        {
            err_tx_lleno++;
        }
        if (tx_cabeza != tx_cola)
        {
            PIE1bits.TXIE = 1;
        }
        return 0U;
    }

    for (i = 0U; i < len; i++)
    {
        tx_buf[tx_cabeza] = datos[i];
        tx_cabeza = (uint8_t)((tx_cabeza + 1U) & (UART_TX_BUF_TAM - 1U));
    }

    if (tx_cabeza != tx_cola)
    {
        PIE1bits.TXIE = 1;
    }

    return 1U;
}

uint8_t drv_uart_errRxLleno(void)
{
    return err_rx_lleno;
}

uint8_t drv_uart_errOERR(void)
{
    return err_oerr;
}

uint8_t drv_uart_errFERR(void)
{
    return err_ferr;
}

uint8_t drv_uart_errTxLleno(void)
{
    return err_tx_lleno;
}
