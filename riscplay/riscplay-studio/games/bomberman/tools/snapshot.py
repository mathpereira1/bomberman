#!/usr/bin/env python3
"""Tira screenshots do jogo no emulador headless (sem navegador).

    python games/bomberman/tools/snapshot.py                 # roteiro padrao
    python games/bomberman/tools/snapshot.py "60:,5:X,200:@stage"

Salva PNGs (2x) em games/bomberman/build/.
"""
import subprocess, sys
from pathlib import Path
from PIL import Image

GAME = Path(__file__).resolve().parents[1]
OUT = GAME / 'build'
DEFAULT = ('60:@title,5:X,150:@intro,40:@play,'
           '30:DOWN,20:RIGHT+DOWN,1:X,10:,40:LEFT,40:UP,60:@bomb,25:@boom,60:RIGHT,60:@later')


def main():
    script = sys.argv[1] if len(sys.argv) > 1 else DEFAULT
    r = subprocess.run(['node', str(GAME / 'tools' / 'snapshot.mjs'), str(OUT / 'bomberman.json.prog'), str(OUT), script])
    if r.returncode:
        sys.exit(r.returncode)
    for ppm in sorted(OUT.glob('*.ppm')):
        im = Image.open(ppm)
        im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(ppm.with_suffix('.png'))
        ppm.unlink()
        print(ppm.with_suffix('.png'))


if __name__ == '__main__':
    main()
