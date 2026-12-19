# SMA-LAMP — Firmware de la Lámpara (PIC16F886)

Firmware en C (`-std=c99`, Microchip XC8 v3.10 / MPLAB X IDE v6.35) para el microcontrolador **PIC16F886** (cristal HS de **7,3728 MHz**, `Fcy = 1,8432 MHz`). Gestiona la monitorización ambiental (ruido, temperatura, humedad, luminosidad y CO₂ equivalente), el control de actuadores (ventilador PWM a 25 kHz y tira LED SK9822 por SPI software), la persistencia no bloqueante en EEPROM interna y la comunicación UART con `SMA-COMP`.

## Arquitectura en 3 capas

```text
SMA-LAMP/
├── lib/                                # Bibliotecas base adaptadas (Capa 1)
│   ├── i2c-v2.{h,c}                    # MSSP I2C maestro con timeout acotado (G-06)
│   └── spi-master-v1.{h,c}             # SPI maestro bit-banging adaptado a PCB (G-01)
├── include/                            # Cabeceras públicas por capa
│   ├── config/                         # Capa 0: parámetros (config_sistema.h) y tipos (tipos_sistema.h)
│   ├── drivers/                        # Capa 1: HAL (drv_adc, drv_eeprom, drv_i2c, drv_pwm, drv_spi_sw, drv_timer, drv_uart)
│   ├── servicios/                      # Capa 2: lógica de sensores, actuadores, protocolo y persistencia
│   │   ├── sensores/                   # srv_ruido, srv_temperatura, srv_humedad, srv_luminosidad, srv_co2
│   │   ├── actuadores/                 # srv_leds, srv_ventilador
│   │   ├── srv_comunicaciones.h        # FSM RX 7 estados + timeout 200 ms + codec TX completo
│   │   └── srv_persistencia.h          # Mapa EEPROM 8 B (0xA5+VER+XOR) + debounce 2 s no bloqueante
│   ├── control/                        # Capa 3: gestor_arranque.h, planificador.h
│   └── tests/                          # Arnés de pruebas unitarias/integración (pruebas_sistema.h)
├── src/                                # Implementaciones C espejando include/ + main.c (< 80 líneas)
├── tests/estimulos/                    # Estímulos UART para el simulador MPLAB X
│   ├── uart_rx_leds.txt                # Trama CMD_LEDS (0x05): AA 04 05 12 34 56 0F 00 00
│   ├── uart_rx_ventilador_25.txt       # Trama CMD_VENTILADOR (0x04) 25 %: AA 01 04 19 00 00
│   └── uart_rx_ventilador_50.txt       # Trama CMD_VENTILADOR (0x04) 50 %: AA 01 04 32 00 00
├── tests/host/                         # Banco de pruebas en PC (gcc): firmware real + hardware simulado
│   ├── mock/{xc.h,sim.h,sim.c}         # SFR simulados, EEPROM, ADC, bus I2C (VEML7700/iAQ-Core), tira SK9822
│   ├── test_firmware.c                 # 74 comprobaciones de requisitos ENC/MO/AC/PC/AP
│   └── pruebas.mk                      # make -C tests/host -f pruebas.mk  (no forma parte del proyecto MPLAB X)
└── nbproject/                          # Proyecto MPLAB X (UTF-8, 10 configuraciones)
```

## Mapa de pines verificado (`lampara-hw.kicad_pcb`)

