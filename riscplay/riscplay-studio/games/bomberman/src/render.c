/* Desenho do jogo. Ordem: chao (cor de fundo) -> blocos -> itens -> bombas
 * -> chamas -> inimigos -> jogador -> HUD. Desenhos do MESMO sprite ficam
 * agrupados para a PPU nao recarregar paleta/pixels a cada bloco. */
#include "render.h"
#include "platform.h"
#include "assets.h"

#define FLOOR_RGB 0x9C1020u     /* vermelho do piso interno da UFABC */
#define BLACK     0x000000u

static int cam_x, cam_y;

static unsigned powerup_asset(uint8_t item);   /* definida no fim do arquivo */

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

/* Desenha um sprite ancorado na celula: centralizado em X, alinhado por baixo. */
static void draw_at(unsigned id, int wx, int wy, int fx, int fy)
{
    const Asset *a = &assets[id];
    gfx_draw(id, wx - cam_x + (TILE - a->width) / 2,
             HUD_H + wy - cam_y + TILE - a->height, fx, fy);
}

/* Quadro de animacao: frame em [0, frames) */
static unsigned anim(unsigned base, unsigned frames, unsigned step) { return base + step % frames; }

/* ---- Texto ----------------------------------------------------------- */
static void text(int x, int y, const char *s)
{
    for (; *s; ++s, x += 8) {
        char c = *s;
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        if (c >= 'A' && c <= 'Z') gfx_draw(ASSET_FONT_A + (unsigned)(c - 'A'), x, y, 0, 0);
        else if (c >= '0' && c <= '9') gfx_draw(ASSET_FONT_0 + (unsigned)(c - '0'), x, y, 0, 0);
    }
}

static int text_len(const char *s) { int n = 0; while (*s++) ++n; return n; }
static void text_center(int y, const char *s) { text((SCREEN_W - text_len(s) * 8) / 2, y, s); }

static void number(int x, int y, uint32_t v, int digits)
{
    char buf[11];
    int i;
    buf[digits] = 0;
    for (i = digits - 1; i >= 0; --i) { buf[i] = (char)('0' + v % 10u); v /= 10u; }
    text(x, y, buf);
}

/* ---- Mundo ------------------------------------------------------------ */
static void camera(const Game *g)
{
    cam_x = clampi(g->player.x + TILE / 2 - SCREEN_W / 2, 0, MAP_W * TILE - SCREEN_W);
    cam_y = clampi(g->player.y + TILE / 2 - VIEW_H / 2, 0, MAP_H * TILE - VIEW_H);
}

static int is_border(int x, int y)
{
    return x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1;
}

static void tiles(const Game *g)
{
    int c0 = cam_x / TILE, c1 = (cam_x + SCREEN_W - 1) / TILE;
    int r0 = cam_y / TILE, r1 = (cam_y + VIEW_H - 1) / TILE;
    int x, y;
    /* "UFABC" pintado no chao: fica sob paredes, tijolos e personagens */
    gfx_draw_parts(UFABC_PARTS, UFABC_PART_COUNT, LOGO_X - cam_x, HUD_H + LOGO_Y - cam_y);
    /* Paredes: borda = base do predio; pilares = placas de concreto.
     * Um passe por sprite para a PPU nao recarregar a paleta. */
    for (y = r0; y <= r1; ++y)
        for (x = c0; x <= c1; ++x)
            if (g->tile[y][x] == T_WALL && is_border(x, y))
                draw_at(ASSET_PAREDE_BORDA, x * TILE, y * TILE, 0, 0);
    for (y = r0; y <= r1; ++y)
        for (x = c0; x <= c1; ++x)
            if (g->tile[y][x] == T_WALL && !is_border(x, y))
                draw_at(ASSET_PAREDE_CONCRETO, x * TILE, y * TILE, 0, 0);
    for (y = r0; y <= r1; ++y)                                   /* itens revelados */
        for (x = c0; x <= c1; ++x) {
            uint8_t it = g->item[y][x];
            if (!it || g->tile[y][x] != T_EMPTY) continue;
            draw_at(it == ITEM_DOOR ? ASSET_DOOR : powerup_asset(it),
                    x * TILE, y * TILE, 0, 0);
        }
    for (y = r0; y <= r1; ++y)                                   /* tijolos: mesas com computador */
        for (x = c0; x <= c1; ++x)
            if (g->tile[y][x] == T_BRICK && !g->burn[y][x]) draw_at(ASSET_MESA, x * TILE, y * TILE, 0, 0);
    for (y = r0; y <= r1; ++y)                                   /* tijolos queimando */
        for (x = c0; x <= c1; ++x)
            if (g->burn[y][x]) {
                unsigned f = (unsigned)(BURN_FRAMES - g->burn[y][x]) * ASSET_MESA_BURN_FRAMES / BURN_FRAMES;
                draw_at(ASSET_MESA_BURN + f, x * TILE, y * TILE, 0, 0);
            }
}

