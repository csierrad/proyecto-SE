/**
 * @file srv_persistencia.c
 * @brief Implementacion del servicio de persistencia diferida no bloqueante en EEPROM.
 * @layer Servicios (Capa 2)
 * @reqs ENC-30, AP-10, G-07
 *
 * Mapa de 8 bytes en EEPROM interna (direcciones 0x00..0x07):
 * - 0x00: MAGIC      (PERS_MAGIC = 0xA5 valido, PERS_MAGIC_INVALIDO = 0x00 invalido)
 * - 0x01: VERSION    (PERS_VERSION = 0x01)
 * - 0x02: ROJO       (0..255)
 * - 0x03: VERDE      (0..255)
 * - 0x04: AZUL       (0..255)
 * - 0x05: BRILLO     (0..LEDS_MAX_BRILLO = 31)
 * - 0x06: VENTILADOR (0..VENTILADOR_MAX_PCT = 100)
 * - 0x07: CHECKSUM   (XOR bit a bit de los bytes 0x01..0x06)
 *
 * Maquina de estados no bloqueante de 9 etapas (minimo desgaste):
 * - Etapa 0: espera guardado_pendiente; captura configuracion deseada y compara
 *            los 8 bytes frente a EEPROM. Si todos coinciden, no escribe nada.
 * - Etapa 1: invalida MAGIC escribiendo 0x00 en direccion 0 (si != 0x00).
 * - Etapas 2..8: recorre direcciones 1..7 buscando el siguiente byte distinto,
 *            inicia como maximo 1 escritura por llamada y avanza etapa; si no
 *            quedan bytes distintos, salta directamente a etapa 9.
 * - Etapa 9: revalida el bloque escribiendo MAGIC = 0xA5 en direccion 0 y
 *            retorna la FSM a etapa 0.
 */

#include <stdint.h>
#include "servicios/srv_persistencia.h"
#include "config/config_sistema.h"
#include "config/tipos_sistema.h"
#include "drivers/drv_eeprom.h"

/* -------------------------------------------------------------------------- */
/* Direcciones internas del bloque de persistencia en EEPROM                  */
/* -------------------------------------------------------------------------- */
#define PERS_DIR_MAGIC      0U
#define PERS_DIR_VERSION    1U
#define PERS_DIR_ROJO       2U
#define PERS_DIR_VERDE      3U
#define PERS_DIR_AZUL       4U
#define PERS_DIR_BRILLO     5U
#define PERS_DIR_VENTILADOR 6U
#define PERS_DIR_CHECK      7U
#define PERS_TAM_BLOQUE     8U

/* -------------------------------------------------------------------------- */
/* Estado interno encapsulado del servicio (acceso exclusivo desde main)      */
/* -------------------------------------------------------------------------- */

/** Configuracion mas reciente solicitada para guardar tras el debounce. */
static DatosLEDs_t cfg_pendiente;
static uint8_t     vel_pendiente;

/** Copia congelada del bloque de 8 bytes durante una escritura en curso. */
static uint8_t     objetivo[PERS_TAM_BLOQUE];

/** Contador regresivo de debounce en ticks de 10 ms (200 ticks = 2.0 s). */
static uint16_t    contador_retardo;

/** Bandera que indica que el debounce vencio y debe evaluarse el guardado. */
static uint8_t     guardado_pendiente;

/** Etapa actual de la FSM de escritura (0 = reposo, 1..9 = escritura activa). */
static uint8_t     etapa;

/** Bandera diagnostica interna de errores WRERR detectados en EEPROM. */
static uint8_t     diag_wrerr;

/**
 * @brief Calcula el checksum XOR de los campos VERSION..VENTILADOR (bytes 1..6).
 * @param bloque Puntero al arreglo de 8 bytes del bloque de persistencia.
 * @return Byte de checksum resultante.
 */
static uint8_t pers_calcular_checksum(const uint8_t *bloque)
{
    return (uint8_t)(bloque[PERS_DIR_VERSION]    ^
                     bloque[PERS_DIR_ROJO]       ^
                     bloque[PERS_DIR_VERDE]      ^
                     bloque[PERS_DIR_AZUL]       ^
                     bloque[PERS_DIR_BRILLO]     ^
                     bloque[PERS_DIR_VENTILADOR]);
}

