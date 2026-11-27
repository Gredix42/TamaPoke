#!/usr/bin/env python3
"""Envia los sprites empaquetados a la SD de la placa por USB.

  python tools/send_sd.py --port COM5             # envia tools/sdcard/mons/*.bin
  python tools/send_sd.py --port COM5 --missing   # solo los que falten o hayan cambiado
  python tools/send_sd.py --port COM5 --ls        # lista lo que hay en la SD
  python tools/send_sd.py --port COM5 --info      # estado de la microSD (montada, libre...)
  python tools/send_sd.py --port COM5 p152.bin p153.bin   # archivos concretos

Sin --port busca la placa sola (Windows, Linux y macOS). Necesita pyserial
(python -m pip install pyserial).

Protocolo (sdmon.cpp): "PUT mons/<nombre> <bytes>" -> la placa responde "OK",
luego se manda en bloques de 2 KB y la placa confirma cada uno con "#"; al
final responde "DONE". Si algo falla responde "SD: <motivo>" y "ERR". Si un
bloque se queda sin confirmar, la placa sigue esperando el resto del archivo:
hay que dejar que se rinda (5 s sin datos -> ERR) antes de mandar otra orden,
o tomaria el siguiente "PUT" como datos y se desincronizaria todo lo que viene
detras. Este script lo hace solo (resync) y reintenta ese archivo.

Con toda la pokedex son ~1000 archivos: por USB tarda bastante. Es mas rapido
copiar tools/sdcard/mons/ a la carpeta /mons de la microSD (FAT32) con un lector.
"""
import argparse
import glob
import os
import sys
import time

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    sys.exit("falta pyserial: python -m pip install pyserial")

BLOCK = 2048
ACK_TIMEOUT = 15      # s por bloque: la SD a veces se para un momento al escribir
OK_TIMEOUT = 10       # s para la respuesta "OK" a un PUT
DONE_TIMEOUT = 30     # s para el "DONE" final
RETRIES = 2           # reintentos por archivo antes de darlo por fallido
MAX_REJECTED = 3      # archivos seguidos rechazados al empezar -> algo va mal con la SD: se para
ESPRESSIF_VID = 0x303A


class Board:
    """Puerto serie con la placa. Guarda el ultimo motivo de error ("SD: ...")."""

    def __init__(self, port):
        self.ser = serial.Serial(port, 115200, timeout=1)
        time.sleep(1.5)
        self.ser.reset_input_buffer()
        self.reason = ''

    def write(self, data):
        self.ser.write(data)

    def read_line(self, deadline):
        """Una linea de la placa (sin espacios), o None si se acaba el tiempo."""
        while time.time() < deadline:
            line = self.ser.readline().decode(errors='replace').strip()
            if line:
                return line
        return None

    def wait_for(self, expect, timeout):
        """Espera la linea `expect`. Ignora mensajes sueltos de la placa (p. ej.
        'cargado /mons/p001.bin'). True si llega; False si llega ERR o se acaba
        el tiempo. El motivo ("SD: ...") queda en self.reason."""
        deadline = time.time() + timeout
        self.reason = ''
        while True:
            line = self.read_line(deadline)
            if line is None:
                if not self.reason:
                    self.reason = 'la placa no respondio'
                return False
            if line == expect:
                return True
            if line.startswith('SD: '):
                self.reason = line[4:]
            elif line == 'ERR':
                if not self.reason:
                    self.reason = 'la placa respondio ERR'
                return False

    def resync(self):
        """Tras un fallo a medias: deja que la placa abandone la recepcion (5 s
        sin datos -> ERR) y vacia lo que quede, para que la siguiente orden se lea
        como orden y no como datos del archivo anterior."""
        print("   resincronizando con la placa...")
        deadline = time.time() + 8
        quiet_since = time.time()
        while time.time() < deadline:
            line = self.ser.readline().decode(errors='replace').strip()
            if line:
                quiet_since = time.time()
                if line == 'ERR':
                    break
            elif time.time() - quiet_since > 6:
                break
        time.sleep(0.3)
        self.ser.reset_input_buffer()

    def command_lines(self, cmd, timeout=30):
        """Manda una orden y devuelve sus lineas hasta DONE (None si no hubo DONE)."""
        self.ser.reset_input_buffer()
        self.write(cmd.encode() + b'\n')
        lines = []
        deadline = time.time() + timeout
        while True:
            line = self.read_line(deadline)
            if line is None:
                return None
            if line == 'DONE':
                return lines
            lines.append(line)

    def sd_info(self):
        """Lineas de SDINFO, o None si el firmware es antiguo y no lo conoce."""
        lines = self.command_lines('SDINFO', timeout=8)
        if lines is None or any('desconocido' in l for l in lines):
            self.ser.reset_input_buffer()
            return None
        return [l[4:] for l in lines if l.startswith('SD: ')]

    def list_sd(self):
        """nombre -> tamano de lo que ya hay en /mons de la SD (comando LS)."""
        have = {}
        for line in self.command_lines('LS') or []:
            parts = line.rsplit(' ', 1)
            if len(parts) == 2 and parts[1].isdigit():
                have[os.path.basename(parts[0])] = int(parts[1])
        return have

    def send_file(self, path):
        """Manda un archivo. Devuelve 'ok', 'rejected' (no acepto el PUT: no
        llego a recibir nada) o 'failed' (fallo a medias o al final)."""
        size = os.path.getsize(path)
        name = f"mons/{os.path.basename(path)}"
        self.write(f"PUT {name} {size}\n".encode())
        if not self.wait_for('OK', OK_TIMEOUT):
            print(f"   rechazado: {self.reason}")
            return 'rejected'
        t0 = time.time()
        with open(path, 'rb') as f:
            while chunk := f.read(BLOCK):
                self.write(chunk)
                if not self.wait_for('#', ACK_TIMEOUT):
                    print(f"   cortado a medias: {self.reason}")
                    return 'failed'
        if not self.wait_for('DONE', DONE_TIMEOUT):
            print(f"   no termino bien: {self.reason}")
            return 'failed'
        kbs = size / 1024 / max(0.01, time.time() - t0)
        print(f"   ok ({kbs:.0f} KB/s)")
        return 'ok'