static void bombs(const Game *g)
{
    static const uint8_t pulse[4] = {0, 1, 2, 1};
    int i;
    for (i = 0; i < MAX_BOMBS; ++i) {
        const Bomb *b = &g->bombs[i];
        if (b->active)
            draw_at(ASSET_LATA + pulse[(g->frame / 10u) & 3] % ASSET_LATA_FRAMES, b->cx * TILE, b->cy * TILE, 0, 0);
    }
}

static void fire(const Game *g)
{
    /* A chama cresce e encolhe: 0 1 2 3 3 2 1 0 */
    static const uint8_t seq[8] = {0, 1, 2, 3, 3, 2, 1, 0};
    int x, y;
    for (y = 0; y < MAP_H; ++y)
        for (x = 0; x < MAP_W; ++x) {
            unsigned t = g->fire[y][x], f, base;
            int fx = 0, fy = 0;
            if (!t) continue;
            f = seq[(FIRE_FRAMES - t) * 8u / FIRE_FRAMES];
            switch (g->fire_kind[y][x]) {
            case FIRE_H:         base = ASSET_ESPUMA_H; break;
            case FIRE_V:         base = ASSET_ESPUMA_V; break;
            case FIRE_END_RIGHT: base = ASSET_ESPUMA_END_H; break;
            case FIRE_END_LEFT:  base = ASSET_ESPUMA_END_LEFT; break;   /* sem espelho X: ver player() */
            case FIRE_END_DOWN:  base = ASSET_ESPUMA_END_V; break;
            case FIRE_END_UP:    base = ASSET_ESPUMA_END_V; fy = 1; break;
            default:             base = ASSET_ESPUMA_CENTER; break;
            }
            draw_at(base + f % ASSET_ESPUMA_CENTER_FRAMES, x * TILE, y * TILE, fx, fy);
        }
}

/* Inimigos sao provas (assets/sprites/prova_K_*, gerados por tools/make_ufabc_art.py).
 * Cada tipo K ocupa 7 assets seguidos: 3 quadros para a direita, morte e 3 para a
 * esquerda (desenhados a parte para a letra da nota nao sair espelhada). */
#define PROVA_ASSETS 7
_Static_assert(ASSET_PROVA_0_DEATH == ASSET_PROVA_0 + 3, "prova_0: esperado 0,1,2,death em sequencia");
_Static_assert(ASSET_PROVA_0_LEFT == ASSET_PROVA_0 + 4, "prova_0: esperado left_0..2 depois de death");
_Static_assert(ASSET_PROVA_1 == ASSET_PROVA_0 + PROVA_ASSETS, "prova_K: 7 sprites por tipo");
_Static_assert(ASSET_PROVA_4_LEFT_2 == ASSET_PROVA_0 + PROVA_ASSETS * ENEMY_KINDS - 1,
               "faltam sprites prova_K_* para ENEMY_KINDS tipos");

static unsigned enemy_asset(const Enemy *e, unsigned frame)
{
    return (e->dir == DIR_LEFT ? ASSET_PROVA_0_LEFT : ASSET_PROVA_0)
           + e->kind * PROVA_ASSETS + frame % ASSET_PROVA_0_FRAMES;
}

