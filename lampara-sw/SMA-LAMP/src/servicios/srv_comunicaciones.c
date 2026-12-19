/**
 * @file srv_comunicaciones.c
 * @brief Implementacion del servicio de protocolo UART (FSM RX + Timeout + Codec TX).
 * @layer Servicios (Capa 2)
 * @reqs PC-10, PC-20, PC-30, PC-40, PC-50, AP-10, G-04, G-05
 *
 * @note Cumple estrictamente las restricciones de capa y pila de llamada del PIC16F886:
 *       - Cero inclusiones de <xc.h> ni accesos directos a registros SFR.
 *       - Profundidad maxima: main -> planificador -> srv_com_enviar* ->
 *         srv_com_enviarTrama -> drv_uart_encolarTX (5 niveles).
 *       - Sin llamadas auxiliares adicionales dentro de srv_com_procesarByteRX()
 *         ni dentro de srv_com_enviarTrama().
 */

#include <stdint.h>
#include "config/config_sistema.h"
#include "config/tipos_sistema.h"
#include "drivers/drv_uart.h"
#include "servicios/srv_comunicaciones.h"

/* -------------------------------------------------------------------------- */
/* Estado interno encapsulado de la FSM de recepcion y diagnostico            */
/* -------------------------------------------------------------------------- */
static EstadoFSMProtocolo_t estado_fsm       = FSM_ESPERA_CABECERA;
static TramaUART_t          trama_rx;
static uint8_t              contador_timeout = 0U;
static uint8_t              rx_indice        = 0U;
static uint8_t              rx_n_datos       = 0U;
static uint8_t              err_timeout_rx   = 0U;

/* -------------------------------------------------------------------------- */
/* Funcion auxiliar interna de empaquetado y transmision atomica              */
/* -------------------------------------------------------------------------- */

/**
 * @brief Empaqueta una trama completa y la encola de forma atomica en drv_uart.
 * @param cmd Codigo de comando de la trama (CodigoComando_t).
 * @param datos Puntero al buffer de carga util.
 * @param n_datos Numero de bytes de carga util (1..4).
 * @return 1 si la trama entera (n_datos + 5 bytes) entro en el buffer TX, 0 en caso contrario.
 * @note Calcula el campo LONGITUD en tiempo de compilacion segun PROTO_MODO_LONGITUD
 *       para evitar avisos por condiciones constantes en XC8 (-mwarn=-3).
 *       Construye la trama completa en un buffer local de maximo 9 bytes y delega
 *       la comprobacion atomica de espacio libre + copia en drv_uart_encolarTX().
 */
uint8_t srv_com_enviarTrama(CodigoComando_t cmd, const uint8_t *datos, uint8_t n_datos)
{
    uint8_t trama[9];
    uint8_t longitud;
    uint8_t i;

    if ((datos == 0) || (n_datos == 0U) || (n_datos > 4U))
    {
        return 0U;
    }

    /* Calculo del campo LONGITUD segun politica compilatoria PROTO_MODO_LONGITUD */
#if (PROTO_MODO_LONGITUD == PROTO_LONG_SOLO_DATOS)
    longitud = n_datos;
#elif (PROTO_MODO_LONGITUD == PROTO_LONG_CMD_Y_DATOS)
    longitud = (uint8_t)(n_datos + 1U);
#elif (PROTO_MODO_LONGITUD == PROTO_LONG_TRAMA_COMPLETA)
    longitud = (uint8_t)(n_datos + 5U);
#else
    longitud = 0x00U;
#endif

    /* Formato de trama: [CABECERA(1)] [LONGITUD(1)] [CMD(1)] [DATOS(n)] [CRC(2)=0x0000] */
    trama[0] = (uint8_t)PROTO_CABECERA;
    trama[1] = longitud;
    trama[2] = (uint8_t)cmd;

    for (i = 0U; i < n_datos; i++)
    {
        trama[3U + i] = datos[i];
    }

    trama[3U + n_datos] = 0x00U;
    trama[4U + n_datos] = 0x00U;

    /* Encolado todo-o-nada: drv_uart_encolarTX protege TXIE y evita tramas cortadas */
    return drv_uart_encolarTX(trama, (uint8_t)(n_datos + 5U));
}

