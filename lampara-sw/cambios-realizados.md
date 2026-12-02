# Registro de Cambios y Validación — Firmware SMA-LAMP (`PIC16F886`)

**Entregable:** R4 — Documento resumen de cambios respecto al código original  
**Componente:** `lampara-sw/SMA-LAMP/` (Microchip `PIC16F886`, XC8 v3.10, MPLAB X v6.35)  
**Plan ejecutado:** [plan-desarrollo-sw.md](./plan-desarrollo-sw.md) (Fases 0 a 5, brechas `G-01` a `G-09`)  
**Documentos de referencia preservados:** [enunciado-v-0-4.md](../enunciado/enunciado-v-0-4.md), [requisitos-v-0-4.md](../enunciado/requisitos-v-0-4.md), [arquitectura-sw.md](./arquitectura-sw.md), [plan-pruebas.md](./plan-pruebas.md), [lampara-design.uml](../lampara-design/lampara-design.uml) y diseño físico [lampara-hw.kicad_pcb](../lampara-hw/lampara-hw.kicad_pcb).

---

## 1. Resumen ejecutivo y arquitectura en 3 capas

El firmware de `lampara-sw/SMA-LAMP/` ha sido reestructurado íntegramente desde una arquitectura plana acoplada por variables globales hacia una **arquitectura modular en 3 capas** (más una capa transversal de configuración y un arnés de pruebas compilable condicionalmente), manteniendo compatibilidad estricta con el compilador **Microchip XC8 v3.10 (`-std=c99`, `-O0`)** y las restricciones de pila (`8` niveles hardware) y memoria (`8192` palabras Flash, `368` bytes RAM, `256` bytes EEPROM) del **PIC16F886** a `20 MHz` (`Fcy = 5 MHz`).

### Organización final en `lampara-sw/SMA-LAMP/`

```text
lampara-sw/SMA-LAMP/
├── Makefile                            # Makefile raíz generado por MPLAB X
├── README.md                           # Guía de arquitectura, pines, configuraciones y compilación
├── nbproject/                          # Proyecto MPLAB X (UTF-8, 10 configuraciones)
│   ├── project.xml
│   ├── configurations.xml
│   ├── Makefile-impl.mk
│   ├── Makefile-variables.mk
│   ├── Makefile-default.mk
│   └── Makefile-Test_{Blink,Timer,UART,PWM,SPI,ADC,I2C,EEPROM,Protocol}.mk
├── lib/                                # Capa 1 (bibliotecas base adaptadas)
│   ├── i2c-v2.{h,c}                    # MSSP I2C maestro con timeout acotado (G-06)
│   └── spi-master-v1.{h,c}             # SPI SW bit-banging adaptado a PCB RC0/RC1/RA5 (G-01)
├── include/                            # Cabeceras organizadas por capa (21 .h)
│   ├── config/                         # Capa 0: config_sistema.h, tipos_sistema.h
│   ├── drivers/                        # Capa 1 HAL: drv_{adc,eeprom,i2c,pwm,spi_sw,timer,uart}.h
│   ├── servicios/                      # Capa 2 Servicios:
│   │   ├── actuadores/                 #   srv_leds.h, srv_ventilador.h
│   │   ├── sensores/                   #   srv_{co2,humedad,luminosidad,ruido,temperatura}.h
│   │   ├── srv_comunicaciones.h
│   │   └── srv_persistencia.h
│   ├── control/                        # Capa 3 Control: gestor_arranque.h, planificador.h
│   └── tests/                          # Verificación: pruebas_sistema.h
├── src/                                # Implementaciones C espejando include/ (20 .c)
│   ├── main.c                          # Config bits, ISR única y despacho producción/tests (76 líneas)
│   ├── drivers/                        # drv_{adc,eeprom,i2c,pwm,spi_sw,timer,uart}.c
│   ├── servicios/
│   │   ├── actuadores/                 # srv_{leds,ventilador}.c
│   │   ├── sensores/                   # srv_{co2,humedad,luminosidad,ruido,temperatura}.c
│   │   ├── srv_comunicaciones.c
│   │   └── srv_persistencia.c
│   ├── control/                        # gestor_arranque.c, planificador.c
│   └── tests/                          # pruebas_sistema.c (9 modos -DTEST_*, 0 B en default)
└── tests/
    └── estimulos/                      # Estímulos UART para simulador MPLAB X
        ├── uart_rx_leds.txt
        ├── uart_rx_ventilador_25.txt
        └── uart_rx_ventilador_50.txt
```

* **Total de ficheros fuente C/H en `SMA-LAMP/`**: **45 ficheros** (`23` cabeceras `.h` y `22` fuentes `.c` entre `include/`, `src/` y `lib/`), todos con cabecera Doxygen (`@file`, `@brief`, `@layer`, `@reqs`), documentación de API pública y comentarios internos de registros, fórmulas físicas enteras, máquinas de estado y secciones críticas.
* **Estado de compilación en producción (`default`)**: verificado directamente con `/opt/microchip/xc8/v3.10/bin/xc8-cc` (`-mcpu=16F886 -O0 -mwarn=-3 -std=c99`), código de salida **`0`**, **`0` errores**, **`0` warnings ajenos a `(520)`**, **`4759 / 8192` palabras Flash (`58,1 %`)** y **`223 / 368` bytes RAM (`60,6 %`)**.

---

## 2. Inventario completo de cambios respecto al código original

El inventario compara el estado inicial del repositorio (`HEAD: 2185943`) frente al estado final tras completar las Fases 0–5 del plan.

### 2.1. Rescate de documentación técnica

| Origen anterior (`HEAD`) | Destino actual | Motivo |
| :--- | :--- | :--- |
| `lampara-sw/SMA-LAMP/docs/datasheets/PIC16F88X.pdf` | `hojas-tecnicas/Microcontroller - PIC16F88X.pdf` | Único datasheet que faltaba en `hojas-tecnicas/` antes de eliminar `SMA-LAMP/docs/` (`G-09`). |

### 2.2. Ficheros y carpetas eliminados

1. **Metadatos, instrucciones obsoletas y estímulos sueltos en raíz de `SMA-LAMP/`**:
   * `lampara-sw/SMA-LAMP/.gitignore` (reglas fusionadas en el único `.gitignore` de la raíz del proyecto).
   * `lampara-sw/SMA-LAMP/.gitattributes` (innecesario tras suprimir copias binarias internas).
   * `lampara-sw/SMA-LAMP/CLAUDE.md` (instrucciones heredadas que prohibían reestructurar y corregir pines en `lib/`).
   * `lampara-sw/SMA-LAMP/uart_leds.txt` y `lampara-sw/SMA-LAMP/uart_ventilador.txt` (estímulos sueltos obsoletos).
2. **Documentación duplicada o contradictoria y evidencias de compilaciones antiguas**:
   * `lampara-sw/SMA-LAMP/docs/` completa (`25` ficheros): `SMA-LAMP_Memoria_de_validacion_R1.pdf`, `adc-ruido.md`, `analisis-requisitos.md`, `decisiones-diseno.md`, `diseno-temporal.md`, `enunciado-v-0-4.pdf`, `requisitos-v-0-4.pdf`, `i2c-sensores.md`, `leds-sk9822.md`, `mapa-pines.md`, `persistencia-eeprom.md`, `protocolo-uart.md`, `sensores-analogicos.md`, `validacion-simulacion.md`, `ventilador-pwm.md` y los `10` PDFs duplicados de `docs/datasheets/` (`51795b.pdf`, `APA102.pdf`, `HIH-4000-series.pdf`, `LM35-texas-instruments.pdf`, `TTL-232R-RPi.pdf`, `VEML7700.pdf`, `alt+sk9822+datasheet+P2350B.pdf`, `designingveml7700.pdf`, `iAQ-Core.pdf`, `uA78xx.pdf`).
   * `lampara-sw/SMA-LAMP/evidencias/` completa (`7` ficheros bajo `evidencias/simulacion-2026-11-27/`: `PROCEDENCIA.md`, `build-final/ProyectoFinal.production.{hex,map,mum}`, `pre-limpieza-cosmetica/{iaq_core,main,ruido}.c`).
   * Carpetas generadas o locales eliminadas/no presentes en el árbol limpio: `lampara-sw/SMA-LAMP/debug/`, `lampara-sw/SMA-LAMP/build/`, `lampara-sw/SMA-LAMP/dist/`, `lampara-sw/SMA-LAMP/nbproject/Makefile-local-*.mk`.
3. **Antiguos ficheros fuente planos migrados a la arquitectura en 3 capas (`28` ficheros eliminados tras verificar cero referencias)**:
   * **Cabeceras planas eliminadas (`14`)**: `include/{adc,eeprom,humedad,i2c_bus,iaq_core,leds,persistencia,protocolo,ruido,temperatura,timer,uart,veml7700,ventilador}.h`.
   * **Fuentes planos eliminados (`14`)**: `src/{adc,eeprom,humedad,i2c_bus,iaq_core,leds,persistencia,protocolo,ruido,temperatura,timer,uart,veml7700,ventilador}.c`.

### 2.3. Ficheros movidos, adaptados o actualizados

