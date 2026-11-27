#!/usr/bin/env python3
"""Desenha uma grade com coordenadas sobre uma folha de sprites (para achar x,y).

    python games/bomberman/tools/sheet_grid.py assets/sheets/general.png --step 8 --zoom 4
    python ... general.png --crop 0 0 120 80     # so um pedaco

Gera <folha>_grid.png em build/. Linhas a cada --step px, rotulo a cada 2 linhas.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw

ap = argparse.ArgumentParser()
ap.add_argument('sheet')
ap.add_argument('--step', type=int, default=8)
ap.add_argument('--zoom', type=int, default=4)
ap.add_argument('--crop', type=int, nargs=4, metavar=('X', 'Y', 'W', 'H'))
ap.add_argument('--out')
a = ap.parse_args()
im = Image.open(a.sheet).convert('RGBA')
ox = oy = 0
if a.crop:
    ox, oy, w, h = a.crop
    im = im.crop((ox, oy, ox + w, oy + h))
z = a.zoom
big = Image.new('RGBA', (im.width * z + 40, im.height * z + 16), (255, 255, 255, 255))
big.alpha_composite(im.resize((im.width * z, im.height * z), Image.NEAREST), (40, 16))
d = ImageDraw.Draw(big)
for x in range(0, im.width + 1, a.step):
    d.line([(40 + x * z, 16), (40 + x * z, big.height)], fill=(255, 0, 255, 140))
    if (x // a.step) % 2 == 0: d.text((40 + x * z + 1, 2), str(ox + x), fill=(0, 0, 0, 255))
for y in range(0, im.height + 1, a.step):
    d.line([(40, 16 + y * z), (big.width, 16 + y * z)], fill=(255, 0, 255, 140))
    if (y // a.step) % 2 == 0: d.text((2, 16 + y * z + 1), str(oy + y), fill=(0, 0, 0, 255))
out = Path(a.out) if a.out else Path(__file__).resolve().parents[1] / 'build' / (Path(a.sheet).stem + '_grid.png')
big.save(out)
print(out)
