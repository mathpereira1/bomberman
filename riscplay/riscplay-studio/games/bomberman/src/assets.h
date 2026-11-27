/* GERADO por tools/build.py - nao edite. Troque os PNGs e rode o build. */
#ifndef BOMBERMAN_ASSETS_H
#define BOMBERMAN_ASSETS_H
#include <stdint.h>

typedef struct { uint32_t palette, pixels; uint8_t width, height; } Asset;
typedef struct { uint16_t asset; uint16_t x, y; } AssetPart;

enum {
    ASSET_BALLOOM_0 = 0,  /* 16x16 */
    ASSET_BALLOOM_1 = 1,  /* 16x16 */
    ASSET_BALLOOM_2 = 2,  /* 16x16 */
    ASSET_BALLOOM_DEATH = 3,  /* 16x16 */
    ASSET_BALLOOM_LEFT_0 = 4,  /* 16x16 */
    ASSET_BALLOOM_LEFT_1 = 5,  /* 16x16 */
    ASSET_BALLOOM_LEFT_2 = 6,  /* 16x16 */
    ASSET_BOMB_0 = 7,  /* 16x16 */
    ASSET_BOMB_1 = 8,  /* 16x16 */
    ASSET_BOMB_2 = 9,  /* 16x16 */
    ASSET_BRICK = 10,  /* 16x16 */
    ASSET_BRICK_BURN_0 = 11,  /* 16x16 */
    ASSET_BRICK_BURN_1 = 12,  /* 16x16 */
    ASSET_BRICK_BURN_2 = 13,  /* 16x16 */
    ASSET_BRICK_BURN_3 = 14,  /* 16x16 */
    ASSET_BRICK_BURN_4 = 15,  /* 16x16 */
    ASSET_BRICK_BURN_5 = 16,  /* 16x16 */
    ASSET_DAHL_0 = 17,  /* 16x16 */
    ASSET_DAHL_1 = 18,  /* 16x16 */
    ASSET_DAHL_2 = 19,  /* 16x16 */
    ASSET_DAHL_DEATH = 20,  /* 16x16 */
    ASSET_DAHL_LEFT_0 = 21,  /* 16x16 */
    ASSET_DAHL_LEFT_1 = 22,  /* 16x16 */
    ASSET_DAHL_LEFT_2 = 23,  /* 16x16 */
    ASSET_DOOR = 24,  /* 16x16 */
    ASSET_FIRE_CENTER_0 = 25,  /* 16x16 */
    ASSET_FIRE_CENTER_1 = 26,  /* 16x16 */
    ASSET_FIRE_CENTER_2 = 27,  /* 16x16 */
    ASSET_FIRE_CENTER_3 = 28,  /* 16x16 */
    ASSET_FIRE_END_H_0 = 29,  /* 16x16 */
    ASSET_FIRE_END_H_1 = 30,  /* 16x16 */
    ASSET_FIRE_END_H_2 = 31,  /* 16x16 */
    ASSET_FIRE_END_H_3 = 32,  /* 16x16 */
    ASSET_FIRE_END_V_0 = 33,  /* 16x16 */
    ASSET_FIRE_END_V_1 = 34,  /* 16x16 */
    ASSET_FIRE_END_V_2 = 35,  /* 16x16 */
    ASSET_FIRE_END_V_3 = 36,  /* 16x16 */
    ASSET_FIRE_H_0 = 37,  /* 16x16 */
    ASSET_FIRE_H_1 = 38,  /* 16x16 */
    ASSET_FIRE_H_2 = 39,  /* 16x16 */
    ASSET_FIRE_H_3 = 40,  /* 16x16 */
    ASSET_FIRE_V_0 = 41,  /* 16x16 */
    ASSET_FIRE_V_1 = 42,  /* 16x16 */
    ASSET_FIRE_V_2 = 43,  /* 16x16 */
    ASSET_FIRE_V_3 = 44,  /* 16x16 */
    ASSET_FLOOR = 45,  /* 16x16 */
    ASSET_FONT_0 = 46,  /* 8x8 */
    ASSET_FONT_1 = 47,  /* 8x8 */
    ASSET_FONT_2 = 48,  /* 8x8 */
    ASSET_FONT_3 = 49,  /* 8x8 */
    ASSET_FONT_4 = 50,  /* 8x8 */
    ASSET_FONT_5 = 51,  /* 8x8 */
    ASSET_FONT_6 = 52,  /* 8x8 */
    ASSET_FONT_7 = 53,  /* 8x8 */
    ASSET_FONT_8 = 54,  /* 8x8 */
    ASSET_FONT_9 = 55,  /* 8x8 */
    ASSET_FONT_A = 56,  /* 8x8 */
    ASSET_FONT_B = 57,  /* 8x8 */
    ASSET_FONT_C = 58,  /* 8x8 */
    ASSET_FONT_D = 59,  /* 8x8 */
    ASSET_FONT_E = 60,  /* 8x8 */
    ASSET_FONT_F = 61,  /* 8x8 */
    ASSET_FONT_G = 62,  /* 8x8 */
    ASSET_FONT_H = 63,  /* 8x8 */
    ASSET_FONT_I = 64,  /* 8x8 */
    ASSET_FONT_J = 65,  /* 8x8 */
    ASSET_FONT_K = 66,  /* 8x8 */
    ASSET_FONT_L = 67,  /* 8x8 */
    ASSET_FONT_M = 68,  /* 8x8 */
    ASSET_FONT_N = 69,  /* 8x8 */
    ASSET_FONT_O = 70,  /* 8x8 */
    ASSET_FONT_P = 71,  /* 8x8 */
    ASSET_FONT_Q = 72,  /* 8x8 */
    ASSET_FONT_R = 73,  /* 8x8 */
    ASSET_FONT_S = 74,  /* 8x8 */
    ASSET_FONT_T = 75,  /* 8x8 */
    ASSET_FONT_U = 76,  /* 8x8 */
    ASSET_FONT_V = 77,  /* 8x8 */
    ASSET_FONT_W = 78,  /* 8x8 */
    ASSET_FONT_X = 79,  /* 8x8 */
    ASSET_FONT_Y = 80,  /* 8x8 */
    ASSET_FONT_Z = 81,  /* 8x8 */
    ASSET_HUD_BAR = 82,  /* 80x16 */
    ASSET_KONDORIA_0 = 83,  /* 16x16 */
    ASSET_KONDORIA_1 = 84,  /* 16x16 */
    ASSET_KONDORIA_2 = 85,  /* 16x16 */
    ASSET_KONDORIA_DEATH = 86,  /* 16x16 */
    ASSET_KONDORIA_LEFT_0 = 87,  /* 16x16 */
    ASSET_KONDORIA_LEFT_1 = 88,  /* 16x16 */
    ASSET_KONDORIA_LEFT_2 = 89,  /* 16x16 */
    ASSET_MINVO_0 = 90,  /* 16x16 */
    ASSET_MINVO_1 = 91,  /* 16x16 */
    ASSET_MINVO_2 = 92,  /* 16x16 */
    ASSET_MINVO_DEATH = 93,  /* 16x16 */
    ASSET_MINVO_LEFT_0 = 94,  /* 16x16 */
    ASSET_MINVO_LEFT_1 = 95,  /* 16x16 */
    ASSET_MINVO_LEFT_2 = 96,  /* 16x16 */
    ASSET_ONIL_0 = 97,  /* 16x16 */
    ASSET_ONIL_1 = 98,  /* 16x16 */
    ASSET_ONIL_2 = 99,  /* 16x16 */
    ASSET_ONIL_DEATH = 100,  /* 16x16 */
    ASSET_ONIL_LEFT_0 = 101,  /* 16x16 */
    ASSET_ONIL_LEFT_1 = 102,  /* 16x16 */
    ASSET_ONIL_LEFT_2 = 103,  /* 16x16 */
    ASSET_OVAPI_0 = 104,  /* 16x16 */
    ASSET_OVAPI_1 = 105,  /* 16x16 */
    ASSET_OVAPI_2 = 106,  /* 16x16 */
    ASSET_OVAPI_DEATH = 107,  /* 16x16 */
    ASSET_OVAPI_LEFT_0 = 108,  /* 16x16 */
    ASSET_OVAPI_LEFT_1 = 109,  /* 16x16 */
    ASSET_OVAPI_LEFT_2 = 110,  /* 16x16 */
    ASSET_PASS_0 = 111,  /* 16x16 */
    ASSET_PASS_1 = 112,  /* 16x16 */
    ASSET_PASS_2 = 113,  /* 16x16 */
    ASSET_PASS_DEATH = 114,  /* 16x16 */
    ASSET_PASS_LEFT_0 = 115,  /* 16x16 */
    ASSET_PASS_LEFT_1 = 116,  /* 16x16 */
    ASSET_PASS_LEFT_2 = 117,  /* 16x16 */
    ASSET_PLAYER_DEATH_0 = 118,  /* 16x16 */
    ASSET_PLAYER_DEATH_1 = 119,  /* 16x16 */
    ASSET_PLAYER_DEATH_2 = 120,  /* 16x16 */
    ASSET_PLAYER_DEATH_3 = 121,  /* 16x16 */
    ASSET_PLAYER_DEATH_4 = 122,  /* 16x16 */
    ASSET_PLAYER_DEATH_5 = 123,  /* 16x16 */
    ASSET_PLAYER_DEATH_6 = 124,  /* 16x16 */
    ASSET_PLAYER_DOWN_0 = 125,  /* 16x16 */
    ASSET_PLAYER_DOWN_1 = 126,  /* 16x16 */
    ASSET_PLAYER_DOWN_2 = 127,  /* 16x16 */
    ASSET_PLAYER_SIDE_0 = 128,  /* 16x16 */
    ASSET_PLAYER_SIDE_1 = 129,  /* 16x16 */
    ASSET_PLAYER_SIDE_2 = 130,  /* 16x16 */
    ASSET_PLAYER_SIDE_LEFT_0 = 131,  /* 16x16 */
    ASSET_PLAYER_SIDE_LEFT_1 = 132,  /* 16x16 */
    ASSET_PLAYER_SIDE_LEFT_2 = 133,  /* 16x16 */
    ASSET_PLAYER_UP_0 = 134,  /* 16x16 */
    ASSET_PLAYER_UP_1 = 135,  /* 16x16 */
    ASSET_PLAYER_UP_2 = 136,  /* 16x16 */
    ASSET_PONTAN_0 = 137,  /* 16x16 */
    ASSET_PONTAN_1 = 138,  /* 16x16 */
    ASSET_PONTAN_2 = 139,  /* 16x16 */
    ASSET_PONTAN_DEATH = 140,  /* 16x16 */
    ASSET_PONTAN_LEFT_0 = 141,  /* 16x16 */
    ASSET_PONTAN_LEFT_1 = 142,  /* 16x16 */
    ASSET_PONTAN_LEFT_2 = 143,  /* 16x16 */
    ASSET_PU_BOMBPASS = 144,  /* 16x16 */
    ASSET_PU_BOMBS = 145,  /* 16x16 */
    ASSET_PU_DETONATOR = 146,  /* 16x16 */
    ASSET_PU_FLAMEPASS = 147,  /* 16x16 */
    ASSET_PU_FLAMES = 148,  /* 16x16 */
    ASSET_PU_MYSTERY = 149,  /* 16x16 */
    ASSET_PU_SPEED = 150,  /* 16x16 */
    ASSET_PU_WALLPASS = 151,  /* 16x16 */
    ASSET_TITLE_PART0 = 152,  /* 127x119 */
    ASSET_TITLE_PART1 = 153,  /* 83x119 */
    ASSET_WALL = 154,  /* 16x16 */
    ASSET_COUNT
};

