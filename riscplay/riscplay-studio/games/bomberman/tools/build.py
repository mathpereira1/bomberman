#!/usr/bin/env python3
"""Build do Bomberman para o Riscplay Studio.

    python games/bomberman/tools/build.py            # sprites + compilacao + pacotes
    python games/bomberman/tools/build.py --watch    # recompila ao salvar
    python games/bomberman/tools/build.py --snapshot # tambem gera PNGs de teste

Etapas:
 1. Sprites: assets/placeholder/*.png  <  assets/sprites/*.png  <  assets/sheets.json
    (da esquerda para a direita, o mais a direita vence quando o nome repete).
 2. Conversao pelo asset_manager do professor (paleta 256 + indices, SDRAM).
 3. Gera src/assets.h e src/assets.c (tabela ASSET_*).
 4. Compila com o mesmo comando do server.py (RV32I, 32 KiB).
 5. Escreve:
      dist/examples/bomberman.json      -> aparece em PROJETO no Studio
      build/bomberman.riscplay.json     -> "Abrir" no Studio
      build/bomberman.json.prog         -> loader da FPGA
"""
from __future__ import annotations
import argparse, base64, hashlib, io, json, os, re, subprocess, sys, time
from pathlib import Path

GAME = Path(__file__).resolve().parents[1]
STUDIO = GAME.parents[1]
sys.path.insert(0, str(STUDIO))
import server  # noqa: E402  (compile_files, convert_images, find_compiler do professor)
from PIL import Image  # noqa: E402

SRC = GAME / 'src'
PLACEHOLDER = GAME / 'assets' / 'placeholder'
SPRITES = GAME / 'assets' / 'sprites'
SHEETS = GAME / 'assets' / 'sheets.json'
OUT = GAME / 'build'
EXAMPLE = STUDIO / 'dist' / 'examples' / 'bomberman.json'
ASSET_BASE = 0x100000          # mesma base que o Studio usa para assets importados
MAX_PART = 127                 # limite da PPU por sprite
XPACK = Path.home() / '.local' / 'xPacks' / 'riscv-none-elf-gcc'
FIRMWARE_UUID = '6b0f5d4e-8a59-5d2b-9f3c-b0b1e2a4d001'


def compiler_prefix():
    prefix = server.find_compiler(os.environ.get('CROSS_COMPILE'))
    if prefix:
        return prefix
    for exe in sorted(XPACK.glob('*/bin/riscv-none-elf-gcc.exe')) + sorted(XPACK.glob('*/bin/riscv-none-elf-gcc')):
        return str(exe)[:-len('gcc.exe' if exe.suffix else 'gcc')]
    sys.exit('GCC RISC-V nao encontrado. Defina CROSS_COMPILE (ver README do Bomberman).')


def key_of(name):
    return re.sub(r'[^A-Za-z0-9_]', '_', name).upper()


def parse_color(value):
    if isinstance(value, str):
        v = value.lstrip('#')
        return tuple(int(v[i:i + 2], 16) for i in (0, 2, 4))
    return tuple(value[:3])


def parse_colors(value):
    """"transparent": "#38870" | [r,g,b] | ["#..", "#.."]  -> set de RGB"""
    if value is None:
        return set()
    if isinstance(value, str) or (isinstance(value, list) and value and isinstance(value[0], int)):
        return {parse_color(value)}
    return {parse_color(v) for v in value}


def color_key(im, colors):
    """Pinta de transparente todo pixel com uma das cores de fundo da folha."""
    im = im.convert('RGBA')
    if not colors:
        return im
    px = [(r, g, b, 0) if (r, g, b) in colors else (r, g, b, a) for r, g, b, a in im.getdata()]
    im.putdata(px)
    return im


def load_sprites():
    """Retorna {nome: (Image RGBA, origem)}."""
    sprites = {}
    for folder, origin in ((PLACEHOLDER, 'placeholder'), (SPRITES, 'sprites')):
        for f in sorted(folder.glob('*.png')) if folder.exists() else []:
            sprites[f.stem] = (Image.open(f).convert('RGBA'), origin)
    if SHEETS.exists():
        cfg = json.loads(SHEETS.read_text(encoding='utf-8'))
        for sheet in cfg.get('sheets', []):
            path = (SHEETS.parent / sheet['file'])
            base = color_key(Image.open(path), parse_colors(sheet.get('transparent')))
            for name, (x, y, w, h) in sheet.get('sprites', {}).items():
                sprites[name] = (base.crop((x, y, x + w, y + h)), 'sheet:' + path.name)
            grid = sheet.get('grid')
            if grid:
                tw, th = grid['tile']
                ox, oy = grid.get('origin', [0, 0])
                sx, sy = grid.get('spacing', [0, 0])
                for r, row in enumerate(grid['names']):
                    for c, name in enumerate(row):
                        if not name:
                            continue
                        x, y = ox + c * (tw + sx), oy + r * (th + sy)
                        sprites[name] = (base.crop((x, y, x + tw, y + th)), 'sheet:' + path.name)
    return sprites


