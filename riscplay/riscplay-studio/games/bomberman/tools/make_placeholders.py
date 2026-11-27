#!/usr/bin/env python3
"""Gera os sprites PROVISORIOS do Bomberman em assets/placeholder/.

Cada arquivo aqui define um NOME que o codigo C usa (ASSET_<NOME>).
Para trocar pela arte do NES, coloque um PNG com o MESMO nome em
assets/sprites/ (ou recorte de uma folha via assets/sheets.json).
O build sempre prefere assets/sprites/ e cai no placeholder se faltar.

Convencoes:
  nome_0.png, nome_1.png ...  -> animacao (ASSET_NOME + quadro, ASSET_NOME_FRAMES)
  sprites laterais olham para a DIREITA (esquerda = espelhado pela PPU)
  fire_end_h aponta para a DIREITA, fire_end_v aponta para BAIXO
"""
from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[1] / 'assets' / 'placeholder'
T = (0, 0, 0, 0)

# Fonte 5x7 propria (desenhada aqui), centralizada em 8x8.
FONT = {
 '0':'01110 10001 10011 10101 11001 10001 01110','1':'00100 01100 00100 00100 00100 00100 01110',
 '2':'01110 10001 00001 00110 01000 10000 11111','3':'11110 00001 00001 01110 00001 00001 11110',
 '4':'00010 00110 01010 10010 11111 00010 00010','5':'11111 10000 11110 00001 00001 10001 01110',
 '6':'00110 01000 10000 11110 10001 10001 01110','7':'11111 00001 00010 00100 01000 01000 01000',
 '8':'01110 10001 10001 01110 10001 10001 01110','9':'01110 10001 10001 01111 00001 00010 01100',
 'A':'01110 10001 10001 11111 10001 10001 10001','B':'11110 10001 10001 11110 10001 10001 11110',
 'C':'01110 10001 10000 10000 10000 10001 01110','D':'11100 10010 10001 10001 10001 10010 11100',
 'E':'11111 10000 10000 11110 10000 10000 11111','F':'11111 10000 10000 11110 10000 10000 10000',
 'G':'01110 10001 10000 10111 10001 10001 01111','H':'10001 10001 10001 11111 10001 10001 10001',
 'I':'01110 00100 00100 00100 00100 00100 01110','J':'00111 00010 00010 00010 00010 10010 01100',
 'K':'10001 10010 10100 11000 10100 10010 10001','L':'10000 10000 10000 10000 10000 10000 11111',
 'M':'10001 11011 10101 10101 10001 10001 10001','N':'10001 10001 11001 10101 10011 10001 10001',
 'O':'01110 10001 10001 10001 10001 10001 01110','P':'11110 10001 10001 11110 10000 10000 10000',
 'Q':'01110 10001 10001 10001 10101 10010 01101','R':'11110 10001 10001 11110 10100 10010 10001',
 'S':'01111 10000 10000 01110 00001 00001 11110','T':'11111 00100 00100 00100 00100 00100 00100',
 'U':'10001 10001 10001 10001 10001 10001 01110','V':'10001 10001 10001 10001 10001 01010 00100',
 'W':'10001 10001 10001 10101 10101 10101 01010','X':'10001 10001 01010 00100 01010 10001 10001',
 'Y':'10001 10001 01010 00100 00100 00100 00100','Z':'11111 00001 00010 00100 01000 10000 11111',
}

def new(w=16, h=16):
    im = Image.new('RGBA', (w, h), T)
    return im, ImageDraw.Draw(im)

def save(im, name):
    im.save(OUT / f'{name}.png')

def glyph(ch, color=(252, 252, 252, 255), scale=1):
    im, d = new(8 * scale, 8 * scale)
    for y, row in enumerate(FONT[ch].split()):
        for x, bit in enumerate(row):
            if bit == '1':
                d.rectangle([(x + 1) * scale, (y) * scale, (x + 2) * scale - 1, (y + 1) * scale - 1], fill=color)
    return im

def tiles():
    im, d = new(); d.rectangle([0, 0, 15, 15], fill=(188, 188, 188, 255))
    d.line([0, 0, 15, 0], fill=(252, 252, 252, 255)); d.line([0, 0, 0, 15], fill=(252, 252, 252, 255))
    d.line([1, 15, 15, 15], fill=(80, 80, 80, 255)); d.line([15, 1, 15, 15], fill=(80, 80, 80, 255))
    save(im, 'wall')
    def brick(c1, c2):
        im, d = new(); d.rectangle([0, 0, 15, 15], fill=c2)
        for r in range(4):
            y = r * 4; off = 0 if r % 2 == 0 else 4
            for x in range(-8 + off, 16, 8):
                d.rectangle([x + 1, y + 1, x + 7, y + 3], fill=c1)
        return im
    save(brick((200, 76, 12, 255), (60, 24, 0, 255)), 'brick')
    for i in range(4):
        k = (i + 1) / 5
        im = brick((255, int(76 + 150 * k), int(12 + 40 * k), 255), (int(60 + 120 * k), int(24 + 40 * k), 0, 255))
        a = im.getchannel('A').point(lambda v: int(v * (1 - i * 0.22)))
        im.putalpha(a); save(im, f'brick_burn_{i}')
    im, d = new(); d.rectangle([0, 0, 15, 15], fill=(16, 112, 16, 255)); save(im, 'floor')
    im, d = new(); d.rectangle([1, 1, 14, 14], fill=(188, 188, 188, 255)); d.rectangle([4, 3, 11, 14], fill=(20, 20, 20, 255))
    d.point([9, 9], fill=(252, 216, 120, 255)); save(im, 'door')
    im, d = new(80, 16); d.rectangle([0, 0, 79, 15], fill=(124, 124, 124, 255)); d.line([0, 15, 79, 15], fill=(40, 40, 40, 255))
    save(im, 'hud_bar')

