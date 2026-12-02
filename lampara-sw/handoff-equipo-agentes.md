# Documento de Traspaso (*Handoff*) para Equipo de Agentes — Proyecto Lámpara SE (`SMA-LAMP`)

Este documento resume de forma autosuficiente el estado exacto del proyecto en `/home/carlos/Desktop/SE/proyecto` para que un nuevo equipo de agentes pueda **retomar el trabajo de inmediato sin perder contexto ni rehacer tareas ya completadas** y llevar el proyecto hasta su cierre definitivo.

---

## 1. Contexto del proyecto y petición actual

* **Proyecto**: Prototipo de sistema empotrado **LMDE — Lámpara de Mesa Diseñada para el Estudio** (asignatura Sistemas Empotrados, grupo `9-CIT41`).
* **Subcomponente en desarrollo (`SMA-LAMP`)**: Hardware basado en **Microchip PIC16F886** (cristal externo `20 MHz`, `Fcy = 5 MHz`, `8192` palabras Flash, `368` B RAM, `256` B EEPROM, pila hardware fija de `8` niveles) y firmware íntegramente en **C (XC8 v3.10 / MPLAB X v6.35)**.
* **Petición original de esta fase**:
  1. Transformar y adaptar el firmware previo de `lampara-sw/SMA-LAMP/` siguiendo íntegramente [plan-desarrollo-sw.md](./plan-desarrollo-sw.md) para corregir todas las brechas (`G-01` a `G-09`) respecto a [requisitos-v-0-4.md](../enunciado/requisitos-v-0-4.md), [arquitectura-sw.md](./arquitectura-sw.md), [plan-pruebas.md](./plan-pruebas.md), [lampara-design.uml](../lampara-design/lampara-design.uml) y la PCB real [lampara-hw.kicad_pcb](../lampara-hw/lampara-hw.kicad_pcb).
  2. Reorganizar el código en directorios por capas y eliminar ficheros inútiles/duplicados (segundo `.gitignore`, `CLAUDE.md`, PDFs repetidos, `evidencias/` antiguas, ficheros `.c`/`.h` planos previos).
  3. Mantener el firmware **100 % en C**, simple, riguroso y completamente documentado con comentarios (cabeceras Doxygen, API pública y explicación interna de registros, fórmulas físicas enteras, FSMs y secciones críticas).
  4. Generar un documento `.md` en `lampara-sw/` con todos los cambios realizados respecto al código original.
  5. **Ajuste de alcance solicitado por el usuario durante la ejecución**: *reducir el número de pruebas/tests automatizados ejecutados por los agentes, priorizar la finalización del código y dejar las pruebas pendientes documentadas por escrito para ejecutarlas posteriormente* (en laboratorio/placa real).
* **Motivo del traspaso**: El equipo anterior completó todos los hitos de implementación (**M1–M5**), incluida la compilación con XC8 y la redacción de [cambios-realizados.md](./cambios-realizados.md), pero **la auditoría final independiente (*Victory Audit*) se interrumpió por límite de cuota HTTP 429**.

---

## 2. Solución técnica adoptada

### 2.1. Arquitectura software en 3 capas (100 % C para PIC16F886 + XC8)
Se adoptó una arquitectura híbrida **Time-Triggered cooperativa (`10 ms`, superciclo `0..499` = `5,00 s`) + Dirigida por eventos (ISRs mínimas con buffers circulares UART + FSM de protocolo)** organizada en 3 capas limpias + configuración central + arnés de pruebas condicional:

* **Capa 0 — Configuración y tipos (`include/config/`)**:
  * `config_sistema.h`: centraliza pines, reloj (`20 MHz`), constantes de temporización y **todos los parámetros pendientes de confirmar con `SMA-COMP`** (baudrate, formato `Longitud`, *endianness*, escala de humedad, política *warm-up* CO₂, validación de rangos, `LEDS_NUM`, timeout I²C, retardo EEPROM y pin WCET).
  * `tipos_sistema.h`: tipos alineados con SysML (`CodigoComando_t`, `NivelRuido_t`, `DatosLEDs_t`, `TramaUART_t`, `EstadoCO2_t`, `EstadoFSMProtocolo_t`).