static unsigned enemy_death_asset(const Enemy *e)
{
    return ASSET_PROVA_0_DEATH + e->kind * PROVA_ASSETS;
}

static void enemies(const Game *g)
{
    int i;
    for (i = 0; i < MAX_ENEMIES; ++i) {
        const Enemy *e = &g->enemies[i];
        if (!e->alive) continue;
        if (e->dying) draw_at(enemy_death_asset(e), e->x, e->y, 0, 0);
        else draw_at(enemy_asset(e, g->frame / 12u), e->x, e->y, 0, 0);
    }
}

static void player(const Game *g)
{
    static const uint8_t walk[4] = {0, 1, 0, 2};
    const Player *p = &g->player;
    unsigned base = p->dir == DIR_UP ? ASSET_ALUNO_UP
                  : p->dir == DIR_DOWN ? ASSET_ALUNO_DOWN
                  : p->dir == DIR_LEFT ? ASSET_ALUNO_SIDE_LEFT : ASSET_ALUNO_SIDE;
    unsigned f = p->moving ? walk[(p->anim / 8u) & 3] : 0;
    if (g->mode == MODE_DYING) {
        unsigned d = (unsigned)(90 - g->mode_timer) * ASSET_ALUNO_DEATH_FRAMES / 90u;
        draw_at(ASSET_ALUNO_DEATH + d, p->x, p->y, 0, 0);
        return;
    }
    /* Esquerda tem quadros proprios: o espelhamento X da PPU desce a imagem 1 px
     * e perde a ultima linha do sprite (onde ficam os pes). */
    draw_at(base + f, p->x, p->y, 0, 0);
}

static void hud(const Game *g)
{
    int i;
    for (i = 0; i < SCREEN_W; i += assets[ASSET_HUD_BAR].width) gfx_draw(ASSET_HUD_BAR, i, 0, 0, 0);
    text(8, 4, "TIME");
    number(48, 4, g->time_left, 3);
    number(128, 4, g->score, 7);
    text(232, 4, "LEFT");
    number(272, 4, g->lives, 1);
}

static void world(const Game *g)
{
    camera(g);
    gfx_begin(FLOOR_RGB);
    tiles(g);
    bombs(g);
    fire(g);
    enemies(g);
    player(g);
    hud(g);
}

void render_game(const Game *g)
{
    switch (g->mode) {
    case MODE_TITLE:
        gfx_begin(BLACK);
        gfx_draw_parts(TITLE_PARTS, TITLE_PART_COUNT, (SCREEN_W - TITLE_WIDTH) / 2, 12);
        if ((g->frame / 30u) & 1) text_center(150, "PRESS X TO START");
        break;
    case MODE_STAGE_INTRO:
        gfx_begin(BLACK);
        text(124, 86, "STAGE");
        number(172, 86, g->stage, 2);
        break;
    case MODE_GAME_OVER:
        gfx_begin(BLACK);
        text_center(86, "GAME OVER");
        break;
    default:
        world(g);
        if (g->mode == MODE_PAUSED) text_center(86, "PAUSE");
        if (g->mode == MODE_STAGE_CLEAR) text_center(86, "STAGE CLEAR");
        break;
    }
    gfx_end();
}

static unsigned powerup_asset(uint8_t item)
{
    switch (item) {
    case ITEM_BOMBS:     return ASSET_PU_LATA;
    case ITEM_FLAMES:    return ASSET_PU_ESPUMA;
    case ITEM_SPEED:     return ASSET_PU_SPEED;
    case ITEM_WALLPASS:  return ASSET_PU_WALLPASS;
    case ITEM_DETONATOR: return ASSET_PU_DETONATOR;
    case ITEM_BOMBPASS:  return ASSET_PU_BOMBPASS;
    case ITEM_FLAMEPASS: return ASSET_PU_FLAMEPASS;
    case ITEM_MYSTERY:   return ASSET_PU_MYSTERY;
    default:             return ASSET_PU_LATA;
    }
}
