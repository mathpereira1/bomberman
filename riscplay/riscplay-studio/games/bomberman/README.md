# Bomberman — Riscplay (DRV32 / RV32I)

Base jogável do Bomberman em C rodando no simulador Riscplay do professor,
com os sprites do NES recortados automaticamente das folhas.

## Rodar

```powershell
.\start_bomberman.cmd
```

Ele compila o Bomberman, sobe o servidor e mostra o endereço `http://localhost:8090/#key=...`.
Abra **o endereço completo** e escolha **PROJETO → Bomberman**.

| Tecla | Ação |
|---|---|
| Setas | andar |
| Espaço / Z / Enter (botão X) | pôr bomba / começar |
| Círculo (X no controle clássico) | detonar bombas após obter Detonator |
| S (triângulo) | pausar |

## Compilador

O xPack GCC 15.2.0-1 está em `%USERPROFILE%\.local\xPacks\riscv-none-elf-gcc\15.2.0-1`.
Ele **não** fica dentro do projeto porque o GCC no Windows falha (`cannot execute 'as'`)
quando o caminho passa de 260 caracteres. `start_bomberman.cmd` e `tools/build.py` já
encontram esse caminho sozinhos. Para rodar o `server.py` puro, defina antes:

```powershell
$env:CROSS_COMPILE="$env:USERPROFILE\.local\xPacks\riscv-none-elf-gcc\15.2.0-1\bin\riscv-none-elf-"
```

## Fluxo de trabalho

O **disco é a fonte da verdade** (use Git aqui). Edite `src/*.c` no VS Code e:

```powershell
python games\bomberman\tools\build.py --watch
```

A cada arquivo salvo ele recompila. No Studio, selecione o Bomberman de novo
(ou recarregue a página) e o build novo substitui a cópia do navegador.
Editar direto no Studio também funciona, mas essas mudanças ficam só no navegador
até você exportar com **Salvar projeto**.

```
games/bomberman/
  src/            main.c (laço 60 Hz) · game.c (regras) · render.c (desenho)
                  sound.c (música/efeitos) · music_data.h (trilha)
                  platform.c (único que inclui console.h) · assets.c/.h (GERADOS)
  assets/
    sheets/       folhas originais do NES
    sheets.json   recortes: nome -> [x, y, largura, altura]
    sprites/      PNGs avulsos (vencem o placeholder)
    placeholder/  arte provisória (tools/make_placeholders.py)
  tools/
    build.py         sprites -> SDRAM -> assets.h -> GCC -> pacotes
    snapshot.py      roda o emulador sem navegador e salva PNGs em build/
    sheet_grid.py    grade com coordenadas sobre uma folha
  build/          bomberman.json.prog (FPGA) · bomberman.riscplay.json (Studio "Abrir")
```

## Sprites

A prioridade é: `placeholder/` < `sprites/` < `sheets.json`. Um nome repetido substitui
o anterior. No C, cada sprite vira `ASSET_<NOME>`. Animações `nome_0..nome_N`
também geram `ASSET_NOME` (primeiro quadro) e `ASSET_NOME_FRAMES`.

- Sprites laterais olham para a **direita**. Para a esquerda, a PPU espelha.
- `fire_end_h` aponta para a direita e `fire_end_v` para baixo. As outras pontas são espelhadas.
- Imagens maiores que 127 px (como `title`) são divididas em `TITLE_PARTS`; desenhe com `gfx_draw_parts`.
- As cores de fundo da folha (`"transparent"`) viram transparência.
- Para achar coordenadas: `python games\bomberman\tools\sheet_grid.py games\bomberman\assets\sheets\general.png --step 16`.

Já recortados e prontos para uso: todos os 8 inimigos (`balloom`, `onil`, `dahl`,
`minvo`, `kondoria`, `ovapi`, `pass`, `pontan`, com `_0..2` para a direita, `_left_0..2`
e `_death`) e os 8 power-ups (`pu_*`). Hoje o jogo usa o Balloom e 3 power-ups.

## O que a base já faz

Arena 31×13 com câmera, HUD (TIME / pontos / LEFT), bombas com pavio, chamas com
alcance, reação em cadeia, tijolos queimando, porta e power-up escondidos,
power-ups de bomba, fogo e velocidade, Balloom andando pela grade, morte e vidas,
fase concluída e game over. O jogador escorrega nos cantos, como no NES.

Custos a ter em mente (32 KiB de RAM, dos quais 4 KiB são pilha): o firmware tem cerca de 15 KB.
Cada troca de sprite recarrega a paleta inteira na PPU, então agrupe desenhos iguais (veja `render.c`).

## Som

`src/sound.c` cuida de música e efeitos; `src/music_data.h` guarda a trilha (composições
originais no formato `rp_song_t` do SDK). No Studio, clique em **Ativar som**.

| Canal | Música | Efeitos que o emprestam |
|---|---|---|
| pulse 1 | melodia | — |
| pulse 2 | harmonia | bomba, item, inimigo, porta, pausa |
| triângulo | baixo | — |
| ruído | bateria | passos, explosão |

- Músicas: título, fase (acelera com `HURRY_SECONDS` = 30 s restantes) e vinhetas de
  início de fase, fase concluída, morte e game over. A pausa silencia a música.
- O sequenciador é próprio (usa a API de canais do `riscplay_audio.h`) porque o player do
  SDK só aceita um efeito por vez; assim explosão e inimigo morrendo tocam juntos.
- Efeitos são tabelas de passos `{valor, variação/quadro, volume, queda, quadros}` em
  `sound.c`: o valor é Hz no pulse e período no ruído. Prioridade maior não é interrompida.
- Para editar uma música: cada linha `R(melodia, harmonia, baixo, bateria, duração)`, com
  duração em semicolcheias (16 = um compasso 4/4). `K`/`S` = ruído grave/agudo.

## Próximos passos sugeridos

- Inimigos diferentes por fase (velocidade e IA), usando os sprites já recortados
- Power-ups restantes: wallpass, detonator, bombpass, flamepass
- Pontos flutuantes (100/200/...)
