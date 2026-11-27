#!/usr/bin/env python3
"""Indice de sprites para el instalador web (web/index.html) y el visor
(web/visor.html): web/mons.json con el nombre y el tamano de cada archivo de
tools/sdcard/mons/.

  python tools/pack_bundle.py

La web ya no descarga un paquete unico (sprites.pak, ~137 MB: GitHub rechaza
archivos de mas de 100 MB). Descarga los sprites UNO A UNO desde
tools/sdcard/mons/ (que van en el repositorio) y solo los que falten en la
tarjeta: compara este indice con lo que responde la placa al comando LS.

Hay que volver a ejecutarlo despues de cambiar sprites (pack_pmd.py,
make_thumbs.py); si no, la web no vera los archivos nuevos o los dara por
cambiados.

Formato de web/mons.json:
  { "base": "../tools/sdcard/mons/",       ruta relativa a web/
    "count": 987, "size": <bytes en total>,
    "files": [ {"name": "p001.bin", "size": 123456}, ... ] }
"""
import glob
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
MONS = os.path.join(HERE, 'sdcard', 'mons')
OUT = os.path.join(HERE, '..', 'web', 'mons.json')


def main():
    files = sorted(glob.glob(os.path.join(MONS, '*.bin')))
    if not files:
        raise SystemExit('no hay sprites en ' + MONS)
    entries = [{'name': os.path.basename(f), 'size': os.path.getsize(f)} for f in files]
    index = {
        'base': '../tools/sdcard/mons/',
        'count': len(entries),
        'size': sum(e['size'] for e in entries),
        'files': entries,
    }
    with open(OUT, 'w') as f:
        json.dump(index, f, separators=(',', ':'))
    print(f'{os.path.normpath(OUT)}: {len(entries)} sprites, '
          f'{index["size"] / 1048576:.1f} MB en tools/sdcard/mons')


if __name__ == '__main__':
    main()
