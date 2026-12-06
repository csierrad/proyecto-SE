# Plan de Transformación, Reestructuración y Desarrollo SW — SMA-LAMP (LMDE)

Documento maestro de ingeniería para transformar y adaptar el firmware existente en `lampara-sw/SMA-LAMP/` hasta cumplir íntegramente:
* La especificación oficial del proyecto ([enunciado-v-0-4.md](../enunciado/enunciado-v-0-4.md) y [requisitos-v-0-4.md](../enunciado/requisitos-v-0-4.md)).
* La arquitectura software en 3 capas ([arquitectura-sw.md](./arquitectura-sw.md)) y el diseño SysML/UML ([lampara-design.uml](../lampara-design/lampara-design.uml)).
* El plan de pruebas unitarias, integración y aceptación ([plan-pruebas.md](./plan-pruebas.md)).
* El diseño físico real de la placa PCB ([lampara-hw.kicad_sch](../lampara-hw/lampara-hw.kicad_sch) y [lampara-hw.kicad_pcb](../lampara-hw/lampara-hw.kicad_pcb)).

> **Audiencia de este plan:** Equipo de agentes de desarrollo encargados de ejecutar la refactorización paso a paso. Cada fase indica dependencias, propiedad exclusiva de ficheros, requisitos cubiertos y criterios de aceptación verificables.

---

## 1. Diagnóstico de partida y brechas a resolver

El firmware actual en `lampara-sw/SMA-LAMP/` está escrito en C (XC8 / PIC16F886), compila con un margen amplio de recursos (34,6 % Flash, 54,1 % RAM en `-O0`) e incluye soluciones técnicas muy aprovechables (aritmética entera sin `float`, compensación térmica del HIH-4000, arranque defensivo antes del I²C y escritura EEPROM no bloqueante con checksum XOR). Sin embargo, presenta **9 brechas concretas** respecto a nuestra especificación y hardware que este plan corrige:

| ID | Brecha detectada en el código actual (`SMA-LAMP`) | Impacto / Requisito afectado | Solución en este plan |
| :---: | :--- | :--- | :--- |
| **G-01** | **Conflicto de pines SPI con la PCB real**: `lib/spi-master-v1.h` usa `RC5` (reloj) y `RC0` (datos) y `src/leds.c` pone `TRISC5=0, TRISC0=0`; en `lampara-hw.kicad_pcb` `/SCK` es **`RC0` (pin 11)** y `/SDO` es **`RC1` (pin 12)** (`RC5` está sin conectar). | **Crítico (HW)**: los LEDs SK9822 no funcionarían en la placa física (`AC-10`, `ENC-30`). | Adaptar `lib/spi-master-v1.h` (`RC0` y `RC1`) y `drv_spi_sw_init()` (`TRISC0=0, TRISC1=0`). Dejar `spi_dat_in` en `RA5` (pin 7 libre en PCB, entrada digital). |
| **G-02** | **Estructura plana acoplada por globales**: `src/` carece de separación por capas y `main.c` concentra arranque, planificador, lectura de sensores y despacho de actuadores mediante variables globales externas. | Desalineación con [arquitectura-sw.md](./arquitectura-sw.md) y [lampara-design.uml](../lampara-design/lampara-design.uml). | Reorganizar en **3 capas** (`drivers/`, `servicios/`, `control/`) con APIs C encapsuladas y un `main.c` mínimo. |
| **G-03** | **Sin escalonamiento temporal en `5 s` y timer con flags booleanos**: `timer.c` usa `flag_10ms` booleano y `main.c` lee los 4 sensores lentos seguidos en `if(flag_5s)` junto al cierre de `1 s`. | Riesgo de perder muestras de ruido (`MO-20`) si el bus I²C / *clock stretching* del iAQ-Core supera el margen de `10 ms`. | Sustituir por `ticks_pendientes` atómico + planificador *Time-Triggered* cíclico `[0..499]` con escalonamiento en ticks `490..493` y cierre de ruido en `% 100 == 99`. |
| **G-04** | **FSM UART RX sin *timeout***: si `SMA-COMP` se desconecta o corta una trama a medias, `protocolo.c` queda esperando bytes indefinidamente. | Incumple robustez ante desconexión (`AP-10`) y prueba `PI-01`. | Añadir temporizador de *timeout* RX de `200 ms` (`20` ticks de `10 ms`) que reinicia la FSM a `ESPERA_CABECERA`. |
| **G-05** | **Tramas de sensores incompletas (`0x01`, `0x02`, `0x03`) y gestión parcial de `FERR`/rangos**: actualmente solo se envían `0x00` (ruido) y `0x06` (temp); `0x01` (luz), `0x02` (CO2) y `0x03` (humedad) están omitidas; `uart.c` no filtra `FERR`. | Incumple `MO-30`, `MO-40`, `PC-20`, `ENC-20`. | Implementar envío completo de las 5 tramas de sensores y validación configurable centralizada en `config_sistema.h` (longitud, *endianness*, escala humedad, política *warm-up* CO2 y rangos). |
| **G-06** | **Bus I²C sin *timeout*** (`wait_MSSP()` en `lib/i2c-v2.c` hace `while(!SSPIF);` infinito). | Riesgo de bloqueo total en arranque o bucle principal (`R-I2C-01`), desalineado con §4.8 de `arquitectura-sw.md` y `Driver_I2C.TIMEOUT_MS` en SysML. | Añadir protección por *timeout* configurable en la capa I²C con recuperación limpia del MSSP (`SSPEN=0/1`) y retorno de error no bloqueante. |
| **G-07** | **Desalineación menor en persistencia EEPROM**: retardo `1 s` vs `2 s` y sin guardado inicial en primer encendido; variables globales expuestas. | Diferencia menor frente a `arquitectura-sw.md` §4.3/§4.7 y `SEQ_Arranque_Sistema`. | Conservar la máquina no bloqueante de 9 etapas + `MAGIC + VERSION + XOR` (superior a la inicial), encapsular su API, parametrizar retardo (`200 ticks = 2 s` por defecto) y solicitar guardado inicial en primer encendido. |
| **G-08** | **Ausencia del arnés de pruebas `-DTEST_*`**: `main.c` no soporta las 9 configuraciones de prueba de [plan-pruebas.md](./plan-pruebas.md) ni pin de medida WCET (`PI-02`). | Impide ejecutar el plan de pruebas hardware/integración sin duplicar proyectos. | Crear módulo `tests/` en C con las 9 pruebas activables por macro (`TEST_BLINK`..`TEST_PROTOCOL`) e instrumentación opcional de pin libre `RB0`. |
| **G-09** | **Ficheros inútiles, duplicados y obsoletos**: segundo `.gitignore`, `.gitattributes`, `CLAUDE.md`, `docs/datasheets/` (PDFs duplicados de `hojas-tecnicas/`), `evidencias/` antiguas, `uart_*.txt` sueltos en raíz y documentación contradictoria. | Ruido en el repositorio, incoherencia documental y riesgo de confusión entre versiones. | Limpieza completa, fusión de reglas en el único `.gitignore` de la raíz del proyecto, rescate de `PIC16F88X.pdf` hacia `hojas-tecnicas/` y actualización del proyecto MPLAB X. |

---

## 2. Principios técnicos, restricciones y estándar de código C

Todo el equipo de agentes debe cumplir **estrictamente** estas reglas en todos los ficheros:

### 2.1. Restricciones de plataforma (PIC16F886 + XC8)
1. **Lenguaje 100 % C** (`*.c` / `*.h`) compilable con **MPLAB X + Microchip XC8** (`#include <xc.h>` y `<stdint.h>` / `<stdbool.h>` o `uint8_t`/`uint16_t` estándar). Prohibido C++, scripts externos en el firmware, Arduino o frameworks ajenos.
2. **Sin aritmética en punto flotante** (`float`/`double` prohibidos): todas las conversiones físicas se implementan en aritmética entera (`uint16_t` / `uint32_t`) con redondeo entero.
3. **Sin memoria dinámica** (`malloc`/`free` prohibidos) y **sin punteros a función** (evitar sobrecoste sobre el *compiled stack* de XC8).
4. **Sin recursión y profundidad de llamadas controlada**: el PIC16F886 tiene una **pila hardware fija de 8 niveles**; la cadena de llamadas desde `main()` no debe superar **5 niveles** para reservar al menos 2–3 niveles a la ISR.
5. **Presupuesto de memoria objetivo** (en `-O0` de XC8):
   * **RAM**: `< 260 / 368 bytes` (`< 70 %`).
   * **Flash**: `< 5000 / 8192 palabras` (`< 62 %`).