* **Capa 1 — HAL / Drivers (`include/drivers/`, `src/drivers/`, `lib/`)**:
  * Acceso exclusivo a registros SFR del PIC16F886: `drv_timer`, `drv_uart`, `drv_adc`, `drv_i2c`, `drv_spi_sw`, `drv_pwm`, `drv_eeprom`.
  * **`lib/spi-master-v1.{h,c}` adaptada a la PCB real (`G-01`)**: `spi_clk = PORTCbits.RC0` (pin 11 `/SCK`), `spi_dat_out = PORTCbits.RC1` (pin 12 `/SDO`), `spi_dat_in = PORTAbits.RA5` (pin 7 libre, no usado por SK9822).
  * **`lib/i2c-v2.{h,c}` adaptada con timeout acotado (`G-06`)**: `wait_MSSP()` acota a `I2C_TIMEOUT_CICLOS = 5000U` cuando `I2C_TIMEOUT_HABILITADO == 1`, con recuperación del MSSP en `drv_i2c_recuperar_bus()`.
* **Capa 2 — Servicios (`include/servicios/`, `src/servicios/`)**:
  * **Sensores (`sensores/`)**: `srv_ruido` (`AN0`, pico cada `1 s`), `srv_temperatura` (`AN2`, LM35 `°C` entero), `srv_humedad` (`AN1`, HIH-4000 con compensación térmica entera), `srv_luminosidad` (VEML7700 `0x10`, `gain x1/4`, `IT=100 ms`), `srv_co2` (iAQ-Core `0x5A`, **solo lectura `0xB5`**, nunca `0xB4`).
  * **Actuadores (`actuadores/`)**: `srv_leds` (tira SK9822 con reordenación `RGB → BGR` y brillo `0..31`) y `srv_ventilador` (`0..100 %` PWM a `25 kHz`).
  * **Comunicaciones (`srv_comunicaciones`)**: FSM RX de 7 estados con **timeout de `200 ms`** (`20` ticks), resincronización ante `0xAA` inesperado, chequeo `FERR`/`OERR` en `drv_uart`, y codec TX atómico para las **5 tramas de sensores** (`0x00`, `0x01`, `0x02`, `0x03`, `0x06`).
  * **Persistencia (`srv_persistencia`)**: bloque de 8 bytes en EEPROM (`MAGIC=0xA5`, `VERSION=0x01`, `R, G, B, BRILLO, VENT`, `XOR`), retardo *debounce* de `2 s` (`200` ticks) y máquina de escritura **100 % no bloqueante en 9 etapas** (invalida `MAGIC` al empezar y lo revalida al final).
* **Capa 3 — Control (`include/control/`, `src/control/`, `src/main.c`)**:
  * `gestor_arranque`: arranque determinista en 7 pasos, aplicando actuadores con la configuración restaurada (o por defecto: blanco `255,255,255`, brillo `16`, ventilador `0 %`) **antes** del primer acceso I²C.
  * `planificador`: bucle asíncrono UART RX + avance EEPROM + tick de `10 ms` con **escalonamiento en `5 s`** (`490` temp, `491` hum, `492` luz, `493` CO₂) y cierre de ruido en `indice_tick % 100 == 99`.
  * `src/main.c` (`76` líneas): `#pragma config`, ISR única (`TMR1IF`, `RCIF`, `TXIE && TXIF`) y selección condicional entre producción y pruebas sin envoltorios intermedios (para mantener la profundidad de pila `<= 5`).
* **Verificación condicional (`include/tests/`, `src/tests/pruebas_sistema.c`)**:
  * Las 9 pruebas `-DTEST_*` (`TEST_BLINK`, `TEST_TIMER`, `TEST_UART`, `TEST_PWM`, `TEST_SPI`, `TEST_ADC`, `TEST_I2C`, `TEST_EEPROM`, `TEST_PROTOCOL`), con coste de **`0` bytes** en compilación `default`.