def find_port():
    """Puerto de la placa: primero por el fabricante (Espressif), si no el unico que haya."""
    ports = list(serial.tools.list_ports.comports())
    for p in ports:
        if p.vid == ESPRESSIF_VID:
            return p.device
    cands = [p.device for p in ports
             if 'usbmodem' in p.device or 'ttyACM' in p.device or p.device.upper().startswith('COM')]
    if len(cands) == 1:
        return cands[0]
    sys.exit("no encuentro la placa: indica el puerto con --port (COM5, /dev/ttyACM0...)")


def stop_no_sd(reason):
    print()
    print(f"PARO: la placa no puede guardar en la microSD ({reason}).")
    print("  1. Apaga la placa, mete la tarjeta hasta que haga clic y enciendela.")
    print("  2. La tarjeta debe estar en FAT32 (Propiedades de la unidad en el PC).")
    print("  3. Comprueba con: python tools/send_sd.py --info")
    print("  4. Vuelve a lanzar el envio (opcion 8 del menu).")
    sys.exit(1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port')
    ap.add_argument('--ls', action='store_true', help='lista lo que hay en /mons de la SD')
    ap.add_argument('--info', action='store_true', help='estado de la microSD')
    ap.add_argument('--missing', action='store_true',
                    help='envia solo los que falten en la SD o tengan otro tamano')
    ap.add_argument('files', nargs='*', help='nombres concretos (p152.bin ...); por defecto todos')
    args = ap.parse_args()

    port = args.port or find_port()
    print(f"puerto {port}")
    board = Board(port)

    # estado de la tarjeta antes de nada (firmware antiguo: no lo sabe, se sigue)
    info = board.sd_info()
    if info is None:
        print("(firmware antiguo: sin diagnostico de la SD; actualiza la placa para tenerlo)")
    else:
        for line in info:
            print(f"SD: {line}")
        if any('no hay microSD' in l for l in info):
            stop_no_sd(info[0])
    if args.info:
        return

    if args.ls:
        have = board.list_sd()
        for n in sorted(have):
            print(f"{n} {have[n]}")
        print(f"{len(have)} archivos en /mons")
        return

    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sdcard', 'mons')
    files = sorted(glob.glob(os.path.join(folder, '*.bin')))
    if args.files:
        wanted = {os.path.basename(f) for f in args.files}
        files = [f for f in files if os.path.basename(f) in wanted]
    if not files:
        sys.exit("no hay .bin que enviar; ejecuta antes tools/pack_pmd.py")
    if args.missing:
        have = board.list_sd()
        total = len(files)
        files = [f for f in files if have.get(os.path.basename(f)) != os.path.getsize(f)]
        print(f"en la SD ya hay {total - len(files)} de {total}; envio {len(files)}")
        if not files:
            print("nada que enviar: la tarjeta esta al dia")
            return

    total_bytes = sum(os.path.getsize(f) for f in files)
    sent_bytes = 0
    failed = []
    rejected_in_a_row = 0
    t_start = time.time()
    for i, path in enumerate(files, 1):
        size = os.path.getsize(path)
        print(f"-> [{i}/{len(files)}] {os.path.basename(path)} ({size/1024:.0f} KB)")
        result = None
        for attempt in range(1 + RETRIES):
            if attempt:
                print(f"   reintento {attempt}/{RETRIES}")
            result = board.send_file(path)
            if result == 'ok':
                break
            board.resync()
            if 'llena' in board.reason or 'no hay microSD' in board.reason:
                break  # reintentar no arregla esto
        if result != 'ok':
            failed.append(os.path.basename(path))
        if 'no hay microSD' in board.reason:
            stop_no_sd(board.reason)
        if 'llena' in board.reason:
            print()
            print("PARO: la tarjeta esta llena. Hacen falta ~140 MB libres para los 493.")
            sys.exit(1)
        rejected_in_a_row = rejected_in_a_row + 1 if result == 'rejected' else 0
        if rejected_in_a_row >= MAX_REJECTED:
            stop_no_sd(board.reason)
        sent_bytes += size
        elapsed = time.time() - t_start
        rate = sent_bytes / max(elapsed, 0.01)
        left = (total_bytes - sent_bytes) / max(rate, 1)
        print(f"   total {sent_bytes / 1048576:.1f}/{total_bytes / 1048576:.1f} MB, "
              f"quedan ~{left / 60:.0f} min")

    print()
    if failed:
        print(f"FALLARON {len(failed)}: {' '.join(failed)}")
        print("Vuelve a lanzarlo con --missing (opcion 8) para reintentar solo esos.")
    else:
        print(f"listo: {len(files)} archivos enviados")
    print("La placa recarga el sprite y las miniaturas sola a los pocos segundos.")


if __name__ == '__main__':
    main()