def natural(name):
    return [int(t) if t.isdigit() else t for t in re.split(r'(\d+)', name)]


def build_assets(sprites):
    """Converte, gera assets.h/.c e devolve os blocos SDRAM."""
    order = sorted(sprites, key=natural)
    # Divide imagens maiores que 127x127 em partes (como o Studio faz).
    images, parts = [], {}
    for name in order:
        im = sprites[name][0]
        if im.width > 1024 or im.height > 1024:
            raise SystemExit(f'{name}: limite de 1024x1024')
        if im.width <= MAX_PART and im.height <= MAX_PART:
            images.append((name, im))
            continue
        parts[name] = []
        for y in range(0, im.height, MAX_PART):
            for x in range(0, im.width, MAX_PART):
                sub = f'{name}_part{len(parts[name])}'
                images.append((sub, im.crop((x, y, min(x + MAX_PART, im.width), min(y + MAX_PART, im.height)))))
                parts[name].append((sub, x, y))
        parts[name] = (parts[name], im.width, im.height)

    entries, blocks, base = [], [], ASSET_BASE
    for i in range(0, len(images), 128):  # o conversor aceita 128 por chamada
        chunk = []
        for name, im in images[i:i + 128]:
            buf = io.BytesIO(); im.save(buf, 'PNG')
            chunk.append({'name': name + '.png', 'data': base64.b64encode(buf.getvalue()).decode()})
        result = server.convert_images({'images': chunk, 'base': base})
        entries += result['entries']; blocks += result['blocks']
        last = result['entries'][-1]
        base = last['palette_addr'] + last['words']

    # Animacoes: nome_0..nome_N-1 viram ASSET_NOME e ASSET_NOME_FRAMES.
    frames = {}
    for name, _ in images:
        m = re.fullmatch(r'(.+)_(\d+)', name)
        if m and '_part' not in name:
            frames.setdefault(m.group(1), []).append(int(m.group(2)))
    h = ['/* GERADO por tools/build.py - nao edite. Troque os PNGs e rode o build. */',
         '#ifndef BOMBERMAN_ASSETS_H', '#define BOMBERMAN_ASSETS_H', '#include <stdint.h>', '',
         'typedef struct { uint32_t palette, pixels; uint8_t width, height; } Asset;',
         'typedef struct { uint16_t asset; uint16_t x, y; } AssetPart;', '', 'enum {']
    for i, e in enumerate(entries):
        h.append(f'    ASSET_{e["name"]} = {i},  /* {e["width"]}x{e["height"]} */')
    h += ['    ASSET_COUNT', '};', '']
    for stem, nums in sorted(frames.items()):
        nums.sort()
        if nums != list(range(len(nums))):
            raise SystemExit(f'Animacao {stem}: quadros devem ser 0..N-1 sem buracos, achei {nums}')
        h.append(f'#define ASSET_{key_of(stem)} ASSET_{key_of(stem)}_0')
        h.append(f'#define ASSET_{key_of(stem)}_FRAMES {len(nums)}')
    h.append('')
    for name, (plist, w, hh) in parts.items():
        k = key_of(name)
        h += [f'#define {k}_WIDTH {w}', f'#define {k}_HEIGHT {hh}', f'#define {k}_PART_COUNT {len(plist)}',
              f'extern const AssetPart {k}_PARTS[{len(plist)}];']
    h += ['', 'extern const Asset assets[ASSET_COUNT];', '',
          '/* A fonte depende de letras/digitos consecutivos. */',
          '_Static_assert(ASSET_FONT_Z - ASSET_FONT_A == 25, "faltam letras font_A..font_Z");',
          '_Static_assert(ASSET_FONT_9 - ASSET_FONT_0 == 9, "faltam digitos font_0..font_9");',
          '', '#endif', '']
    c = ['/* GERADO por tools/build.py - nao edite. */', '#include "assets.h"', '',
         'const Asset assets[ASSET_COUNT] = {']
    for e in entries:
        c.append(f'    [ASSET_{e["name"]}] = {{0x{e["palette_addr"]:X}u, 0x{e["pixels_addr"]:X}u, {e["width"]}, {e["height"]}}},')
    c += ['};', '']
    for name, (plist, w, hh) in parts.items():
        k = key_of(name)
        c.append(f'const AssetPart {k}_PARTS[{len(plist)}] = {{')
        c += [f'    {{ASSET_{key_of(sub)}, {x}, {y}}},' for sub, x, y in plist]
        c += ['};', '']
    return '\n'.join(h), '\n'.join(c), entries, blocks, base


