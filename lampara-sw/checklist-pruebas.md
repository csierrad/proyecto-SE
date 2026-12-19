# Checklist de Pruebas — SMA-LAMP

Lista de comprobaciones para ir marcando (`- [ ]` → `- [x]`) durante la fase de laboratorio: comprobaciones estáticas del hardware, pruebas por sensor y actuador, y pruebas del componente software (caja blanca y caja negra).

Leyenda de estado: `[ ]` Pendiente · `[x]` PASA · *(anotar fecha / incidencias a la derecha)*

**Puerto serie para las pruebas con consola**: cable FTDI `TTL-232R-RPi` en `RC6/TX` (pin 17), `RC7/RX` (pin 18) y `GND`; terminal a `9600 bps, 8N1`, sin control de flujo.

---

### Bloque 1 — Comprobaciones estáticas y puesta en marcha del Hardware SMA (12 ítems)

#### 1.1. Traza diseño lógico ↔ diseño físico

- [x] **EST-01** — Todos los componentes del esquemático (`lampara-hw.kicad_sch`) aparecen en la PCB (`lampara-hw.kicad_pcb`) con referencias y encapsulados coherentes.

  - **Resultado:** PASA
  - **Observaciones:** 
  
- [x] **EST-02** — El 100 % de las conexiones/redes del esquemático están ruteadas en la PCB, sin conexiones pendientes.

  - **Resultado:** PASA
  - **Observaciones:** 

#### 1.2. Comprobaciones físicas de fabricación

- [x] **EST-03** — Todas las soldaduras son realizables y accesibles (sin pads ocultos ni interferencias mecánicas).

  - **Resultado:** PASA
  - **Observaciones:** 
  
- [x] **EST-04** — Espacio libre alrededor del conector `PIC-KIT3` para insertar la sonda sin colisión (`~15,1 mm` hasta la fila de pines de `U1`).

  - **Resultado:** PASA
  - **Observaciones:** 
- [x] **EST-05** — Pistas de `0,6 mm` en una sola cara (`B.Cu`) con separación suficiente para el proceso de fabricación (mínimo pista-pista medido `~0,53 mm`).

  - **Resultado:** PASA
  - **Observaciones:** 
  
- [x] **EST-06** — Todos los componentes correctamente alimentados (`+5 V` en `U1.20`, `R1`, `C2`, `PIC-KIT3.2`; masa común `GND` verificada con `CA`).

  - **Resultado:** PASA
  - **Observaciones:** 

- [x] **EST-07** — Serigrafía/cobre legible: `AN0..AN2`, `SCK`, `SDO`, `PWM`, `SCL`, `SDA`, `TX`, `RX`, `USART`, `VCC`, `GND`, `9-CIT41`.

  - **Resultado:** PASA
  - **Observaciones:** 

- [x] **EST-08** — 4 taladros de sujeción **M4** en las esquinas (`J4..J7`) con margen de `5 mm` de diámetro para la cabeza del tornillo.

  - **Resultado:** PASA
  - **Observaciones:** 

- [x] **EST-09** — Ninguna pista en contacto con las partes metálicas de los taladros (distancia mínima real centro-borde de pista `6,21 mm`).

  - **Resultado:** PASA
  - **Observaciones:** 

#### 1.3. Inspección eléctrica en banco (`PB-01` a `PB-03`)

- [x] **EST-10 (`PB-01`)** — Sin tensión: 0 cortocircuitos entre `VDD`/`GND` y entre pines adyacentes (`SCL/SDA`, `SCK/SDO`, `ICSP`); continuidad 100 % conectores ↔ zócalo del PIC; taladros M4 aislados.

  - **Resultado:** PASA
  - **Observaciones:** 
- [x] **EST-11 (`PB-02`)** — Con tensión y **sin PIC**: `5,0 V ± 5 %` estables a la salida del `LM7805` y en `VDD/VSS` del zócalo; `MCLR` en nivel alto; sin sobrecalentamiento.

  - **Resultado:** PASA
  - **Observaciones:** 