6. **ISRs mínimas y no bloqueantes**: dentro de `void __interrupt() isr(void)` nunca se llama a ADC, I²C, SPI, EEPROM, retardos (`__delay_*`) ni al parser del protocolo. Solo captura de flags/bytes y servicio TX.
7. **Concurrencia segura**: toda variable compartida entre ISR y bucle principal se declara `volatile`. Operaciones de lectura-modificación-escritura desde `main()` sobre contadores modificados por la ISR (`ticks_pendientes`) se protegen con una sección crítica mínima (`INTCONbits.GIE = 0; ... INTCONbits.GIE = 1;`).
8. **Prohibido `__delay_ms()` en régimen permanente (`RUNNING`)**: únicamente se permite `__delay_us(20)` para el tiempo de adquisición del ADC (`T_ACQ`), y `__delay_ms()` únicamente dentro de los tests aislados (`TEST_BLINK`, `TEST_PWM`, `TEST_SPI`).

### 2.2. Mapa de pines definitivo (coherente 100 % con `lampara-hw.kicad_pcb`)

| Pin PIC | Puerto | Señal PCB (`lampara-hw`) | Periférico / Módulo | Dirección | Notas de configuración |
| :---: | :--- | :--- | :--- | :---: | :--- |
| 1 | `RE3/MCLR` | `/MCLR` | ICSP (`R1 = 5 kΩ`) | Entrada | `MCLRE = ON` |
| 2 | `RA0/AN0` | `/AN0` | ADC — **Ruido** (`MO-10`) | Analógica | `TRISA0 = 1`, `ANSEL<0> = 1` |
| 3 | `RA1/AN1` | `/AN1` | ADC — **Humedad HIH-4000** | Analógica | `TRISA1 = 1`, `ANSEL<1> = 1` |
| 4 | `RA2/AN2` | `/AN2` | ADC — **Temperatura LM35** | Analógica | `TRISA2 = 1`, `ANSEL<2> = 1`, `CVREF = OFF` |
| 7 | `RA5/AN4` | *(Libre)* | `spi_dat_in` (sin uso) | Entrada D | `TRISA5 = 1`, `ANSEL<4> = 0` |
| 8, 19 | `VSS` | `GND` | Masa | — | — |
| 9, 10 | `RA7/RA6` | `OSC1/OSC2` | Cristal `20 MHz` (`Y1`, `22 pF`) | — | `FOSC = HS`, `OSCCONbits.SCS = 0` |
| **11** | **`RC0`** | **`/SCK`** | **SPI SW — Reloj SK9822** | **Salida** | **`TRISC0 = 0`, `T1OSCEN = 0`** |
| **12** | **`RC1`** | **`/SDO`** | **SPI SW — Datos SK9822** | **Salida** | **`TRISC1 = 0`, `CCP2` sin uso** |
| 13 | `RC2/CCP1` | `/CCP1` | ECCP1 PWM — **Ventilador** | Salida | `25 kHz` (`PR2 = 199`, Timer2 1:1) |
| 14 | `RC3/SCL` | `/SCL` | MSSP I²C (`100 kHz`) | E/S OD | `TRISC3 = 1`, `SSPADD = 49` |
| 15 | `RC4/SDA` | `/SDA` | MSSP I²C (`100 kHz`) | E/S OD | `TRISC4 = 1`, `SMP = 1` |
| 17 | `RC6/TX` | `/TX` | EUSART TX (`9600 8N1`) | Salida | `SPEN = 1`, `TXEN = 1` |
| 18 | `RC7/RX` | `/RX` | EUSART RX (`9600 8N1`) | Entrada | `SPEN = 1`, `CREN = 1`, `RCIE = 1` |
| 20 | `VDD` | `+5V` | Alimentación `5 V` (`LM7805`) | — | — |
| 21 | `RB0` | *(Libre)* | **Pin debug/test** (`PB-04`, `PU-01`, `PI-02`) | Salida D | `ANSELH = 0x00`; conmutado solo en tests o modo WCET |
| 27, 28 | `RB6/RB7` | `/ICSPCLK`, `/ICSPDAT` | ICSP (`PICkit 3`) | E/S | `LVP = OFF` |

### 2.3. Estándar obligatorio de documentación y comentarios en el código C

Cada fichero `.h` y `.c` debe quedar **autoexplicativo** para revisión docente y mantenimiento:

1. **Cabecera de fichero obligatoria** (en todos los `.h` y `.c`):
   ```c
   /**
    * @file    drv_timer.c
    * @brief   Driver de base de tiempos de 10 ms basado en Timer1 (PIC16F886).
    * @layer   Capa 1 - HAL / Drivers Hardware
    * @reqs    MO-20, MO-30
    * @hw      Timer1 interno (Fosc/4 = 5 MHz, prescaler 1:1, recarga 0x3CB0).
    */
   ```
2. **Documentación de cada función pública en `.h`** (estilo Doxygen):
   * `@brief`: propósito exacto en una frase.
   * `@param`: significado, unidad y rango válido de cada parámetro.
   * `@return`: significado exacto del valor devuelto.
   * `@note`: indicar explícitamente si es **no bloqueante**, **bloqueante acotada**, si **solo se llama desde `main()`** o **solo desde la ISR**.
3. **Comentarios internos de implementación en `.c`**:
   * **Configuración de registros**: comentar el porqué de cada bit/valor con la fórmula o referencia del datasheet `PIC16F88X` (p. ej., `SSPADD = 49` → `20 MHz / (4 * 100 kHz) - 1`).
   * **Algoritmos y fórmulas físicas**: escribir la ecuación original del datasheet del sensor antes de la versión entera equivalente y justificar el término de redondeo y las saturaciones.
   * **Máquinas de estado**: comentar cada `case` indicando evento esperado, acción y transición siguiente.
   * **Secciones críticas y concurrencia**: explicar en comentario por qué se desactiva `GIE` o por qué una variable `volatile` es segura sin lock.
4. **Codificación de caracteres**: guardar todos los `.c` y `.h` en **UTF-8** (sin BOM) o ASCII limpio, configurando coherentemente `nbproject/project.xml` (`UTF-8`) para evitar caracteres corruptos en MPLAB X.

---

## 3. Estructura de directorios objetivo y plan de limpieza

### 3.1. Limpieza de ficheros inútiles, duplicados y obsoletos