| Fichero(s) | Cambio realizado |
| :--- | :--- |
| `.gitignore` (raíz) | Fusiona reglas de exclusión de MPLAB X (`build/`, `dist/`, `debug/`, `nbproject/private/`, `nbproject/Makefile-local-*.mk`, `nbproject/Makefile-genesis.properties`, `*.log`, `*.lck`, `.vscode/`, `Thumbs.db`, `Desktop.ini`) junto con `.metadata` y `lampara-hw/.history/`. |
| `lib/spi-master-v1.{h,c}` | **Corrección crítica `G-01`**: `spi_clk` cambia de `RC5` a `PORTCbits.RC0` (pin 11 `/SCK`), `spi_dat_out` cambia de `RC0` a `PORTCbits.RC1` (pin 12 `/SDO`), `spi_dat_in` se mantiene en `PORTAbits.RA5` (pin 7 libre). Se añade cast explícito `(char)(answer << 1)` para eliminar warnings en XC8 `-mwarn=-3` y cabecera Doxygen completa. |
| `lib/i2c-v2.{h,c}` | **Corrección `G-06`**: añade timeout acotado por `I2C_TIMEOUT_CICLOS` (`5000U`) controlado por `I2C_TIMEOUT_HABILITADO` en `wait_MSSP()`, indicador enclavado `i2c_timeout_flag` y API `i2c_hubo_timeout()` / `i2c_limpiar_timeout()`. Cabeceras Doxygen completas. |
| `tests/estimulos/uart_rx_*.txt` | Movidos desde `SMA-LAMP/test/` a `SMA-LAMP/tests/estimulos/` y actualizados para coincidir con `PROTO_LONG_SOLO_DATOS`: `uart_rx_leds.txt` (`AA 04 05 12 34 56 0F 00 00`), `uart_rx_ventilador_25.txt` (`AA 01 04 19 00 00`) y `uart_rx_ventilador_50.txt` (`AA 01 04 32 00 00`). |
| `nbproject/project.xml` | Codificación cambiada de `ISO-8859-1` a `UTF-8` y `<confList>` actualizada con las 10 configuraciones (`default` + 9 `Test_*`). |
| `nbproject/configurations.xml` | Carpetas lógicas reorganizadas por capas (`config`, `drivers`, `servicios/{actuadores,sensores}`, `control`, `tests`, `lib`) con correspondencia 1:1 exacta (`23` `.h`, `22` `.c`); `PIC16F886`, XC8 v3.10, DFP `1.8.167`, `extra-include-directories="include;lib"`, `-O0`, `-mwarn=-3`, `-std=c99`, y 10 configuraciones (`define-macros` específico en cada `Test_*`). |
| `nbproject/Makefile-*.mk` | Regenerados mediante `prjMakefilesGenerator.sh` (`Makefile-impl.mk`, `Makefile-variables.mk`, `Makefile-default.mk` y 9 `Makefile-Test_*.mk` nuevos). |
| `lampara-sw/SMA-LAMP/README.md` | Reescrito para documentar la arquitectura en 3 capas, mapa de pines PCB, 10 configuraciones, compilación por CLI con `xc8-cc` y estímulos. |
| `lampara-sw/SMA-LAMP/src/main.c` | Reescrito íntegramente (`186` líneas → `76` líneas): 12 `#pragma config`, ISR única (`TMR1IF`, `RCIF`, `TXIE && TXIF`) y conmutación en tiempo de compilación entre `prueba_ejecutar()` y producción (`gestor_arranque_inicializar()` + `while(1) { planificador_ejecutar(); }`). |

### 2.4. Ficheros nuevos creados por capa

| Capa | Ficheros `.h` creados (`include/`) | Ficheros `.c` creados (`src/`) | Función principal |
| :--- | :--- | :--- | :--- |
| **Capa 0 — Config** | `config/config_sistema.h`<br>`config/tipos_sistema.h` | — | Parámetros centralizados (§5 del plan) y tipos SysML (`CodigoComando_t`, `NivelRuido_t`, `DatosLEDs_t`, `TramaUART_t`, `EstadoCO2_t`, `EstadoFSMProtocolo_t`). |
| **Capa 1 — Drivers HAL** | `drivers/drv_adc.h`<br>`drivers/drv_eeprom.h`<br>`drivers/drv_i2c.h`<br>`drivers/drv_pwm.h`<br>`drivers/drv_spi_sw.h`<br>`drivers/drv_timer.h`<br>`drivers/drv_uart.h` | `drivers/drv_adc.c`<br>`drivers/drv_eeprom.c`<br>`drivers/drv_i2c.c`<br>`drivers/drv_pwm.c`<br>`drivers/drv_spi_sw.c`<br>`drivers/drv_timer.c`<br>`drivers/drv_uart.c` | Encapsulación exclusiva de registros SFR del PIC16F886: ADC 10 bits, EEPROM AN576 no bloqueante, I2C MSSP 100 kHz con recuperación, PWM 25 kHz, SPI SW sobre `lib/`, Timer1 10 ms atómico y EUSART ISR RX/TX con `FERR`/`OERR`. |
| **Capa 2 — Sensores** | `servicios/sensores/srv_co2.h`<br>`servicios/sensores/srv_humedad.h`<br>`servicios/sensores/srv_luminosidad.h`<br>`servicios/sensores/srv_ruido.h`<br>`servicios/sensores/srv_temperatura.h` | `servicios/sensores/srv_co2.c`<br>`servicios/sensores/srv_humedad.c`<br>`servicios/sensores/srv_luminosidad.c`<br>`servicios/sensores/srv_ruido.c`<br>`servicios/sensores/srv_temperatura.c` | Conversión física en aritmética entera y lectura encapsulada: `AN0` ruido (pico 1 s), `AN2` LM35 (°C), `AN1` HIH-4000 (compensación térmica), VEML7700 (`0x10`), iAQ-Core (`0x5A` solo lectura `0xB5`). |
| **Capa 2 — Actuadores** | `servicios/actuadores/srv_leds.h`<br>`servicios/actuadores/srv_ventilador.h` | `servicios/actuadores/srv_leds.c`<br>`servicios/actuadores/srv_ventilador.c` | Control de tira SK9822 (`RGB -> BGR`, brillo `0..31`) y ventilador (`0..100 %` a `25 kHz`). |
| **Capa 2 — Com. / Pers.** | `servicios/srv_comunicaciones.h`<br>`servicios/srv_persistencia.h` | `servicios/srv_comunicaciones.c`<br>`servicios/srv_persistencia.c` | FSM RX de 7 estados con timeout `200 ms`, codec TX atómico (`0x00..0x03`, `0x06`) y persistencia EEPROM diferenciada (8 B, debounce `2 s`, 9 etapas). |
| **Capa 3 — Control** | `control/gestor_arranque.h`<br>`control/planificador.h` | `control/gestor_arranque.c`<br>`control/planificador.c` | Secuencia determinista de arranque en 7 pasos y planificador híbrido cooperativo `[0..499]` ticks. |
| **Verificación** | `tests/pruebas_sistema.h` | `tests/pruebas_sistema.c` | Arnés condicional de las 9 pruebas `-DTEST_*` (`PB-04`, `PU-01..PU-07`, `PI-01`), con guarda de exclusión mutua y `0` B en `default`. |

---

## 3. Brechas resueltas (`G-01` a `G-09`), correspondencia PCB y parámetros por defecto

### 3.1. Resolución técnica de brechas `G-01` a `G-09`

| ID | Problema original | Solución implementada y archivos clave |
| :---: | :--- | :--- |
| **G-01** | `lib/spi-master-v1.h` usaba `RC5`/`RC0`, incompatible con la PCB real `lampara-hw.kicad_pcb` (`RC5` sin conectar). | `lib/spi-master-v1.h` reasigna `spi_clk = PORTCbits.RC0` (pin 11 `/SCK`), `spi_dat_out = PORTCbits.RC1` (pin 12 `/SDO`), `spi_dat_in = PORTAbits.RA5` (pin 7 libre). `drv_spi_sw_init()` fija `TRISC0=0`, `TRISC1=0`, `TRISA5=1` y `drv_timer_init()` fija `T1OSCEN=0` para liberar `RC0/RC1`. |
| **G-02** | Estructura plana acoplada por globales; `main.c` concentraba arranque, planificador y acceso hardware. | Separación estricta en 3 capas (`drivers/`, `servicios/`, `control/`) con estado encapsulado (`static`) y `main.c` de `76` líneas. |
| **G-03** | `timer.c` usaba bandera booleana y `main.c` leía los 4 sensores lentos juntos en un mismo tick de `5 s`. | `drv_timer` acumula `volatile uint8_t ticks_pendientes` (saturado a `255` + `err_desborde`) consumido atómicamente con sección crítica AN576 (`GIE=0` verificado). `planificador` usa superciclo `[0..499]` escalonando `TICK_TEMP=490`, `TICK_HUM=491`, `TICK_LUZ=492`, `TICK_CO2=493` y cierre de ruido en `% 100 == 99`. |
| **G-04** | FSM UART RX sin timeout ante desconexión de `SMA-COMP` o tramas truncadas. | `srv_comunicaciones` reinicia la FSM a `FSM_ESPERA_CABECERA` tras `PROTO_TIMEOUT_RX_TICKS = 20` (`200 ms`) mediante `srv_com_actualizar_timeout()` e implementa resincronización inmediata ante `0xAA` inesperado. |
| **G-05** | Faltaban tramas TX de sensores (`0x01`, `0x02`, `0x03`) y gestión de `FERR`/rangos configurable. | Implementadas las 5 tramas de telemetría (`0x00`, `0x01`, `0x02`, `0x03`, `0x06`) con comprobación atómica en `drv_uart_encolar_bloque()`, chequeo de `RCSTAbits.FERR` **antes** de leer `RCREG`, recuperación de `OERR` y políticas en `config_sistema.h`. |
| **G-06** | `wait_MSSP()` en `lib/i2c-v2.c` podía bloquear indefinidamente el bucle principal ante fallo físico del bus I2C. | `wait_MSSP()` acota la espera a `I2C_TIMEOUT_CICLOS` (`5000U`) si `I2C_TIMEOUT_HABILITADO == 1`; ante timeout, `drv_i2c_recuperar_bus()` reinicia el módulo MSSP (`SSPEN=0; SSPCON2=0; SSPEN=1; SSPIF=0`) y los servicios preservan su última lectura válida. |
| **G-07** | Persistencia EEPROM con retardo `1 s`, globales expuestas y sin guardado inicial en primer encendido. | `srv_persistencia` encapsula el mapa de 8 bytes (`0xA5/0x01/XOR`), la FSM no bloqueante de 9 etapas y el retardo parametrizado (`PERS_RETARDO_TICKS = 200`, `2 s`). `gestor_arranque` solicita el guardado diferido de valores por defecto si `srv_persistencia_cargar() == 0`. |
| **G-08** | Ausencia de arnés de pruebas `-DTEST_*` e instrumentación WCET (`PI-02`). | `include/tests/pruebas_sistema.h` y `src/tests/pruebas_sistema.c` implementan las 9 configuraciones `-DTEST_*` con `0` bytes de coste en `default`; `DEBUG_WCET_HABILITADO` permite medir WCET del planificador sobre `RB0`. |
| **G-09** | Ficheros duplicados, `.gitignore` doble, `CLAUDE.md` contradictorio, `PIC16F88X.pdf` fuera de `hojas-tecnicas/`. | Limpieza completa del árbol, rescate de `PIC16F88X.pdf`, `.gitignore` unificado en raíz y proyecto MPLAB X actualizado a 10 configuraciones en UTF-8. |