| Pin PIC16F886 | Puerto | Señal PCB | Módulo / Periférico | Notas |
| :---: | :--- | :--- | :--- | :--- |
| 2 | `RA0/AN0` | `/AN0` | `drv_adc` / `srv_ruido` | Entrada analógica (`ANSEL<0>=1`) |
| 3 | `RA1/AN1` | `/AN1` | `drv_adc` / `srv_humedad` | Sensor HIH-4000 (`ANSEL<1>=1`) |
| 4 | `RA2/AN2` | `/AN2` | `drv_adc` / `srv_temperatura` | Sensor LM35 (`ANSEL<2>=1`) |
| 7 | `RA5` | *(Libre)* | `drv_spi_sw` (`SDI`) | Sin conectar: salida digital a `0` (`ANSEL<4>=0`, `TRISA5=0`) |
| 9, 10 | `RA7/RA6` | `OSC1/OSC2` | Reloj HS `7,3728 MHz` | `FOSC=HS`, `OSCCONbits.SCS=0` |
| 11 | `RC0` | `/SCK` | `drv_spi_sw` / `srv_leds` | Reloj SPI SK9822 (`T1OSCEN=0`, `TRISC0=0`) |
| 12 | `RC1` | `/SDO` | `drv_spi_sw` / `srv_leds` | Datos SPI SK9822 (`TRISC1=0`) |
| 13 | `RC2/CCP1` | `/CCP1` | `drv_pwm` / `srv_ventilador` | PWM `24,9 kHz` (`PR2=73`, Timer2 1:1) |
| 14 | `RC3/SCL` | `/SCL` | `drv_i2c` (MSSP `97 kHz`) | VEML7700 (`0x10`) e iAQ-Core (`0x5A`, solo lectura `0xB5`) |
| 15 | `RC4/SDA` | `/SDA` | `drv_i2c` (MSSP `97 kHz`) | `SSPADD=18`, `SMP=1`, timeout acotado |
| 17 | `RC6/TX` | `/TX` | `drv_uart` (EUSART) | `9600 8N1` (`BRGH=1, SPBRG=47`, error 0 %) |
| 18 | `RC7/RX` | `/RX` | `drv_uart` (EUSART) | Interrupción RX + detección `FERR`/`OERR` |
| 21 | `RB0` | *(Libre)* | Pin debug / WCET | Digital (`ANSELH=0x00`), usado en `TEST_BLINK`, `TEST_TIMER` y WCET |
| 5, 6, 16, 22–26 | `RA3`, `RA4`, `RC5`, `RB1..RB5` | *(Libres)* | `gestor_arranque` | Salidas digitales a `0` (evita entradas flotantes) |
| 27, 28 | `RB6`, `RB7` | `ICSPCLK/ICSPDAT` | PICkit | Se dejan como entradas |

## Configuraciones y compilación (MPLAB X / XC8 v3.10)

El proyecto (`nbproject/project.xml` y `nbproject/configurations.xml`) define **10 configuraciones** con `PIC16F886`, `XC8 v3.10`, `PIC16Fxxx_DFP 1.8.167`, `-O0`, `-mwarn=-3`, `-std=c99` e includes `include;lib`:

| Configuración MPLAB X | Macro definida | Propósito |
| :--- | :--- | :--- |
| `default` | *(ninguna)* | Firmware completo de producción (`gestor_arranque` + `planificador` 500 ticks) |
| `Test_Blink` | `-DTEST_BLINK` | `PB-04`: conmutación de `RB0` cada 500 ms (`1 Hz`) |
| `Test_Timer` | `-DTEST_TIMER` | `PU-01`: base de tiempos Timer1 de `10 ms` en `RB0` (`50 Hz`) |
| `Test_UART` | `-DTEST_UART` | `PU-02`: eco RX inmediato + trama periódica cada `1 s` |
| `Test_PWM` | `-DTEST_PWM` | `PU-03`: barrido `0 % → 25 % → 50 % → 75 % → 100 %` cada `3 s` |
| `Test_SPI` | `-DTEST_SPI` | `PU-04`: secuencia de color y brillo en tira SK9822 (`RC0`/`RC1`) |
| `Test_ADC` | `-DTEST_ADC` | `PU-05`: lectura cruda y convertida de `AN0..AN2` por UART cada `1 s` |
| `Test_I2C` | `-DTEST_I2C` | `PU-06`: sondeo `0x10` y `0x5A` (solo lectura `0xB5`) + lectura cada `1 s` |
| `Test_EEPROM` | `-DTEST_EEPROM` | `PU-07`: lectura inicial, escritura diferida y verificación en EEPROM |
| `Test_Protocol` | `-DTEST_PROTOCOL` | `PI-01`: FSM RX UART + timeout `200 ms` + actuadores reales |