def player():
    skin, body, dark = (252, 224, 168, 255), (252, 252, 252, 255), (0, 88, 248, 255)
    for direction in ('down', 'up', 'side'):
        for f in range(3):
            im, d = new()
            d.ellipse([4, 0, 11, 7], fill=body)                       # cabeca
            if direction == 'down': d.rectangle([6, 3, 9, 5], fill=skin); d.point([6, 4], fill=(0,0,0,255)); d.point([9, 4], fill=(0,0,0,255))
            if direction == 'side': d.rectangle([8, 3, 10, 5], fill=skin); d.point([10, 4], fill=(0,0,0,255))
            d.rectangle([4, 8, 11, 12], fill=dark)                    # corpo
            leg = [0, 1, -1][f]
            d.rectangle([4, 13, 6, 15 - max(leg, 0)], fill=body)      # pernas
            d.rectangle([9, 13, 11, 15 + min(leg, 0)], fill=body)
            save(im, f'player_{direction}_{f}')
    for f in range(4):
        im, d = new(); r = 7 - f * 2
        d.ellipse([8 - r, 8 - r, 7 + r, 7 + r], fill=(252, 252 - f * 50, 252 - f * 70, 255))
        save(im, f'player_death_{f}')

def bomb():
    for f, r in enumerate((6, 7, 6)):
        im, d = new(); d.ellipse([8 - r, 9 - r, 7 + r, 8 + r], fill=(16, 16, 16, 255))
        d.point([6, 5], fill=(200, 200, 200, 255)); d.line([10, 3, 12, 1], fill=(200, 120, 40, 255))
        d.point([13, 0], fill=(252, 200, 0, 255) if f != 1 else (252, 60, 0, 255)); save(im, f'bomb_{f}')

def fire():
    col = [(252, 160, 68, 255), (252, 200, 0, 255), (252, 248, 120, 255), (252, 252, 252, 255)]
    for f in range(4):
        w = 3 + f                                    # meia largura da chama
        inner = col[min(f + 1, 3)]
        im, d = new(); d.rectangle([0, 8 - w, 15, 7 + w], fill=col[f]); d.rectangle([8 - w, 0, 7 + w, 15], fill=col[f])
        d.rectangle([3, 6, 12, 9], fill=inner); d.rectangle([6, 3, 9, 12], fill=inner); save(im, f'fire_center_{f}')
        im, d = new(); d.rectangle([0, 8 - w, 15, 7 + w], fill=col[f]); d.rectangle([0, 7, 15, 8], fill=inner); save(im, f'fire_h_{f}')
        im, d = new(); d.rectangle([8 - w, 0, 7 + w, 15], fill=col[f]); d.rectangle([7, 0, 8, 15], fill=inner); save(im, f'fire_v_{f}')
        im, d = new(); d.rectangle([0, 8 - w, 11, 7 + w], fill=col[f]); d.ellipse([8, 8 - w, 15, 7 + w], fill=col[f])
        d.rectangle([0, 7, 13, 8], fill=inner); save(im, f'fire_end_h_{f}')   # ponta para a direita
        im, d = new(); d.rectangle([8 - w, 0, 7 + w, 11], fill=col[f]); d.ellipse([8 - w, 8, 7 + w, 15], fill=col[f])
        d.rectangle([7, 0, 8, 13], fill=inner); save(im, f'fire_end_v_{f}')   # ponta para baixo

def enemy():
    for f in range(3):
        im, d = new(); dy = [0, 1, 0][f]
        d.ellipse([1, 1 + dy, 14, 14], fill=(252, 120, 40, 255))
        d.rectangle([9, 5 + dy, 10, 8 + dy], fill=(255, 255, 255, 255)); d.point([10, 7 + dy], fill=(0, 0, 0, 255))
        d.rectangle([12, 5 + dy, 13, 8 + dy], fill=(255, 255, 255, 255)); d.point([13, 7 + dy], fill=(0, 0, 0, 255))
        save(im, f'balloom_{f}')                     # olha para a DIREITA
    im, d = new(); d.ellipse([1, 1, 14, 14], fill=(120, 120, 120, 255)); d.line([8, 5, 11, 8], fill=(0,0,0,255)); d.line([11, 5, 8, 8], fill=(0,0,0,255))
    save(im, 'balloom_death')

def powerups():
    for name, ch, color in (('pu_bombs', 'B', (0, 88, 248, 255)), ('pu_flames', 'F', (228, 0, 88, 255)), ('pu_speed', 'S', (0, 168, 0, 255))):
        im, d = new(); d.rectangle([0, 0, 15, 15], fill=color); d.rectangle([1, 1, 14, 14], outline=(252, 252, 252, 255))
        im.alpha_composite(glyph(ch), (4, 4)); save(im, name)

def font():
    for ch in FONT:
        save(glyph(ch), f'font_{ch}')

def title():
    text = 'BOMBERMAN'; s = 3
    im = Image.new('RGBA', (len(text) * 8 * s + 8, 8 * s + 8), T)
    for i, ch in enumerate(text):
        im.alpha_composite(glyph(ch, (0, 0, 0, 255), s), (4 + i * 8 * s + 2, 6))   # sombra
        im.alpha_composite(glyph(ch, (252, 160, 68, 255), s), (4 + i * 8 * s, 4))
    save(im, 'title')                                # >127 px: o build divide em partes

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for f in OUT.glob('*.png'): f.unlink()
    for step in (tiles, player, bomb, fire, enemy, powerups, font, title): step()
    print(f'{len(list(OUT.glob("*.png")))} placeholders em {OUT}')

if __name__ == '__main__':
    main()