### 3.2. Correspondencia verificada de pines (`lampara-hw.kicad_sch` / `lampara-hw.kicad_pcb`)

| Pin PIC16F886 | Puerto | Señal PCB | Módulo firmware | Configuración verificada |
| :---: | :--- | :--- | :--- | :--- |
| 1 | `RE3/MCLR` | `MCLR` | ICSP | `#pragma config MCLRE = ON` |
| 2 | `RA0/AN0` | `AN0` | `drv_adc` / `srv_ruido` | `TRISA0 = 1`, `ANSEL<0> = 1` |
| 3 | `RA1/AN1` | `AN1` | `drv_adc` / `srv_humedad` | `TRISA1 = 1`, `ANSEL<1> = 1` |
| 4 | `RA2/AN2` | `AN2` | `drv_adc` / `srv_temperatura` | `TRISA2 = 1`, `ANSEL<2> = 1`, `C1ON=0`, `C2ON=0`, `VREN=0` |
| 7 | `RA5/AN4` | *(Libre)* | `drv_spi_sw` (`spi_dat_in`) | `TRISA5 = 1`, `ANSEL<4> = 0` (entrada digital sin uso) |
| 8, 19 | `VSS` | `GND` | Masa | — |
| 9, 10 | `RA7/RA6` | `OSC1/OSC2` | Reloj HS `20 MHz` | `#pragma config FOSC = HS`, `OSCCONbits.SCS = 0` |
| **11** | **`RC0`** | **`SCK`** | `drv_spi_sw` / `srv_leds` | `TRISC0 = 0`, `T1OSCEN = 0` |
| **12** | **`RC1`** | **`SDO`** | `drv_spi_sw` / `srv_leds` | `TRISC1 = 0` |
| 13 | `RC2/CCP1` | `CCP1` | `drv_pwm` / `srv_ventilador` | `TRISC2 = 0` (tras espera de ciclo), `PR2 = 199`, `T2CON = 0x04` (`25 kHz`) |
| 14 | `RC3/SCL` | `SCL` | `drv_i2c` (MSSP `100 kHz`) | `TRISC3 = 1`, `SSPADD = 49` (`SMP = 1`) |
| 15 | `RC4/SDA` | `SDA` | `drv_i2c` (MSSP `100 kHz`) | `TRISC4 = 1`, `SSPCON = 0x28` |
| 17 | `RC6/TX` | `TX` | `drv_uart` (EUSART) | `9600 8N1` (`BRGH=1`, `BRG16=0`, `SPBRG=129`) |
| 18 | `RC7/RX` | `RX` | `drv_uart` (EUSART) | `CREN = 1`, `RCIE = 1` |
| 20 | `VDD` | `VDD` (`+5V`) | Alimentación | — |
| 21 | `RB0` | *(Libre)* | Debug / WCET / Tests | `ANSELH = 0x00` (digital), usado en `TEST_BLINK`, `TEST_TIMER` y `DEBUG_WCET_HABILITADO=1` |
| 27, 28 | `RB6/RB7` | `ICSPCLK/ICSPDAT` | ICSP (PICkit) | `#pragma config LVP = OFF` |

### 3.3. Regla crítica de solo lectura para `iAQ-Core` (`0xB5`)

El sensor **iAQ-Core** (dirección de 7 bits `0x5A`) exige direccionamiento **exclusivamente en lectura (`0xB5`)**. Una verificación estática completa confirma **cero transacciones o constantes de escritura `0xB4` ejecutables** en todo el código:
* `src/servicios/sensores/srv_co2.c`: define `IAQ_CORE_ADDR_LECTURA = 0xB5U` y ejecuta únicamente `START | 0xB5 | MSB(ACK) | LSB(ACK) | STATUS(NACK) | STOP`.
* `src/drivers/drv_i2c.c`: `drv_i2c_sondear_direccion(0x5AU)` aplica caso especial obligatorio usando `(0x5A << 1) | 0x01 = 0xB5` seguido de lectura de 1 byte con NACK y STOP. Las únicas apariciones de la cadena `0xB4` en el repositorio corresponden a comentarios de advertencia en `include/drivers/drv_i2c.h:77` y `src/drivers/drv_i2c.c:133-134`.

### 3.4. Parámetros por defecto en `include/config/config_sistema.h` (§5 del plan)

| Macro | Valor por defecto | Significado / Opciones |
| :--- | :--- | :--- |
| `_XTAL_FREQ` | `20000000UL` | Cristal externo HS `20 MHz` (`Fcy = 5 MHz`) |
| `UART_BAUDRATE` | `9600` | `9600` (`BRGH=1, SPBRG=129`, err `+0,16 %`) o `115200` (`BRG16=1, SPBRG=42`) |
| `UART_RX_BUF_TAM` / `UART_TX_BUF_TAM` | `16U` (`32U` a `115200`) / `64U` | Buffers circulares potencia de 2 |
| `PROTO_CABECERA` / `PROTO_TIMEOUT_RX_TICKS` | `0xAAU` / `20U` | Cabecera `0xAA` y timeout RX de `200 ms` (`20 × 10 ms`) |
| `PROTO_MODO_LONGITUD` | `PROTO_LONG_SOLO_DATOS` (`0`) | Opciones: `SOLO_DATOS (0)`, `CMD_Y_DATOS (1)`, `TRAMA_COMPLETA (2)`, `SIN_VALIDAR (3)` |
| `PROTO_BIG_ENDIAN` | `1` | `1` (MSB primero) / `0` (Little-Endian) para campos de 2 B (`0x01..0x03`) |
| `PROTO_CO2_WARMUP_MODO` | `PROTO_CO2_ENVIAR_CENTINELA` (`1`) *(cambiado en §8)* | `0` (omite `0x02` hasta `OK`) / `1` (envía centinela `PROTO_CO2_CENTINELA = 0xFFFF` en `RUNIN`) |
| `PROTO_VALIDAR_RANGOS` | `PROTO_RANGO_RECHAZAR` (`0`) | `0` (rechaza `vent>100` o `brillo>31`) / `1` (satura al máximo) |
| `PROTO_HUMEDAD_DECIMAS` | `0` | `0` (`%` entero redondeado `0..100`) / `1` (décimas `0..1000`) |
| `LEDS_NUM` / `LEDS_MAX_BRILLO` | `8U` / `31U` | Número de LEDs SK9822 (`1..60`) y brillo máximo de 5 bits |
| `VENTILADOR_PR2` / `VENTILADOR_MAX_PCT` | `199U` / `100U` | PWM a `25 kHz` (800 pasos) y tope `100 %` |
| `I2C_SSPADD_100KHZ` | `49U` | `20 MHz / (4 × 50) = 100 kHz` |
| `I2C_TIMEOUT_HABILITADO` / `I2C_TIMEOUT_CICLOS` | `1` / `5000U` | Timeout I2C acotado y recuperación MSSP habilitados |
| `PERS_MAGIC` / `PERS_VERSION` | `0xA5U` / `0x01U` | Firma y versión del bloque EEPROM (`PERS_MAGIC_INVALIDO = 0x00U`) |
| `PERS_RETARDO_TICKS` | `200U` | Debounce EEPROM de `2,0 s` (`200 × 10 ms`) |
| `PERS_DEF_{ROJO,VERDE,AZUL,BRILLO,VENTILADOR}` | `255, 255, 255, 16, 0` | Luz blanca a brillo intermedio y ventilador detenido (`0 %`) |
| `TICK_PERIODO_MS` / `PLANIF_TICKS_CICLO` / `SEGUNDO` | `10U` / `500U` / `100U` | Base `10 ms`, ciclo `5,00 s`, ventana ruido `1,00 s` |
| `TICK_TEMP`, `TICK_HUM`, `TICK_LUZ`, `TICK_CO2` | `490U`, `491U`, `492U`, `493U` | Ticks escalonados para sensores lentos cada `5 s` |
| `ADC_CANAL_{RUIDO,HUMEDAD,TEMPERATURA}` / `TACQ` | `0U`, `1U`, `2U` / `20U` | `AN0`, `AN1`, `AN2` con `20 µs` de adquisición |
| `DEBUG_WCET_HABILITADO` / `DEBUG_PIN` | `0` / `PORTBbits.RB0` | Instrumentación WCET desactivada en producción |
| `PLANIF_TICK_INICIAL` *(nuevo, §8)* | `400U` | Índice inicial del superciclo: primera ronda de sensores lentos a los ~0,9 s |
| `TEMP_GANANCIA_CA_X10` *(nuevo, §8)* | `10U` | Ganancia ×10 del `CA` sobre el LM35 (`10` = sin amplificar) |
| `VEML7700_CORRECCION_NO_LINEAL` *(nuevo, §8)* | `1` | Corrección polinómica de la nota Vishay 84323 |