- [x] **EST-12 (`PB-03`)** — Con PIC insertado: MPLAB X detecta el `Device ID` del `PIC16F886` con PICkit 3/4 y programa sin errores de verificación. Comprobar que el cristal montado en `Y1` es de **7,3728 MHz** (marcado del encapsulado). *(El parpadeo de `1 Hz` en `RB0` se registra en `SW-CB-01`.)*

  - **Resultado:** PASA
  - **Observaciones:** 

---

### Bloque 2 — Pruebas por sensor y actuador (7 ítems)

#### Sensores (5 dispositivos — 5 pruebas)

* **Sensor de ruido (`AN0`, 1 prueba — `Test_ADC_Ruido`)**
    - [x] **SENS-RUI-01** (`Test_ADC_Ruido`) — La consola muestra cada segundo `AN0 adc:<n> mV:<mV> nivel:<0..2>`. En silencio, `nivel:0` (`adc ≤ 400`); con estímulo sonoro creciente, `nivel:1` (`adc` en `401..900`) y `nivel:2` (`adc > 900`).
        - **Resultado:** PASA
        - **Evidencia:** ![SENS-RUI-01](./evidencias/SENS-RUI-01.mp4)
        - **Observaciones:** 

* **Sensor de temperatura `LM35` (`AN2`, 1 prueba — `Test_ADC_Temp`)**
    - [x] **SENS-TMP-01** (`Test_ADC_Temp`) — La consola muestra cada segundo `AN2 adc:<n> mV:<mV> T:<C>C`, con `C ≈ mV / 10` (`10 mV/°C`) coherente con la temperatura ambiente, y `T` sube al calentar el encapsulado con el dedo. Si el `CA` amplifica la señal, ajustar `TEMP_GANANCIA_CA_X10` en `config_sistema.h`.
        - **Resultado:** PASA
        - **Evidencia:** ![SENS-TMP-01](./evidencias/SENS-TMP-01.mp4)
        - **Observaciones:** 

* **Sensor de humedad relativa `HIH-4000` (`AN1`, 1 prueba — `Test_ADC_Humedad`)**
    - [x] **SENS-HUM-01** (`Test_ADC_Humedad`) — La consola muestra cada segundo `AN1 adc:<n> mV:<mV> H:<d>d%` (décimas de %RH, compensadas a `25 °C` fijos en esta configuración); `H` sube al exhalar sobre el sensor y después vuelve al valor ambiente.
        - **Resultado:** PASA
        - **Evidencia:** ![SENS-HUM-01](./evidencias/SENS-HUM-01.mp4)
        - **Observaciones:** 

* **Sensor de luminosidad `VEML7700` (I²C `97 kHz`, `0x10`, 1 prueba — `Test_I2C`)**
    - [x] **SENS-LUZ-01** (`Test_I2C`) — Comportamiento general: la primera línea de consola es `I2C 0x10:1 0x5A:1` (el sensor responde con ACK, `SCL ≈ 97 kHz`) y después cada segundo `LX:<val> OK`, que baja al tapar el sensor y sube con luz ambiente y con una linterna.
        - **Resultado:** PASA
        - **Evidencia:** ![SENS-LUZ-01](./evidencias/SENS-LUZ-01.mp4)
        - **Observaciones:** 

* **Sensor de CO₂ `iAQ-Core` (I²C `97 kHz`, `0x5A`, solo lectura `0xB5`, 1 prueba — `Test_I2C`)**
    - [x] **SENS-CO2-01** (`Test_I2C`) — Comportamiento general: solo accesos de lectura `0xB5` (nunca `0xB4`); recién encendido la consola muestra `ST:RUNIN` (`ENC-20`); tras ~5 min pasa a `ST:OK` con `CO2:<ppm>` en rango (450..2000), que sube al exhalar cerca del sensor.
        - **Resultado:** PASA
        - **Evidencia:** ![SENS-CO2-01](./evidencias/SENS-CO2-01.mp4)
        - **Observaciones:** 

#### Actuadores (2 dispositivos — 2 pruebas)