#define ASSET_BALLOOM ASSET_BALLOOM_0
#define ASSET_BALLOOM_FRAMES 3
#define ASSET_BALLOOM_LEFT ASSET_BALLOOM_LEFT_0
#define ASSET_BALLOOM_LEFT_FRAMES 3
#define ASSET_BOMB ASSET_BOMB_0
#define ASSET_BOMB_FRAMES 3
#define ASSET_BRICK_BURN ASSET_BRICK_BURN_0
#define ASSET_BRICK_BURN_FRAMES 6
#define ASSET_DAHL ASSET_DAHL_0
#define ASSET_DAHL_FRAMES 3
#define ASSET_DAHL_LEFT ASSET_DAHL_LEFT_0
#define ASSET_DAHL_LEFT_FRAMES 3
#define ASSET_FIRE_CENTER ASSET_FIRE_CENTER_0
#define ASSET_FIRE_CENTER_FRAMES 4
#define ASSET_FIRE_END_H ASSET_FIRE_END_H_0
#define ASSET_FIRE_END_H_FRAMES 4
#define ASSET_FIRE_END_V ASSET_FIRE_END_V_0
#define ASSET_FIRE_END_V_FRAMES 4
#define ASSET_FIRE_H ASSET_FIRE_H_0
#define ASSET_FIRE_H_FRAMES 4
#define ASSET_FIRE_V ASSET_FIRE_V_0
#define ASSET_FIRE_V_FRAMES 4
#define ASSET_FONT ASSET_FONT_0
#define ASSET_FONT_FRAMES 10
#define ASSET_KONDORIA ASSET_KONDORIA_0
#define ASSET_KONDORIA_FRAMES 3
#define ASSET_KONDORIA_LEFT ASSET_KONDORIA_LEFT_0
#define ASSET_KONDORIA_LEFT_FRAMES 3
#define ASSET_MINVO ASSET_MINVO_0
#define ASSET_MINVO_FRAMES 3
#define ASSET_MINVO_LEFT ASSET_MINVO_LEFT_0
#define ASSET_MINVO_LEFT_FRAMES 3
#define ASSET_ONIL ASSET_ONIL_0
#define ASSET_ONIL_FRAMES 3
#define ASSET_ONIL_LEFT ASSET_ONIL_LEFT_0
#define ASSET_ONIL_LEFT_FRAMES 3
#define ASSET_OVAPI ASSET_OVAPI_0
#define ASSET_OVAPI_FRAMES 3
#define ASSET_OVAPI_LEFT ASSET_OVAPI_LEFT_0
#define ASSET_OVAPI_LEFT_FRAMES 3
#define ASSET_PASS ASSET_PASS_0
#define ASSET_PASS_FRAMES 3
#define ASSET_PASS_LEFT ASSET_PASS_LEFT_0
#define ASSET_PASS_LEFT_FRAMES 3
#define ASSET_PLAYER_DEATH ASSET_PLAYER_DEATH_0
#define ASSET_PLAYER_DEATH_FRAMES 7
#define ASSET_PLAYER_DOWN ASSET_PLAYER_DOWN_0
#define ASSET_PLAYER_DOWN_FRAMES 3
#define ASSET_PLAYER_SIDE ASSET_PLAYER_SIDE_0
#define ASSET_PLAYER_SIDE_FRAMES 3
#define ASSET_PLAYER_SIDE_LEFT ASSET_PLAYER_SIDE_LEFT_0
#define ASSET_PLAYER_SIDE_LEFT_FRAMES 3
#define ASSET_PLAYER_UP ASSET_PLAYER_UP_0
#define ASSET_PLAYER_UP_FRAMES 3
#define ASSET_PONTAN ASSET_PONTAN_0
#define ASSET_PONTAN_FRAMES 3
#define ASSET_PONTAN_LEFT ASSET_PONTAN_LEFT_0
#define ASSET_PONTAN_LEFT_FRAMES 3

#define TITLE_WIDTH 210
#define TITLE_HEIGHT 119
#define TITLE_PART_COUNT 2
extern const AssetPart TITLE_PARTS[2];

extern const Asset assets[ASSET_COUNT];

/* A fonte depende de letras/digitos consecutivos. */
_Static_assert(ASSET_FONT_Z - ASSET_FONT_A == 25, "faltam letras font_A..font_Z");
_Static_assert(ASSET_FONT_9 - ASSET_FONT_0 == 9, "faltam digitos font_0..font_9");

#endif