/* -------------------------------------------------------------------------- */
/* API publica de recepcion y gestion de timeout                              */
/* -------------------------------------------------------------------------- */

void srv_com_inicializar(void)
{
    estado_fsm       = FSM_ESPERA_CABECERA;
    contador_timeout = 0U;
    rx_indice        = 0U;
    rx_n_datos       = 0U;
    err_timeout_rx   = 0U;

    trama_rx.cabecera = 0U;
    trama_rx.longitud = 0U;
    trama_rx.comando  = CMD_RUIDO;
    trama_rx.datos[0] = 0U;
    trama_rx.datos[1] = 0U;
    trama_rx.datos[2] = 0U;
    trama_rx.datos[3] = 0U;
    trama_rx.crc      = 0U;
}

uint8_t srv_com_procesarByteRX(uint8_t byte)
{
    uint8_t n;

    switch (estado_fsm)
    {
        /* ------------------------------------------------------------------ */
        /* Estado 0: Esperando byte de sincronizacion 0xAA                    */
        /* ------------------------------------------------------------------ */
        case FSM_ESPERA_CABECERA:
            if (byte == (uint8_t)PROTO_CABECERA)
            {
                trama_rx.cabecera = byte;
                trama_rx.longitud = 0U;
                trama_rx.comando  = CMD_RUIDO;
                trama_rx.datos[0] = 0U;
                trama_rx.datos[1] = 0U;
                trama_rx.datos[2] = 0U;
                trama_rx.datos[3] = 0U;
                trama_rx.crc      = 0U;

                rx_indice        = 0U;
                rx_n_datos       = 0U;
                contador_timeout = PROTO_TIMEOUT_RX_TICKS;
                estado_fsm       = FSM_ESPERA_LONGITUD;
            }
            return 0U;

        /* ------------------------------------------------------------------ */
        /* Estado 1: Captura del campo LONGITUD y comprobacion gruesa de cota */
        /* ------------------------------------------------------------------ */
        case FSM_ESPERA_LONGITUD:
            trama_rx.longitud = byte;

            /* Cotas validas considerando comandos conocidos con n en {1, 2, 4} */
#if (PROTO_MODO_LONGITUD == PROTO_LONG_SOLO_DATOS)
            if ((byte < 1U) || (byte > 4U))
#elif (PROTO_MODO_LONGITUD == PROTO_LONG_CMD_Y_DATOS)
            if ((byte < 2U) || (byte > 5U))
#elif (PROTO_MODO_LONGITUD == PROTO_LONG_TRAMA_COMPLETA)
            if ((byte < 6U) || (byte > 9U))
#endif
#if (PROTO_MODO_LONGITUD != PROTO_LONG_SIN_VALIDAR)
            {
                if (byte == (uint8_t)PROTO_CABECERA)
                {
                    /* Re-sincronizacion inmediata: 0xAA abre nueva trama sin perderla */
                    trama_rx.cabecera = (uint8_t)PROTO_CABECERA;
                    trama_rx.longitud = 0U;
                    trama_rx.comando  = (CodigoComando_t)0;
                    trama_rx.datos[0] = 0U;
                    trama_rx.datos[1] = 0U;
                    trama_rx.datos[2] = 0U;
                    trama_rx.datos[3] = 0U;
                    trama_rx.crc      = 0U;

                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                    contador_timeout = PROTO_TIMEOUT_RX_TICKS;
                    estado_fsm       = FSM_ESPERA_LONGITUD;
                }
                else
                {
                    estado_fsm       = FSM_ESPERA_CABECERA;
                    contador_timeout = 0U;
                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                }
                return 0U;
            }
#endif
            contador_timeout = PROTO_TIMEOUT_RX_TICKS;
            estado_fsm       = FSM_ESPERA_COMANDO;
            return 0U;

        /* ------------------------------------------------------------------ */
        /* Estado 2: Mapeo de comando y validacion exacta de LONGITUD vs CMD  */
        /* ------------------------------------------------------------------ */
        case FSM_ESPERA_COMANDO:
            switch (byte)
            {
                case (uint8_t)CMD_RUIDO:       n = 1U; break;
                case (uint8_t)CMD_LUMINOSIDAD: n = 2U; break;
                case (uint8_t)CMD_CO2:         n = 2U; break;
                case (uint8_t)CMD_HUMEDAD:     n = 2U; break;
                case (uint8_t)CMD_VENTILADOR:  n = 1U; break;
                case (uint8_t)CMD_LEDS:        n = 4U; break;
                case (uint8_t)CMD_TEMPERATURA: n = 1U; break;
                default:                       n = 0U; break;
            }

            if (n == 0U)
            {
                /* Comando desconocido: abortar trama y resincronizar si llega 0xAA */
                if (byte == (uint8_t)PROTO_CABECERA)
                {
                    trama_rx.cabecera = (uint8_t)PROTO_CABECERA;
                    trama_rx.longitud = 0U;
                    trama_rx.comando  = (CodigoComando_t)0;
                    trama_rx.datos[0] = 0U;
                    trama_rx.datos[1] = 0U;
                    trama_rx.datos[2] = 0U;
                    trama_rx.datos[3] = 0U;
                    trama_rx.crc      = 0U;

                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                    contador_timeout = PROTO_TIMEOUT_RX_TICKS;
                    estado_fsm       = FSM_ESPERA_LONGITUD;
                }
                else
                {
                    estado_fsm       = FSM_ESPERA_CABECERA;
                    contador_timeout = 0U;
                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                }
                return 0U;
            }

            /* Validacion exacta entre LONGITUD declarada y el comando recibido */
#if (PROTO_MODO_LONGITUD == PROTO_LONG_SOLO_DATOS)
            if (trama_rx.longitud != n)
            {
                estado_fsm       = FSM_ESPERA_CABECERA;
                contador_timeout = 0U;
                rx_indice        = 0U;
                rx_n_datos       = 0U;
                return 0U;
            }
#elif (PROTO_MODO_LONGITUD == PROTO_LONG_CMD_Y_DATOS)
            if (trama_rx.longitud != (uint8_t)(n + 1U))
            {
                estado_fsm       = FSM_ESPERA_CABECERA;
                contador_timeout = 0U;
                rx_indice        = 0U;
                rx_n_datos       = 0U;
                return 0U;
            }
#elif (PROTO_MODO_LONGITUD == PROTO_LONG_TRAMA_COMPLETA)
            if (trama_rx.longitud != (uint8_t)(n + 5U))
            {
                estado_fsm       = FSM_ESPERA_CABECERA;
                contador_timeout = 0U;
                rx_indice        = 0U;
                rx_n_datos       = 0U;
                return 0U;
            }
#endif
            trama_rx.comando = (CodigoComando_t)byte;
            rx_n_datos       = n;
            rx_indice        = 0U;
            contador_timeout = PROTO_TIMEOUT_RX_TICKS;
            estado_fsm       = FSM_RECIBIENDO_DATOS;
            return 0U;

        /* ------------------------------------------------------------------ */
        /* Estado 3: Recepcion secuencial de n bytes de carga util (1..4 B)   */
        /* ------------------------------------------------------------------ */
        case FSM_RECIBIENDO_DATOS:
            if (rx_indice >= 4U)
            {
                estado_fsm       = FSM_ESPERA_CABECERA;
                contador_timeout = 0U;
                rx_indice        = 0U;
                rx_n_datos       = 0U;
                return 0U;
            }

            trama_rx.datos[rx_indice] = byte;
            rx_indice++;
            contador_timeout = PROTO_TIMEOUT_RX_TICKS;

            if (rx_indice >= rx_n_datos)
            {
                estado_fsm = FSM_ESPERA_CRC_1;
            }
            return 0U;

        /* ------------------------------------------------------------------ */
        /* Estado 4: Captura del primer byte del campo CRC (MSB)              */
        /* ------------------------------------------------------------------ */
        case FSM_ESPERA_CRC_1:
            trama_rx.crc     = (uint16_t)((uint16_t)byte << 8);
            contador_timeout = PROTO_TIMEOUT_RX_TICKS;
            estado_fsm       = FSM_ESPERA_CRC_2;
            return 0U;

        /* ------------------------------------------------------------------ */
        /* Estado 5: Captura del segundo byte de CRC y validacion semantica   */
        /* ------------------------------------------------------------------ */
        case FSM_ESPERA_CRC_2:
            trama_rx.crc |= (uint16_t)byte;

#if (PROTO_VALIDAR_CRC == 1)
            if (trama_rx.crc != 0x0000U)
#else
            if (0)   /* CRC ignorado (PROTO_VALIDAR_CRC = 0) */
#endif
            {
                if (byte == (uint8_t)PROTO_CABECERA)
                {
                    /* Re-sincronizacion inmediata si el segundo byte de CRC es 0xAA */
                    trama_rx.cabecera = (uint8_t)PROTO_CABECERA;
                    trama_rx.longitud = 0U;
                    trama_rx.comando  = (CodigoComando_t)0;
                    trama_rx.datos[0] = 0U;
                    trama_rx.datos[1] = 0U;
                    trama_rx.datos[2] = 0U;
                    trama_rx.datos[3] = 0U;
                    trama_rx.crc      = 0U;

                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                    contador_timeout = PROTO_TIMEOUT_RX_TICKS;
                    estado_fsm       = FSM_ESPERA_LONGITUD;
                }
                else
                {
                    estado_fsm       = FSM_ESPERA_CABECERA;
                    contador_timeout = 0U;
                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                }
                return 0U;
            }

            if (trama_rx.comando == CMD_VENTILADOR)
            {
                if (trama_rx.datos[0] > VENTILADOR_MAX_PCT)
                {
#if (PROTO_VALIDAR_RANGOS == PROTO_RANGO_RECHAZAR)
                    estado_fsm       = FSM_ESPERA_CABECERA;
                    contador_timeout = 0U;
                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                    return 0U;
#else
                    trama_rx.datos[0] = VENTILADOR_MAX_PCT;
#endif
                }
                estado_fsm       = FSM_TRAMA_VALIDA;
                contador_timeout = 0U;
                return 1U;
            }

            if (trama_rx.comando == CMD_LEDS)
            {
                if (trama_rx.datos[3] > LEDS_MAX_BRILLO)
                {
#if (PROTO_VALIDAR_RANGOS == PROTO_RANGO_RECHAZAR)
                    estado_fsm       = FSM_ESPERA_CABECERA;
                    contador_timeout = 0U;
                    rx_indice        = 0U;
                    rx_n_datos       = 0U;
                    return 0U;
#else
                    trama_rx.datos[3] = LEDS_MAX_BRILLO;
#endif
                }
                estado_fsm       = FSM_TRAMA_VALIDA;
                contador_timeout = 0U;
                return 1U;
            }

            /* Comandos de sentido inverso (0x00..0x03, 0x06): consumidos y descartados */
            estado_fsm       = FSM_ESPERA_CABECERA;
            contador_timeout = 0U;
            rx_indice        = 0U;
            rx_n_datos       = 0U;
            return 0U;

        /* ------------------------------------------------------------------ */
        /* Estado 6: Trama valida en espera de ser extraida por el controlador*/
        /* ------------------------------------------------------------------ */
        case FSM_TRAMA_VALIDA:
            /* Protege la trama ya validada hasta que srv_com_obtenerTramaRX() la consuma */
            return 1U;

        default:
            estado_fsm       = FSM_ESPERA_CABECERA;
            contador_timeout = 0U;
            rx_indice        = 0U;
            rx_n_datos       = 0U;
            return 0U;
    }
}