---

## 4. Resumen de módulos, protocolos y restricciones de tiempo real

### 4.1. Protocolo UART RX FSM y codificador TX atómico (`srv_comunicaciones`)
* **FSM de recepción (7 estados)**: `FSM_ESPERA_CABECERA` → `FSM_ESPERA_LONGITUD` → `FSM_ESPERA_COMANDO` → `FSM_RECIBIENDO_DATOS` → `FSM_ESPERA_CRC_1` → `FSM_ESPERA_CRC_2` → `FSM_TRAMA_VALIDA`.
  * Cada byte recibido dentro de una trama recarga `contador_timeout = PROTO_TIMEOUT_RX_TICKS` (`20` ticks = `200 ms`). Si `srv_com_actualizar_timeout()` alcanza `0`, la FSM descarta la trama parcial y vuelve a `FSM_ESPERA_CABECERA`.
  * Ante longitud inválida, comando desconocido o `CRC != 0x0000`, si el byte erróneo es `0xAA` se **resincroniza de inmediato** pasando a `FSM_ESPERA_LONGITUD`.
  * Solo `CMD_VENTILADOR (0x04)` y `CMD_LEDS (0x05)` alcanzan `FSM_TRAMA_VALIDA`; los comandos de telemetría (`0x00..0x03`, `0x06`) se consumen completos y se descartan para no perder sincronización.
* **Codificador TX atómico**: `srv_com_enviar_trama()` construye la trama `[0xAA][LONG][CMD][DATOS][0x00][0x00]` (máx. 9 B) y llama a `drv_uart_encolar_bloque()`, que deshabilita momentáneamente `TXIE`, comprueba `libre >= len` todo-o-nada y reactiva `TXIE` evitando tramas partidas.

### 4.2. Persistencia EEPROM no bloqueante (`srv_persistencia`)
* **Mapa de 8 bytes (`0x00..0x07`)**: `[0: MAGIC=0xA5][1: VER=0x01][2: R][3: G][4: B][5: BRILLO][6: VENT][7: XOR(1..6)]`.
* **Retardo *debounce***: `srv_persistencia_solicitar_guardado()` fija `contador_retardo = PERS_RETARDO_TICKS` (`200` = `2 s`) sin abortar una escritura ya iniciada (`etapas 1..9`).
* **FSM de escritura en 9 etapas** (mínimo desgaste, 1 escritura máx. por llamada cuando `drv_eeprom_lista() != 0`):
  * **Etapa 0**: compara los 8 bytes deseados contra la EEPROM; si coinciden exactamente, no escribe nada.
  * **Etapa 1**: invalida el bloque escribiendo `0x00` en la dirección `0x00` para proteger frente a cortes de alimentación.
  * **Etapas 2..8**: recorre `0x01..0x07` escribiendo como máximo 1 byte modificado por iteración.
  * **Etapa 9**: revalida el bloque escribiendo `MAGIC = 0xA5` en `0x00` y vuelve a etapa `0`.

### 4.3. Secuencia de arranque determinista en 7 pasos (`gestor_arranque`)
1. `OSCCONbits.SCS = 0;` (selección del reloj primario HS de `20 MHz`).
2. Inicialización de drivers base: `drv_uart_init()`, `srv_com_init()`, `drv_timer_init()`, `drv_adc_init()` (y `RB0` si `DEBUG_WCET_HABILITADO == 1`).
3. Carga de EEPROM con `srv_persistencia_cargar(&leds_cfg, &vel_cfg)`. Si devuelve `0` (primer encendido o bloque inválido), programa guardado inicial de los valores por defecto.
4. **Actuadores inicializados y aplicados antes que el bus I2C**: `srv_ventilador_init()`, `srv_leds_init()`, `srv_ventilador_fijar_velocidad(vel_cfg)`, `srv_leds_fijar(&leds_cfg)`.
5. Inicialización de sensores y bus I2C: `srv_ruido_init()`, `drv_i2c_init()`, `srv_luminosidad_init()`, `srv_co2_init()` (sin transacción I2C).
6. `planificador_init()` (`indice_tick = 0`).
7. Habilitación final de interrupciones: `INTCONbits.PEIE = 1; INTCONbits.GIE = 1;`.

### 4.4. Planificador híbrido `[0..499]` (`planificador`)
* **Plano asíncrono (en cada vuelta de `while(1)`)**: vacía `drv_uart_hay_dato()` → `srv_com_recibir_byte()` → aplica `CMD_VENTILADOR`/`CMD_LEDS` y reprograma persistencia; llama a `srv_persistencia_procesar()`.
* **Plano *Time-Triggered* (`10 ms` vía `drv_timer_consumir_tick()`)**:
  * **Cada `10 ms`**: `srv_ruido_muestrear()` (`AN0`), `srv_com_actualizar_timeout()` y `srv_persistencia_actualizar_temporizador()`.
  * **Escalonamiento cada `5,00 s`**: `490` temperatura LM35 (`0x06`), `491` humedad HIH-4000 compensada con última temperatura (`0x03`), `492` luminosidad VEML7700 (`0x01`), `493` CO2 iAQ-Core solo lectura `0xB5` (`0x02`, obedeciendo `PROTO_CO2_WARMUP_MODO`).
  * **Cada `1,00 s` (`indice_tick % 100 == 99`: `99, 199, 299, 399, 499`)**: cierra ventana tras muestrear la muestra 100.ª y envía trama `0x00`.

---

## 5. Resultados de compilación en producción (`default`) y verificación estática

### 5.1. Compilación y enlace en producción con XC8 v3.10 (verificación directa en M5)

Ejecutado sobre un directorio temporal limpio en `/tmp` (eliminado inmediatamente tras capturar resultados, sin dejar artefactos en `lampara-sw/SMA-LAMP/`):

```bash
/opt/microchip/xc8/v3.10/bin/xc8-cc -mcpu=16F886 \
  -mdfp="/opt/microchip/mplabx/v6.35/packs/Microchip/PIC16Fxxx_DFP/1.8.167/xc8" \
  -O0 -mwarn=-3 -std=c99 \
  -I/home/carlos/Desktop/SE/proyecto/lampara-sw/SMA-LAMP/include \
  -I/home/carlos/Desktop/SE/proyecto/lampara-sw/SMA-LAMP/lib \
  -Wl,--memorysummary,/tmp/teamwork_probe/mem.xml \
  -o /tmp/teamwork_probe/sma_lamp.elf \
  $(find lib src -name '*.c' | sort)
```

* **Código de salida**: **`0`** (`22/22` unidades `.c` compiladas y enlazadas).
* **Errores**: **`0`**.
* **Warnings**: **`0` warnings distintos de `(520)`**. Los únicos 13 avisos emitidos a nivel de programa completo son mensajes informativos estándar de XC8 `(520) function "..." is never called` correspondientes a getters de diagnóstico y utilidades de test no invocadas en `default` (`drv_i2c_sondear_direccion`, `drv_pwm_obtener_duty_pct`, `drv_spi_sw_escribir_buffer`, `drv_timer_obtener_desbordes`, `drv_uart_tx_libre`, `drv_uart_enviar_byte`, `drv_uart_err_*`, `srv_co2_obtener_estado`, `srv_luminosidad_obtener_ultima`, `srv_luminosidad_disponible`).
* **Consumo de memoria verificado (`XC8 Memory Summary` y `mem.xml`)**:
  * **Flash (`program`)**: **`4759` / `8192` palabras (`1297h`, `58,1 %`)** — `3433` palabras libres *(presupuesto `< 5000` palabras, `< 62 %` → **CUMPLE**)*.
  * **RAM (`data`)**: **`223` / `368` bytes (`DFh`, `60,6 %`)** — `145` bytes libres *(presupuesto `< 260` bytes, `< 70 %` → **CUMPLE**)*.
  * **Bits de configuración**: `2 / 2` palabras (`100,0 %`).
  * **Sobrecarga de `src/tests/pruebas_sistema.c` en `default`**: **`0` bytes** de Flash y **`0` bytes** de RAM (unidad vacía controlada por `#if (PRUEBA_SISTEMA_ACTIVA == 0)`).

*(Nota de trazabilidad M4: en la fase M4 previa, las 9 configuraciones `-DTEST_*` también compilaron y enlazaron con código de salida `0`, `0` errores y `0` warnings no-`(520)`, quedando pendiente su ejecución física sobre placa real según lo indicado en la sección 7).*

### 5.2. Profundidad de pila (`FNCALL`) y verificación estática / higiene

* **Profundidad de llamadas real extraída de las directivas `FNCALL` generadas por XC8 (`default`)**:
  * **`_main`**: profundidad máxima **`5`** (`<= 5`):  
    `_main -> _planificador_ejecutar -> _srv_luminosidad_leer -> _drv_i2c_escribir_byte -> _i2c_write -> _i2c_hubo_timeout`  
    *(y en arranque: `_main -> _gestor_arranque_inicializar -> _srv_luminosidad_init -> _drv_i2c_escribir_byte -> _i2c_write -> _i2c_hubo_timeout`, también `5`)*.
  * **`_isr`**: profundidad máxima **`1`** (`<= 2`):  
    `_isr -> _drv_uart_isr_tx` (e igualmente `1` en `_drv_timer_isr` y `_drv_uart_isr_rx`).
  * **Funciones no reentrantes compartidas entre `_main` e `_isr`**: **ninguna** (`0`).
  * **Peor caso total en pila hardware de 8 niveles**: `5 (main) + 1 (interrupción) + 1 (callee ISR) = 7 / 8` niveles utilizados (margen positivo garantizado).
