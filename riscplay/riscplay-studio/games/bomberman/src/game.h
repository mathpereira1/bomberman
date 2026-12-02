/* Estado e regras do Bomberman (sem desenho, sem hardware). */
#ifndef GAME_H
#define GAME_H
#include <stdint.h>

/* ---- Ajustes de jogabilidade --------------------------------------- */
#define TILE          16
#define MAP_W         31          /* arena classica: 31 x 13 blocos */
#define MAP_H         13
#define HUD_H         16
#define VIEW_H        (180 - HUD_H)
#define MAX_BOMBS     8
#define MAX_ENEMIES   10
#define FUSE_FRAMES   150         /* 2,5 s ate explodir */
#define FIRE_FRAMES   32          /* duracao da chama */
#define BURN_FRAMES   30          /* tijolo queimando */
#define STAGE_SECONDS 200
#define START_LIVES   2           /* "LEFT 2" */
#define SPEED_BASE    16          /* em 1/16 px por quadro: 16 = 1 px/quadro */
#define SPEED_FAST    22
#define ENEMY_SPEED   8           /* 0,5 px/quadro */
#define MYSTERY_FRAMES 600        /* invulnerabilidade temporaria por 10 s */
#define ENEMY_KINDS   5           /* provas F, D, C, B, A (assets/sprites/prova_K_*) */

/* "UFABC" pintado no chao (assets/sprites/ufabc.png), centrado na arena.
 * Nenhum tijolo e sorteado sobre ele. Tamanho = UFABC_WIDTH x UFABC_HEIGHT. */
#define LOGO_X        ((MAP_W * TILE - UFABC_WIDTH) / 2)
#define LOGO_Y        ((MAP_H * TILE - UFABC_HEIGHT) / 2)
#define POWERUP_CHANCE_PERCENT 10      /* chance de cada tijolo destruido soltar um power-up */
#define POWERUP_PER_STAGE_LIMIT 3

enum { T_EMPTY, T_WALL, T_BRICK };
enum {
    ITEM_NONE,
    ITEM_DOOR,
    ITEM_BOMBS,
    ITEM_FLAMES,
    ITEM_SPEED,
    ITEM_WALLPASS,
    ITEM_DETONATOR,
    ITEM_BOMBPASS,
    ITEM_FLAMEPASS,
    ITEM_MYSTERY
};
enum { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT };
enum { FIRE_NONE, FIRE_CENTER, FIRE_H, FIRE_V,
       FIRE_END_LEFT, FIRE_END_RIGHT, FIRE_END_UP, FIRE_END_DOWN };
enum { MODE_TITLE, MODE_STAGE_INTRO, MODE_PLAYING, MODE_DYING,
       MODE_STAGE_CLEAR, MODE_GAME_OVER, MODE_PAUSED };

typedef struct {
    uint8_t active, cx, cy, owner_inside;
    uint16_t timer;
} Bomb;

typedef struct {
    uint8_t alive, dir, dying;
    int16_t x, y;                 /* canto superior esquerdo, em pixels do mapa */
    uint8_t sub, kind;
} Enemy;

typedef struct {
    int16_t x, y;                 /* canto superior esquerdo, em pixels do mapa */
    uint8_t dir, moving, sub;
    uint8_t max_bombs, range, speed;
    uint8_t wallpass, bombpass, flamepass, detonator;
    uint16_t mystery_frames;
    uint16_t anim;
} Player;

typedef struct {
    uint8_t tile[MAP_H][MAP_W];
    uint8_t item[MAP_H][MAP_W];   /* porta fixa ou power-up criado ao destruir o tijolo */
    uint8_t fire[MAP_H][MAP_W];   /* tempo restante da chama */
    uint8_t fire_kind[MAP_H][MAP_W];
    uint8_t burn[MAP_H][MAP_W];   /* tempo restante do tijolo queimando */
    Bomb bombs[MAX_BOMBS];
    Enemy enemies[MAX_ENEMIES];
    Player player;
    uint8_t mode, stage, lives, enemies_left;
    uint16_t mode_timer, time_left, second_frames;
    uint32_t score, frame;
    uint16_t buttons, pressed;    /* pressed = borda de descida neste quadro */
    uint16_t rng;
    uint8_t powerups_spawned;
    uint16_t sfx;                 /* eventos de som deste quadro (bits SFX_*) */
} Game;

/* Eventos de som (tocados por sound.c). DIE, CLEAR e START viram vinhetas de musica. */
enum { SFX_BOMB = 1, SFX_EXPLODE = 2, SFX_ITEM = 4, SFX_DIE = 8, SFX_CLEAR = 16, SFX_START = 32,
       SFX_ENEMY = 64, SFX_DOOR = 128, SFX_STEP = 256 };

void game_init(Game *g, uint16_t seed);
void game_tick(Game *g, uint16_t buttons);
int  game_cell_has_bomb(const Game *g, int cx, int cy);

#endif
