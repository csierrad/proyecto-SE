#!/usr/bin/env python3
"""
lab_serie.py - Utilidad de puerto serie para la sesion de laboratorio de SMA-LAMP.

Requiere: pip install pyserial      (cable FTDI TTL-232R-RPi, 9600 8N1)

Uso (PUERTO por defecto /dev/ttyUSB0; en Windows COM3, etc.):
  python3 lab_serie.py ascii   [PUERTO]          # Test_ADC / Test_I2C / Test_EEPROM: lineas con hora
  python3 lab_serie.py tramas  [PUERTO]          # default / Test_UART: decodifica tramas AA LEN CMD ... CRC
  python3 lab_serie.py eco     [PUERTO]          # SW-CB-03 (Test_UART): rafagas de 16 y 32 B + trama periodica
  python3 lab_serie.py leds R G B BRILLO [PUERTO] # orden 0x05 (Test_Protocol / default)
  python3 lab_serie.py vent PORCENTAJE  [PUERTO]  # orden 0x04 (Test_Protocol / default)
  python3 lab_serie.py rafaga-vent [PUERTO]      # ACT-VEN-03: 100 %, 120 % (debe descartarse) y rafaga 0<->100 %
  python3 lab_serie.py cb11    [PUERTO]          # SW-CB-11 (default): 20 ordenes 0x05 en < 2 s
Ctrl+C para salir de los modos de escucha.
"""
import sys
import time

try:
    import serial  # pyserial
except ImportError:
    sys.exit("Falta pyserial: pip install pyserial")

BAUDIOS = 9600
CMD = {0x00: "RUIDO", 0x01: "LUZ", 0x02: "CO2", 0x03: "HUMEDAD",
       0x04: "VENTILADOR", 0x05: "LEDS", 0x06: "TEMPERATURA"}
TRAMA_PERIODICA = bytes.fromhex("AA 02 06 19 00 00")   # Test_UART: temperatura 25 C


def abrir(puerto):
    p = serial.Serial(puerto, BAUDIOS, bytesize=8, parity="N", stopbits=1, timeout=0.05)
    time.sleep(0.3)
    p.reset_input_buffer()
    return p


def hora():
    return time.strftime("%H:%M:%S") + ".%03d" % (int(time.time() * 1000) % 1000)


def hexs(b):
    return " ".join("%02X" % x for x in b)


def trama(cmd, datos):
    return bytes([0xAA, len(datos) + 1, cmd]) + bytes(datos) + b"\x00\x00"   # LONGITUD = CMD + DATOS (L1)


def enviar(p, b, nota=""):
    p.write(b)
    p.flush()
    print(f"{hora()}  -> {hexs(b)}  {nota}")


def modo_ascii(puerto):
    with abrir(puerto) as p:
        buf = b""
        while True:
            buf += p.read(256)
            while b"\n" in buf:
                linea, buf = buf.split(b"\n", 1)
                print(f"{hora()}  {linea.decode('ascii', 'replace').rstrip()}")


def decodificar(cmd, datos):
    if cmd in (0x00, 0x06, 0x04) and len(datos) == 1:
        v = datos[0]
        if cmd == 0x00:
            return f"nivel {v} ({['bajo', 'medio', 'alto'][v] if v < 3 else '??'})"
        return f"{v} {'C' if cmd == 0x06 else '%'}"
    if len(datos) == 2:
        v = (datos[0] << 8) | datos[1]          # PROTO_BIG_ENDIAN = 1
        if cmd == 0x02 and v == 0xFFFF:
            return "0xFFFF (centinela: iAQ-Core calentando)"
        return f"{v} {dict([(1, 'lx'), (2, 'ppm'), (3, '% (o decimas)')]).get(cmd, '')}"
    if cmd == 0x05 and len(datos) == 4:
        return "R%d G%d B%d brillo %d" % tuple(datos)
    return hexs(datos)


def modo_tramas(puerto):
    with abrir(puerto) as p:
        buf = bytearray()
        ultimo = {}
        while True:
            buf += p.read(256)
            while True:
                i = buf.find(0xAA)
                if i < 0:
                    if buf:
                        print(f"{hora()}  basura: {hexs(buf)}")
                    buf.clear()
                    break
                if i > 0:
                    print(f"{hora()}  basura: {hexs(buf[:i])}")
                    del buf[:i]
                if len(buf) < 3:
                    break
                n = buf[1] - 1          # LONGITUD = CMD + DATOS (L1)
                total = 3 + n + 2
                if n < 0 or n > 8:
                    print(f"{hora()}  longitud rara {n}: {hexs(buf[:3])}")
                    del buf[:1]
                    continue
                if len(buf) < total:
                    break
                t = bytes(buf[:total])
                del buf[:total]
                cmd, datos, crc = t[2], t[3:3 + n], t[3 + n:]
                ahora = time.time()
                dt = ahora - ultimo.get(cmd, ahora)
                ultimo[cmd] = ahora
                aviso = "" if crc == b"\x00\x00" else "  CRC != 0!"
                print(f"{hora()}  {hexs(t):<26} {CMD.get(cmd, '??'):<11} "
                      f"{decodificar(cmd, datos):<38} (+{dt:4.1f} s){aviso}")


