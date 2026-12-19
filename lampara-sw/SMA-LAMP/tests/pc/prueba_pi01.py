#!/usr/bin/env python3
"""
prueba_pi01.py - Envia desde el PC las tramas de la prueba SW-CB-09 / PI-01
(configuracion Test_Protocol) al PIC por el cable FTDI TTL-232R-RPi.

Uso:
    pip install pyserial
    python3 prueba_pi01.py                 # puerto por defecto /dev/ttyUSB0
    python3 prueba_pi01.py /dev/ttyUSB1    # otro puerto (Windows: COM3)

En cada paso el script envia las tramas, dice que debe observarse en la
lampara (LEDs / ventilador) y espera a que pulses Enter para continuar.
Test_Protocol no responde por la UART: el resultado se comprueba mirando
los actuadores (y, si se quiere, el pin RC2 con el osciloscopio).
"""
import sys
import time

import serial  # pyserial

PUERTO = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
BAUDIOS = 9600  # UART_BAUDRATE en config_sistema.h
# Tramas con LONGITUD = CMD + DATOS (PROTO_MODO_LONGITUD = 1, convencion de SMA-COMP)


def hexa(texto):
    """'AA 01 04 32 00 00' -> bytes"""
    return bytes.fromhex(texto)


def enviar(puerto, texto, pausa=0.3):
    datos = hexa(texto)
    puerto.write(datos)
    puerto.flush()
    print(f"    -> {texto}")
    time.sleep(pausa)


def paso(titulo, esperado):
    print(f"\n=== {titulo}")
    return esperado


def confirmar(esperado):
    print(f"    Esperado: {esperado}")
    r = input("    Se cumple? [s/n] (Enter = s): ").strip().lower()
    ok = r in ("", "s", "si", "y")
    print("    PASA" if ok else "    FALLA")
    return ok


def main():
    resultados = []
    with serial.Serial(PUERTO, BAUDIOS, bytesize=8, parity="N", stopbits=1, timeout=0.1) as p:
        time.sleep(0.5)
        p.reset_input_buffer()

        # Estado de partida conocido: LEDs blancos medios y ventilador parado
        print("Estado inicial: blanco brillo 16, ventilador 0 %")
        enviar(p, "AA 05 05 FF FF FF 10 00 00")
        enviar(p, "AA 02 04 00 00 00")

        # 1. Tramas validas
        e = paso("1a. Trama valida de LEDs (R=0x12 G=0x34 B=0x56, brillo 15)",
                 "la tira cambia AL INSTANTE a un azul verdoso tenue (brillo 15)")
        enviar(p, "AA 05 05 12 34 56 0F 00 00")
        resultados.append(("1a LEDs validos", confirmar(e)))

        e = paso("1b. Trama valida de ventilador al 50 %",
                 "el ventilador gira a media velocidad (duty 50 %, 20 us de 40 us en RC2)")
        enviar(p, "AA 02 04 32 00 00")
        resultados.append(("1b Ventilador 50 %", confirmar(e)))

        # 2. Tramas invalidas: nada debe cambiar
        e = paso("2. Tramas invalidas (basura, longitud erronea, CRC != 0, fuera de rango)",
                 "NI la tira NI el ventilador cambian (siguen como en 1a y 1b)")
        enviar(p, "00 13 FF 55")                      # basura antes de 0xAA
        enviar(p, "AA 03 04 10 00 00")                # longitud 3 con comando de 1 byte (L1 correcto seria 2)
        enviar(p, "AA 02 04 20 00 01")                # CRC distinto de 0x0000
        enviar(p, "AA 02 04 78 00 00")                # ventilador 120 %
        enviar(p, "AA 05 05 01 02 03 28 00 00")       # brillo 40 (> 31)
        resultados.append(("2 Tramas invalidas descartadas", confirmar(e)))

        # 3. Trama cortada + timeout + trama valida
        e = paso("3. Trama cortada, pausa > 250 ms y trama valida (ventilador 0 %)",
                 "el ventilador se PARA: la FSM se recupero por timeout (200 ms)")
        enviar(p, "AA 05 05 10", pausa=0.0)
        time.sleep(0.30)                              # > 200 ms de timeout del PIC
        enviar(p, "AA 02 04 00 00 00")
        resultados.append(("3 Recuperacion por timeout", confirmar(e)))

    print("\n=== Resumen SW-CB-09 / PI-01")
    for nombre, ok in resultados:
        print(f"  [{'x' if ok else ' '}] {nombre}")
    print("RESULTADO:", "PASA" if all(ok for _, ok in resultados) else "FALLA")


if __name__ == "__main__":
    main()