void srv_com_actualizarTimeout(void)
{
    /*
     * Solo se descuenta cuando la FSM esta en medio de una trama incompleta.
     * Ni el reposo (FSM_ESPERA_CABECERA) ni una trama ya cerrada (FSM_TRAMA_VALIDA)
     * deben expirar por timeout.
     */
    if ((estado_fsm != FSM_ESPERA_CABECERA) &&
        (estado_fsm != FSM_TRAMA_VALIDA) &&
        (contador_timeout > 0U))
    {
        contador_timeout--;
        if (contador_timeout == 0U)
        {
            if (err_timeout_rx < 255U)
            {
                err_timeout_rx++;
            }
            estado_fsm = FSM_ESPERA_CABECERA;
            rx_indice  = 0U;
            rx_n_datos = 0U;
        }
    }
}

uint8_t srv_com_obtenerTramaRX(TramaUART_t *trama_out)
{
    if ((estado_fsm == FSM_TRAMA_VALIDA) && (trama_out != 0))
    {
        *trama_out       = trama_rx;
        estado_fsm       = FSM_ESPERA_CABECERA;
        contador_timeout = 0U;
        rx_indice        = 0U;
        rx_n_datos       = 0U;
        return 1U;
    }

    return 0U;
}

/* -------------------------------------------------------------------------- */
/* API publica de codificacion y transmision de telemetria                    */
/* -------------------------------------------------------------------------- */