* **Tira de LEDs `SK9822` (SPI software en `RC0=/SCK`, `RC1=/SDO`, 1 prueba — `Test_SPI`, un paso por segundo)**
    - [x] **ACT-LED-01** (`Test_SPI`) — Comportamiento general: la tira muestra sucesivamente Rojo `(255,0,0)`, Verde `(0,255,0)` y Azul `(0,0,255)` con los colores correctos (`RGB → BGR` bien reordenado) y, a continuación, en Blanco `(255,255,255)` recorre los niveles de brillo (`0..31`) de menor a mayor, con la escala visible y uniforme en todos los LEDs; cada paso se ve en el mismo segundo en que se envía (*reset frame* de 32 ceros, `F-01`).
        - **Resultado:** PASA
        - **Evidencia:** ![ACT-LED-01](./evidencias/ACT-LED-01.mp4)
        - **Observaciones:** 

* **Ventilador DC (PWM `24,9 kHz` en `RC2/CCP1`, 1 prueba — `Test_PWM`)**
    - [x] **ACT-VEN-01** (`Test_PWM`) — Comportamiento general: el *duty cycle* sube en escalones cada `3 s` de `0 % → 25 % → 50 % → 75 % → 100 %` a frecuencia constante de `24,9 kHz` (periodo `40,1 µs`, `PR2 = 73`). En `0 %` el ventilador está parado y acelera progresivamente con cada escalón hasta `100 %`.
        - **Resultado:** PASA
        - **Evidencia:** ![ACT-VEN-01](./evidencias/ACT-VEN-01.mp4)
        - **Observaciones:** 

---

### Bloque 3 — Pruebas del Componente Software SMA (23 ítems: 13 Caja Blanca + 10 Caja Negra)

#### 3.1. Caja Blanca — Pruebas unitarias e integración del firmware (13 ítems)

- [x] **SW-CB-01 (`PB-04` / `Test_Blink`)** — Reloj y *configuration bits*: onda cuadrada de `1,00 Hz` en `RB0` (pin 21) generada con `__delay_ms(500)`, confirmando el cristal de `7,3728 MHz` (con un cristal de `20 MHz` se vería ~`2,7 Hz`).

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-01](./evidencias/SW-CB-01.jpeg)
  - **Observaciones:** 

- [x] **SW-CB-02 (`PU-01` / `Test_Timer`)** — Timer1 (recarga `0xB800`, 18432 ciclos exactos): `RB0` conmuta en cada tick → `50 Hz` (semiperiodo `10,0 ms ± 1 %`).

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-02](./evidencias/SW-CB-02.jpeg)
  - **Observaciones:** 

- [x] **SW-CB-03 (`PU-02` / `Test_UART`)** — EUSART (`SPBRG = 47`, `9600 bps` con error `0 %`) + buffers circulares: cada `1 s` llega `AA 01 06 19 00 00`; eco sin pérdidas de ráfagas de `16–32` B y sin bloqueo por `OERR`/`FERR`.

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-03](./evidencias/SW-CB-03.mp4)
  - **Observaciones:** 

- [x] **SW-CB-04 (`PU-03` / `Test_PWM`)** — `drv_pwm` + `srv_ventilador`: barrido `0..100 %` cada `3 s` (ver `ACT-VEN-01`).

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-04](./evidencias/SW-CB-04.mp4)
  - **Observaciones:** 

- [x] **SW-CB-05 (`PU-04` / `Test_SPI`)** — SPI software (`RC0`/`RC1`) + `srv_leds`: secuencia de 7 pasos, uno por segundo (ver `ACT-LED-01`).

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-05](./evidencias/SW-CB-05.mp4)
  - **Observaciones:** 