def modo_eco(puerto):
    with abrir(puerto) as p:
        print("1) Escuchando 5 s la trama periodica (esperado: 5 x AA 01 06 19 00 00, una por segundo)")
        t0 = time.time()
        rx = b""
        while time.time() - t0 < 5.2:
            rx += p.read(64)
        n_per = rx.count(TRAMA_PERIODICA)
        print(f"   tramas periodicas recibidas: {n_per}  -> {'PASA' if 4 <= n_per <= 6 else 'REVISAR'}")
        ok_total = True
        for tam in (16, 32, 32, 32):
            datos = bytes((0x30 + i) % 0x80 for i in range(tam))   # sin 0xAA
            p.reset_input_buffer()
            p.write(datos)
            p.flush()
            t0 = time.time()
            rx = b""
            while time.time() - t0 < 1.5:
                rx += p.read(128)
            eco = rx.replace(TRAMA_PERIODICA, b"")
            ok = eco == datos
            ok_total &= ok
            print(f"2) Rafaga de {tam} B: eco {len(eco)} B -> {'PASA' if ok else 'FALLA'}")
            if not ok:
                print(f"   enviado : {hexs(datos)}\n   recibido: {hexs(eco)}")
        print("RESULTADO SW-CB-03:", "PASA" if ok_total and 4 <= n_per <= 6 else "FALLA / REVISAR")


def modo_rafaga_vent(puerto):
    with abrir(puerto) as p:
        enviar(p, trama(0x04, [100]), "100 %: debe ir a tope")
        input("   Enter para seguir...")
        enviar(p, trama(0x04, [120]), "120 %: debe DESCARTARSE (sigue al 100 %)")
        input("   Enter para seguir...")
        print("   Rafaga 0 % <-> 100 % (20 ordenes, 1 cada 100 ms); al final queda en 0 %")
        for k in range(20):
            enviar(p, trama(0x04, [100 if k % 2 == 0 else 0]))
            time.sleep(0.1)
        print("   Esperado: sin bloqueos y ventilador parado al final. Comprueba que aun responde:")
        input("   Enter para enviar 50 %...")
        enviar(p, trama(0x04, [50]), "50 %: debe responder")


def modo_cb11(puerto):
    with abrir(puerto) as p:
        input("Fija antes un estado conocido (por ejemplo blanco brillo 16). Enter para enviar las 20 ordenes...")
        t0 = time.time()
        for k in range(20):
            r = 255 if k % 3 == 0 else 0
            g = 255 if k % 3 == 1 else 0
            b = 255 if k % 3 == 2 else 0
            p.write(trama(0x05, [r, g, b, 10 + k % 10]))
            p.flush()
            time.sleep(0.08)
        p.write(trama(0x05, [0, 0, 255, 20]))     # orden final: azul brillo 20
        p.flush()
        print(f"{hora()}  20 ordenes + final AZUL brillo 20 enviadas en {time.time() - t0:.2f} s")
        print("Caso A: corta la alimentacion ANTES de 1 s -> al encender debe volver el estado PREVIO (no se guardo).")
        print("Caso B: repite y espera > 3 s antes de cortar -> al encender debe salir AZUL brillo 20.")


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    modo = sys.argv[1]
    args = sys.argv[2:]
    if modo == "leds":
        r, g, b, l = (int(x) for x in args[:4])
        puerto = args[4] if len(args) > 4 else "/dev/ttyUSB0"
        with abrir(puerto) as p:
            enviar(p, trama(0x05, [r, g, b, l]))
        return
    if modo == "vent":
        puerto = args[1] if len(args) > 1 else "/dev/ttyUSB0"
        with abrir(puerto) as p:
            enviar(p, trama(0x04, [int(args[0])]))
        return
    puerto = args[0] if args else "/dev/ttyUSB0"
    try:
        {"ascii": modo_ascii, "tramas": modo_tramas, "eco": modo_eco,
         "rafaga-vent": modo_rafaga_vent, "cb11": modo_cb11}[modo](puerto)
    except KeyError:
        sys.exit(__doc__)
    except KeyboardInterrupt:
        print()


if __name__ == "__main__":
    main()
