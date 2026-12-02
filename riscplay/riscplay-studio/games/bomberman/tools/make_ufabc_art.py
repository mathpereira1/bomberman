#!/usr/bin/env python3
"""Gera a arte tematica da UFABC em assets/sprites/:

    python games/bomberman/tools/make_ufabc_art.py

  ufabc.png            "UFABC" em pixel art para pintar no chao da arena
  prova_K_0..2.png     inimigo "prova" do tipo K (0..4), 3 quadros andando para a direita
  prova_K_death.png    prova rasgada (morte)
  prova_K_left_0..2    os mesmos 3 quadros andando para a esquerda (nota nao espelhada)
  mesa.png             bloco quebravel: mesa de laboratorio com computador
  mesa_burn_0..5       mesa sendo destruida (tela pisca, pega fogo, vira destrocos)
  aluno_{down,up,side,side_left}_0..2  jogador: aluno de mochila
  aluno_death_0..5     aluno levando a explosao
  lata_0..2            "bomba": lata de energetico chacoalhando e estufando
  espuma_*_0..3        "explosao": jato de espuma (center, h, v, end_h -> direita,
                       end_left -> esquerda, end_v -> baixo; cima usa end_v espelhado em Y)
  pu_lata, pu_espuma   icones dos power-ups +1 lata e +alcance (moldura do NES)
  parede_concreto      pilar: placas de concreto da fachada
  parede_borda         borda da arena: base de concreto com sulcos horizontais

Cada tipo de inimigo e uma prova com uma nota diferente (GRADES); F e D sao
vermelhas e mais bravas. Ha quadros proprios para a esquerda porque espelhar
na PPU inverteria a letra da nota.
"""
from pathlib import Path
from PIL import Image, ImageOps

OUT = Path(__file__).resolve().parents[1] / 'assets' / 'sprites'

# NOTA_ESPELHO: o espelhamento horizontal da PPU (invert_render_x) desce a imagem
# 1 linha e nunca desenha a ultima linha do sprite. Por isso tudo que olha para a
# esquerda ganha quadros proprios ja espelhados aqui, em vez de usar a PPU.

# ---- "UFABC" no chao --------------------------------------------------------
LOGO_COLOR = (0x70, 0x08, 0x18, 255)   # vermelho mais escuro que FLOOR_RGB (0x9C1020, piso da UFABC)
LOGO_SCALE = 5
LOGO_GAP = 1                            # colunas vazias entre letras (antes de ampliar)
BIG = {
    'U': ['10001', '10001', '10001', '10001', '10001', '10001', '01110'],
    'F': ['11111', '10000', '10000', '11110', '10000', '10000', '10000'],
    'A': ['01110', '10001', '10001', '11111', '10001', '10001', '10001'],
    'B': ['11110', '10001', '10001', '11110', '10001', '10001', '11110'],
    'C': ['01110', '10001', '10000', '10000', '10000', '10001', '01110'],
}


def logo(text='UFABC'):
    cols = len(text) * 5 + (len(text) - 1) * LOGO_GAP
    im = Image.new('RGBA', (cols * LOGO_SCALE, 7 * LOGO_SCALE), (0, 0, 0, 0))
    for i, ch in enumerate(text):
        ox = i * (5 + LOGO_GAP)
        for y, row in enumerate(BIG[ch]):
            for x, bit in enumerate(row):
                if bit == '1':
                    for dy in range(LOGO_SCALE):
                        for dx in range(LOGO_SCALE):
                            im.putpixel(((ox + x) * LOGO_SCALE + dx, y * LOGO_SCALE + dy), LOGO_COLOR)
    save(im, 'ufabc')


# ---- Provas (inimigos) ------------------------------------------------------
INK = (0, 0, 0, 255)
PAPER = (255, 255, 255, 255)
FOLD = (188, 188, 188, 255)      # verso da folha no canto dobrado
DEAD_PAPER = (188, 188, 188, 255)
LINE = (60, 188, 252, 255)
RED = (228, 0, 88, 255)
# Provas reprovadas (F e D): folha vermelha e cara mais brava.
ANGRY = {'F', 'D'}
ANGRY_PAPER = (228, 0, 88, 255)
ANGRY_LINE = (255, 160, 180, 255)
ANGRY_GRADE = (255, 255, 255, 255)
GRADES = ['F', 'D', 'C', 'B', 'A']   # tipo 0..4 (Enemy.kind); ENEMY_KINDS em game.h
SMALL = {
    'F': ['111', '100', '110', '100', '100'],
    'D': ['110', '101', '101', '101', '110'],
    'C': ['011', '100', '100', '100', '011'],
    'B': ['110', '101', '110', '101', '110'],
    'A': ['010', '101', '111', '101', '101'],
}


