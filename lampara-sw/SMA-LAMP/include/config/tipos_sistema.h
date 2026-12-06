/**
 * @file tipos_sistema.h
 * @brief Definiciones de tipos comunes alineadas con el modelo SysML y los servicios.
 * @layer Configuracion (Capa 0)
 * @reqs PC-10, PC-20, PC-30, PC-40, MO-10, MO-30, MO-40, AC-10, AC-29
 */

#ifndef TIPOS_SISTEMA_H
#define TIPOS_SISTEMA_H

#include <stdint.h>

/**
 * @brief Codigos de comando del protocolo UART SMA-LAMP <-> SMA-COMP.
 */
typedef enum
{
    CMD_RUIDO       = 0x00, /**< Telemetria: nivel de ruido (1 byte) */
    CMD_LUMINOSIDAD = 0x01, /**< Telemetria: luminosidad en lux (2 bytes) */
    CMD_CO2         = 0x02, /**< Telemetria: concentracion CO2 en ppm (2 bytes) */
    CMD_HUMEDAD     = 0x03, /**< Telemetria: humedad relativa (2 bytes) */
    CMD_VENTILADOR  = 0x04, /**< Orden: velocidad del ventilador 0..100 % (1 byte) */
    CMD_LEDS        = 0x05, /**< Orden: color RGB y brillo LEDs SK9822 (4 bytes) */
    CMD_TEMPERATURA = 0x06  /**< Telemetria: temperatura en grados C (1 byte) */
} CodigoComando_t;

/**
 * @brief Clasificacion discreta del nivel de ruido ambiental (ventana de 1 s).
 */
typedef enum
{
    RUIDO_BAJO       = 0,   /**< Pico <= 400 cuentas ADC */
    RUIDO_INTERMEDIO = 1,   /**< Pico en 401..900 cuentas ADC */
    RUIDO_ALTO       = 2    /**< Pico > 900 cuentas ADC */
} NivelRuido_t;

/**
 * @brief Estado de color RGB y brillo global de los LEDs SK9822.
 */
typedef struct
{
    uint8_t rojo;           /**< Componente roja (0..255) */
    uint8_t verde;          /**< Componente verde (0..255) */
    uint8_t azul;           /**< Componente azul (0..255) */
    uint8_t brillo;         /**< Brillo global de 5 bits (0..31) */
} DatosLEDs_t;

/**
 * @brief Estructura de una trama decodificada del protocolo UART.
 */
typedef struct
{
    uint8_t         cabecera;   /**< Byte de cabecera (0xAA) */
    uint8_t         longitud;   /**< Longitud declarada de trama/datos */
    CodigoComando_t comando;    /**< Codigo de comando recibido */
    uint8_t         datos[4];   /**< Carga util (hasta 4 bytes) */
    uint16_t        crc;        /**< Campo CRC de 16 bits (0x0000) */
} TramaUART_t;

/**
 * @brief Estado operativo de la lectura del sensor iAQ-Core (CO2).
 */
typedef enum
{
    CO2_SIN_LEER    = 0,    /**< Aun no se ha realizado lectura */
    CO2_DISPONIBLE  = 1,    /**< Medida valida (status 0x00) */
    CO2_CALENTANDO  = 2,    /**< Sensor en fase RUNIN / calentamiento (status 0x10) */
    CO2_OCUPADO     = 3,    /**< Sensor ocupado actualizando medida (status 0x01) */
    CO2_ERROR       = 4,    /**< Error interno reportado por el sensor (status 0x80) */
    CO2_NO_RESPONDE = 5     /**< NACK o timeout en bus I2C */
} EstadoCO2_t;

/**
 * @brief Estados de la maquina de estados finita (FSM) de recepcion UART.
 */
typedef enum
{
    FSM_ESPERA_CABECERA  = 0, /**< Esperando byte de sincronizacion 0xAA */
    FSM_ESPERA_LONGITUD  = 1, /**< Esperando byte de longitud */
    FSM_ESPERA_COMANDO   = 2, /**< Esperando codigo de comando */
    FSM_RECIBIENDO_DATOS = 3, /**< Recibiendo bytes de datos (0..4) */
    FSM_ESPERA_CRC_1     = 4, /**< Esperando primer byte de CRC */
    FSM_ESPERA_CRC_2     = 5, /**< Esperando segundo byte de CRC */
    FSM_TRAMA_VALIDA     = 6  /**< Trama completa y validada lista para consumir */
} EstadoFSMProtocolo_t;

#endif /* TIPOS_SISTEMA_H */
