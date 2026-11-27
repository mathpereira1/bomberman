/* Camada fina sobre o console.h do professor: video, controle e tempo.
 * Todo o resto do jogo so conversa com o hardware por aqui. */
#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdint.h>
#include "assets.h"

#define SCREEN_W 320
#define SCREEN_H 180

/* Bits do controle PS2 (mesmos de console.h). Teclado no Studio:
 * setas = direcional, Espaco/Z/Enter = X, X = Circulo, A = Quadrado, S = Triangulo. */
enum {
    BTN_UP = 1u << 4, BTN_RIGHT = 1u << 5, BTN_DOWN = 1u << 6, BTN_LEFT = 1u << 7,
    BTN_L2 = 1u << 8, BTN_R2 = 1u << 9, BTN_L1 = 1u << 10, BTN_R1 = 1u << 11,
    BTN_TRIANGLE = 1u << 12, BTN_CIRCLE = 1u << 13, BTN_X = 1u << 14, BTN_SQUARE = 1u << 15
};

void gfx_init(void);
void gfx_begin(uint32_t rgb);                  /* limpa o backbuffer com uma cor 0xRRGGBB */
void gfx_draw(unsigned asset, int x, int y, int flip_x, int flip_y);
void gfx_draw_parts(const AssetPart *parts, unsigned count, int x, int y);
void gfx_end(void);                            /* espera a PPU e apresenta o quadro */

uint16_t input_read(void);
uint32_t time_cs(void);                        /* centesimos de segundo desde o reset */

#endif