### 2.2. Mapa de pines físico verificado (`lampara-hw.kicad_pcb`)
* `RA0/AN0` (2): Ruido · `RA1/AN1` (3): Humedad · `RA2/AN2` (4): Temperatura · `RA5` (7): `spi_dat_in` (libre, entrada digital).
* `RA7/RA6` (9, 10): Cristal HS `20 MHz`.
* **`RC0` (11): `/SCK` LEDs** · **`RC1` (12): `/SDO` LEDs** · `RC2/CCP1` (13): PWM ventilador `25 kHz`.
* `RC3/SCL` (14), `RC4/SDA` (15): I²C MSSP `100 kHz`.
* `RC6/TX` (17), `RC7/RX` (18): EUSART `9600 8N1` (`BRGH=1, SPBRG=129`, error `+0,16 %`).
* `RB0` (21): Pin libre de depuración/WCET (`TEST_BLINK`, `TEST_TIMER`, `DEBUG_WCET_HABILITADO`).
* `RE3/MCLR` (1), `RB6` (27), `RB7` (28): ICSP (`PICkit 3`).

---

## 3. Acciones ya realizadas y verificadas en disco

| Bloque | Estado | Evidencia en el repositorio |
| :--- | :---: | :--- |
| **Limpieza de repositorio (Fase 0 / M1)** | **Completado** | Único `.gitignore` consolidado en la raíz (`/home/carlos/Desktop/SE/proyecto/.gitignore`); rescatado `hojas-tecnicas/Microcontroller - PIC16F88X.pdf`; eliminados `SMA-LAMP/.gitignore`, `.gitattributes`, `CLAUDE.md`, `SMA-LAMP/docs/`, `SMA-LAMP/evidencias/`, `uart_*.txt` sueltos y los `28` ficheros `.c`/`.h` planos antiguos. |
| **Capa 0 y Capa 1 — Config, `lib/` y Drivers (Fase 1 / M2)** | **Completado y auditado `CLEAN`** | `include/config/{config_sistema,tipos_sistema}.h`, `lib/{i2c-v2,spi-master-v1}.{h,c}`, `include/drivers/drv_*.h` y `src/drivers/drv_*.c` (`7` drivers). |
| **Capa 2 — Servicios (Fase 2 / M3)** | **Completado y auditado `CLEAN`** | `5` servicios de sensores, `2` de actuadores, `srv_comunicaciones.{h,c}` y `srv_persistencia.{h,c}` (`18` ficheros, `0` inclusiones de `<xc.h>` en Capa 2). |
| **Capa 3 — Control, `main.c` y Pruebas `-DTEST_*` (Fases 3–4 / M4)** | **Completado** | `control/{gestor_arranque,planificador}.{h,c}`, `src/main.c` (`76` líneas), `tests/pruebas_sistema.{h,c}`, estímulos actualizados en `tests/estimulos/uart_rx_*.txt`. |
| **Proyecto MPLAB X y `README.md` (Fase 4 / M4)** | **Completado** | `nbproject/configurations.xml` (`46` `itemPath`, `0` faltantes, `10` configuraciones: `default` + `9` `Test_*`), `nbproject/project.xml` (`UTF-8`), `nbproject/Makefile-*.mk` regenerados y `lampara-sw/SMA-LAMP/README.md` reescrito. |
| **Compilación XC8 v3.10 (`default`) y verificación estática (M5)** | **Ejecutado en M5** | Según [cambios-realizados.md §5](./cambios-realizados.md): código salida `0`, `0` errores, `0` warnings no-`(520)`, **Flash `4759/8192` (`58,1 %`)**, **RAM `223/368` (`60,6 %`)**, profundidad `FNCALL` `_main = 5` y `_isr = 1`, `0` `float`/`malloc`/punteros a función, `0` escrituras `0xB4` a `iAQ-Core`. |
| **Documento resumen de cambios (Entregable R4)** | **Completado** | [lampara-sw/cambios-realizados.md](./cambios-realizados.md) (`384` líneas) con inventario completo, tabla de brechas `G-01..G-09`, resultados de compilación, discrepancias y guía detallada de pruebas pendientes. |
| **Preservación de documentos maestros** | **Verificado** | `enunciado/`, `lampara-sw/arquitectura-sw.md` y `lampara-sw/plan-pruebas.md` permanecen intactos. *(Nota: `lampara-design/*` ya tenía modificaciones locales del usuario previas a esta fase).* |

---

## 4. Acciones pendientes para terminar el proyecto