- [ ] **SW-CB-06 (`PU-05` / `Test_ADC_Ruido`, `Test_ADC_Temp`, `Test_ADC_Humedad`)** — `drv_adc` (reloj `Fosc/16`, `TAD = 2,17 µs`, `T_ACQ = 20 µs`) + servicios analógicos: con cada configuración individual, una línea `ANx adc:<n> mV:<mV> …` cada `1 s`, con `mV` dentro de ±2 % (o ±1 LSB ≈ 5 mV) del multímetro en ese pin.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-06](./evidencias/SW-CB-06.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-07 (`PU-06` / `Test_I2C`)** — `drv_i2c` (timeout + liberación del bus) + `srv_luminosidad` + `srv_co2`: `I2C 0x10:1 0x5A:1` y línea `LX:… CO2:… ST:…` cada `1 s`.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-07](./evidencias/SW-CB-07.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [x] **SW-CB-08 (`PU-07` / `Test_EEPROM`)** — `drv_eeprom` + `srv_persistencia`: cambiamos la configuración incial de luces y ventilador (luces blancas y ventilador apagado). Tras desconectar de la corriente unos segundos, volvemos a encender el sistema y mantiene la ćonfiguración.

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-08](./evidencias/SW-CB-08.mp4)
  - **Observaciones:** 

- [x] **SW-CB-09 (`PI-01` / `Test_Protocol`)** — Enviar en HEX tramas para cambiar el color de los leds (`AA 05 05 FF 00 00 1F 00 00`) y otra trama para cambiar el pwm del ventilador al 50% (AA 02 04 32 00 00).

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-09](./evidencias/SW-CB-09.mp4)
  - **Observaciones:** A la hora de conectar el sistema SMA-LAMP a SMA-COMP detectamos que los comandos que mandábamos desde SMA-COMP no realizaban ninguna acción sobre el micro lo que nos indicó que había diferencias entre las tramas que nosotros usábamos para comunicar el estado de leds y ventilador
  - *Solo si FALLA:*
      - **Defecto:** en nuestro código teníamos indicado que todos los CRCs de las tramas tenían que venir a `00 00` y descartábamos todos los que no era de esta forma. Sin embargo, SMA-COMP sí que mandaba el CRC de las tramas calculado. Para detectarlo utilizamos dos cables USB-UART conectados entre sí para poder capturar en nuestro ordenador una de las tramas mandadas desde SMA-COMP y poder verificar las diferencias. 
      - **Solución elegida y justificación:** Configuramos el software para que ignorar los CRC de las tramas UART. 
      - **Resultado tras la corrección:** SMA-COMP ya puede modificar los valores del sistema.  

