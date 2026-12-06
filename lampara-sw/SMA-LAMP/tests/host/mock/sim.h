/**
 * @file sim.h
 * @brief Modelo de hardware simulado (MCU + sensores + tira LED) para pruebas en host.
 * @layer Verificacion en host (no forma parte del firmware)
 */
#ifndef SIM_H
#define SIM_H

#include <stdint.h>

/* ---------------- Tiempo simulado ---------------- */
extern uint32_t sim_ticks;              /**< Ticks de 10 ms transcurridos */

/* ---------------- ADC ---------------- */
extern uint16_t sim_adc_valor[16];      /**< Valor que devolvera cada canal ANx */

/* ---------------- EEPROM ---------------- */
extern uint8_t  sim_eeprom[256];
extern uint32_t sim_eeprom_escrituras;  /**< Numero total de bytes escritos */
extern uint8_t  sim_eeprom_sin_secuencia; /**< 1 si se detecto WR sin WREN */

/* ---------------- UART ---------------- */
extern uint8_t  sim_tx[65536];
extern uint32_t sim_tx_n;

/* ---------------- SPI (tira SK9822) ---------------- */
extern uint8_t  sim_spi[4096];
extern uint32_t sim_spi_n;

/* ---------------- I2C ---------------- */
extern uint8_t  sim_veml_presente;      /**< 1 = VEML7700 responde ACK */
extern uint8_t  sim_veml_conf_escrita;  /**< 1 = se escribio ALS_CONF_0 */
extern uint16_t sim_veml_conf;          /**< Valor de ALS_CONF_0 (defecto 0x0001: apagado) */
extern uint16_t sim_veml_cuentas;       /**< Cuentas ALS devueltas si encendido */
extern uint8_t  sim_iaq_presente;
extern uint16_t sim_iaq_ppm;
extern uint8_t  sim_iaq_status;
extern uint8_t  sim_i2c_error_b4;       /**< 1 si alguien escribio 0xB4 en el bus */
extern uint8_t  sim_i2c_forzar_timeout; /**< n > 0: las proximas n operaciones dan timeout */
extern uint32_t sim_i2c_recuperaciones; /**< Llamadas observadas a recuperacion de bus */

void sim_reset_hw(void);

#endif /* SIM_H */