| Ruta actual | Acción | Motivo |
| :--- | :--- | :--- |
| `lampara-sw/SMA-LAMP/.gitignore` | **Fusionar y ELIMINAR** | Existe ya un `.gitignore` en la raíz del proyecto ([.gitignore](file:///home/carlos/Desktop/SE/proyecto/.gitignore)). Trasladar ahí las exclusiones de MPLAB X (`lampara-sw/SMA-LAMP/build/`, `dist/`, `debug/`, `nbproject/private/`, `nbproject/Makefile-local-*.mk`, `nbproject/Makefile-genesis.properties`, `*.log`, `*.lck`) y eliminar el segundo `.gitignore`. |
| `lampara-sw/SMA-LAMP/.gitattributes` | **ELIMINAR** | Innecesario tras eliminar las copias de PDFs y evidencias internas. |
| `lampara-sw/SMA-LAMP/CLAUDE.md` | **ELIMINAR** | Instrucciones heredadas de otro flujo que contradicen este plan (prohibían reestructurar y adaptar los pines de `lib/`). |
| `lampara-sw/SMA-LAMP/docs/datasheets/PIC16F88X.pdf` | **MOVER** a `hojas-tecnicas/Microcontroller - PIC16F88X.pdf` | Es el **único** datasheet que no existía aún en `hojas-tecnicas/`. |
| Resto de `lampara-sw/SMA-LAMP/docs/datasheets/*.pdf` (10 ficheros) | **ELIMINAR** | Duplicados exactos de `hojas-tecnicas/`. |
| `lampara-sw/SMA-LAMP/docs/enunciado-v-0-4.pdf` y `requisitos-v-0-4.pdf` | **ELIMINAR** | Duplicados exactos de `enunciado/`. |
| `lampara-sw/SMA-LAMP/docs/*.md` y `SMA-LAMP_Memoria_de_validacion_R1.pdf` | **ELIMINAR** (toda la carpeta `SMA-LAMP/docs/`) | Describen la arquitectura anterior (plana, pines `RC5/RC0`, sin escalonamiento, sin timeout RX) y generarían contradicciones con `lampara-sw/arquitectura-sw.md` y `lampara-sw/plan-pruebas.md`. |
| `lampara-sw/SMA-LAMP/evidencias/` | **ELIMINAR** | Contienen `.hex`/`.map`/`.mum` y fuentes `pre-limpieza-cosmetica` de una versión obsoleta. |
| `lampara-sw/SMA-LAMP/uart_leds.txt` y `uart_ventilador.txt` | **ELIMINAR** (o consolidar en `tests/estimulos/`) | Ficheros sueltos en la raíz; centralizar todos los estímulos de simulación en `tests/estimulos/`. |
| `lampara-sw/SMA-LAMP/test/` | **RENOMBRAR / MOVER** a `tests/estimulos/` | Integrar junto al código de pruebas unitarias. |
| `lampara-hw/~lampara-hw.kicad_pro.lck` | **Ignorar** vía `.gitignore` raíz (`*.lck`) | Fichero temporal de bloqueo de KiCad (no borrar si KiCad está abierto). |

### 3.2. Árbol de directorios limpio objetivo en `lampara-sw/SMA-LAMP/`

La nueva organización refleja **1 a 1** la arquitectura por capas de [arquitectura-sw.md](./arquitectura-sw.md) y los paquetes de [lampara-design.uml](../lampara-design/lampara-design.uml):

```text
lampara-sw/
├── arquitectura-sw.md                  (Documento maestro de arquitectura SW)
├── plan-pruebas.md                     (Protocolo maestro de pruebas HW/SW)
├── plan-desarrollo-sw.md               (Este plan de transformación)
└── SMA-LAMP/                           (Proyecto MPLAB X + XC8 en C)
    ├── Makefile                        (Makefile raíz de MPLAB X)
    ├── README.md                       (Guía breve de compilación, pines y configuraciones)
    ├── nbproject/                      (Configuración MPLAB X actualizada con las nuevas rutas)
    │   ├── configurations.xml
    │   ├── project.xml
    │   └── Makefile-*.mk
    ├── lib/                            (Librerías base de la asignatura adaptadas)
    │   ├── i2c-v2.h
    │   ├── i2c-v2.c                    (Con soporte de timeout configurable)
    │   ├── spi-master-v1.h             (Pines adaptados a PCB real: RC0=SCK, RC1=SDO, RA5=SDI)
    │   └── spi-master-v1.c
    ├── include/                        (Cabeceras organizadas por capa)
    │   ├── config/
    │   │   ├── config_sistema.h        (Reloj, pines, parámetros protocolo, defaults, debug WCET)
    │   │   └── tipos_sistema.h         (Enums y structs comunes: CodigoComando_t, NivelRuido_t, DatosLEDs_t, TramaUART_t)
    │   ├── drivers/
    │   │   ├── drv_timer.h
    │   │   ├── drv_uart.h
    │   │   ├── drv_adc.h
    │   │   ├── drv_i2c.h
    │   │   ├── drv_spi_sw.h
    │   │   ├── drv_pwm.h
    │   │   └── drv_eeprom.h
    │   ├── servicios/
    │   │   ├── sensores/
    │   │   │   ├── srv_ruido.h
    │   │   │   ├── srv_temperatura.h
    │   │   │   ├── srv_humedad.h
    │   │   │   ├── srv_luminosidad.h
    │   │   │   └── srv_co2.h
    │   │   ├── actuadores/
    │   │   │   ├── srv_leds.h
    │   │   │   └── srv_ventilador.h
    │   │   ├── srv_comunicaciones.h
    │   │   └── srv_persistencia.h
    │   ├── control/
    │   │   ├── gestor_arranque.h
    │   │   └── planificador.h
    │   └── tests/
    │       └── pruebas_sistema.h
    ├── src/                            (Implementaciones C espejando include/)
    │   ├── main.c                      (Config bits, ISR única y punto de entrada app/tests)
    │   ├── drivers/
    │   │   ├── drv_timer.c
    │   │   ├── drv_uart.c
    │   │   ├── drv_adc.c
    │   │   ├── drv_i2c.c
    │   │   ├── drv_spi_sw.c
    │   │   ├── drv_pwm.c
    │   │   └── drv_eeprom.c
    │   ├── servicios/
    │   │   ├── sensores/
    │   │   │   ├── srv_ruido.c
    │   │   │   ├── srv_temperatura.c
    │   │   │   ├── srv_humedad.c
    │   │   │   ├── srv_luminosidad.c
    │   │   │   └── srv_co2.c
    │   │   ├── actuadores/
    │   │   │   ├── srv_leds.c
    │   │   │   └── srv_ventilador.c
    │   │   ├── srv_comunicaciones.c
    │   │   └── srv_persistencia.c
    │   ├── control/
    │   │   ├── gestor_arranque.c
    │   │   └── planificador.c
    │   └── tests/
    │       └── pruebas_sistema.c       (Implementación condicional #if defined(TEST_...) de las 9 pruebas)
    └── tests/
        └── estimulos/                  (Estímulos de simulador MPLAB X: uart_rx_leds.txt, uart_rx_ventilador_*.txt)
```

> **Nota para XC8 / MPLAB X**: configurar `extra-include-directories` en `nbproject/configurations.xml` con `include;lib` y usar `#include "config/config_sistema.h"`, `#include "drivers/drv_uart.h"`, `#include "servicios/sensores/srv_ruido.h"`, `#include "control/planificador.h"`, etc. Esto evita colisiones de nombres y hace explícita la capa desde cada `#include`.

---

## 4. Plan de ejecución por fases para equipo de agentes

```text
[Fase 0: Limpieza y esqueleto]  (1 agente — bloqueante)
              │
              ▼
[Fase 1: Config + Capa 1 Drivers + lib/]  (3 agentes en paralelo)
   ├── WP-1A: config/ + drv_timer + drv_uart
   ├── WP-1B: drv_adc + drv_pwm + drv_eeprom
   └── WP-1C: lib/ (SPI/I2C) + drv_i2c + drv_spi_sw
              │
              ▼
[Fase 2: Capa 2 Servicios]  (4 agentes en paralelo)
   ├── WP-2A: servicios/sensores/ (ruido, temp, hum, luz, co2)
   ├── WP-2B: servicios/actuadores/ (leds, ventilador)
   ├── WP-2C: srv_comunicaciones (FSM RX + timeout + Codec TX)
   └── WP-2D: srv_persistencia (EEPROM no bloqueante + retardo)
              │
              ▼
[Fase 3: Capa 3 Control + main.c]  (1 agente integrador)
   └── WP-3A: gestor_arranque + planificador + main.c
              │
              ▼
[Fase 4: Pruebas en C + Proyecto MPLAB X]  (2 agentes en paralelo)
   ├── WP-4A: tests/pruebas_sistema.{h,c} + tests/estimulos/
   └── WP-4B: nbproject/configurations.xml + project.xml + README.md
              │
              ▼
[Fase 5: Auditoría QA, trazabilidad y validación]  (1 agente revisor)
```

---

### FASE 0 — Limpieza del repositorio y creación del esqueleto de directorios

* **Agente**: `Agente-Infraestructura` (ejecución única previa al resto).
* **Tareas exactas**:
  1. Mover `lampara-sw/SMA-LAMP/docs/datasheets/PIC16F88X.pdf` → `hojas-tecnicas/Microcontroller - PIC16F88X.pdf`.
  2. Fusionar las reglas útiles de `lampara-sw/SMA-LAMP/.gitignore` en el `.gitignore` raíz (`/home/carlos/Desktop/SE/proyecto/.gitignore`), añadiendo también `*.lck`.
  3. Eliminar ficheros inútiles/duplicados:
     * `lampara-sw/SMA-LAMP/.gitignore`
     * `lampara-sw/SMA-LAMP/.gitattributes`
     * `lampara-sw/SMA-LAMP/CLAUDE.md`
     * `lampara-sw/SMA-LAMP/uart_leds.txt` y `lampara-sw/SMA-LAMP/uart_ventilador.txt`
     * `lampara-sw/SMA-LAMP/docs/` (completa)
     * `lampara-sw/SMA-LAMP/evidencias/` (completa)
  4. Crear la jerarquía de carpetas `include/{config,drivers,servicios/sensores,servicios/actuadores,control,tests}`, `src/{drivers,servicios/sensores,servicios/actuadores,control,tests}` y `tests/estimulos/`.
  5. Mover los ficheros de `lampara-sw/SMA-LAMP/test/uart_rx_*.txt` a `lampara-sw/SMA-LAMP/tests/estimulos/` y eliminar la carpeta vacía `test/`.
  6. **No borrar todavía los `.c`/`.h` antiguos de `src/` e `include/`** hasta que sus módulos equivalentes hayan sido migrados y verificados (o moverlos temporalmente a una referencia durante la migración y borrarlos al cerrar la Fase 3). *Alternativa más limpia para agentes*: leer toda la lógica útil (fórmulas, constantes, registros) durante Fases 1–2 y eliminar los antiguos `.c`/`.h` planos al finalizar la Fase 3.
* **Criterio de aceptación (DoD)**:
  * Solo existe **un único `.gitignore`** en todo el repositorio (en la raíz).
  * No existe `CLAUDE.md`, `SMA-LAMP/.gitattributes`, `SMA-LAMP/docs/` ni `SMA-LAMP/evidencias/`.
  * `hojas-tecnicas/Microcontroller - PIC16F88X.pdf` está presente.
  * Toda la estructura de subdirectorios de §3.2 está creada.

---

### FASE 1 — Configuración común, librerías base y Capa 1 (Drivers HAL)

Puede ejecutarse en **3 agentes en paralelo** (propiedad disjunta de ficheros).

#### WP-1A: Configuración común, Tipos, Timer y UART
* **Ficheros asignados**:
  * `include/config/config_sistema.h`
  * `include/config/tipos_sistema.h`
  * `include/drivers/drv_timer.h`, `src/drivers/drv_timer.c`
  * `include/drivers/drv_uart.h`, `src/drivers/drv_uart.c`
* **Especificación técnica**:
  1. **`config_sistema.h`**: centralizar en un único punto todas las constantes de HW y los parámetros pendientes de confirmar con `SMA-COMP` (ver tabla de §5):
     * `_XTAL_FREQ 20000000UL`
     * Canales ADC: `ADC_CANAL_RUIDO 0`, `ADC_CANAL_HUMEDAD 1`, `ADC_CANAL_TEMPERATURA 2`, `ADC_TACQ_US 20`.
     * Pines SPI SW (coherentes con PCB `lampara-hw`): `RC0` (`SCK`), `RC1` (`SDO`), `RA5` (`SDI` sin uso).
     * Pin de depuración/WCET: `DEBUG_PIN_TRIS TRISBbits.TRISB0`, `DEBUG_PIN PORTBbits.RB0`, macro `#define DEBUG_WCET_HABILITADO 0`.
     * Temporización: `TICK_PERIODO_MS 10`, `PLANIF_TICKS_CICLO 500`, `PLANIF_TICKS_SEGUNDO 100`, ticks escalonados `TICK_TEMP 490`, `TICK_HUM 491`, `TICK_LUZ 492`, `TICK_CO2 493`.
     * Protocolo UART: baudrate (`9600`), `UART_RX_BUF_TAM 16`, `UART_TX_BUF_TAM 64`, `PROTO_CABECERA 0xAA`, `PROTO_TIMEOUT_RX_TICKS 20` (`200 ms`), y macros configurables para `PROTO_MODO_LONGITUD`, `PROTO_BIG_ENDIAN`, `PROTO_HUMEDAD_DECIMAS`, `PROTO_CO2_ENVIAR_EN_WARMUP`, `PROTO_VALIDAR_RANGOS`, `LEDS_NUM`.
     * Persistencia: `PERS_MAGIC 0xA5`, `PERS_VERSION 0x01`, `PERS_RETARDO_TICKS 200` (`2 s`, coherente con `arquitectura-sw.md` y SysML), valores por defecto `PERS_DEF_ROJO 255`, `PERS_DEF_VERDE 255`, `PERS_DEF_AZUL 255`, `PERS_DEF_BRILLO 16`, `PERS_DEF_VENTILADOR 0`.
     * I²C: `I2C_SSPADD_100KHZ 49`, `I2C_TIMEOUT_HABILITADO 1`, `I2C_TIMEOUT_CICLOS 5000U`.
  2. **`tipos_sistema.h`**: definir los tipos exactos del modelo SysML (`CodigoComando_t`, `NivelRuido_t`, `DatosLEDs_t`, `TramaUART_t`, `EstadoCO2_t`). Usar `uint8_t` / `uint16_t` de `<stdint.h>` y `typedef struct` compactos.
  3. **`drv_timer.{h,c}`**:
     * Migrar la configuración probada de Timer1 (`TMR1CS=0`, prescaler `1:1`, `T1OSCEN=0`, `TMR1GE=0`, recarga `0x3CB0` = 50 000 cuentas = `10 ms` a `Fcy = 5 MHz`).
     * Exponer:
       * `void drv_timer_init(void);`
       * `void drv_timer_isr(void);` → recarga Timer1, limpia `TMR1IF` e incrementa `volatile uint8_t ticks_pendientes` (saturado en 255, incrementando `drv_timer_err_desborde` si satura).
       * `uint8_t drv_timer_consumir_tick(void);` → entra en sección crítica mínima (`GIE = 0`), comprueba si `ticks_pendientes > 0`, decrementa y devuelve `1` (o `0` si vacío), restaurando `GIE`.
  4. **`drv_uart.{h,c}`**:
     * Migrar configuración EUSART `9600 8N1` (`Fosc = 20 MHz`, `BRGH = 0`, `BRG16 = 0`, `SPBRG = 32` → 9470 bps, error `-1,36 %`; documentar en comentario la alternativa `BRGH = 1, SPBRG = 129` → 9615 bps, error `+0,16 %` para fácil ajuste si se desea mayor precisión).
     * Conservar buffers circulares `rx_buf[16]` y `tx_buf[64]` e ISRs cortas.
     * **Mejora obligatoria respecto al código anterior**: en `drv_uart_isr_rx()`, comprobar `RCSTAbits.FERR` **antes** de leer `RCREG`; si `FERR == 1`, leer `RCREG` para descartar el byte con error de framing e incrementar `uart_err_ferr` en lugar de encolar basura. Mantener recuperación de `OERR` (`CREN = 0; CREN = 1;`).
     * Exponer API encapsulada: `drv_uart_init()`, `drv_uart_isr_rx()`, `drv_uart_isr_tx()`, `drv_uart_hay_dato()`, `drv_uart_leer_byte()`, `drv_uart_tx_libre()`, `drv_uart_enviar_byte()`, `drv_uart_encolar_bloque(const uint8_t *datos, uint8_t len)`.
* **DoD**: Cero variables globales de buffer expuestas directamente fuera de los `.c` (solo getters de diagnóstico si hacen falta), comentarios completos en cada registro.

#### WP-1B: Drivers de ADC, PWM y EEPROM
* **Ficheros asignados**:
  * `include/drivers/drv_adc.h`, `src/drivers/drv_adc.c`
  * `include/drivers/drv_pwm.h`, `src/drivers/drv_pwm.c`
  * `include/drivers/drv_eeprom.h`, `src/drivers/drv_eeprom.c`
* **Especificación técnica**:
  1. **`drv_adc.{h,c}`**:
     * Reutilizar la configuración verificada de `src/adc.c`: desactivar `C1ON`, `C2ON`, `VREN`, `VROE`; `TRISA<2:0> = 1`, `ANSEL = 0x07` (`AN0..AN2` analógicos; `AN3`, `AN4/RA5` digitales), `ANSELH = 0x00` (`RB0..RB5` digitales); `ADFM = 1`, `VCFG1 = VCFG0 = 0`, `ADCS = 10` (`Fosc/32`, `TAD = 1,6 µs`), `ADON = 1`.
     * API: `void drv_adc_init(void);`, `uint16_t drv_adc_leer_canal(uint8_t canal);` (selecciona `CHS`, espera `ADC_TACQ_US`, lanza `GO_nDONE`, espera fin y devuelve 10 bits).
  2. **`drv_pwm.{h,c}`**:
     * Reutilizar el procedimiento oficial §11.5.7 de `src/ventilador.c`: `RC2/CCP1` salida simple (`P1A`), `PR2 = 199`, prescaler Timer2 `1:1` (`25 kHz`, 800 pasos de duty), arranque seguro a `0 %`.
     * API: `void drv_pwm_init(void);`, `void drv_pwm_fijar_duty_pct(uint8_t porcentaje);`, `uint8_t drv_pwm_obtener_duty_pct(void);` (saturando localmente en `100` como protección HW).
  3. **`drv_eeprom.{h,c}`**:
     * Reutilizar exactamente el excelente acceso no bloqueante de `src/eeprom.c` (Ej. 10-1 y Ej. 10-2 + AN576 del datasheet).
     * API: `uint8_t drv_eeprom_leer_byte(uint8_t direccion);`, `uint8_t drv_eeprom_esta_libre(void);`, `uint8_t drv_eeprom_iniciar_escritura(uint8_t direccion, uint8_t dato);`, `uint8_t drv_eeprom_leer_y_limpiar_wrerr(void);`.
* **DoD**: Encapsulación limpia, documentación completa de cada registro y secuencia crítica `0x55/0xAA`.

#### WP-1C: Adaptación de `lib/` (SPI + I²C) y Drivers `drv_spi_sw` y `drv_i2c`
* **Ficheros asignados**:
  * `lib/spi-master-v1.h`, `lib/spi-master-v1.c`
  * `lib/i2c-v2.h`, `lib/i2c-v2.c`
  * `include/drivers/drv_spi_sw.h`, `src/drivers/drv_spi_sw.c`
  * `include/drivers/drv_i2c.h`, `src/drivers/drv_i2c.c`
* **Especificación técnica**:
  1. **`lib/spi-master-v1.h`** (corrección crítica **G-01**):
     * Cambiar líneas 11 y 12 para alinear con la PCB real `lampara-hw`:
       ```c
       #define spi_clk     PORTCbits.RC0   /* Pin 11: /SCK en PCB lampara-hw */
       #define spi_dat_out PORTCbits.RC1   /* Pin 12: /SDO en PCB lampara-hw */
       #define spi_dat_in  PORTAbits.RA5   /* Pin 7: libre en PCB, no usado por SK9822 */
       ```
     * Documentar en comentario de cabecera la adaptación respecto a la versión original del profesor (`RC5`/`RC0` → `RC0`/`RC1`). No alterar la lógica de `spi_write_read()` en `lib/spi-master-v1.c`.
  2. **`drv_spi_sw.{h,c}`**:
     * `void drv_spi_sw_init(void);`: configura `TRISCbits.TRISC0 = 0`, `TRISCbits.TRISC1 = 0`, `TRISAbits.TRISA5 = 1`, `spi_clk = 0`, `spi_dat_out = 0`.
     * `void drv_spi_sw_enviar_byte(uint8_t dato);`: llama a `(void)spi_write_read((char)dato);`.
     * `void drv_spi_sw_enviar_trama(const uint8_t *datos, uint8_t longitud);`: envía secuencia de bytes.
  3. **`lib/i2c-v2.{h,c}` y `drv_i2c.{h,c}`** (corrección **G-06**):
     * Mantener la API base de `i2c-v2.h` para compatibilidad, añadiendo soporte de *timeout* controlado por `I2C_TIMEOUT_HABILITADO` (en `config_sistema.h`):
       * Añadir un flag interno o valor de retorno de timeout (`uint8_t i2c_timeout_ocurrido(void)` / `void i2c_limpiar_timeout(void)`) para que `wait_MSSP()` cuente hasta `I2C_TIMEOUT_CICLOS` en lugar de colgarse infinitamente.
       * Si ocurre timeout, abortar la operación en `drv_i2c_recuperar_bus()` reiniciando el módulo MSSP (`SSPCONbits.SSPEN = 0; SSPCONbits.SSPEN = 1; PIR1bits.SSPIF = 0;`) para dejar el bus limpio sin bloquear el bucle principal.
       * Si el profesor exigiera compilar sin timeout (versión literal `i2c-v2.c`), poner `#define I2C_TIMEOUT_HABILITADO 0` revierte al comportamiento original en una sola línea.
     * **`drv_i2c.{h,c}`**:
       * `void drv_i2c_init(void);`: configuración MSSP a `100 kHz` (`TRISC3 = 1`, `TRISC4 = 1`, `SSPADD = 49`, `SMP = 1`, `CKE = 0`, `SSPCON2 = 0x00`, `SSPCON = 0x28`, `SSPIE = 0`, `SSPIF = 0`).
       * Primitivas encapsuladas con chequeo de timeout y retorno de estado (`1` = OK / ACK, `0` = NACK o timeout):
         * `uint8_t drv_i2c_start(void);`
         * `uint8_t drv_i2c_rstart(void);`
         * `uint8_t drv_i2c_stop(void);`
         * `uint8_t drv_i2c_escribir_byte(uint8_t dato);`
         * `uint8_t drv_i2c_leer_byte(uint8_t enviar_ack, uint8_t *dato_out);`
         * `void drv_i2c_recuperar_bus(void);`
       * Incluir también un helper de diagnóstico `uint8_t drv_i2c_sondear_direccion(uint8_t dir_7bits);` (solo para escaneo en `TEST_I2C`, **con aviso en comentario de NO sondear en escritura la dirección `0x5A` del `iAQ-Core`**; para `iAQ-Core` sondear siempre en lectura `0xB5`).
* **DoD**: Pines SPI coinciden al 100 % con `lampara-hw.kicad_pcb`; I²C no puede colgar `main()` cuando `I2C_TIMEOUT_HABILITADO == 1`.

---

### FASE 2 — Capa 2 (Servicios: Sensores, Actuadores, Comunicaciones y Persistencia)

Puede ejecutarse en **4 agentes en paralelo** tras terminar la Fase 1.

#### WP-2A: Servicios de Sensores (`servicios/sensores/`)
* **Ficheros asignados**:
  * `include/servicios/sensores/srv_ruido.h`, `src/servicios/sensores/srv_ruido.c`
  * `include/servicios/sensores/srv_temperatura.h`, `src/servicios/sensores/srv_temperatura.c`
  * `include/servicios/sensores/srv_humedad.h`, `src/servicios/sensores/srv_humedad.c`
  * `include/servicios/sensores/srv_luminosidad.h`, `src/servicios/sensores/srv_luminosidad.c`
  * `include/servicios/sensores/srv_co2.h`, `src/servicios/sensores/srv_co2.c`
* **Especificación técnica**:
  1. **`srv_ruido`** (`MO-10`, `MO-20`, `PC-30`):
     * Estado encapsulado (`static NivelRuido_t max_ruido_seg;`).
     * `void srv_ruido_init(void);`
     * `NivelRuido_t srv_ruido_clasificar(uint16_t valor_adc);` (`<= 400` → `RUIDO_BAJO (0)`, `<= 900` → `RUIDO_INTERMEDIO (1)`, `> 900` → `RUIDO_ALTO (2)`).
     * `void srv_ruido_muestrear(void);` (lee `ADC_CANAL_RUIDO`, clasifica y actualiza `max_ruido_seg` si supera el máximo).
     * `NivelRuido_t srv_ruido_obtener_y_resetear_maximo(void);` (devuelve `max_ruido_seg` y lo reinicia a `RUIDO_BAJO`).
  2. **`srv_temperatura`** (`MO-30`, `MO-40`, `PC-50`):
     * `uint8_t srv_temperatura_convertir(uint16_t adc);` → `((uint32_t)adc * 500UL + 512UL) / 1024UL`, saturado en `255`.
     * `uint8_t srv_temperatura_leer(void);` (lee `ADC_CANAL_TEMPERATURA`, convierte, guarda internamente y devuelve `°C` enteros sin decimales).
     * `uint8_t srv_temperatura_obtener_ultima(void);` (usado por `srv_humedad` en el tick siguiente `491` para compensación térmica).
  3. **`srv_humedad`** (`MO-30`, `MO-40`, `PC-20`):
     * Conservar la excelente fórmula entera con compensación térmica de `src/humedad.c` (datasheet HIH-4000, ratiométrica + compensación `True RH = RH / (1.0546 - 0.00216 * T)`).
     * `uint16_t srv_humedad_convertir_decimas(uint16_t adc, uint8_t temp_c);` (devuelve `0..1000`, décimas de `% RH`).
     * `uint16_t srv_humedad_leer(uint8_t temp_c);` (devuelve en décimas o en `%` entero redondeado según `PROTO_HUMEDAD_DECIMAS` al preparar trama, guardando siempre el valor en décimas internamente).
  4. **`srv_luminosidad`** (`ENC-20`, `MO-30`, `MO-40`, `PC-20`):
     * Migrar lógica de `src/veml7700.c` usando `drv_i2c_*` (con control de timeout):
       * `void srv_luminosidad_init(void);` escribe `ALS_CONF_0 = 0x1800` (`gain x1/4`, `IT = 100 ms`), actualizando flags internos `configurado` y `disponible` (`DD-61`).
       * `uint8_t srv_luminosidad_leer(uint16_t *lux_out);` lee `0x04` (LSB primero, MSB después) y convierte `((uint32_t)cuentas * 2304UL + 5000UL) / 10000UL`. Si falla ACK o timeout, limpia `disponible` y conserva última medida válida.
       * `uint8_t srv_luminosidad_esta_disponible(void);` y `uint8_t srv_luminosidad_esta_configurado(void);`.
  5. **`srv_co2`** (`ENC-20`, `MO-30`, `MO-40`, `PC-20`):
     * Migrar lógica de `src/iaq_core.c` usando `drv_i2c_*`:
       * **Regla crítica del datasheet**: **NUNCA** escribir al `iAQ-Core` (`0xB4` prohibido); solo lectura de 3 bytes con `0xB5` (`byte0 MSB`, `byte1 LSB`, `byte2 status`).
       * `void srv_co2_init(void);` inicializa estado a `CO2_SIN_LEER` (sin transacción I²C).
       * `EstadoCO2_t srv_co2_leer(void);` actualiza `ppm` solo cuando `status == 0x00 (OK)`, distingue `RUNIN (0x10)` → `CO2_CALENTANDO`, `BUSY (0x01)` → `CO2_OCUPADO`, `ERROR (0x80)` → `CO2_ERROR`, NACK/timeout → `CO2_NO_RESPONDE`.
       * `uint8_t srv_co2_esta_listo(void);`, `uint16_t srv_co2_obtener_ppm(void);`, `EstadoCO2_t srv_co2_obtener_estado(void);`.
* **DoD**: Ningún servicio accede directamente a registros hardware (solo vía `drv_*`); funciones de conversión puras separadas de lectura HW para facilitar pruebas unitarias.

#### WP-2B: Servicios de Actuadores (`servicios/actuadores/`)
* **Ficheros asignados**:
  * `include/servicios/actuadores/srv_leds.h`, `src/servicios/actuadores/srv_leds.c`
  * `include/servicios/actuadores/srv_ventilador.h`, `src/servicios/actuadores/srv_ventilador.c`
* **Especificación técnica**:
  1. **`srv_leds`** (`ENC-30`, `AC-10`, `PC-40`):
     * Mantiene estado encapsulado `static DatosLEDs_t estado_actual;`.
     * `void srv_leds_init(void);` inicializa `drv_spi_sw_init()` sin emitir color (evita parpadeo antes de aplicar la configuración restaurada).
     * `void srv_leds_fijar(const DatosLEDs_t *datos);`: limita `brillo <= 31`, emite trama SK9822 vía `drv_spi_sw_enviar_byte()` (start frame `4×0x00`, por cada uno de los `LEDS_NUM` LEDs: `0xE0 | brillo`, `azul`, `verde`, `rojo` — convirtiendo de orden `RGB` del protocolo `PC-40` a orden físico `BGR` del SK9822 — y end frame `4×0xFF` o `(LEDS_NUM + 15) / 16` bytes adicionales si la tira supera 64 LEDs; documentar nota técnica en comentario).
     * `void srv_leds_obtener_estado(DatosLEDs_t *salida);`.
  2. **`srv_ventilador`** (`ENC-30`, `AC-29`/`AC-20`):
     * `void srv_ventilador_init(void);` llama a `drv_pwm_init()` (deja PWM en `0 %`).
     * `void srv_ventilador_fijar_velocidad(uint8_t porcentaje);` limita a `0..100` y llama a `drv_pwm_fijar_duty_pct()`.
     * `uint8_t srv_ventilador_obtener_velocidad(void);`.
* **DoD**: Reordenación `RGB → BGR` documentada y verificada; cero acceso directo a registros `PORTC`/`CCP1`.

#### WP-2C: Servicio de Comunicaciones y Protocolo UART (`srv_comunicaciones`)
* **Ficheros asignados**:
  * `include/servicios/srv_comunicaciones.h`, `src/servicios/srv_comunicaciones.c`
* **Especificación técnica** (`PC-10..PC-50`, `AP-10`, `FSM_Protocolo_UART` de SysML):
  1. **FSM de recepción con *timeout* (`G-04`)**:
     * Estados alineados con SysML: `FSM_ESPERA_CABECERA`, `FSM_ESPERA_LONGITUD`, `FSM_ESPERA_COMANDO`, `FSM_RECIBIENDO_DATOS`, `FSM_ESPERA_CRC_1`, `FSM_ESPERA_CRC_2`, `FSM_TRAMA_VALIDA`.
     * Al recibir `0xAA` en `FSM_ESPERA_CABECERA`, pasa a `FSM_ESPERA_LONGITUD` y carga `contador_timeout = PROTO_TIMEOUT_RX_TICKS` (`20` = `200 ms`). Cada byte recibido dentro de una trama reinicia `contador_timeout = PROTO_TIMEOUT_RX_TICKS`.
     * **`void srv_com_actualizar_timeout(void);`** (llamado cada `10 ms` desde el planificador): si el estado `!= FSM_ESPERA_CABECERA` y `contador_timeout > 0`, decrementa; al llegar a `0`, descarta la trama incompleta, incrementa contador diagnóstico `err_timeout_rx` y vuelve a `FSM_ESPERA_CABECERA`.
     * Validación configurable de `LONGITUD` (`PROTO_MODO_LONGITUD`) y de rangos de comandos recibidos (`0x04`: `pct <= 100`, `0x05`: `brillo <= 31`, controlado por `PROTO_VALIDAR_RANGOS`).
     * Solo se aceptan como ejecutables los comandos de sentido PC → Lámpara (`CMD_VENTILADOR = 0x04`, `CMD_LEDS = 0x05`); comandos de sentido inverso (`0x00..0x03`, `0x06`) se consumen enteros para no perder sincronización y se descartan (`DD-32`). Comandos desconocidos o `CRC != 0x0000` vuelven inmediatamente a `FSM_ESPERA_CABECERA`.
  2. **Codec TX completo para los 5 sensores (`G-05`)**:
     * Función genérica `uint8_t srv_com_enviar_trama(CodigoComando_t cmd, const uint8_t *datos, uint8_t n_datos);` que calcula el campo `LONGITUD` según `PROTO_MODO_LONGITUD`, comprueba espacio suficiente (`n_datos + 5` bytes) en `drv_uart_tx_libre()`, y encola `[0xAA][LONG][CMD][DATOS...][0x00][0x00]` de forma atómica (sin tramas cortadas).
     * Funciones tipadas de conveniencia (resuelven *endianness* en un solo sitio según `PROTO_BIG_ENDIAN`):
       * `uint8_t srv_com_enviar_ruido(NivelRuido_t nivel);` (`0x00`, 1 B)
       * `uint8_t srv_com_enviar_luminosidad(uint16_t lux);` (`0x01`, 2 B)
       * `uint8_t srv_com_enviar_co2(uint16_t ppm);` (`0x02`, 2 B)
       * `uint8_t srv_com_enviar_humedad(uint16_t humedad_valor);` (`0x03`, 2 B)
       * `uint8_t srv_com_enviar_temperatura(uint8_t temp_c);` (`0x06`, 1 B)
  3. **API de extracción de trama recibida**:
     * `uint8_t srv_com_procesar_byte_rx(uint8_t byte);` (devuelve `1` cuando completa una trama válida de actuación).
     * `void srv_com_obtener_trama_rx(TramaUART_t *destino);` (copia la trama y reinicia la FSM a `FSM_ESPERA_CABECERA`).
* **DoD**: Cubre `PC-10..PC-50` y `AP-10`; timeout RX de `200 ms` implementado y verificable; las 5 tramas de sensores listas para transmitirse.

#### WP-2D: Servicio de Persistencia EEPROM (`srv_persistencia`)
* **Ficheros asignados**:
  * `include/servicios/srv_persistencia.h`, `src/servicios/srv_persistencia.c`
* **Especificación técnica** (`ENC-30`, `arquitectura-sw.md` §4.7, `SEQ_Actuacion_y_Persistencia`):
  1. Conservar el formato robusto de 8 bytes en EEPROM de `SMA-LAMP`:
     `[0: MAGIC (0xA5)] [1: VERSION (0x01)] [2: R] [3: G] [4: B] [5: BRILLO] [6: VENT] [7: CHECK (XOR bytes 1..6)]`.
  2. Conservar la máquina no bloqueante de 9 etapas (invalida `MAGIC = 0x00`, escribe solo bytes distintos de `1..7`, valida `MAGIC = 0xA5` al final) apoyada en `drv_eeprom_*`.
  3. Integrar el temporizador de *debounce* internamente en el servicio (encapsulado, sin globales sueltas):
     * `uint8_t srv_persistencia_cargar(DatosLEDs_t *leds_out, uint8_t *vel_out);` devuelve `1` si restauró de EEPROM válida, o `0` si aplicó los valores por defecto (`ENC-30`: blanco `255,255,255`, brillo `16`, ventilador `0 %`).
     * `void srv_persistencia_solicitar_guardado(const DatosLEDs_t *leds, uint8_t vel_pct);` guarda copia deseada y carga/reinicia `contador_retardo = PERS_RETARDO_TICKS` (`200` = `2 s`).
     * `void srv_persistencia_actualizar_temporizador(void);` (llamado cada `10 ms` por el planificador): descuenta `contador_retardo` y al llegar a `0` marca `guardado_pendiente = 1`.
     * `void srv_persistencia_procesar(void);` (llamado en cada vuelta de `main()`): si `drv_eeprom_esta_libre()`, avanza como máximo 1 etapa sin bloquear nunca.
* **DoD**: Escritura 100 % no bloqueante, cero accesos directos a `EECON*`, retardo de *debounce* encapsulado.

---

### FASE 3 — Capa 3 (Control: Gestor de Arranque, Planificador y `main.c`)

* **Agente**: `Agente-Integrador` (tras completar Fases 1 y 2).
* **Ficheros asignados**:
  * `include/control/gestor_arranque.h`, `src/control/gestor_arranque.c`
  * `include/control/planificador.h`, `src/control/planificador.c`
  * `src/main.c`
  * Eliminación de los ficheros planos antiguos en `include/*.h` y `src/*.c` (los 14 originales ya sustituidos por la nueva jerarquía).
* **Especificación técnica**:
  1. **`gestor_arranque.{h,c}`** (`INIT` → `RUNNING`, `ENC-10`, `ENC-20`, `ENC-30`, `SEQ_Arranque_Sistema`):
     * `void gestor_arranque_iniciar_sistema(void);` ejecuta en este orden estricto:
       1. Selección de reloj: `OSCCONbits.SCS = 0;` (cristal HS `20 MHz`). Si `DEBUG_WCET_HABILITADO`, configurar `RB0` como salida a `0`.
       2. Inicializar drivers base: `drv_uart_init()`, `srv_com_init()`, `drv_timer_init()`, `drv_adc_init()`.
       3. Cargar persistencia (`srv_persistencia_cargar(&leds_cfg, &vel_cfg)`). Si devolvió `0` (primer encendido), programar guardado inicial de valores por defecto (`srv_persistencia_solicitar_guardado(&leds_cfg, vel_cfg)`).
       4. Inicializar y aplicar actuadores **antes del I²C** (arranque defensivo): `srv_ventilador_init()`, `srv_leds_init()`, `srv_ventilador_fijar_velocidad(vel_cfg)`, `srv_leds_fijar(&leds_cfg)`.
       5. Inicializar sensores analógicos y bus I²C + sensores digitales: `srv_ruido_init()`, `drv_i2c_init()`, `srv_luminosidad_init()`, `srv_co2_init()`.
       6. Inicializar estado del planificador (`planificador_init()`).
       7. Habilitar interrupciones globales al final (`INTCONbits.PEIE = 1; INTCONbits.GIE = 1;`).
  2. **`planificador.{h,c}`** (`OPERACION_NORMAL`, `MO-20`, `MO-30`, `AP-10`, `SEQ_Monitorizacion_Periodica`, `SEQ_Actuacion_y_Persistencia`):
     * `void planificador_init(void);` pone `indice_tick = 0`.
     * `void planificador_ejecutar_ciclo(void);` (llamado dentro de `while(1)`):
       1. **Eventos asíncronos UART RX** (máxima reactividad): mientras `drv_uart_hay_dato()`, lee byte y lo pasa a `srv_com_procesar_byte_rx()`. Si completa trama válida, la obtiene con `srv_com_obtener_trama_rx()`, aplica `CMD_LEDS` (`srv_leds_fijar`) o `CMD_VENTILADOR` (`srv_ventilador_fijar_velocidad`), y reprograma el guardado diferido (`srv_persistencia_solicitar_guardado`).
       2. **Avance no bloqueante de EEPROM**: llama a `srv_persistencia_procesar()`.
       3. **Tick *Time-Triggered* de `10 ms`**: si `drv_timer_consumir_tick()` devuelve `1`:
          * *(Opcional)* Si `DEBUG_WCET_HABILITADO == 1`, pone `DEBUG_PIN = 1` al entrar y `DEBUG_PIN = 0` al salir (para prueba `PI-02`).
          * **Siempre (cada `10 ms`)**: `srv_ruido_muestrear()`, `srv_com_actualizar_timeout()`, `srv_persistencia_actualizar_temporizador()`.
          * **Escalonamiento de sensores lentos (cada `5 s` exactos, sin coincidir)**:
            * `indice_tick == 490`: lee temperatura (`srv_temperatura_leer()`) y encola trama `0x06`.
            * `indice_tick == 491`: lee humedad compensada con `srv_temperatura_obtener_ultima()` y encola trama `0x03`.
            * `indice_tick == 492`: lee luminosidad (`srv_luminosidad_leer()`); si válida, encola trama `0x01`.
            * `indice_tick == 493`: lee CO2 (`srv_co2_leer()`); si `srv_co2_esta_listo()`, encola `0x02` con `ppm`; si está en *warm-up* (`CO2_CALENTANDO`), aplica política `PROTO_CO2_ENVIAR_EN_WARMUP` (`ENC-20`).
          * **Cierre de ventana de ruido de `1 s` (`indice_tick % 100 == 99`, es decir `99, 199, 299, 399, 499`)**: obtiene y reinicia el máximo (`srv_ruido_obtener_y_resetear_maximo()`) y encola trama `0x00`. *(Al ejecutarse tras `srv_ruido_muestrear()` y fuera de `490..493`, la muestra 100.ª pertenece a la ventana cerrada y nunca colisiona con lecturas I²C).*
          * Incrementar `indice_tick = (indice_tick + 1 >= 500) ? 0 : (indice_tick + 1)`.
  3. **`src/main.c`**:
     * Palabra de configuración (`#pragma config FOSC=HS, WDTE=OFF, PWRTE=ON, MCLRE=ON, CP=OFF, CPD=OFF, BOREN=OFF, IESO=OFF, FCMEN=OFF, LVP=OFF, BOR4V=BOR21V, WRT=OFF`).
     * ISR única (`void __interrupt() isr(void)`) que despacha `TMR1IF` → `drv_timer_isr()`, `RCIF` → `drv_uart_isr_rx()`, `TXIE && TXIF` → `drv_uart_isr_tx()`.
     * Selección en tiempo de compilación en `main()` entre las 9 macros `TEST_*` de [plan-pruebas.md](./plan-pruebas.md#L38-L60) y `app_main()` (que llama a `gestor_arranque_iniciar_sistema()` y entra en `while(1) { planificador_ejecutar_ciclo(); }`).
* **DoD**: `main.c` tiene menos de 90 líneas y es totalmente legible; no queda ningún fichero fuente plano antiguo en `src/` ni `include/`.

---

### FASE 4 — Arnés de pruebas en C y actualización del proyecto MPLAB X

Puede ejecutarse en **2 agentes en paralelo** tras terminar la Fase 3.

#### WP-4A: Implementación de las 9 pruebas en C (`src/tests/pruebas_sistema.c`)
* **Ficheros asignados**:
  * `include/tests/pruebas_sistema.h`
  * `src/tests/pruebas_sistema.c`
  * `tests/estimulos/*.txt` (revisar y documentar los estímulos de simulador existentes)
* **Especificación técnica** (alineada 100 % con [plan-pruebas.md](./plan-pruebas.md#L22-L108)):
  * Cada función de prueba debe estar rodeada por `#if defined(TEST_...)` para que en compilación `Production` (sin macro) **ocupe 0 bytes de Flash y 0 bytes de RAM**:
    1. `TEST_BLINK` (`PB-04`): conmuta `RB0` cada `500 ms` (`1 Hz`).
    2. `TEST_TIMER` (`PU-01`): configura Timer1 de `10 ms` y conmuta `RB0` en cada tick (`50 Hz`, semiperiodo `10,0 ms`).
    3. `TEST_UART` (`PU-02`): eco inmediato de todo lo recibido por `drv_uart` (prueba ráfagas y `OERR`) + envío periódico de trama conocida cada `1 s`.
    4. `TEST_PWM` (`PU-03`): barrido `0 % → 25 % → 50 % → 75 % → 100 %` cada `3 s` sobre `srv_ventilador`.
    5. `TEST_SPI` (`PU-04`): secuencia de colores sobre `srv_leds`: Rojo `(255,0,0)`, Verde `(0,255,0)`, Azul `(0,0,255)`, Blanco brillo `5`, `15`, `31` y Apagado (`brillo = 0`).
    6. `TEST_ADC` (`PU-05`): muestrea cada `1 s` los 3 canales (`AN0`, `AN1`, `AN2`) y envía por UART (texto ASCII legible o tramas) el valor crudo y convertido de ruido, humedad y temperatura.
    7. `TEST_I2C` (`PU-06`): verifica respuesta de `VEML7700` (`0x10`) y lectura solo-lectura de `iAQ-Core` (`0xB5`, sin escribir nunca a `0xB4`), imprimiendo por UART `lx`, `ppm` y estado (`RUNIN`/`OK`/`BUSY`/`ERROR`).
    8. `TEST_EEPROM` (`PU-07`): al arrancar lee e informa por UART la configuración actual en EEPROM; luego escribe una configuración de prueba conocida con `srv_persistencia` para verificar persistencia tras corte de alimentación.
    9. `TEST_PROTOCOL` (`PI-01`): activa únicamente UART + `srv_comunicaciones` + `srv_leds` + `srv_ventilador` + timeout de `200 ms`, permitiendo inyectar desde PC o simulador tramas válidas, basura, CRC erróneo y tramas cortadas.
* **DoD**: En modo `Production` las funciones de test no se compilan; cada test ejercita los **mismos drivers y servicios reales** de producción.

#### WP-4B: Actualización de proyecto MPLAB X y `README.md`
* **Ficheros asignados**:
  * `lampara-sw/SMA-LAMP/nbproject/configurations.xml`
  * `lampara-sw/SMA-LAMP/nbproject/project.xml`
  * `lampara-sw/SMA-LAMP/README.md`
* **Especificación técnica**:
  1. Actualizar `<logicalFolder name="HeaderFiles">` y `<logicalFolder name="SourceFiles">` en `nbproject/configurations.xml` con las nuevas subcarpetas organizadas (`config`, `drivers`, `servicios/sensores`, `servicios/actuadores`, `servicios`, `control`, `tests`, `lib`), eliminando todas las rutas viejas.
  2. Mantener `extra-include-directories` en `include;lib`, dispositivo `PIC16F886`, toolchain `XC8`, optimización `-O0` y `warning-level = -3`.
  3. Añadir las configuraciones de compilación (*Build Configurations*) documentadas en [plan-pruebas.md](./plan-pruebas.md#L22-L33) (`default` = producción, más `Test_Blink`, `Test_Timer`, `Test_UART`, `Test_PWM`, `Test_SPI`, `Test_ADC`, `Test_I2C`, `Test_EEPROM`, `Test_Protocol` definiendo la macro `TEST_*` correspondiente en `define-macros`), o documentar en `README.md` cómo activarlas si se prefiere mantener solo `default` ligera + `#define` en `config_sistema.h`. *(Recomendado: crear todas las configuraciones limpiamente en `configurations.xml` y `project.xml` clonando el bloque `<conf name="default">` con la única diferencia de `define-macros`).*
  4. Actualizar `project.xml` (`<sourceEncoding>UTF-8</sourceEncoding>` y `<confList>` sincronizada con `configurations.xml`).
  5. Redactar un `README.md` conciso en `lampara-sw/SMA-LAMP/` que explique: estructura de carpetas, tabla de pines real (`RC0/RC1` SPI), cómo compilar en MPLAB X (producción y tests) y enlace a `arquitectura-sw.md` y `plan-pruebas.md`.
* **DoD**: Todas las rutas de `configurations.xml` existen en disco (0 referencias rotas); `project.xml` y `configurations.xml` son XML bien formados y consistentes entre sí.

---

### FASE 5 — Auditoría QA, verificación de restricciones y trazabilidad

* **Agente**: `Agente-QA` (revisión integral antes de dar por cerrada la transformación).
* **Lista de verificación obligatoria**:
  1. **Integridad de rutas y compilación**:
     * Comprobar que todo `#include` resuelve a un fichero real dentro de `include/` o `lib/`.
     * Comprobar que todos los `.c` y `.h` de disco figuran en `nbproject/configurations.xml` y viceversa.
     * Si `xc8` está disponible en el entorno, compilar `default` y las 9 configuraciones `Test_*` con cero errores y cero warnings; si no está instalado localmente, realizar verificación sintáctica estática exhaustiva y documentar los comandos/pasos de verificación en MPLAB X.
  2. **Auditoría de restricciones PIC16F886 / XC8**:
     * Buscar y confirmar 0 apariciones de `float`, `double`, `malloc`, `free`, punteros a función y `__delay_ms` fuera de `src/tests/`.
     * Verificar manualmente la profundidad máxima de llamadas desde `main()` (`<= 5` niveles) y desde `isr()` (`<= 2` niveles).
     * Verificar que ninguna ISR llama a funciones no reentrantes usadas también por `main()`.
     * Verificar que `iAQ-Core` **nunca** se direcciona con bit de escritura (`0xB4`).
     * Verificar que `spi_clk` es `PORTCbits.RC0` (`TRISC0 = 0`) y `spi_dat_out` es `PORTCbits.RC1` (`TRISC1 = 0`).
  3. **Auditoría de comentarios y limpieza**:
     * Confirmar que el 100 % de los `.c` y `.h` tienen cabecera Doxygen, documentación de funciones públicas y explicación de registros/fórmulas.
     * Confirmar con `git status` / listado de árbol que no queda ningún archivo basura (`CLAUDE.md`, segundo `.gitignore`, PDFs duplicados, `.c`/`.h` antiguos sin borrar).
  4. **Actualización final de coherencia documental**:
     * Comprobar que los valores por defecto (`PERS_MAGIC`, `PERS_RETARDO_TICKS`, pines reales `RC0`/`RC1`) quedan alineados entre `config_sistema.h`, [arquitectura-sw.md](./arquitectura-sw.md) y el modelo SysML (señalando al usuario cualquier ajuste menor que desee reflejar luego en Papyrus).

---

## 5. Parámetros de integración centralizados en `config_sistema.h`

Las cuestiones aún abiertas respecto al prototipo `SMA-COMP` o al módulo `CA` **no deben bloquear el desarrollo**: se implementan todas las funcionalidades de forma completa pero controladas desde `include/config/config_sistema.h` para poder ajustarlas en segundos durante la integración en laboratorio:

| Macro en `config_sistema.h` | Pendiente que cubre | Valor por defecto sugerido | Opciones soportadas |
| :--- | :--- | :--- | :--- |
| `UART_BAUDRATE` | Velocidad UART (`SMA-COMP`) | `9600` (`BRGH=1, SPBRG=129`, err `+0,16 %` o `BRGH=0, SPBRG=32`) | `9600`, `115200` |
| `PROTO_MODO_LONGITUD` | `P-UART-01` (campo `Longitud`) | `PROTO_LONG_SOLO_DATOS` (`n`) | `SOLO_DATOS (n)`, `CMD_Y_DATOS (n+1)`, `TRAMA_COMPLETA (n+5)`, `SIN_VALIDAR (0x00)` |
| `PROTO_BIG_ENDIAN` | `P-UART-02` (campos de 2 B: `0x01`, `0x02`, `0x03`) | `1` (MSB primero) | `1` (Big-Endian) / `0` (Little-Endian) |
| `PROTO_CO2_WARMUP_MODO` | `P-UART-03` / `ENC-20` (*warm-up* `iAQ-Core`) | `PROTO_CO2_OMITIR_EN_WARMUP` | `OMITIR_EN_WARMUP` / `ENVIAR_CENTINELA` (`0xFFFF`) |
| `PROTO_VALIDAR_RANGOS` | `P-UART-04` (`vent > 100`, `brillo > 31`) | `PROTO_RANGO_RECHAZAR` | `RECHAZAR` (descarta trama) / `SATURAR` (limita al máximo) |
| `PROTO_HUMEDAD_DECIMAS` | `P-UART-05` (escala de humedad `0x03`) | `0` (`%` entero `0..100`) | `0` (`%` entero) / `1` (décimas `0..1000`) |
| `LEDS_NUM` | `P-LED-01` (número de LEDs SK9822) | `8` *(o el nº físico real de la tira)* | `1..60` |
| `I2C_TIMEOUT_HABILITADO` | `R-I2C-01` (bloqueo `wait_MSSP()`) | `1` (habilitado) | `1` (con timeout y recuperación MSSP) / `0` (sondeo puro `i2c-v2`) |
| `PERS_RETARDO_TICKS` | Retardo guardado EEPROM (`ENC-30`) | `200` (`2,0 s`) | `100` (`1 s`) / `200` (`2 s`) |
| `DEBUG_WCET_HABILITADO` | Medida WCET en `RB0` (`PI-02`) | `0` (desactivado en producción) | `0` / `1` |

---

## 6. Matriz de trazabilidad final (Módulos objetivo → Requisitos)

| Capa | Módulo (`include/` & `src/`) | Requisitos cubiertos |
| :--- | :--- | :--- |
| **Capa 3 — Control** | `control/gestor_arranque` | `ENC-10`, `ENC-20`, `ENC-30` |
| **Capa 3 — Control** | `control/planificador` | `MO-20`, `MO-30`, `AP-10`, `AC-10`, `AC-29`/`AC-20` |
| **Capa 2 — Servicios** | `servicios/sensores/srv_ruido` | `MO-10`, `MO-20`, `PC-30` |
| **Capa 2 — Servicios** | `servicios/sensores/srv_temperatura` | `MO-30`, `MO-40`, `PC-50` |
| **Capa 2 — Servicios** | `servicios/sensores/srv_humedad` | `MO-30`, `MO-40`, `PC-20` |
| **Capa 2 — Servicios** | `servicios/sensores/srv_luminosidad` | `ENC-20`, `MO-30`, `MO-40`, `PC-20` |
| **Capa 2 — Servicios** | `servicios/sensores/srv_co2` | `ENC-20`, `MO-30`, `MO-40`, `PC-20` |
| **Capa 2 — Servicios** | `servicios/actuadores/srv_leds` | `ENC-30`, `AC-10`, `PC-40` |
| **Capa 2 — Servicios** | `servicios/actuadores/srv_ventilador` | `ENC-30`, `AC-29`/`AC-20` |
| **Capa 2 — Servicios** | `servicios/srv_comunicaciones` | `AP-10`, `PC-10`, `PC-20`, `PC-30`, `PC-40`, `PC-50` |
| **Capa 2 — Servicios** | `servicios/srv_persistencia` | `ENC-30`, `AP-10` |
| **Capa 1 — Drivers** | `drivers/drv_*` + `lib/` | Soporte hardware PIC16F886 e interfaz `CA` / `FTDI` (§2.3) |
| **Verificación** | `tests/pruebas_sistema` | `PB-04`, `PU-01..PU-07`, `PI-01..PI-03` ([plan-pruebas.md](./plan-pruebas.md)) |