uint8_t srv_persistencia_cargarConfiguracion(DatosLEDs_t *leds_out, uint8_t *vel_out)
{
    uint8_t buf[PERS_TAM_BLOQUE];
    uint8_t i;
    uint8_t es_valida;

    if ((leds_out == 0) || (vel_out == 0))
    {
        return 0U;
    }

    /* Reiniciar estado de la FSM y limpiar cualquier WRERR previo en arranque */
    etapa              = 0U;
    guardado_pendiente = 0U;
    contador_retardo   = 0U;
    diag_wrerr         = drv_eeprom_errorEscritura();
    (void)diag_wrerr;

    /* Leer secuencialmente las 8 posiciones del mapa EEPROM */
    for (i = 0U; i < PERS_TAM_BLOQUE; i++)
    {
        buf[i] = drv_eeprom_leerByte(i);
    }

    /* Validar cabecera, version, checksum XOR(1..6) y rangos fisicos */
    es_valida = (uint8_t)((buf[PERS_DIR_MAGIC]      == (uint8_t)PERS_MAGIC) &&
                          (buf[PERS_DIR_VERSION]    == (uint8_t)PERS_VERSION) &&
                          (buf[PERS_DIR_CHECK]      == pers_calcular_checksum(buf)) &&
                          (buf[PERS_DIR_BRILLO]     <= (uint8_t)LEDS_MAX_BRILLO) &&
                          (buf[PERS_DIR_VENTILADOR] <= (uint8_t)VENTILADOR_MAX_PCT));

    if (es_valida != 0U)
    {
        leds_out->rojo   = buf[PERS_DIR_ROJO];
        leds_out->verde  = buf[PERS_DIR_VERDE];
        leds_out->azul   = buf[PERS_DIR_AZUL];
        leds_out->brillo = buf[PERS_DIR_BRILLO];
        *vel_out         = buf[PERS_DIR_VENTILADOR];
    }
    else
    {
        /* EEPROM borrada (0xFF), escritura interrumpida (0x00) o corrupta */
        leds_out->rojo   = (uint8_t)PERS_DEF_ROJO;
        leds_out->verde  = (uint8_t)PERS_DEF_VERDE;
        leds_out->azul   = (uint8_t)PERS_DEF_AZUL;
        leds_out->brillo = (uint8_t)PERS_DEF_BRILLO;
        *vel_out         = (uint8_t)PERS_DEF_VENTILADOR;
    }

    /* Sincronizar la copia interna pendiente con el estado efectivo inicial */
    cfg_pendiente = *leds_out;
    vel_pendiente = *vel_out;

    return (es_valida != 0U) ? 1U : 0U;
}

void srv_persistencia_solicitarGuardado(const DatosLEDs_t *leds, uint8_t vel)
{
    uint8_t brillo_seguro;
    uint8_t vel_segura;

    if (leds == 0)
    {
        return;
    }

    /* Saturar parametros dentro de los limites validos antes de encolar */
    brillo_seguro = (leds->brillo > (uint8_t)LEDS_MAX_BRILLO)
                        ? (uint8_t)LEDS_MAX_BRILLO
                        : leds->brillo;
    vel_segura    = (vel > (uint8_t)VENTILADOR_MAX_PCT)
                        ? (uint8_t)VENTILADOR_MAX_PCT
                        : vel;

    cfg_pendiente.rojo   = leds->rojo;
    cfg_pendiente.verde  = leds->verde;
    cfg_pendiente.azul   = leds->azul;
    cfg_pendiente.brillo = brillo_seguro;
    vel_pendiente        = vel_segura;

    /*
     * Reiniciar el temporizador de debounce (2.0 s) y anular cualquier disparo
     * previo pendiente. NO se aborta una escritura ya iniciada (etapa 1..9)
     * para garantizar que un ciclo activo cierre siempre con MAGIC = 0xA5.
     */
#if (PERS_RETARDO_TICKS == 0U)
    contador_retardo   = 0U;
    guardado_pendiente = 1U;
#else
    contador_retardo   = (uint16_t)PERS_RETARDO_TICKS;
    guardado_pendiente = 0U;
#endif
}