def prova(grade, top, bottom, dead=False, left_facing=False):
    """Folha de 12 px de largura (x 2..13) entre as linhas top..bottom.
    left_facing espelha a folha e o rosto, mas mantem a nota legivel."""
    im = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    px = im.putpixel
    left, right = 2, 13
    angry = grade in ANGRY
    paper = DEAD_PAPER if dead else ANGRY_PAPER if angry else PAPER
    line, ink_grade = (ANGRY_LINE, ANGRY_GRADE) if angry and not dead else (LINE, RED)
    body = min(top + (9 if angry else 8), bottom - 5)     # brava: boca empurra o texto 1 px
    face = min(top + 5, body - (4 if angry else 3))       # folha agachada: rosto sobe
    for y in range(top, bottom + 1):
        for x in range(left, right + 1):
            edge = x in (left, right) or y in (top, bottom)
            px((x, y), INK if edge else paper)
    # canto cortado na diagonal (folha com a ponta dobrada para tras)
    for i in range(3):
        for x in range(right - 2 + i, right + 1):
            im.putpixel((x, top + i), (0, 0, 0, 0))
    for i in range(4):
        px((right - 3 + i, top + i), INK)
    px((right - 3, top + 1), FOLD)
    # rosto: olhos 2x2 olhando para a direita e sobrancelhas bravas
    lx, rx, ey = 6, 10, face
    if dead:
        for cx in (5, 11):                                # olhos em X
            for d in (-1, 0, 1):
                px((cx + d, ey + d), INK)
                px((cx + d, ey - d), INK)
    elif angry:
        # sobrancelhas grossas em V, olhos cortados por elas e boca carrancuda
        for (x, y) in ((lx - 2, ey - 3), (lx - 1, ey - 3), (lx - 1, ey - 2), (lx, ey - 2),
                       (lx + 1, ey - 1), (lx, ey - 1),
                       (rx + 3, ey - 3), (rx + 2, ey - 3), (rx + 2, ey - 2), (rx + 1, ey - 2),
                       (rx, ey - 1), (rx + 1, ey - 1)):
            px((x, y), INK)
        for ex in (lx, rx):
            for dx in (0, 1):
                px((ex + dx, ey), INK)
            px((ex + (0 if ex == lx else 1), ey + 1), INK)
        for (x, y) in ((lx, ey + 3), (lx + 1, ey + 2), (lx + 2, ey + 2), (lx + 3, ey + 2),
                       (lx + 4, ey + 2), (lx + 5, ey + 3)):
            px((x, y), INK)
    else:
        for (x, y) in ((lx - 1, ey - 2), (lx, ey - 2), (lx + 1, ey - 1),
                       (rx + 2, ey - 2), (rx + 1, ey - 2), (rx, ey - 1)):
            px((x, y), INK)
        for ex in (lx, rx):
            for dx in (0, 1):
                px((ex + dx, ey), INK)
                px((ex + dx, ey + 1), INK)
    # linhas de texto e a nota
    for k in range(3):
        y = body + 2 * k
        if y < bottom:
            for x in range(4, 8):
                px((x, y), line)
    gx0 = 9
    if left_facing:                                       # espelha tudo menos a nota
        im = ImageOps.mirror(im)
        px = im.putpixel
        gx0 = 15 - 9 - 2
    for gy, row in enumerate(SMALL[grade]):
        for gx, bit in enumerate(row):
            y = body + gy
            if bit == '1' and y < bottom:
                px((gx0 + gx, y), ink_grade)
    if dead:                                              # rasgo em zigue-zague
        for y in range(top, bottom + 1):
            x = 7 + (1 if (y // 2) % 2 else 0)
            px((x, y), (0, 0, 0, 0))
            px((x + 1, y), INK)
    return im


def provas():
    for k, grade in enumerate(GRADES):
        save(prova(grade, 1, 15), f'prova_{k}_0')         # parado
        save(prova(grade, 0, 14), f'prova_{k}_1')         # pulinho
        save(prova(grade, 2, 15), f'prova_{k}_2')         # agachado
        save(prova(grade, 1, 15, dead=True), f'prova_{k}_death')
        for n, (top, bottom) in enumerate(((1, 15), (0, 14), (2, 15))):
            save(prova(grade, top, bottom, left_facing=True), f'prova_{k}_left_{n}')


# ---- Mesa com computador (bloco quebravel) ----------------------------------
WOOD_LIGHT = (252, 160, 68, 255)
WOOD = (200, 76, 12, 255)
WOOD_DARK = (136, 20, 0, 255)
CASE = (188, 188, 188, 255)
CASE_DARK = (116, 116, 116, 255)
SCREEN = (0, 88, 248, 255)
SCREEN_HI = (60, 188, 252, 255)
FIRE_HOT = (252, 224, 168, 255)
FIRE = (252, 160, 68, 255)
FIRE_RED = (248, 56, 0, 255)
ASH = (80, 80, 80, 255)


def rect(im, x0, y0, x1, y1, color):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            im.putpixel((x, y), color)


def mesa_base(screen=SCREEN, screen_hi=SCREEN_HI, glare=True):
    """Vista de frente: monitor sobre a mesa, teclado ao lado, gaveta e pes."""
    im = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    # monitor
    rect(im, 2, 0, 12, 8, INK)
    rect(im, 3, 1, 11, 7, CASE)
    rect(im, 4, 2, 10, 6, screen)
    if glare:
        for (x, y) in ((5, 3), (6, 3), (5, 4)):           # reflexo
            im.putpixel((x, y), screen_hi)
        for x in range(7, 10):                            # "codigo" na tela
            im.putpixel((x, 5), screen_hi)
    im.putpixel((11, 7), CASE_DARK)                       # botao liga
    rect(im, 6, 8, 8, 9, CASE_DARK)                       # pe do monitor
    rect(im, 5, 9, 9, 9, INK)
    # teclado
    rect(im, 11, 8, 15, 9, INK)
    rect(im, 12, 9, 14, 9, CASE)
    im.putpixel((13, 8), CASE_DARK)                       # teclas
    # tampo, frente e pes
    rect(im, 0, 10, 15, 10, WOOD_LIGHT)
    rect(im, 0, 11, 15, 11, WOOD)
    rect(im, 0, 12, 15, 12, INK)
    rect(im, 0, 13, 15, 13, WOOD_DARK)
    rect(im, 6, 13, 9, 13, WOOD)                          # gaveta
    im.putpixel((7, 13), INK)
    rect(im, 0, 14, 2, 15, WOOD_DARK)
    rect(im, 13, 14, 15, 15, WOOD_DARK)
    for x in (0, 15):                                     # contorno lateral
        rect(im, x, 10, x, 15, INK)
    return im


def flames(im, height, seed):
    """Chamas subindo do tampo da mesa; height = linhas cobertas a partir de baixo."""
    for x in range(1, 15):
        h = height - ((x * 7 + seed * 3) % 4)
        for k in range(max(0, h)):
            y = 13 - k
            if 0 <= y < 16:
                color = FIRE_HOT if k < h // 3 else FIRE if k < 2 * h // 3 else FIRE_RED
                im.putpixel((x, y), color)
    return im


def rubble(level):
    """Destrocos: monte que diminui (level 0 = maior)."""
    im = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    top = 9 + 2 * level
    for y in range(top, 16):
        half = 2 + (y - top) * 2
        for x in range(max(0, 8 - half), min(16, 8 + half)):
            im.putpixel((x, y), ASH if (x + y) % 3 else INK)
    for (x, y) in ((6, top + 1), (9, top + 2)):           # brasa
        if y < 16:
            im.putpixel((x, y), FIRE_RED)
    return im


def mesa():
    save(mesa_base(), 'mesa')
    frames = [
        mesa_base(screen=(255, 255, 255, 255), glare=False),          # tela estoura em branco
        flames(mesa_base(screen=INK, glare=False), 4, 0),               # tela apaga, fogo baixo
        flames(mesa_base(screen=INK, glare=False), 9, 1),
        flames(mesa_base(screen=INK, glare=False), 14, 2),              # tudo em chamas
        rubble(0),
        rubble(2),
    ]
    for i, im in enumerate(frames):
        save(im, f'mesa_burn_{i}')


# ---- Aluno (jogador) ----------------------------------------------------------
# Desenhado a mao em grades 16x16. Letras -> cores:
ALUNO_COLORS = {
    'k': INK,
    'h': (136, 20, 0, 255),       # cabelo castanho
    's': (252, 188, 176, 255),    # pele
    'y': (248, 184, 0, 255),      # camiseta amarela
    'b': (0, 88, 248, 255),       # calca jeans
    'w': (255, 255, 255, 255),    # tenis / olhos arregalados
    'r': (228, 0, 88, 255),       # mochila
}
HEAD_DOWN = [
    "................",
    ".....kkkkkk.....",
    "....khhhhhhk....",
    "...khhhhhhhhk...",
    "...khsssssshk...",
    "...kssksskssk...",
    "...kssssssssk...",
    "....ksskkssk....",
]
BODY_DOWN = [
    "...kyryyyyryk...",
    "..ksyryyyyrysk..",
    "..ksyryyyyrysk..",
    "..kskyyyyyyksk..",
    "....kbbbbbbk....",
]
HEAD_UP = [
    "................",
    ".....kkkkkk.....",
    "....khhhhhhk....",
    "...khhhhhhhhk...",
    "...khhhhhhhhk...",
    "...khhhhhhhhk...",
    "...kshhhhhhsk...",
    "....kshhhhsk....",
]
BODY_UP = [
    "...kyrrrrrryk...",
    "..ksyrrrrrrysk..",
    "..ksyrrkkrrysk..",
    "..kskrrrrrrksk..",
    "....kbbbbbbk....",
]
LEGS_FRONT = {       # 3 linhas de baixo: parado, passo esquerdo, passo direito
    0: ["....kbbkkbbk....", "....kbbkkbbk....", "...kwwwk.kwwwk.."],
    1: ["....kbbkkbbk....", "...kwwwkkbbk....", ".......kkwwwk..."],
}
SIDE = {
    'head': [
        "................",
        "......kkkkk.....",
        ".....khhhhhk....",
        "....khhhhhhhk...",
        "....khhhsssssk..",
        "....khhssssksk..",
        "....khsssssssk..",
        ".....kssssskk...",
        "...krrkyyyyk....",
        "...krrkyyyyk....",
        "...krrkyyysk....",
        "....kkkyyyyk....",
        ".....kbbbbk.....",
    ],
    0: [".....kbbbbk.....", ".....kbbbbk.....", ".....kwwwwwk...."],
    1: ["....kbbkkbbk....", "...kbbk..kbbk...", "..kwwwk..kwwwk.."],
    2: [".....kbbbbk.....", "....kbbkkbbk....", "...kwwk..kwwwk.."],
}


def grid(rows):
    assert len(rows) == 16 and all(len(r) == 16 for r in rows), rows
    im = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != '.':
                im.putpixel((x, y), ALUNO_COLORS[c])
    return im


def recolor(im, mapping):
    out = im.copy()
    for y in range(16):
        for x in range(16):
            c = out.getpixel((x, y))
            if c[3] and c in mapping:
                out.putpixel((x, y), mapping[c])
    return out


def shift_down(im, dy):
    out = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    out.paste(im.crop((0, 0, 16, 16 - dy)), (0, dy))
    return out


def aluno():
    for name, head, body in (('down', HEAD_DOWN, BODY_DOWN), ('up', HEAD_UP, BODY_UP)):
        save(grid(head + body + LEGS_FRONT[0]), f'aluno_{name}_0')
        step = grid(head + body + LEGS_FRONT[1])
        save(step, f'aluno_{name}_1')
        save(ImageOps.mirror(step), f'aluno_{name}_2')   # outro pe
    for n in range(3):
        side = grid(SIDE['head'] + SIDE[n])
        save(side, f'aluno_side_{n}')
        save(ImageOps.mirror(side), f'aluno_side_left_{n}')   # ver NOTA_ESPELHO
    # morte: susto -> chamuscado -> afunda -> fumaca
    scared_face = HEAD_DOWN[:5] + [
        "...kwwsssswwk...",                              # olhos arregalados
        "...kkwsssswkk...",
        "....kskkkksk....",                              # boca aberta
    ]
    scared = grid(scared_face + BODY_DOWN + LEGS_FRONT[0])
    char = {ALUNO_COLORS['s']: (116, 116, 116, 255), ALUNO_COLORS['y']: (80, 80, 80, 255),
            ALUNO_COLORS['b']: (60, 60, 60, 255), ALUNO_COLORS['r']: (100, 40, 40, 255),
            ALUNO_COLORS['h']: INK, ALUNO_COLORS['w']: (188, 188, 188, 255)}
    burnt = recolor(scared, char)
    for x in (5, 7, 9, 11):                              # cabelo arrepiado
        burnt.putpixel((x, 0), INK)
    smoke = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    for (x, y) in ((5, 8), (6, 7), (7, 7), (8, 6), (9, 7), (10, 8), (4, 10), (11, 10),
                   (6, 11), (9, 12), (7, 13), (8, 9)):
        smoke.putpixel((x, y), (188, 188, 188, 255))
    for i, im in enumerate((scared, burnt, shift_down(burnt, 3), shift_down(burnt, 7),
                            shift_down(burnt, 11), smoke)):
        save(im, f'aluno_death_{i}')


# ---- Lata de energetico (bomba) e espuma (explosao) -------------------------
LATA_COLORS = {
    'k': INK,
    'S': (188, 188, 188, 255),    # tampa
    'G': (116, 116, 116, 255),    # aros
    'B': (0, 88, 248, 255),       # lata azul
    'L': (60, 188, 252, 255),     # brilho / bolhas
    'D': (0, 0, 168, 255),        # sombra
    'Y': (248, 184, 0, 255),      # raio
    'W': (255, 255, 255, 255),    # espuma
}
LATA = [
    "................",
    "................",
    ".....kkkkkk.....",
    "....kSSGSSSk....",
    "....kGGGGGGk....",
    "....kBLBBBDk....",
    "....kBLBBYDk....",
    "....kBLBYBDk....",
    "....kBLYYYDk....",
    "....kBLBYBDk....",
    "....kBLYBBDk....",
    "....kBLBBBDk....",
    "....kBLBBBDk....",
    "....kGGGGGGk....",
    ".....kkkkkk.....",
    "................",
]
LATA_ESTUFADA = [
    "......W..W......",
    ".....WLWWW......",
    ".....kWWWWk.....",
    "....kSSGSSSk....",
    "...kGGGGGGGGk...",
    "...kBLBBBBBDk...",
    "...kBLBBBYBDk...",
    "...kBLBBYBBDk...",
    "...kBLBYYYBDk...",
    "...kBLBBYBBDk...",
    "...kBLBYBBBDk...",
    "...kBLBBBBBDk...",
    "...kBLBBBBBDk...",
    "...kGGGGGGGGk...",
    ".....kkkkkk.....",
    "................",
]
FOAM = (255, 255, 255, 255)
FOAM_EDGE = (60, 188, 252, 255)
LIME = (184, 248, 24, 255)
FOAM_HALF = [3.0, 5.0, 7.0, 8.0]   # meia espessura do jato por estagio (0 = fino, 3 = cheio)


def paint(rows, colors):
    assert len(rows) == 16 and all(len(r) == 16 for r in rows), rows
    im = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c != '.':
                im.putpixel((x, y), colors[c])
    return im


def lata():
    base = paint(LATA, LATA_COLORS)
    save(base, 'lata_0')
    shaken = Image.new('RGBA', (16, 16), (0, 0, 0, 0))        # chacoalha para o lado
    shaken.paste(base, (1, 0))
    for (x, y) in ((8, 1), (9, 1), (9, 0)):                   # primeira espuma no lacre
        shaken.putpixel((x, y), FOAM)
    save(shaken, 'lata_1')
    save(paint(LATA_ESTUFADA, LATA_COLORS), 'lata_2')        # estufada, vazando


def foam_pixel(d, half, x, y, stage):
    """Cor do jato a distancia d do eixo; borda ondulada e bolhas."""
    wobble = 1 if (x * 5 + y * 3 + stage * 7) % 4 == 0 else 0
    edge = half - wobble
    if d >= edge:
        return None
    if stage >= 1 and d < half * 0.35:
        return LIME                                         # energetico no meio do jato
    if d >= edge - 1:
        return FOAM_EDGE
    if (x * 7 + y * 3 + stage) % 11 == 0:
        return FOAM_EDGE                                    # bolha
    return FOAM


def foam(kind, stage):
    half = FOAM_HALF[stage]
    im = Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    for y in range(16):
        for x in range(16):
            dy, dx = abs(y + 0.5 - 8), abs(x + 0.5 - 8)
            if kind == 'h':
                d = dy
            elif kind == 'v':
                d = dx
            elif kind in ('end_h', 'end_v'):
                a, b = (x, dy) if kind == 'end_h' else (y, dx)   # a = ao longo do jato
                tip = 15.5 - half                                # ponta arredondada
                d = b if a <= tip else ((a - tip) ** 2 + b ** 2) ** 0.5
            else:                                                # centro: cruz + circulo
                d = min(dy, dx, ((dx * dx + dy * dy) ** 0.5) - 1.5)
            c = foam_pixel(d, half, x, y, stage)
            if c:
                im.putpixel((x, y), c)
    return im


def espuma():
    for kind in ('center', 'h', 'v', 'end_h', 'end_v'):
        for stage in range(4):
            save(foam(kind, stage), f'espuma_{kind}_{stage}')
    for stage in range(4):                                   # ver NOTA_ESPELHO
        save(ImageOps.mirror(foam('end_h', stage)), f'espuma_end_left_{stage}')


# Icones de power-up no estilo do NES: moldura oliva, desenho em oliva claro e preto.
PU_COLORS = {'a': (107, 109, 0, 255), 'b': (188, 190, 0, 255), 'c': (0, 0, 1, 255)}
PU_TOP = ["abbbbbbbbbbbbbac", "baccccccccccccbc"]
PU_BOTTOM = ["abbbbbbbbbbbbbac", "cccccccccccccccc"]
PU_LATA = [
    "aaaaaaaaaaaa", "aaaccccccaaa", "aaacbbbbcaaa", "aaaccccccaaa",
    "aaacbbcbcaaa", "aaacbcbbcaaa", "aaaccccbcaaa", "aaacbcbbcaaa",
    "aaaccbbbcaaa", "aaaccccccaaa", "aaaaaaaaaaaa", "aaaaaaaaaaaa",
]
PU_ESPUMA = [
    "aaaaaaaaaaaa", "aaabaabbaaaa", "aaaabbbbaaba", "abaabbbbbaaa",
    "aaabbbcbbbaa", "aabbbcccbbba", "aabbbcccbbaa", "aaabbbcbbbaa",
    "aabaabbbbaaa", "aaaaabbaabaa", "aaabaaaaaaaa", "aaaaaaaaaaaa",
]


def powerup_icons():
    for name, icon in (('pu_lata', PU_LATA), ('pu_espuma', PU_ESPUMA)):
        rows = PU_TOP + ['bc' + r + 'bc' for r in icon] + PU_BOTTOM
        save(paint(rows, PU_COLORS), name)


# ---- Paredes inspiradas no predio da UFABC ------------------------------------
PAREDE_COLORS = {
    'k': INK,
    'W': (228, 228, 228, 255),    # concreto iluminado
    'C': (188, 188, 188, 255),    # concreto
    'G': (136, 136, 136, 255),    # junta / concreto escuro
    'D': (92, 92, 92, 255),       # sombra
}
PAREDE_CONCRETO = [               # 4 placas com juntas, luz no alto/esquerda, sombra embaixo/direita
    "WWWWWWWGWWWWWWWD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "GGGGGGGGGGGGGGGD",
    "WWWWWWWGWWWWWWWD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "WCCCCCCGWCCCCCCD",
    "DDDDDDDDDDDDDDDk",
]
PAREDE_BORDA = [                  # base do predio: concreto escuro com sulcos horizontais
    "CCCCCCCCCCCCCCCC",
    "GGGGGGGGGGGGGGGG",
    "GGGGGGGGGGGGGGGG",
    "DDDDDDDDDDDDDDDD",
    "CCCCCCCCCCCCCCCC",
    "GGGGGGGGGGGGGGGG",
    "GGGGGGGGGGGGGGGG",
    "DDDDDDDDDDDDDDDD",
    "CCCCCCCCCCCCCCCC",
    "GGGGGGGGGGGGGGGG",
    "GGGGGGGGGGGGGGGG",
    "DDDDDDDDDDDDDDDD",
    "CCCCCCCCCCCCCCCC",
    "GGGGGGGGGGGGGGGG",
    "GGGGGGGGGGGGGGGG",
    "DDDDDDDDDDDDDDDD",
]


def paredes():
    save(paint(PAREDE_CONCRETO, PAREDE_COLORS), 'parede_concreto')
    save(paint(PAREDE_BORDA, PAREDE_COLORS), 'parede_borda')


def save(im, name):
    OUT.mkdir(parents=True, exist_ok=True)
    im.save(OUT / f'{name}.png')


if __name__ == '__main__':
    logo()
    provas()
    mesa()
    aluno()
    lata()
    espuma()
    powerup_icons()
    paredes()
    print(f'Arte UFABC gerada em {OUT}')
