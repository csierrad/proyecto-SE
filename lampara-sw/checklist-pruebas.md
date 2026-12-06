# Checklist de Pruebas — SMA-LAMP

Lista de comprobaciones para ir marcando (`- [ ]` → `- [x]`) durante la fase de laboratorio: comprobaciones estáticas del hardware, pruebas por sensor y actuador, y pruebas del componente software (caja blanca y caja negra).

Leyenda de estado: `[ ]` Pendiente · `[x]` PASA · *(anotar fecha / incidencias a la derecha)*

**Puerto serie para las pruebas con consola**: cable FTDI `TTL-232R-RPi` en `RC6/TX` (pin 17), `RC7/RX` (pin 18) y `GND`; terminal a `9600 bps, 8N1`, sin control de flujo.

---

### Bloque 1 — Comprobaciones estáticas y puesta en marcha del Hardware SMA (12 ítems)

#### 1.1. Traza diseño lógico ↔ diseño físico

- [ ] **EST-01** — Todos los componentes del esquemático (`lampara-hw.kicad_sch`) aparecen en la PCB (`lampara-hw.kicad_pcb`) con referencias y encapsulados coherentes.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-01](./evidencias/EST-01.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-02** — El 100 % de las conexiones/redes del esquemático están ruteadas en la PCB, sin conexiones pendientes.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-02](./evidencias/EST-02.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

#### 1.2. Comprobaciones físicas de fabricación

- [ ] **EST-03** — Todas las soldaduras son realizables y accesibles (sin pads ocultos ni interferencias mecánicas).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-03](./evidencias/EST-03.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-04** — Espacio libre alrededor del conector `PIC-KIT3` para insertar la sonda sin colisión (`~15,1 mm` hasta la fila de pines de `U1`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-04](./evidencias/EST-04.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-05** — Pistas de `0,6 mm` en una sola cara (`B.Cu`) con separación suficiente para el proceso de fabricación (mínimo pista-pista medido `~0,53 mm`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-05](./evidencias/EST-05.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-06** — Todos los componentes correctamente alimentados (`+5 V` en `U1.20`, `R1`, `C2`, `PIC-KIT3.2`; masa común `GND` verificada con `CA`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-06](./evidencias/EST-06.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-07** — Serigrafía/cobre legible: `AN0..AN2`, `SCK`, `SDO`, `PWM`, `SCL`, `SDA`, `TX`, `RX`, `USART`, `VCC`, `GND`, `9-CIT41`.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-07](./evidencias/EST-07.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-08** — 4 taladros de sujeción **M4** en las esquinas (`J4..J7`) con margen de `5 mm` de diámetro para la cabeza del tornillo.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-08](./evidencias/EST-08.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-09** — Ninguna pista en contacto con las partes metálicas de los taladros (distancia mínima real centro-borde de pista `6,21 mm`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-09](./evidencias/EST-09.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

#### 1.3. Inspección eléctrica en banco (`PB-01` a `PB-03`)

- [ ] **EST-10 (`PB-01`)** — Sin tensión: 0 cortocircuitos entre `VDD`/`GND` y entre pines adyacentes (`SCL/SDA`, `SCK/SDO`, `ICSP`); continuidad 100 % conectores ↔ zócalo del PIC; taladros M4 aislados.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-10](./evidencias/EST-10.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-11 (`PB-02`)** — Con tensión y **sin PIC**: `5,0 V ± 5 %` estables a la salida del `LM7805` y en `VDD/VSS` del zócalo; `MCLR` en nivel alto; sin sobrecalentamiento.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-11](./evidencias/EST-11.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **EST-12 (`PB-03`)** — Con PIC insertado: MPLAB X detecta el `Device ID` del `PIC16F886` con PICkit 3/4 y programa sin errores de verificación. Comprobar que el cristal montado en `Y1` es de **7,3728 MHz** (marcado del encapsulado). *(El parpadeo de `1 Hz` en `RB0` se registra en `SW-CB-01`.)*

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![EST-12](./evidencias/EST-12.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

---

### Bloque 2 — Pruebas por sensor y actuador (19 ítems)

#### Sensores (5 dispositivos — 13 pruebas)

* **Sensor de ruido (`AN0`, 3 pruebas)**
    - [ ] **SENS-RUI-01** (`Test_ADC`) — Silencio: la consola muestra `R:<adc>(0)` con `adc ≤ 400` cada segundo.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-RUI-01](./evidencias/SENS-RUI-01.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-RUI-02** (`Test_ADC`) — Estímulo sonoro creciente: `R:<adc>(1)` con `401..900` y `R:<adc>(2)` con `> 900`; cuentas coherentes con el multímetro (`adc ≈ V × 1024 / 5`).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-RUI-02](./evidencias/SENS-RUI-02.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-RUI-03** (`default`, terminal en HEX) — Palmada breve (`< 100 ms`): la trama de ruido de ese segundo es `AA 01 00 01 00 00` o `AA 01 00 02 00 00` y la del segundo siguiente vuelve a `AA 01 00 00 00 00`. *(`Test_ADC` toma una sola muestra por segundo; la retención del pico la hace el planificador de `default`, que muestrea cada `10 ms`.)*
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-RUI-03](./evidencias/SENS-RUI-03.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
* **Sensor de temperatura `LM35` (`AN2`, 2 pruebas — `Test_ADC`)**
    - [ ] **SENS-TMP-01** — Temperatura ambiente: `T:<adc>(<C>C)` coherente con el multímetro (`10 mV/°C`) y con un termómetro de referencia (±1 °C + tolerancia del sensor). Si el `CA` amplifica la señal, ajustar `TEMP_GANANCIA_CA_X10` en `config_sistema.h`.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-TMP-01](./evidencias/SENS-TMP-01.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-TMP-02** — Al calentar el encapsulado con el dedo, `C` sube de forma progresiva y estable.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-TMP-02](./evidencias/SENS-TMP-02.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
* **Sensor de humedad relativa `HIH-4000` (`AN1`, 2 pruebas — `Test_ADC`)**
    - [ ] **SENS-HUM-01** — `H:<adc>(<d>d%)` (décimas de %RH compensadas con la temperatura) coherente con el voltaje medido (`Vout = 5 V × (0,0062·RH + 0,16)`).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-HUM-01](./evidencias/SENS-HUM-01.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-HUM-02** — Al exhalar sobre el sensor, `%RH` sube y después vuelve al valor ambiente.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-HUM-02](./evidencias/SENS-HUM-02.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
* **Sensor de luminosidad `VEML7700` (I²C `97 kHz`, `0x10`, 3 pruebas — `Test_I2C`)**
    - [ ] **SENS-LUZ-01** — Osciloscopio/analizador: `SCL ≈ 97 kHz` (`SSPADD = 18`, `≤ 100 kHz`); primera línea de consola `I2C 0x10:1 0x5A:1`; escritura de `ALS_CONF_0 = 0x1800` (`gain x1/4`, `IT = 100 ms`).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-LUZ-01](./evidencias/SENS-LUZ-01.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-LUZ-02** — `LX:<val> OK` baja al tapar el sensor y sube con luz ambiente y con una linterna (por encima de ~1000 lx se aplica la corrección polinómica de Vishay).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-LUZ-02](./evidencias/SENS-LUZ-02.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-LUZ-03** — Al desconectar el sensor la consola sigue imprimiendo cada segundo con `ERR` y el último valor válido (sin bloqueo); al reconectarlo vuelve a `OK` sin reiniciar el PIC (un ciclo `ERR` mientras se reconfigura).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-LUZ-03](./evidencias/SENS-LUZ-03.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
* **Sensor de CO₂ `iAQ-Core` (I²C `97 kHz`, `0x5A`, solo lectura `0xB5`, 3 pruebas — `Test_I2C`)**
    - [ ] **SENS-CO2-01** — En el analizador solo aparecen accesos con `0xB5` (nunca `0xB4`); recién encendido la consola muestra `ST:RUNIN` (`0x10`, `ENC-20`).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-CO2-01](./evidencias/SENS-CO2-01.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-CO2-02** — Tras ~5 min pasa a `ST:OK` con `CO2:<ppm>` en rango (450..2000) que sube al exhalar cerca.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-CO2-02](./evidencias/SENS-CO2-02.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **SENS-CO2-03** — Al desconectar el sensor aparece `ST:NACK` y el resto sigue funcionando; si se observan `ST:BUSY` o `ST:ERR` no hay bloqueo. En `default` no se envía trama `0x02` en esos casos.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![SENS-CO2-03](./evidencias/SENS-CO2-03.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 

#### Actuadores (2 dispositivos — 6 pruebas)

* **Tira de LEDs `SK9822` (SPI software en `RC0=/SCK`, `RC1=/SDO`, 3 pruebas — `Test_SPI`, un paso por segundo)**
    - [ ] **ACT-LED-01** — Rojo `(255,0,0)`, Verde `(0,255,0)` y Azul `(0,0,255)` a brillo `16` aparecen correctos (`RGB → BGR` bien reordenado) y **cada color se ve en el mismo segundo en que se envía** (*reset frame* de 32 ceros, `F-01`).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![ACT-LED-01](./evidencias/ACT-LED-01.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **ACT-LED-02** — Blanco a brillo `5`, `15` y `31`: escala visible y uniforme en todos los LEDs (`LEDS_NUM` = número real de LEDs).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![ACT-LED-02](./evidencias/ACT-LED-02.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **ACT-LED-03** — Paso final `(0,0,0,0)`: tira completamente apagada; sin parpadeos ni LED extra encendido al final de la tira durante el ciclo.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![ACT-LED-03](./evidencias/ACT-LED-03.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
* **Ventilador DC (PWM `24,9 kHz` en `RC2/CCP1`, 3 pruebas)**
    - [ ] **ACT-VEN-01** (`Test_PWM`) — Osciloscopio en `RC2` (pin 13): `24,9 kHz` (periodo `40,1 µs`, `PR2 = 73`) constante y escalones cada `3 s` de `0 %` (0 V fijo) `→ 25 % (10,0 µs en alto) → 50 % (20,1 µs) → 75 % (30,1 µs) → 100 %` (5 V fijo).
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![ACT-VEN-01](./evidencias/ACT-VEN-01.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **ACT-VEN-02** (`Test_PWM`) — Con el motor conectado al `CA`: parado en `0 %`, arranque limpio y aceleración progresiva hasta `100 %`.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![ACT-VEN-02](./evidencias/ACT-VEN-02.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 
    - [ ] **ACT-VEN-03** (`Test_Protocol`) — Enviar `AA 01 04 64 00 00` (`100 %`), `AA 01 04 78 00 00` (`120 %`, se descarta y el ventilador no cambia) y una ráfaga rápida de órdenes `0 % ↔ 100 %` sin bloqueos.
        - **Fecha / responsable:** 
        - **Resultado:** PASA / FALLA
        - **Evidencia:** ![ACT-VEN-03](./evidencias/ACT-VEN-03.png)
        - **Observaciones:** 
        - *Solo si FALLA:*
            - **Defecto:** 
            - **Alternativas de solución:** 1) … · 2) …
            - **Solución elegida y justificación:** 
            - **Resultado tras la corrección:** 

---

### Bloque 3 — Pruebas del Componente Software SMA (23 ítems: 13 Caja Blanca + 10 Caja Negra)

#### 3.1. Caja Blanca — Pruebas unitarias e integración del firmware (13 ítems)

- [ ] **SW-CB-01 (`PB-04` / `Test_Blink`)** — Reloj y *configuration bits*: onda cuadrada de `1,00 Hz` en `RB0` (pin 21) generada con `__delay_ms(500)`, confirmando el cristal de `7,3728 MHz` (con un cristal de `20 MHz` se vería ~`2,7 Hz`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-01](./evidencias/SW-CB-01.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-02 (`PU-01` / `Test_Timer`)** — Timer1 (recarga `0xB800`, 18432 ciclos exactos): `RB0` conmuta en cada tick → `50 Hz` (semiperiodo `10,0 ms ± 1 %`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-02](./evidencias/SW-CB-02.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-03 (`PU-02` / `Test_UART`)** — EUSART (`SPBRG = 47`, `9600 bps` con error `0 %`) + buffers circulares: cada `1 s` llega `AA 01 06 19 00 00`; eco sin pérdidas de ráfagas de `16–32` B y sin bloqueo por `OERR`/`FERR`.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-03](./evidencias/SW-CB-03.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-04 (`PU-03` / `Test_PWM`)** — `drv_pwm` + `srv_ventilador`: barrido `0..100 %` cada `3 s` (ver `ACT-VEN-01/02`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-04](./evidencias/SW-CB-04.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-05 (`PU-04` / `Test_SPI`)** — SPI software (`RC0`/`RC1`) + `srv_leds`: secuencia de 7 pasos, uno por segundo (ver `ACT-LED-01..03`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-05](./evidencias/SW-CB-05.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-06 (`PU-05` / `Test_ADC`)** — `drv_adc` (reloj `Fosc/16`, `TAD = 2,17 µs`) + servicios analógicos: línea `R:… T:… H:…` cada `1 s`, sin diafonía entre `AN0/AN1/AN2` (`T_ACQ = 20 µs`).

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-06](./evidencias/SW-CB-06.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-07 (`PU-06` / `Test_I2C`)** — `drv_i2c` (timeout + liberación del bus) + `srv_luminosidad` + `srv_co2`: `I2C 0x10:1 0x5A:1` y línea `LX:… CO2:… ST:…` cada `1 s`.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-07](./evidencias/SW-CB-07.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-08 (`PU-07` / `Test_EEPROM`)** — `drv_eeprom` + `srv_persistencia`: arranque con `EEP:…`, a los ~2,5 s `SAVE:OK R10 G20 B30 L25 V60`; tras quitar la alimentación `10 s`, la primera línea es `EEP:VAL R10 G20 B30 L25 V60`.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-08](./evidencias/SW-CB-08.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-09 (`PI-01` / `Test_Protocol`)** — **Caso detallado en el vídeo**. Enviar en HEX:

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-09](./evidencias/SW-CB-09.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

  1. Válidas: `AA 04 05 12 34 56 0F 00 00` (LEDs) y `AA 01 04 32 00 00` (ventilador `50 %`) → se aplican al instante.
  2. Inválidas: bytes basura antes de `AA`; longitud errónea `AA 02 04 10 00 00`; CRC distinto de cero `AA 01 04 20 00 01`; fuera de rango `AA 01 04 78 00 00` (`120 %`) y `AA 04 05 01 02 03 28 00 00` (brillo `40`) → se descartan sin cambiar los actuadores (`PROTO_VALIDAR_RANGOS = RECHAZAR`).
  3. Trama cortada `AA 04 05 10`, pausa `> 250 ms` y `AA 01 04 00 00 00` → la FSM vuelve a `FSM_ESPERA_CABECERA` por timeout (`200 ms`) y ejecuta la trama válida.
- [ ] **SW-CB-10 (`PI-02` / `default` + `DEBUG_WCET_HABILITADO=1`)** — Osciloscopio en `RB0` con persistencia infinita, sensores activos y órdenes UART frecuentes: pulso del planificador `< 10 ms` (objetivo `< 5 ms`) también en los ticks `490..493` y `499`, con periodo de `10 ms` estable. Volver a `DEBUG_WCET_HABILITADO=0` para producción.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-10](./evidencias/SW-CB-10.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-11 (`PI-03` / `default`)** — 20 órdenes `0x05` seguidas en `< 2 s`: la EEPROM no se toca hasta `2 s` después de la última y entonces se ejecuta **un único ciclo de guardado** del bloque (solo los bytes que cambian, ≤ 8); tras un corte de alimentación se restaura la última orden.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-11](./evidencias/SW-CB-11.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-12 (Banco de pruebas en PC)** — `make -C tests/host -f pruebas.mk`: firmware real sobre hardware simulado → `RESULTADO: 74 comprobaciones, 0 fallos` y las 9 configuraciones `TEST_*` compilan. *(PASA el 05-12-2026 con el código actual a 7,3728 MHz.)*

  - **Fecha / responsable:** 2026-12-05
  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-12](./evidencias/SW-CB-12.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-13 (Compilación y análisis XC8 v3.10)** — `default` (producción) y las 9 `Test_*`: `0` errores; anotar Flash y RAM (objetivo fijado en [plan-desarrollo-sw.md §2.1](./plan-desarrollo-sw.md): Flash `< 5000/8192` palabras, RAM `< 260/368` B; el límite físico del PIC es `8192` palabras y `368` B); profundidad de pila `≤ 5` desde `main` (`FNCALL`); `0` accesos `0xB4`. *(Última compilación disponible, `default` en modo **depuración** del 05-12-2026: Flash `5639/8192` palabras (`68,8 %`) y RAM `250/368` B (`67,9 %`). La RAM cumple el objetivo; la Flash **supera el objetivo de 5000 palabras** del plan de desarrollo, aunque cabe en el PIC. Anotar las cifras de la compilación de **producción**, que no incluye el ejecutivo del depurador.)*

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-13](./evidencias/SW-CB-13.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

#### 3.2. Caja Negra — Pruebas globales de aceptación con `CA` + `SMA-COMP` (10 ítems)

- [ ] **PG-01 (`ENC-30`)** — Primer encendido (EEPROM borrada con PICkit): luz blanca `(255,255,255)` a brillo `16/31` y ventilador al `0 %`.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-01](./evidencias/PG-01.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-02 (`ENC-10`, `ENC-20`)** — Arrancar `SMA-LAMP` y después `SMA-COMP`: los sensores aparecen en menos de ~1 s y, durante el calentamiento del iAQ-Core, el CO₂ llega con el valor centinela `0xFFFF` (`PROTO_CO2_WARMUP_MODO = ENVIAR_CENTINELA`) hasta que entrega `PPM`. *(Confirmar cómo lo muestra `SMA-COMP`.)*

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-02](./evidencias/PG-02.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-03 (`ENC-30`, `AC-10`, `AC-20`)** — Fijar color (ej. azul, brillo `20`) y ventilador al `60 %`, esperar `> 3 s`, apagar y reencender → arranca exactamente con esa configuración.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-03](./evidencias/PG-03.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-04 (`MO-10`, `MO-20`, `PC-20`, `PC-30`)** — Silencio (`0`) → palmada `< 100 ms` → categoría máxima (`1`/`2`) en ese segundo → `0` en el siguiente.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-04](./evidencias/PG-04.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-05 (`MO-30`, `MO-40`, `PC-20`, `PC-50`)** — CO₂ (`PPM`), humedad (`%`), temperatura (`°C` entero) e iluminancia (`lx`) se refrescan cada `5 s` reflejando los estímulos físicos.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-05](./evidencias/PG-05.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-06 (`AC-10`, `PC-20`, `PC-40`)** — `R/G/B` en `0` y `255` (individuales y combinados) y brillo `0`, `15` y `31`: la tira cambia en el momento de cada orden y con brillo `0` se apaga por completo.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-06](./evidencias/PG-06.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-07 (`AC-20`, `PC-20`)** — Ventilador en `0 %`, `25 %`, `50 %`, `75 %`, `100 %` y barrido rápido sin bloqueos.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-07](./evidencias/PG-07.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-08 (`AP-10`)** — Cerrar `SMA-COMP` o desconectar el cable FTDI `1 min`: `SMA-LAMP` mantiene luz y ventilador y, al reconectar, `SMA-COMP` vuelve a recibir datos y a controlar los actuadores.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-08](./evidencias/PG-08.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-09 (`AP-20`)** — Quitar la alimentación de `SMA-LAMP`: `SMA-COMP` conserva los últimos datos y los cambios de actuadores no tienen efecto ni provocan fallos.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-09](./evidencias/PG-09.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **PG-10 (Estabilidad / estrés)** — `15–30 min` continuos con ráfagas periódicas de órdenes: sin reinicios ni pérdida de sincronización UART y con periodos de `1 s` y `5 s` sostenidos.

  - **Fecha / responsable:** 
  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-10](./evidencias/PG-10.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