> **Actualización 30-11-2026 — fase de cierre completada.** La auditoría final se ha realizado: se corrigieron 12 defectos (`F-01`..`F-12`, entre ellos el *reset frame* del SK9822 y el reintento de configuración del VEML7700) y se añadió el banco de pruebas en PC `SMA-LAMP/tests/host` (74 comprobaciones, 0 fallos). Detalle en [cambios-realizados.md §8](./cambios-realizados.md). Del bloque A solo queda **recompilar con XC8 v3.10** en el equipo con las herramientas de Microchip y anotar Flash/RAM/pila, y hacer el commit.

### A. Cierre inmediato de la fase SW (lo único que quedó interrumpido por HTTP 429)
1. **Auditoría final independiente (*Victory Audit*) del firmware `SMA-LAMP`**:
   * Re-ejecutar la compilación directa con `/opt/microchip/xc8/v3.10/bin/xc8-cc` (requiere acceso fuera de sandbox si `/opt/microchip` no está montado en el sandbox) para confirmar de primera mano el `exit 0`, `0` errores, Flash `< 5000` y RAM `< 260` en `default` (y opcionalmente en las 9 configuraciones `-DTEST_*`):
     ```bash
     cd /home/carlos/Desktop/SE/proyecto/lampara-sw/SMA-LAMP
     /opt/microchip/xc8/v3.10/bin/xc8-cc -mcpu=16F886 \
       -mdfp="/opt/microchip/mplabx/v6.35/packs/Microchip/PIC16Fxxx_DFP/1.8.167/xc8" \
       -O0 -mwarn=-3 -std=c99 -Iinclude -Ilib \
       -Wl,--memorysummary,/tmp/sma_lamp_mem.xml \
       -o /tmp/sma_lamp.elf $(find lib src -name '*.c' | sort)
     ```
   * Verificar que los comentarios Doxygen, la ausencia de `0xB4` en `iAQ-Core`, los pines `RC0`/`RC1` y las reglas de no-bloqueo se cumplen en todos los ficheros.
   * *(Opcional, cosmético)* Unificar en comentarios Doxygen las menciones `AC-20` → `AC-29` para coincidir literalmente con `enunciado/requisitos-v-0-4.md`.
2. **Revisión y commit en Git**:
   * El árbol de trabajo tiene todos los cambios sin commitear (`git status -s`). Revisar junto al usuario antes de hacer commit (separando los cambios de `lampara-design/` y `entregas/` que eran previos a esta refactorización SW).

### B. Validación hardware en placa real e integración con `SMA-COMP` (siguiente gran hito)
Seguir exactamente la guía paso a paso ya escrita en [cambios-realizados.md §7](./cambios-realizados.md) y [plan-pruebas.md](./plan-pruebas.md):
1. **Bring-up eléctrico (`PB-01` a `PB-03`)**: continuidad sin tensión, tensión `5,0 V` en `VDD`/`MCLR` sin PIC, y detección de `Device ID` del `PIC16F886` con `PICkit 3/4`.
   * **Comprobación HW crítica antes de pruebas I²C/UART**: verificar en el módulo `CA` que existen resistencias *pull-up* y **adaptación de niveles I²C 3,3 V ↔ 5 V** (el `PIC16F886` tiene $V_{IH} \ge 4,0\text{ V}$ y el `VEML7700` tolera máx. `3,6 V`), masa común `GND` entre `SMA-LAMP` y `CA` (los conectores `PINES_ANALOGICOS1` y `Senores/Actuadores1` no llevan pin `GND`), y recepción UART `3,3 V` desde el cable `TTL-232R-RPi` en `RC7/RX`.