* **Restricciones de lenguaje y arquitectura**:
  * **`0` apariciones** en código de `float`, `double`, `malloc`, `free`, `calloc`, `realloc`, `printf`, `sprintf` o punteros a función.
  * **`0` apariciones** de `__delay_ms()` fuera de `src/tests/pruebas_sistema.c` (solo `__delay_us(ADC_TACQ_US)` en `drv_adc.c`).
  * **Aislamiento de capas**: `src/servicios/**` tiene `0` inclusiones de `<xc.h>`; `src/control/` no accede a registros periféricos salvo `OSCCONbits.SCS`, `PEIE/GIE` en `gestor_arranque.c` y `DEBUG_PIN` bajo `#if (DEBUG_WCET_HABILITADO == 1)`.
* **Higiene del repositorio y correspondencia XML**:
  * Único `.gitignore` del proyecto en la raíz (`/home/carlos/Desktop/SE/proyecto/.gitignore`, además del `.gitignore` interno de herramientas bajo `lampara-hw/.history/`).
  * `hojas-tecnicas/Microcontroller - PIC16F88X.pdf` presente (`5 409 571` bytes).
  * Cero ficheros antiguos planos en `include/` o `src/` (solo `src/main.c`), cero `CLAUDE.md`, `.gitattributes`, `docs/`, `evidencias/`, `test/`, `uart_*.txt`, `build/`, `dist/`, `debug/` ni `Makefile-local-*`.
  * `nbproject/project.xml` (`UTF-8`, `10` configuraciones) y `nbproject/configurations.xml` (`23` `.h`, `22` `.c`) validados como XML bien formado con **correspondencia 1:1 exacta** frente a los ficheros en disco.
  * `45/45` ficheros `.h`/`.c` contienen cabecera Doxygen (`@file`, `@brief`, `@layer`).
  * Documentos preservados sin ninguna modificación en `git diff`: `enunciado/`, `lampara-sw/arquitectura-sw.md`, `lampara-sw/plan-pruebas.md`.

---

## 6. Observaciones y discrepancias detectadas frente a los documentos de diseño

1. **Estado previo en Git de `lampara-design/lampara-design.uml` (y ficheros Papyrus asociados)**:
   * `git status` muestra modificados `lampara-design/lampara-design.uml`, `lampara-design/lampara-design.notation` y `lampara-design/lampara-design_en_US.properties` con marca temporal `2026-11-29 11:00:51 +0100`, **anterior** al inicio de la ejecución del plan de desarrollo SW (`12:10 UTC`). Dichos ficheros no fueron modificados en ninguna fase de implementación. Asimismo, `entregas/entrega1/Entrega1_SE_9_CIT41_comprimido.mp4` aparecía borrado con los nuevos `.mp4` sin seguimiento previos a esta fase.
2. **Alineación menor a reflejar opcionalmente en Papyrus / `arquitectura-sw.md`**:
   * **`PERS_MAGIC`**: `arquitectura-sw.md` §4.3 menciona `0x5A` como ejemplo ilustrativo de marca mágica, mientras que el firmware y `plan-desarrollo-sw.md` §5 utilizan **`0xA5`** + `VERSION = 0x01` + checksum `XOR` (coherente con el código original validado).
   * **Nombre del estado final en FSM UART RX**: `arquitectura-sw.md` §4.5 etiqueta el estado terminal como `EJECUTAR_COMANDO`, mientras que `tipos_sistema.h` y el modelo SysML utilizan `FSM_TRAMA_VALIDA` (el planificador extrae y ejecuta la trama desde ese estado).
   * **Pines SPI en `lampara-hw.kicad_pcb`**: confirmados `RC0` (pin 11, `SCK`) y `RC1` (pin 12, `SDO`), quedando `RA5` (pin 7) como entrada digital sin uso. Si en una revisión posterior de Papyrus se documentan pines físicos concretos en `Driver_SPI_SW`, debe reflejarse `RC0/RC1`.
3. **Nomenclatura `AC-29` vs `AC-20` en requisitos**:
   * `enunciado/requisitos-v-0-4.md` numera el requisito de ajuste del ventilador como **`AC-29`** (mientras que en algunas cabeceras Doxygen de `drv_pwm`, `srv_ventilador`, `tipos_sistema.h` y `planificador.c` se referencia como `AC-20` por errata histórica de trazabilidad en el plan). Funcionalmente ambos refieren al mismo requisito (`0..100 %` de velocidad).
4. **Configuración EUSART `9600 bps` (`BRGH=1, SPBRG=129` vs `BRGH=0, SPBRG=32`)**:
   * `plan-desarrollo-sw.md` §4 Fase 1 WP-1A citaba `BRGH=0, SPBRG=32` (`-1,36 %` error) y documentaba la alternativa `BRGH=1, SPBRG=129` (`+0,16 %` error); `§5` y `PROJECT.md` adoptaron directamente **`BRGH=1, SPBRG=129`** (`drv_uart.c:55-59`) para maximizar la estabilidad de baudios frente a tolerancias del cristal o conversor FTDI.
5. **Omisión de envoltorios `app_main()` y `test_*_run()` en `src/main.c`**:
   * `plan-pruebas.md` §2.1 y `arquitectura-sw.md` sugerían funciones envoltorio (`app_main()`, `test_blink_run()`, etc.). En la implementación real (`src/main.c:65-75`), `main()` invoca **directamente** a `gestor_arranque_inicializar()`, `planificador_ejecutar()` y `prueba_ejecutar()`, ahorrando 1 nivel de llamada para cumplir estrictamente `profundidad <= 5` en la pila hardware de `8` niveles (`_main` alcanza exactamente `5` en llamadas I2C).
6. **Formato de salida en `TEST_ADC`, `TEST_I2C` y `TEST_EEPROM`**:
   * `pruebas_sistema.c` usa helpers ligeros (`test_enviar_str`, `test_enviar_u16`) sin `printf`/`sprintf` para mantener bajo uso de Flash/RAM y pila `<= 5`, imprimiendo tramas ASCII compactas (`R:... T:... H:...`, `I2C 0x10:... 0x5A:...`, `LX:... CO2:... ST:...`, `EEP:...` / `SAVE:...`).
7. **Comportamiento de `-Werror` en fase de enlace completo con XC8 v3.10**:
   * Cada uno de los `22` ficheros `.c` compila individualmente (`-c -mwarn=-3 -Werror -std=c99`) con `0` errores y `0` avisos. Al pasar `-Werror` al enlazador completo, las fuentes internas C99 de XC8 v3.10 (`__eeprom.c` / `Umul64.c`) emiten `error: (1516) compiler does not support 64-bit integers on the target architecture`. En compilación/enlace normal (`-mwarn=-3` sin `-Werror`, igual que MPLAB X `configurations.xml`), el proyecto completo enlaza limpiamente con código de salida `0`.

---

## 7. Pruebas pendientes para ejecución en laboratorio y validación hardware

Siguiendo la instrucción de priorizar la entrega del código y documentar de forma exhaustiva las pruebas para su ejecución presencial en laboratorio, quedan **pendientes de ejecución física** las pruebas de placa real, buses/sensores, actuadores, integraciones `TEST_*` y validación global con `SMA-COMP`.

### 7.1. Comprobaciones eléctricas previas (`PB-01` a `PB-03`)

Antes de flashear código o conectar sensores caros (`iAQ-Core`, `VEML7700`), ejecutar en orden:
1. **`PB-01` (Sin tensión)**: con multímetro en continuidad, verificar ausencia de cortocircuitos entre `VDD` y `GND`, entre pistas adyacentes (`RC3/SCL`–`RC4/SDA`, `RC0/SCK`–`RC1/SDO`, pines ICSP) y comprobar continuidad punto a punto desde los conectores `CA`, `FTDI` e `ICSP` hasta los pines del zócalo del `PIC16F886`, además del aislamiento de los 4 taladros M4.
2. **`PB-02` (Con tensión, sin PIC en zócalo)**: alimentar la placa y verificar `5,0 V ± 5 %` estables a la salida del regulador (`uA78xx`), en los pines `VDD` (`pin 20`) / `VSS` (`pines 8, 19`) y nivel alto en `MCLR` (`pin 1`). Comprobar ausencia de calentamiento anómalo.
3. **`PB-03` (Conexión ICSP con PIC instalado)**: insertar el `PIC16F886`, conectar `PICkit 3` o `PICkit 4` verificando que no colisiona mecánicamente, abrir MPLAB X IDE y comprobar detección del `Device ID` correcto del `PIC16F886` y programación sin errores de verificación.

### 7.2. Procedimiento de compilación y flasheo de los 9 modos `-DTEST_*`

#### Opción A — Desde MPLAB X IDE v6.35 (recomendada en laboratorio)
1. Abrir el proyecto `lampara-sw/SMA-LAMP` en MPLAB X.
2. En el desplegable de configuraciones de la barra superior, seleccionar la configuración deseada (`Test_Blink`, `Test_Timer`, `Test_UART`, `Test_PWM`, `Test_SPI`, `Test_ADC`, `Test_I2C`, `Test_EEPROM`, `Test_Protocol` o `default`).
3. Pulsar **Make and Program Device Main Project** (o **Clean and Build** para generar el `.hex` bajo `dist/<Config>/production/`).

#### Opción B — Desde línea de comandos con `xc8-cc` v3.10 (generando `.hex` en `/tmp`)
Sustituir `<MACRO_TEST>` por la macro deseada (`TEST_BLINK`, `TEST_TIMER`, `TEST_UART`, `TEST_PWM`, `TEST_SPI`, `TEST_ADC`, `TEST_I2C`, `TEST_EEPROM`, `TEST_PROTOCOL`; omitir `-D...` para `default`):