### Compilación desde línea de comandos (`xc8-cc` / `make`)

- **Desde MPLAB X IDE**: seleccionar la configuración deseada en la barra de herramientas (`default` o `Test_*`) y pulsar **Clean and Build**.
- **Con `xc8-cc` directo** (ejemplo producción `default` hacia un directorio temporal):

```bash
/opt/microchip/xc8/v3.10/bin/xc8-cc -mcpu=16F886 -O0 -mwarn=-3 -std=c99 \
  -Iinclude -Ilib \
  -mdfp=/opt/microchip/mplabx/v6.35/packs/Microchip/PIC16Fxxx_DFP/1.8.167/xc8 \
  -o /tmp/sma_lamp.elf \
  $(find src lib -name '*.c' | sort)
```

Añadir `-DTEST_BLINK` (o cualquiera de las 9 macros `TEST_*`) para compilar una configuración de prueba aislada. Los estímulos de `tests/estimulos/` se cargan en el módulo UART1 IO del Simulador MPLAB X (`1,8432 MHz` `Fcy`).

## Parámetros a ajustar en laboratorio (`include/config/config_sistema.h`)

| Macro | Defecto | Uso |
| :--- | :--- | :--- |
| `UART_BAUDRATE` | `9600` | `9600` o `115200` según `SMA-COMP` (a `115200` el buffer RX pasa a 32 B) |
| `PROTO_MODO_LONGITUD` | `PROTO_LONG_SOLO_DATOS` | Qué cuenta el campo *Longitud* |
| `PROTO_BIG_ENDIAN` | `1` | Orden de bytes de los campos de 2 bytes |
| `PROTO_HUMEDAD_DECIMAS` | `0` | Humedad en `%` entero o en décimas |
| `PROTO_CO2_WARMUP_MODO` | `PROTO_CO2_ENVIAR_CENTINELA` | `ENC-20`: durante el calentamiento del iAQ-Core se envía `0x02` con `0xFFFF` |
| `PROTO_VALIDAR_RANGOS` | `PROTO_RANGO_RECHAZAR` | Rechazar o saturar ventilador > 100 / brillo > 31 |
| `LEDS_NUM` | `8U` | Número real de LEDs de la tira |
| `TEMP_GANANCIA_CA_X10` | `10U` | Ganancia (×10) del CA sobre el LM35 (10 = sin amplificar) |
| `VEML7700_CORRECCION_NO_LINEAL` | `1` | Corrección polinómica Vishay del VEML7700 |
| `PLANIF_TICK_INICIAL` | `400U` | Primera ronda de sensores lentos a los ~0,9 s del arranque |

## Banco de pruebas en PC (sin placa)

```bash
make -C tests/host -f pruebas.mk          # compila el firmware real con gcc, ejecuta las pruebas y compila las 9 configuraciones TEST_*
make -C tests/host -f pruebas.mk run CFLAGS_EXTRA="-DUART_BAUDRATE=115200"   # misma batería con otra configuración
```

Simula Timer1 (10 ms), EUSART, ADC, EEPROM con ciclo de escritura y cortes de alimentación, el bus I²C con VEML7700 e iAQ-Core (detecta cualquier escritura `0xB4`) y la tira SK9822. No sustituye a las pruebas en placa (`pruebas/plan-pruebas.md`), pero valida la lógica antes de ir al laboratorio.

## Documentación de referencia

- [Arquitectura Software (`../arquitectura-sw.md`)](../arquitectura-sw.md)
- [Plan de Pruebas (`../pruebas/plan-pruebas.md`)](../pruebas/plan-pruebas.md)
- [Plan de Transformación y Desarrollo SW (`../plan-desarrollo-sw.md`)](../plan-desarrollo-sw.md)