void srv_persistencia_actualizarTemporizador(void)
{
    if (contador_retardo > 0U)
    {
        contador_retardo--;
        if (contador_retardo == 0U)
        {
            guardado_pendiente = 1U;
        }
    }
}

void srv_persistencia_procesarGuardado(void)
{
    uint8_t i;
    uint8_t addr;

    /* Operacion estrictamente no bloqueante: esperar a que WR == 0 */
    if (drv_eeprom_estaLista() == 0U)
    {
        return;
    }

    /* Registrar cualquier error WRERR del ciclo anterior sin bloquear la FSM */
    if (drv_eeprom_errorEscritura() != 0U)
    {
        diag_wrerr = 1U;
    }

    if (etapa == 0U)
    {
        if (guardado_pendiente == 0U)
        {
            return;
        }

        /* Consumir solicitud y congelar instantanea de 8 bytes a escribir */
        guardado_pendiente             = 0U;
        objetivo[PERS_DIR_MAGIC]       = (uint8_t)PERS_MAGIC;
        objetivo[PERS_DIR_VERSION]     = (uint8_t)PERS_VERSION;
        objetivo[PERS_DIR_ROJO]        = cfg_pendiente.rojo;
        objetivo[PERS_DIR_VERDE]       = cfg_pendiente.verde;
        objetivo[PERS_DIR_AZUL]        = cfg_pendiente.azul;
        objetivo[PERS_DIR_BRILLO]      = cfg_pendiente.brillo;
        objetivo[PERS_DIR_VENTILADOR]  = vel_pendiente;
        objetivo[PERS_DIR_CHECK]       = pers_calcular_checksum(objetivo);

        /* Evitar desgaste si los 8 bytes de la EEPROM ya coinciden */
        for (i = 0U; i < PERS_TAM_BLOQUE; i++)
        {
            if (drv_eeprom_leerByte(i) != objetivo[i])
            {
                etapa = 1U;
                return;
            }
        }
        return;
    }
    else if (etapa == 1U)
    {
        /*
         * Etapa 1: invalidar el bloque escribiendo MAGIC = 0x00 antes de alterar
         * los campos de datos, protegiendo ante cortes de alimentacion.
         */
        if (drv_eeprom_leerByte(PERS_DIR_MAGIC) != (uint8_t)PERS_MAGIC_INVALIDO)
        {
            if (drv_eeprom_escribirByte(PERS_DIR_MAGIC,
                                             (uint8_t)PERS_MAGIC_INVALIDO) != 0U)
            {
                etapa = 2U;
            }
        }
        else
        {
            etapa = 2U;
        }
    }
    else if ((etapa >= 2U) && (etapa <= 8U))
    {
        /*
         * Etapas 2..8 (direcciones 1..7): buscar el siguiente byte que difiera
         * respecto al contenido actual en EEPROM, iniciar como maximo 1 escritura
         * y avanzar etapa mas alla de la posicion escrita.
         */
        addr = (uint8_t)(etapa - 1U);
        while (addr <= PERS_DIR_CHECK)
        {
            if (drv_eeprom_leerByte(addr) != objetivo[addr])
            {
                if (drv_eeprom_escribirByte(addr, objetivo[addr]) != 0U)
                {
                    etapa = (uint8_t)(addr + 2U);
                }
                return;
            }
            addr++;
        }

        /* Ningun byte restante en 1..7 difiere: pasar a validacion final */
        etapa = 9U;
    }
    else if (etapa == 9U)
    {
        /*
         * Etapa 9: restaurar MAGIC = 0xA5 para validar atomicamente el bloque
         * completo y devolver la FSM a reposo (etapa 0).
         */
        if (drv_eeprom_leerByte(PERS_DIR_MAGIC) != (uint8_t)PERS_MAGIC)
        {
            if (drv_eeprom_escribirByte(PERS_DIR_MAGIC,
                                             (uint8_t)PERS_MAGIC) != 0U)
            {
                etapa = 0U;
            }
        }
        else
        {
            etapa = 0U;
        }
    }
    else
    {
        /* Salvaguarda defensiva ante estado fuera de rango */
        etapa = 0U;
    }
}