- [ ] **SW-CB-10 (`PI-02` / `default` + `DEBUG_WCET_HABILITADO=1`)** — Osciloscopio en `RB0` con persistencia infinita, sensores activos y órdenes UART frecuentes: pulso del planificador `< 10 ms` (objetivo `< 5 ms`) también en los ticks `490..493` y `499`, con periodo de `10 ms` estable. Volver a `DEBUG_WCET_HABILITADO=0` para producción.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-10](./evidencias/SW-CB-10.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-11 (`PI-03` / `default`)** — 20 órdenes `0x05` seguidas en `< 2 s`: la EEPROM no se toca hasta `2 s` después de la última y entonces se ejecuta **un único ciclo de guardado** del bloque (solo los bytes que cambian, ≤ 8); tras un corte de alimentación se restaura la última orden.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![SW-CB-11](./evidencias/SW-CB-11.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
- [ ] **SW-CB-12 (Banco de pruebas en PC)** — `make -C tests/host -f pruebas.mk`: firmware real sobre hardware simulado → `RESULTADO: 74 comprobaciones, 0 fallos` y las 9 configuraciones `TEST_*` compilan. *(PASA el 05-12-2026 con el código actual a 7,3728 MHz.)*

  - **Resultado:** PASA
  - **Evidencia:** ![SW-CB-12](./evidencias/SW-CB-12.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
      
#### 3.2. Caja Negra — Pruebas globales de aceptación con `CA` + `SMA-COMP` (10 ítems)

- [ ] **PG-01 (`ENC-30`)** — Primer encendido (EEPROM borrada con PICkit): luz blanca `(255,255,255)` a brillo `16/31` y ventilador al `0 %`.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-01](./evidencias/PG-01.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

- [ ] **PG-02 (`ENC-10`, `ENC-20`)** — Arrancar `SMA-LAMP` y después `SMA-COMP`: los sensores aparecen en menos de ~1 s y, durante el calentamiento del iAQ-Core, el CO₂ llega con el valor centinela `0xFFFF` (`PROTO_CO2_WARMUP_MODO = ENVIAR_CENTINELA`) hasta que entrega `PPM`. *(Confirmar cómo lo muestra `SMA-COMP`.)*

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-02](./evidencias/PG-02.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
      
- [ ] **PG-03 (`ENC-30`, `AC-10`, `AC-20`)** — Fijar color (ej. azul, brillo `20`) y ventilador al `60 %`, esperar `> 3 s`, apagar y reencender → arranca exactamente con esa configuración.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-03](./evidencias/PG-03.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 
  
- [ ] **PG-04 (`MO-10`, `MO-20`, `PC-20`, `PC-30`)** — Silencio (`0`) → palmada `< 100 ms` → categoría máxima (`1`/`2`) en ese segundo → `0` en el siguiente.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-04](./evidencias/PG-04.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

- [x] **PG-05 (`MO-30`, `MO-40`, `PC-20`, `PC-50`)** — CO₂ (`PPM`), humedad (`%`), temperatura (`°C` entero) e iluminancia (`lx`) se refrescan cada `5 s` reflejando los estímulos físicos.

  - **Resultado:** PASA
  - **Evidencia:** ![PG-05](./evidencias/PG-05.mp4)
  - **Observaciones:** en un incio la comunicación con SMA-COMP no funcionaba y no llegaban valores. 
  - *Solo si FALLA:*
      - **Defecto:** desde SMA-LAMP habíamos interpretado que la longitud que había que mandar era la longitud del campo de datos pero SMA-COMP esperaba que la longitud fuese comando + datos.
      - **Solución elegida y justificación:** modificar el contenido del campo longitud para ajustarse a SMA-COMP
      - **Resultado tras la corrección:** Lega el valor de los sensores a SMA-COMP
 
- [x] **PG-06 (`AC-10`, `PC-20`, `PC-40`)** — `R/G/B` en `0` y `255` (individuales y combinados) y brillo `0`, `15` y `31`: la tira cambia en el momento de cada orden y con brillo `0` se apaga por completo.

  - **Resultado:** PASA
  - **Evidencia:** ![PG-06](./evidencias/PG-06.mp4)
  - **Observaciones:** 

- [x] **PG-07 (`AC-20`, `PC-20`)** — Ventilador en `0 %`, `25 %`, `50 %`, `75 %`, `100 %` y barrido rápido sin bloqueos.

  - **Resultado:** PASA
  - **Evidencia:** ![PG-07](./evidencias/PG-07.mp4)
  - **Observaciones:** 

- [ ] **PG-08 (`AP-10`)** — Cerrar `SMA-COMP` o desconectar el cable FTDI `1 min`: `SMA-LAMP` mantiene luz y ventilador y, al reconectar, `SMA-COMP` vuelve a recibir datos y a controlar los actuadores.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-08](./evidencias/PG-08.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 

- [x] **PG-09 (`AP-20`)** — Quitar la alimentación de `SMA-LAMP`: `SMA-COMP` conserva los últimos datos y los cambios de actuadores no tienen efecto ni provocan fallos.

  - **Resultado:** PASA
  - **Evidencia:** ![PG-09](./evidencias/PG-09.mp4)
  - **Observaciones:** 

- [ ] **PG-10 (Estabilidad / estrés)** — `15–30 min` continuos con ráfagas periódicas de órdenes: sin reinicios ni pérdida de sincronización UART y con periodos de `1 s` y `5 s` sostenidos.

  - **Resultado:** PASA / FALLA
  - **Evidencia:** ![PG-10](./evidencias/PG-10.png)
  - **Observaciones:** 
  - *Solo si FALLA:*
      - **Defecto:** 
      - **Alternativas de solución:** 1) … · 2) …
      - **Solución elegida y justificación:** 
      - **Resultado tras la corrección:** 