def write_if_changed(path: Path, text: str):
    if not path.exists() or path.read_text(encoding='utf-8') != text:
        path.write_text(text, encoding='utf-8', newline='\n')


def build(snapshot=False):
    t0 = time.time()
    sprites = load_sprites()
    header, source, entries, blocks, end = build_assets(sprites)
    write_if_changed(SRC / 'assets.h', header)
    write_if_changed(SRC / 'assets.c', source)

    files = {p.name: p.read_text(encoding='utf-8') for p in sorted(SRC.iterdir()) if p.suffix in ('.c', '.h')}
    result = server.compile_files(files, compiler_prefix())
    if not result['ok']:
        print(result['error'])
        print('\n*** ERRO DE COMPILACAO ***')
        return False

    firmware = {'comp_uuid': FIRMWARE_UUID, 'type': 0, 'addr': '20000000', 'addr_mem': '20000000', 'value': result['hex']}
    package = [firmware] + blocks
    rev = hashlib.sha256(json.dumps(package).encode() + json.dumps(files, sort_keys=True).encode()).hexdigest()[:16]
    OUT.mkdir(exist_ok=True)
    EXAMPLE.write_text(json.dumps({'id': 'bomberman', 'title': 'Bomberman', 'rev': rev, 'files': files, 'package': package}, separators=(',', ':')), encoding='utf-8')
    project = {'format': 'riscplay-studio', 'version': 1, 'id': 'bomberman', 'title': 'Bomberman', 'rev': rev,
               'files': files, 'package': package, 'baseAssets': blocks, 'images': [], 'assetBlocks': [], 'assetEntries': [], 'header': ''}
    (OUT / 'bomberman.riscplay.json').write_text(json.dumps(project, separators=(',', ':')), encoding='utf-8')
    (OUT / 'bomberman.json.prog').write_text(json.dumps(package, separators=(',', ':')), encoding='utf-8')

    origins = {}
    for name, (_, origin) in sprites.items():
        origins.setdefault(origin.split(':')[0], []).append(name)
    still = sorted(origins.get('placeholder', []), key=natural)
    print(f'Firmware: {result["size"]:,} bytes de {0x7000:,} (RAM 32 KiB - 4 KiB pilha)'.replace(',', '.'))
    print(f'Sprites: {len(sprites)} ({len(entries)} blocos PPU) | SDRAM 0x{ASSET_BASE:X}-0x{end:X} | '
          f'arte real: {len(sprites) - len(still)} | placeholder: {len(still)}')
    if still and len(still) < len(sprites):
        print('  ainda placeholder: ' + ', '.join(still))
    print(f'OK em {time.time() - t0:.1f}s -> dist/examples/bomberman.json (rev {rev})')
    if snapshot:
        subprocess.run([sys.executable, str(GAME / 'tools' / 'snapshot.py')], check=False)
    return True


def watch(snapshot):
    def stamp():
        paths = [p for d in (SRC, SPRITES, PLACEHOLDER, SHEETS.parent) if d.exists() for p in d.rglob('*')
                 if p.is_file() and p.name not in ('assets.c', 'assets.h')]
        return {str(p): p.stat().st_mtime for p in paths}
    last = None
    print('Observando src/ e assets/ (Ctrl+C para sair)...')
    while True:
        now = stamp()
        if now != last:
            last = now
            try:
                build(snapshot)
            except SystemExit as e:
                print('ERRO:', e)
            except Exception as e:  # mantem o watch vivo
                print('ERRO:', type(e).__name__, e)
            last = stamp()
        time.sleep(1)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--watch', action='store_true', help='recompila sempre que um arquivo mudar')
    ap.add_argument('--snapshot', action='store_true', help='roda o emulador headless e salva PNGs em build/')
    a = ap.parse_args()
    if a.watch:
        watch(a.snapshot)
    else:
        sys.exit(0 if build(a.snapshot) else 1)