```bash
cd /home/carlos/Desktop/SE/proyecto/lampara-sw/SMA-LAMP
mkdir -p /tmp/sma_lamp_hex
/opt/microchip/xc8/v3.10/bin/xc8-cc -mcpu=16F886 \
  -mdfp="/opt/microchip/mplabx/v6.35/packs/Microchip/PIC16Fxxx_DFP/1.8.167/xc8" \
  -O0 -mwarn=-3 -std=c99 -D<MACRO_TEST> \
  -Iinclude -Ilib \
  -o /tmp/sma_lamp_hex/SMA-LAMP_<MACRO_TEST>.elf \
  $(find lib src -name '*.c' | sort)
```
El fichero `/tmp/sma_lamp_hex/SMA-LAMP_<MACRO_TEST>.hex` generado puede grabarse directamente con MPLAB IPE + PICkit 3/4. *(Importante: nunca definir más de una macro `TEST_*` a la vez; `pruebas_sistema.h` abortará con `#error`).*

### 7.3. Guía paso a paso y criterios PASS/FAIL para los 9 modos `-DTEST_*`

Para las pruebas con consola UART (`TEST_UART`, `TEST_ADC`, `TEST_I2C`, `TEST_EEPROM`, `TEST_PROTOCOL`), conectar el conversor **FTDI `TTL-232R-RPi`** a `RC6/TX` (`pin 17`), `RC7/RX` (`pin 18`) y `GND`, y abrir un terminal serie (`CuteCom`, `PuTTY`, `CoolTerm` o `pyserial`) configurado a **`9600 bps, 8N1, sin control de flujo`**.

| Modo (`-D...`) / ID | Pines / Instrumentos a medir | Procedimiento de ejecución | Criterio exacto de **PASS** | Criterio de **FAIL** |
| :--- | :--- | :--- | :--- | :--- |
| **`TEST_BLINK`** (`PB-04`) | Pin **21 (`RB0`)** + `GND` con osciloscopio (o LED con resistencia serie `330 Ω`–`1 kΩ` / multímetro). | Flashear `Test_Blink` y alimentar la placa a `5 V`. | Onda cuadrada estable de **`1,00 Hz`** (`500 ms` a nivel alto `~5 V`, `500 ms` a `0 V`, periodo `1,000 s ± 1 %`). Confirma cristal HS `20 MHz` y `#pragma config`. | Pin fijo en `0 V`/`5 V`, o frecuencia `!= 1 Hz` (indica fallo de cristal `20 MHz` o oscilador interno erróneo). |
| **`TEST_TIMER`** (`PU-01`) | Pin **21 (`RB0`)** + `GND` con osciloscopio o frecuencímetro. | Flashear `Test_Timer`, medir periodo y frecuencia de `RB0`. | Onda cuadrada de **`50,0 Hz`** (semiperiodo **`10,0 ms ± 1 %`**, periodo `20,0 ms`), sin deriva ni saltos. | Frecuencia distinta de `50 Hz`, jitter elevado o señal plana (interrupciones/Timer1 no disparan). |
| **`TEST_UART`** (`PU-02`) | Pines **17 (`RC6/TX`)** y **18 (`RC7/RX`)** con cable FTDI + terminal PC (HEX y ASCII) y osciloscopio opcional. | 1) Observar transmisión automática cada `1 s`.<br>2) Enviar desde PC ráfagas rápidas de `16`–`32` bytes (p. ej. cadena continua) y comprobar eco. | 1) Llega cada `1,00 s` la trama exacta **`AA 01 06 19 00 00`** (`CMD_TEMPERATURA = 25 °C`).<br>2) Todo byte enviado vuelve idéntico por eco sin pérdidas ni bloqueo del receptor tras ráfagas (`OERR` recuperado). | Bytes corruptos (desajuste de baudios), ausencia de trama periódica o pérdida/congelación tras ráfaga TX→PIC. |
| **`TEST_PWM`** (`PU-03`) | Pin **13 (`RC2/CCP1`)** con osciloscopio; después conectar entrada PWM del `CA` y ventilador físico. | Medir primero solo el pin `RC2` y después con el ventilador conectado durante al menos `15 s` completos. | Frecuencia fija de **`25,0 kHz`** (`periodo 40,0 µs`) y escalones de *duty* exactos cada `3,0 s`: **`0 % → 25 % (10 µs) → 50 % (20 µs) → 75 % (30 µs) → 100 % (continuo a +5V)`**. Ventilador parado en `0 %` y aceleración suave sin zumbidos graves hasta `100 %`. | Frecuencia distinta de `25 kHz`, glitches en el arranque, o ventilador que no arranca/no se detiene en `0 %`. |
| **`TEST_SPI`** (`PU-04`) | Pines **11 (`RC0=/SCK`)**, **12 (`RC1=/SDO`)** con analizador lógico/osciloscopio + tira física **LEDs SK9822** (`LEDS_NUM = 8` por defecto). | Alimentar tira SK9822 (`+5 V` estable y masa común), flashear `Test_SPI` y observar secuencia cada `1 s`. | Secuencia cíclica limpia de `7` pasos cada `1 s`: **Rojo** `(255,0,0,16)` → **Verde** `(0,255,0,16)` → **Azul** `(0,0,255,16)` → **Blanco tenue** `(brillo 5)` → **Blanco medio** `(brillo 15)` → **Blanco máximo** `(brillo 31)` → **Apagado** `(0,0,0,0)`. | Colores intercambiados (p. ej. azul en lugar de rojo), parpadeo errático o LEDs sin respuesta (revisar `RC0/RC1` y masa común). |
| **`TEST_ADC`** (`PU-05`) | Pines **2 (`AN0` ruido)**, **3 (`AN1` hum)**, **4 (`AN2` temp)** con multímetro + `CA` + terminal PC (`9600 8N1`). | Observar consola cada `1 s` (`R:<adc>(<cat>) T:<adc>(<C>C) H:<adc>(<d%>)`). Aplicar: silencio, palmada cerca del micrófono, calentar LM35 con dedo y exhalar sobre HIH-4000. | Voltaje medido `V` coherente con cuentas (`adc ≈ V × 1024 / 5,0`); ruido salta de `(0)` a `(1)` (`401..900`) o `(2)` (`>900`) al dar una palmada; temperatura sube al tocar LM35; humedad sube al exhalar sobre HIH-4000. | Cuentas fijas/saturadas (`0` o `1023`), diafonía entre canales (insuficiente `T_ACQ`) o discrepancia fuerte frente al multímetro. |
| **`TEST_I2C`** (`PU-06`) | Pines **14 (`RC3/SCL`)**, **15 (`RC4/SDA`)** con osciloscopio/analizador I2C + sensores **VEML7700 (`0x10`)** e **iAQ-Core (`0x5A`)** + terminal PC. | Flashear y capturar la primera línea de sondeo (`I2C 0x10:<ack> 0x5A:<ack>`) y las lecturas cada `1 s` (`LX:<val> <OK/ERR> CO2:<ppm> ST:<estado>`). Tapar/iluminar VEML7700; esperar fin de *warm-up* del iAQ-Core (~5 min) y exhalar encima. | 1) En osciloscopio: `SCL ≈ 100 kHz`, flancos limpios con pull-ups.<br>2) Primera línea **`I2C 0x10:1 0x5A:1`**.<br>3) `LX` baja al tapar y sube al iluminar con `OK`.<br>4) iAQ-Core muestra `ST:RUNIN` inicialmente y pasa a **`ST:OK`** con subida clara de `CO2:<ppm>` al exhalar. | `0x10:0` o `0x5A:0` (NACK / fallo pull-up / pinado), `ERR`/`NACK` continuo, `SCL` bloqueado en bajo o `iAQ-Core` bloqueado en `ERR` (verificar que nunca se emitió `0xB4`). |
| **`TEST_EEPROM`** (`PU-07`) | EEPROM interna + terminal PC (`9600 8N1`) + corte físico de alimentación. | 1) Arranque 1 (EEPROM vacía/previa): anotar línea `EEP:...` y esperar `> 3 s` hasta ver `SAVE:OK R10 G20 B30 L25 V60`.<br>2) **Desconectar completamente la alimentación `10 s`**.<br>3) Reconectar y observar la nueva línea inicial `EEP:...`. | Tras el corte de alimentación, la primera línea impresa es **`EEP:VAL R10 G20 B30 L25 V60`**, demostrando persistencia física intacta tras reinicio en frío. | Tras reiniciar aparece `EEP:DEF ...` o valores distintos de `R10 G20 B30 L25 V60`, o `SAVE:ERR`. |
| **`TEST_PROTOCOL`** (`PI-01`) | `RC6/RC7` con script PC / terminal HEX + tira SK9822 + ventilador PWM. | Enviar en HEX:<br>1) `AA 04 05 12 34 56 0F 00 00` (LEDs).<br>2) `AA 01 04 32 00 00` (Ventilador 50 %).<br>3) Bytes basura antes de `AA`, longitud errónea, CRC `!= 00 00`, rangos fuera (`vent=120`, `brillo=40`).<br>4) Trama cortada `AA 04 05 10`, pausa **`> 250 ms`**, y nueva trama válida `AA 01 04 00 00 00`. | 1) LEDs y ventilador responden al instante a las tramas válidas.<br>2) Tramas erróneas o fuera de rango se descartan silenciosamente sin alterar actuadores.<br>3) Tras la pausa `> 200 ms`, la FSM se recupera por timeout y ejecuta la trama válida siguiente. | Bloqueo de la FSM tras trama truncada, actuación con CRC erróneo o saturación inesperada cuando `PROTO_VALIDAR_RANGOS == RECHAZAR`. |

### 7.4. Pruebas de validación en placa real con firmware de producción (`default`)

