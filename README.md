# Lámpara de estudio con monitorización ambiental

Sistema empotrado para una lámpara de mesa que mide el ambiente de estudio (ruido, CO₂, temperatura, humedad y luz) y permite controlar desde un PC el color y el brillo de los LEDs y la velocidad de un ventilador.

El proyecto cubre el desarrollo completo de la placa de control: requisitos, modelado en SysML/UML, diseño del esquemático y la PCB, montaje, firmware en C para un microcontrolador **PIC16F886** y pruebas en laboratorio.

<p align="center">
  <img src="lampara-sw/pruebas/evidencias/imagenes_memoria/IMAGEN_3.jpeg" alt="Lámpara montada en el laboratorio, con la placa de control conectada" height="380">
  <img src="lampara-sw/pruebas/evidencias/imagenes_memoria/IMAGEN_1.jpg" alt="Placa de control vista por la cara de componentes" height="380">
</p>

## Cómo funciona

```text
Sensores y actuadores  <-->  Placa de control (PIC16F886)  <-- UART/USB -->  Aplicación de PC
```

- **Monitorización:** el ruido se muestrea cada 10 ms y se envía el nivel máximo de cada segundo. El resto de sensores se lee cada 5 s.
- **Control:** la placa recibe órdenes del PC para cambiar los LEDs (RGB y 32 niveles de brillo) y el ventilador (0-100 %).
- **Autonomía:** la última configuración se guarda en EEPROM y se recupera al encender. La lámpara está diseñada para seguir funcionando aunque se cierre la aplicación del PC.

| Elemento         | Componente              | Interfaz           |
| :--------------- | :---------------------- | :----------------- |
| Ruido            | Micrófono acondicionado | ADC                |
| Temperatura      | LM35                    | ADC                |
| Humedad relativa | HIH-4000                | ADC                |
| Luminosidad      | VEML7700                | I²C                |
| CO₂ equivalente  | iAQ-Core                | I²C                |
| Tira de LEDs     | SK9822                  | SPI por software   |
| Ventilador       | Motor DC                | PWM a 25 kHz       |
| PC               | Cable FTDI TTL-232R-RPi | UART, 9600 baudios |

## Aspectos técnicos destacados

- **Firmware por capas** (drivers, servicios y control), sin sistema operativo, adaptado a un micro de 8 bits con 368 bytes de RAM.
- **Planificador cooperativo de 10 ms** que reparte las lecturas de los sensores lentos en ticks distintos. La UART funciona por interrupciones con buffers circulares.
- **Protocolo serie con la aplicación de PC**, interpretado con una máquina de estados con timeout y validación de rangos.
- **Escritura diferida en EEPROM**, sin bloquear el programa y preparada para cortes de alimentación.
- **PCB de una cara de 6 × 6 cm**, diseñada en KiCad y montada a mano.
- **Banco de pruebas en PC** que compila el firmware real con gcc sobre un hardware simulado y ejecuta 74 comprobaciones.

## Estructura del repositorio

```text
.
├── enunciado/            Enunciado y requisitos de partida
├── lampara-design/       Modelo SysML/UML (Eclipse Papyrus) y diagramas exportados
├── lampara-hw/           Esquemático y PCB (KiCad)
├── lampara-sw/
│   ├── SMA-LAMP/         Firmware en C (proyecto de MPLAB X)
│   │   ├── include/      Cabeceras, organizadas por capas
│   │   ├── src/          Código fuente: control, servicios y drivers
│   │   ├── lib/          Rutinas base de I²C y SPI
│   │   └── tests/        Banco de pruebas en PC, estímulos y scripts
│   ├── pruebas/          Plan de pruebas, checklist y evidencias
│   └── arquitectura-sw.md
├── hojas-tecnicas/       Hojas técnicas de los componentes
└── entregas/             Memorias y vídeos del proyecto
```

## Compilación y pruebas

**Firmware:** abrir `lampara-sw/SMA-LAMP` en MPLAB X con el compilador XC8, elegir la configuración `default` y grabar el PIC con un PICkit. Las configuraciones `Test_*` cargan pruebas de cada periférico por separado.

**Pruebas en PC**, sin necesidad de la placa (requiere `gcc` y `make`):

```bash
make -C lampara-sw/SMA-LAMP/tests/host -f pruebas.mk
```

## Estado

El prototipo está montado y funciona con la aplicación de PC: se han verificado en placa todos los sensores y actuadores. Se han superado 31 de las 42 pruebas del plan. Las 11 restantes no se llegaron a realizar por falta de tiempo de laboratorio; entre ellas están la prueba de estrés y la medida del tiempo de ejecución del planificador. El detalle está en la [checklist de pruebas](lampara-sw/pruebas/checklist-pruebas.md).



## Uso de inteligencia artificial

El diseño del sistema es trabajo del equipo: el análisis de los requisitos, la arquitectura, el modelo SysML/UML, el esquemático y la PCB. El código del firmware se generó con ayuda de herramientas de IA a partir de ese diseño. El equipo se encargó de integrarlo, probarlo en la placa y depurarlo en el laboratorio.