2. **Ejecución en placa de las 9 configuraciones `-DTEST_*`**: `Test_Blink` (`PB-04`), `Test_Timer` (`PU-01`), `Test_UART` (`PU-02`), `Test_PWM` (`PU-03`), `Test_SPI` (`PU-04`), `Test_ADC` (`PU-05`), `Test_I2C` (`PU-06`), `Test_EEPROM` (`PU-07`) y `Test_Protocol` (`PI-01`).
3. **Ajuste final de los 7 parámetros de integración en `include/config/config_sistema.h`** al conectar con el `SMA-COMP` real y la tira física:
   * `UART_BAUDRATE` (`9600` vs `115200`)
   * `PROTO_MODO_LONGITUD` (`SOLO_DATOS` vs `CMD_Y_DATOS` vs `TRAMA_COMPLETA` vs `SIN_VALIDAR`)
   * `PROTO_BIG_ENDIAN` (`1` vs `0`)
   * `PROTO_HUMEDAD_DECIMAS` (`0` entero vs `1` décimas)
   * `PROTO_CO2_WARMUP_MODO` (`ENVIAR_CENTINELA` por defecto desde la fase de cierre vs `OMITIR_EN_WARMUP`)
   * `TEMP_GANANCIA_CA_X10` (ganancia del `CA` sobre el LM35; `10` = sin amplificar)
   * `PROTO_VALIDAR_RANGOS` (`RECHAZAR` vs `SATURAR`)
   * `LEDS_NUM` (`8U` por defecto → ajustar al número real de LEDs de la tira Adafruit)
   * Revisar `I2C_TIMEOUT_CICLOS` si el *clock stretching* real del `iAQ-Core` supera el margen configurado.
4. **Pruebas de integración y aceptación (`PI-02`, `PI-03`, `PG-01` a `PG-10`)**:
   * Medir WCET del planificador en `RB0` activando temporalmente `-DDEBUG_WCET_HABILITADO=1` (`< 10 ms`, objetivo `< 5 ms`) y volver a `0` para producción.
   * Ejecutar `PG-01`..`PG-10` con `CA` + `SMA-COMP` y registrar cada resultado en la plantilla de [plan-pruebas.md §8](./plan-pruebas.md).

### C. Pendientes fuera del firmware (para cerrar la documentación completa de la asignatura)
1. **Modelo SysML (`lampara-design/`)**:
   * Añadir/verificar las relaciones `«satisfy»` de los bloques SW contra los 20 requisitos hoja (paquete `Trazabilidad`) y modelar `Diseño/Pruebas` (`«testCase»` + `«verify»`) si el profesorado lo requiere en Papyrus.
2. **Hardware KiCad (`lampara-hw/`)**:
   * Sincronizar referencias de conectores/taladros entre `lampara-hw.kicad_sch` (`J2..J9`) y `lampara-hw.kicad_pcb` (`PIC-KIT3`, `PINES_ANALOGICOS1`, `Senores/Actuadores1`, `USART1`, `J4..J7`) para la traza lógico–físico del enunciado, y alinear el BOM de `lampara-especificacion/Plan_Trabajo_Cronograma_Presupuesto_PRoyecto_Lampara.docx` con los componentes reales soldados.
3. **Memoria de la 2.ª entrega (`Construcción y pruebas`)**:
   * Redactar informe con incidencias HW/SW y soluciones, protocolo y resultados de pruebas ejecutadas, cuadro de tiempos invertidos y desviación frente a lo planificado ([enunciado-v-0-4.md §3](../enunciado/enunciado-v-0-4.md)).

---

## 5. Reglas e invariantes para el nuevo equipo de agentes

1. **No rehacer M1–M5**: el firmware en `lampara-sw/SMA-LAMP/` ya está implementado en 3 capas; trabajar incrementalmente sobre él.
2. **Documentos intocables** (salvo autorización expresa del usuario): `enunciado/`, `lampara-sw/arquitectura-sw.md`, `lampara-sw/plan-pruebas.md` y `lampara-design/lampara-design.uml`.
3. **Restricciones estrictas del firmware**: 100 % C para `PIC16F886` + XC8 (`-O0 -mwarn=-3 -std=c99`); prohibidos `float`/`double`, `malloc`/`free`, punteros a función, librerías externas ajenas al proyecto y `__delay_ms()` en código de producción; pila `<= 5` niveles desde `main()`; **nunca** direccionar `iAQ-Core` en escritura (`0xB4`).
4. **Lecturas obligatorias antes de tocar código**:
   * [lampara-sw/cambios-realizados.md](./cambios-realizados.md) (inventario completo y guía de pruebas pendientes).
   * [lampara-sw/SMA-LAMP/include/config/config_sistema.h](./SMA-LAMP/include/config/config_sistema.h) (todos los parámetros configurables).
   * [lampara-sw/plan-desarrollo-sw.md](./plan-desarrollo-sw.md) (especificación técnica de la refactorización).