1. **Medición de WCET del planificador (`PI-02`)**:
   * Compilar temporalmente `default` añadiendo `-DDEBUG_WCET_HABILITADO=1` en *Project Properties* o CLI.
   * Conectar osciloscopio en modo **persistencia infinita** al pin **21 (`RB0`)** mientras operan todos los sensores (`AN0..AN2`, `VEML7700`, `iAQ-Core`) y se envían comandos UART frecuentes (`0x04`, `0x05`).
   * **Criterio PASS**: el pulso positivo en `RB0` en el peor *tick* (`490..493` y `499`) debe ser estrictamente **`< 10,0 ms`** (objetivo `< 5 ms`) y mantener periodicidad exacta de `10,0 ms` sin acumulación de ticks. *(Volver a compilar con `DEBUG_WCET_HABILITADO = 0` para la entrega final).*
2. **Validación de sensores y actuadores integrados en placa (`default`)**:
   * **SK9822**: verificar consumo eléctrico y ausencia de parpadeo durante el arranque (paso 4 de `gestor_arranque` antes del bus I2C) y orden cromático exacto `R, G, B`.
   * **Ventilador 25 kHz**: comprobar arranque suave sin picos y parada completa en `0 %`.
   * **LM35 + HIH-4000 + Micrófono `AN0`**: contrastar valores recibidos en trama `0x06`, `0x03` y `0x00` frente a termómetro/higrómetro de referencia y palmadas cortas (`< 100 ms`).
   * **VEML7700 + iAQ-Core**: verificar que ante desconexión física momentánea de un sensor I2C la lámpara **no se congela** (gracias al timeout de `drv_i2c`), sigue respondiendo a `UART` y `PWM/SPI`, y recupera lecturas al reconectar. Esperar ~5 min para confirmar transición de `iAQ-Core` desde `RUNIN` (`0x10`) hasta emisión de tramas `0x02` en `OK` (`0x00`).
   * **Persistencia EEPROM (`PI-03`)**: enviar una ráfaga rápida de `20` comandos `0x05` en `< 2 s`, esperar `> 3 s` después del último comando, cortar alimentación y verificar al reencender que se restauró exactamente el último estado aplicado.

### 7.5. Pruebas E2E con `SMA-COMP` y estímulos de simulador