uint8_t srv_com_enviarRuido(NivelRuido_t nivel)
{
    uint8_t payload[1];

    payload[0] = (uint8_t)nivel;
    return srv_com_enviarTrama(CMD_RUIDO, payload, 1U);
}

uint8_t srv_com_enviarLuminosidad(uint16_t lux)
{
    uint8_t payload[2];

#if (PROTO_BIG_ENDIAN == 1)
    payload[0] = (uint8_t)(lux >> 8);
    payload[1] = (uint8_t)(lux & 0xFFU);
#else
    payload[0] = (uint8_t)(lux & 0xFFU);
    payload[1] = (uint8_t)(lux >> 8);
#endif

    return srv_com_enviarTrama(CMD_LUMINOSIDAD, payload, 2U);
}

uint8_t srv_com_enviarCO2(uint16_t ppm)
{
    uint8_t payload[2];

#if (PROTO_BIG_ENDIAN == 1)
    payload[0] = (uint8_t)(ppm >> 8);
    payload[1] = (uint8_t)(ppm & 0xFFU);
#else
    payload[0] = (uint8_t)(ppm & 0xFFU);
    payload[1] = (uint8_t)(ppm >> 8);
#endif

    return srv_com_enviarTrama(CMD_CO2, payload, 2U);
}

uint8_t srv_com_enviarHumedad(uint16_t humedad)
{
    uint8_t payload[2];

#if (PROTO_BIG_ENDIAN == 1)
    payload[0] = (uint8_t)(humedad >> 8);
    payload[1] = (uint8_t)(humedad & 0xFFU);
#else
    payload[0] = (uint8_t)(humedad & 0xFFU);
    payload[1] = (uint8_t)(humedad >> 8);
#endif

    return srv_com_enviarTrama(CMD_HUMEDAD, payload, 2U);
}

uint8_t srv_com_enviarTemperatura(uint8_t temp_c)
{
    uint8_t payload[1];

    payload[0] = temp_c;
    return srv_com_enviarTrama(CMD_TEMPERATURA, payload, 1U);
}