* **Estímulos en MPLAB X Simulator (`tests/estimulos/*.txt`)**: en *Window → Simulator → Stimulus → Register Injection* (`RCREG`, `5 MHz` `Fcy`) o *UART1 IO*, pueden inyectarse `uart_rx_leds.txt`, `uart_rx_ventilador_25.txt` y `uart_rx_ventilador_50.txt` sobre `default` o `Test_Protocol` para comprobar actualización de `PORTC` (`RC0/RC1`, `RC2/CCP1`) y registros internos antes de ir al laboratorio.
* **Pruebas de aceptación `PG-01` a `PG-10` con `SMA-COMP` + `CA`** (detalle en [plan-pruebas.md §6](./plan-pruebas.md#L111-L127)):
  * **`PG-01`**: borrar EEPROM con PICkit (todo `0xFF`), alimentar `SMA-LAMP` → comprobar luz blanca `(255,255,255)` brillo `16` y ventilador `0 %`.
  * **`PG-02`**: arrancar `SMA-LAMP` y después `SMA-COMP` → verificar visibilidad inmediata de sensores y estado de calentamiento del CO2 hasta que entrega `PPM`.
  * **`PG-03`**: fijar color + ventilador `60 %` desde `SMA-COMP`, esperar `> 3 s`, quitar alimentación y reencender → verificar restauración exacta.
  * **`PG-04`**: silencio vs palmada corta (`< 100 ms`) → comprobar retención del pico de `1 s` en `SMA-COMP` y vuelta a `0` al segundo siguiente.
  * **`PG-05`**: cronometrar refresco cada `5 s` de `CO2 (PPM)`, `Humedad (%)`, `Temperatura (°C)` y `Iluminancia (lx)` ante estímulos físicos.
  * **`PG-06` y `PG-07`**: extremos RGB (`0`/`255`), brillo (`0`, `15`, `31`) y ventilador (`0 %`, `25 %`, `50 %`, `75 %`, `100 %`) en barrido rápido.
  * **`PG-08` y `PG-09`**: desconectar/cerrar `SMA-COMP` durante `1 min` (`AP-10`: `SMA-LAMP` mantiene estado y retoma al reconectar) y desconectar `SMA-LAMP` (`AP-20`: `SMA-COMP` conserva últimos datos sin cerrarse).
  * **`PG-10`**: prueba de estabilidad continua `15–30 min` con ráfagas periódicas de comandos sin reinicios ni pérdida de sincronización UART.
  * Registrar cada ejecución usando la plantilla de `plan-pruebas.md §8` para la Memoria de la 2.ª entrega.

### 7.6. Dudas y puntos clave a confirmar en el laboratorio

Los parámetros siguientes están centralizados en `include/config/config_sistema.h` para ajustarse en una sola recompilación durante la integración con `SMA-COMP` y la placa real:

| Punto a confirmar | Macro en `config_sistema.h` | Qué verificar en laboratorio |
| :--- | :--- | :--- |
| **1. Velocidad UART de `SMA-COMP`** | `UART_BAUDRATE` (`9600`) | Confirmar si `SMA-COMP` abre el puerto FTDI a `9600` o `115200 bps` (`8N1`). |
| **2. Campo `Longitud` (`P-UART-01`)** | `PROTO_MODO_LONGITUD` (`PROTO_LONG_SOLO_DATOS`) | Verificar con captura real de `SMA-COMP` si `Longitud` cuenta solo los `n` bytes de datos, `CMD + Datos` (`n+1`), trama completa (`n+5`) o `0x00`. |
| **3. Orden de bytes en 16 bits (`P-UART-02`)** | `PROTO_BIG_ENDIAN` (`1`) | Comprobar si `SMA-COMP` interpreta `lux`, `CO2` y `humedad` como Big-Endian (`1`) o Little-Endian (`0`). |
| **4. Escala de humedad (`0x03`, `P-UART-05`)** | `PROTO_HUMEDAD_DECIMAS` (`0`) | La trama `0x03` reserva 2 bytes: confirmar si `SMA-COMP` espera `%` entero (`0..100`) o décimas (`0..1000`). |
| **5. Trama `0x02` en *warm-up* (`ENC-20`)** | `PROTO_CO2_WARMUP_MODO` (`PROTO_CO2_ENVIAR_CENTINELA` desde §8) | Confirmar si `SMA-COMP` prefiere no recibir `0x02` mientras el iAQ-Core está en `RUNIN` (`0`) o recibir centinela `0xFFFF` (`1`). |
| **6. Política ante rangos inválidos (`P-UART-04`)** | `PROTO_VALIDAR_RANGOS` (`PROTO_RANGO_RECHAZAR`) | Confirmar si valores recibidos `> 100` (ventilador) o `> 31` (brillo) deben descartarse (`0`) o saturarse al máximo (`1`). |
| **7. Número físico real de LEDs SK9822** | `LEDS_NUM` (`8U`) | Contar los LEDs físicos de la tira conectada a `CA` y ajustar `LEDS_NUM` si difiere de `8`. |
| **8. Hardware del `CA` y buses físicos** | — | Verificar en osciloscopio: (a) presencia y valor de resistencias pull-up en `SCL`/`SDA` y si el *clock stretching* del `iAQ-Core` exige ajustar `I2C_TIMEOUT_CICLOS`; (b) nivel DC de reposo del micrófono en `AN0` frente a umbrales `400`/`900`; (c) respuesta del MOSFET/etapa del ventilador a `25 kHz` (por si el ventilador real necesita frecuencia más baja o *kickstart* desde `0 %`); (d) caída de tensión de la fuente de `5 V` con todos los LEDs blancos a brillo `31`. |

---

## 8. Fase de cierre: auditoría final, correcciones y banco de pruebas en PC (30-11-2026)

Esta fase retoma la auditoría final (*Victory Audit*) que quedó interrumpida. Se revisó el firmware línea a línea frente a `requisitos-v-0-4.md`, la PCB real (`lampara-hw.kicad_pcb`, red de cada pin del `U1`) y las hojas técnicas de `hojas-tecnicas/` (SK9822, VEML7700 + nota de aplicación Vishay 84323, iAQ-Core, HIH-4000). Para poder verificar el comportamiento sin placa se creó un banco de pruebas en PC que compila el firmware real con `gcc` contra un hardware simulado.

### 8.1. Defectos encontrados y corregidos

| ID | Severidad | Defecto | Corrección | Ficheros |
| :--- | :---: | :--- | :--- | :--- |
| **F-01** | **Alta** (`AC-10`, `ENC-30`) | La trama SK9822 terminaba con `4 × 0xFF` (formato APA102). El **SK9822 solo vuelca los valores a sus registros PWM al recibir 32 bits a `0`** (*reset frame*), por lo que la tira mostraba **el color de la orden anterior** (retraso de una orden; con una sola orden, el arranque no se vería hasta la siguiente). Además `0xFF…` se interpreta como un LED blanco extra. | Tras los *LED frames* se envían 32 bits a `0` (*reset frame*) más `⌈LEDS_NUM/16⌉` bytes a `0` (≥ `LEDS_NUM/2` flancos de reloj de *end frame*). Compatible SK9822 y APA102. | `src/servicios/actuadores/srv_leds.c` |
| **F-02** | **Alta** (`MO-30`, `ENC-20`) | El VEML7700 arranca **apagado** (`ALS_CONF_0 = 0x0001`, `ALS_SD = 1`, hoja técnica). Si la configuración del arranque fallaba (sensor aún sin tensión, conector, bus ocupado), nunca se reintentaba y **no se volvía a enviar la luminosidad hasta reiniciar**. | `srv_luminosidad_leer()` reescribe `ALS_CONF_0` si el sensor no está configurado (y lo marca como no configurado si deja de responder) y omite esa lectura (aún no hay integración completa). Secuencia *inline* para no añadir nivel de pila. | `src/servicios/sensores/srv_luminosidad.c`, `.h` |
| **F-03** | Media (`ENC-20`) | Con el valor por defecto `OMITIR_EN_WARMUP` no se informaba del calentamiento del iAQ-Core (~5 min), incumpliendo literalmente `ENC-20` («se indicará el estado de aquellos que requieran un proceso de arranque más prolongado»). | Valor por defecto `PROTO_CO2_ENVIAR_CENTINELA`: durante `RUNIN` se envía `0x02` con `PROTO_CO2_CENTINELA = 0xFFFF` (fuera del rango físico 450..2000 ppm). Sigue siendo configurable. | `include/config/config_sistema.h`, `src/control/planificador.c` |
| **F-04** | Media (`MO-30`) | Con el sensor de CO₂ desconectado, ocupado o en error se **reenviaba cada 5 s el último ppm** como si fuera una medida nueva. | Solo se envía `0x02` con estado `OK` (medida nueva) o el centinela en `RUNIN`; en otro caso no se envía y `SMA-COMP` conserva el valor anterior. | `src/control/planificador.c` |
| **F-05** | Media (`ENC-20`) | Tras el arranque la primera temperatura/humedad/luz/CO₂ llegaba a los **~4,9 s** (ticks `490..493` desde índice `0`). | `planificador_init()` arranca en `PLANIF_TICK_INICIAL = 400`: primera ronda a los **~0,9 s**, ventanas de ruido de 1 s intactas y periodo de 5 s exacto. No cambia los *ticks* documentados en `arquitectura-sw.md`. | `src/control/planificador.c`, `config_sistema.h` |
| **F-06** | Media (robustez I²C) | `drv_i2c_recuperar_bus()` solo reiniciaba el MSSP (`SSPEN 0/1`): si un esclavo quedaba reteniendo `SDA` a `0` (reset del PIC a mitad de una lectura, *clock stretching* del iAQ-Core), el bus seguía bloqueado. | Procedimiento *bus clear* (UM10204 §3.1.16): hasta 9 pulsos de `SCL` mientras `SDA = 0` + condición `STOP`, emulando drenador abierto con `TRISC`. Se ejecuta también en `drv_i2c_init()`. Duración ≤ ~100 µs. | `src/drivers/drv_i2c.c`, `.h` |
| **F-07** | Baja (precisión `MO-40`) | VEML7700 no lineal por encima de ~1000 lx con ganancia 1/4 (error > 50 % a 15 klx). | `srv_luminosidad_convertir()` (función pura) aplica la corrección polinómica de la nota Vishay 84323 (fig. 10) en enteros de 32 bits sin desbordamiento; error frente a la fórmula en coma flotante ≤ 2 lx / 0,08 %. Desactivable con `VEML7700_CORRECCION_NO_LINEAL = 0`. | `srv_luminosidad.c`, `.h`, `config_sistema.h` |
| **F-08** | Baja (ajuste HW) | La conversión del LM35 suponía que el `CA` no amplifica la señal (sin forma de ajustarlo). | Nuevo `TEMP_GANANCIA_CA_X10` (defecto `10` = ×1,0): `T = (adc·5000 + 512·G10) / (1024·G10)`. | `srv_temperatura.c`, `.h`, `config_sistema.h` |
| **F-09** | Baja (precisión) | Humedad: dos divisiones enteras truncadas (error hasta 0,2 %RH). | Redondeo en ambas divisiones (error ≤ 0,1 %RH frente a coma flotante). | `srv_humedad.c` |
| **F-10** | Baja (buenas prácticas HW) | Pines sin conectar en la PCB (`RA3`, `RA4`, `RA5`, `RC5`, `RB0..RB5`) quedaban como entradas CMOS flotantes. | Se configuran como salidas a `0` (`gestor_arranque`, `drv_spi_sw_init` para `RA5`). `RB6/RB7` (ICSP) siguen como entradas. | `gestor_arranque.c`, `drv_spi_sw.c`, `.h`, `lib/spi-master-v1.h` |
| **F-11** | Baja (`UART` a 115200) | Con `UART_BAUDRATE = 115200` llegan ~11,5 B/ms y el buffer RX de 16 B podía desbordarse durante un refresco de la tira. | `UART_RX_BUF_TAM` por defecto `32U` cuando se elige `115200` (`16U` a `9600`). | `config_sistema.h` |
| **F-12** | Cosmética (trazabilidad) | Etiquetas `@reqs` con identificadores inexistentes (`RE-01`, `MO-50`, `AC-20`) o imprecisos (`PC-10` en todos los sensores). | Etiquetas alineadas con `requisitos-v-0-4.md` (`AC-29`, `MO-30/40`, `PC-20/30/50`, `ENC-20`…), útiles para la traza de diseño contra requisitos del enunciado. | Cabeceras de `src/`, `include/` y `lib/` |

Restricciones mantenidas: 100 % C, sin `float`/`double`/`malloc`/punteros a función, sin `__delay_ms()` en producción (solo `__delay_us` de 5 µs en la liberación del bus I²C), profundidad de pila máxima sin cambios (`main → planificador → srv_luminosidad_leer → drv_i2c_escribir_byte → i2c_write → i2c_hubo_timeout` = 5; las nuevas llamadas `drv_i2c_recuperar_bus` y `srv_luminosidad_convertir` quedan en niveles 3–4) y ninguna escritura `0xB4` al iAQ-Core.

### 8.2. Banco de pruebas en PC (`SMA-LAMP/tests/host/`)

* `mock/xc.h`, `mock/sim.{h,c}`: sustituyen a `<xc.h>` y a `lib/` (solo en PC). Modelan los SFR, la conversión ADC, el ciclo de escritura de la EEPROM (incluida la comprobación de `WREN`), la EUSART (~10 B por tick = 9600 bps), el bus I²C con VEML7700 (arranque apagado) e iAQ-Core (estados `RUNIN/OK`, detección de cualquier `0xB4`) y la tira SK9822. **Los drivers `src/drivers/*.c` se compilan sin modificar.**
* `test_firmware.c`: arranca el firmware real (`gestor_arranque` + `planificador` + ISR de `main.c`) y lo ejecuta en tiempo simulado. **74 comprobaciones, 0 fallos**:
  * `ENC-30/PG-01`: primer arranque con EEPROM borrada (blanco 255/255/255, brillo 16, ventilador 0 %, guardado tras 2 s).
  * `ENC-20/MO-20/MO-30/PC-*`: formato de las 5 tramas, `LONGITUD`, periodos exactos de 1 s y 5 s, primera ronda de sensores a los 0,91 s, centinela de CO₂ en calentamiento, sin desbordamiento TX.
  * `MO-10/MO-20/PC-30`: umbrales 400/401/900/901 y retención del pico de una palmada de 30 ms durante 1 s.
  * `AC-10/AC-29/PC-40/ENC-30/PI-03`: orden RGB→BGR, *reset frame* SK9822, registros PWM, debounce de 2 s, restauración tras corte y ráfaga de 20 órdenes (≤ 8 escrituras EEPROM).
  * `PI-01/AP-10`: basura, longitud y CRC erróneos, rangos fuera, trama truncada + timeout, resincronización con `0xAA`, `0xAA` como dato, tramas en sentido inverso y 60 s sin `SMA-COMP`.
  * `ENC-30`: corte de alimentación en cada etapa de la escritura EEPROM → nunca se restaura una mezcla (se obtiene la configuración anterior, la nueva o la de fábrica).
  * `ENC-20/R-I2C`: VEML7700 ausente en el arranque y conectado después, fin de calentamiento del iAQ-Core, CO₂ desconectado, 50 *timeouts* I²C seguidos sin bloqueo y cero `0xB4`.
  * `MO-40`: conversiones enteras frente a coma flotante (temperatura ≤ 0,5 °C = redondeo; humedad ≤ 0,1 %RH; luminosidad ≤ 2 lx / 0,08 %).
* `make -C tests/host -f pruebas.mk` ejecuta además la compilación de las 9 configuraciones `-DTEST_*`. La batería también pasa con `UART_BAUDRATE=115200`, `LEDS_NUM=1` y `LEDS_NUM=60` (`make -C tests/host -f pruebas.mk run CFLAGS_EXTRA="..."`).
* Verificación estática adicional: todos los `.c` de `src/` y `lib/` compilan con `clang --target=i386` (`long` de 32 bits como en XC8) y `-Wall -Wextra -Wconversion` **sin avisos** en 14 combinaciones de parámetros de `config_sistema.h`.

### 8.3. Pendiente (no ejecutable sin las herramientas de Microchip ni la placa)

1. **Recompilar con XC8 v3.10** (`default` y las 9 `Test_*`) y anotar Flash/RAM y profundidad de pila del informe (`FNCALL`) en §5. Se espera un aumento moderado de Flash (polinomio de 32 bits y liberación del bus) dentro del margen (`4759/8192` palabras antes de esta fase). Comando: el de §5.1.
2. Las pruebas en placa de §7 siguen vigentes. Cambian dos criterios: en `TEST_SPI` cada color debe aparecer **en el mismo segundo** en que se envía (antes de F-01 se habría visto con un paso de retraso) y en `PG-02` el CO₂ debe mostrarse como «calentando» (`0xFFFF`) hasta que el iAQ-Core pase a `OK`.
3. Confirmar con `SMA-COMP` cómo representa el centinela `0xFFFF`; si no lo admite, volver a `PROTO_CO2_OMITIR_EN_WARMUP`.
4. Limitación conocida (aceptada): un corte de alimentación justo durante los ~40 ms de escritura del bloque EEPROM devuelve la configuración de fábrica (nunca una mezcla). Si se quisiera conservar siempre la anterior, habría que usar doble banco con número de secuencia.

