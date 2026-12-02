/* Desenho do jogo. Ordem: chao (cor de fundo) -> blocos -> itens -> bombas
 * -> chamas -> inimigos -> jogador -> HUD. Desenhos do MESMO sprite ficam
 * agrupados para a PPU nao recarregar paleta/pixels a cada bloco. */
#include "render.h"
#include "platform.h"
#include "assets.h"

#define FLOOR_RGB 0x398400u     /* verde do chao do NES (amostrado da folha Playfield) */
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

static void tiles(const Game *g)
{
    int c0 = cam_x / TILE, c1 = (cam_x + SCREEN_W - 1) / TILE;
    int r0 = cam_y / TILE, r1 = (cam_y + VIEW_H - 1) / TILE;
    int x, y;
    for (y = r0; y <= r1; ++y)                                   /* paredes */
        for (x = c0; x <= c1; ++x)
            if (g->tile[y][x] == T_WALL) draw_at(ASSET_WALL, x * TILE, y * TILE, 0, 0);
    for (y = r0; y <= r1; ++y)                                   /* itens revelados */
        for (x = c0; x <= c1; ++x) {
            uint8_t it = g->item[y][x];
            if (!it || g->tile[y][x] != T_EMPTY) continue;
            draw_at(it == ITEM_DOOR ? ASSET_DOOR : powerup_asset(it),
                    x * TILE, y * TILE, 0, 0);
        }
    for (y = r0; y <= r1; ++y)                                   /* tijolos */
        for (x = c0; x <= c1; ++x)
            if (g->tile[y][x] == T_BRICK && !g->burn[y][x]) draw_at(ASSET_BRICK, x * TILE, y * TILE, 0, 0);
    for (y = r0; y <= r1; ++y)                                   /* tijolos queimando */
        for (x = c0; x <= c1; ++x)
            if (g->burn[y][x]) {
                unsigned f = (unsigned)(BURN_FRAMES - g->burn[y][x]) * ASSET_BRICK_BURN_FRAMES / BURN_FRAMES;
                draw_at(ASSET_BRICK_BURN + f, x * TILE, y * TILE, 0, 0);
            }
}

static void bombs(const Game *g)
{
    static const uint8_t pulse[4] = {0, 1, 2, 1};
    int i;
    for (i = 0; i < MAX_BOMBS; ++i) {
        const Bomb *b = &g->bombs[i];
        if (b->active)
            draw_at(ASSET_BOMB + pulse[(g->frame / 10u) & 3] % ASSET_BOMB_FRAMES, b->cx * TILE, b->cy * TILE, 0, 0);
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
            case FIRE_H:         base = ASSET_FIRE_H; break;
            case FIRE_V:         base = ASSET_FIRE_V; break;
            case FIRE_END_RIGHT: base = ASSET_FIRE_END_H; break;
            case FIRE_END_LEFT:  base = ASSET_FIRE_END_H; fx = 1; break;
            case FIRE_END_DOWN:  base = ASSET_FIRE_END_V; break;
            case FIRE_END_UP:    base = ASSET_FIRE_END_V; fy = 1; break;
            default:             base = ASSET_FIRE_CENTER; break;
            }
            draw_at(base + f % ASSET_FIRE_CENTER_FRAMES, x * TILE, y * TILE, fx, fy);
        }
}

static unsigned enemy_asset(const Enemy *e, unsigned frame)
{
    switch (e->kind) {
    case 1: return e->dir == DIR_LEFT ? ASSET_ONIL_LEFT + frame % ASSET_ONIL_FRAMES
                                      : ASSET_ONIL + frame % ASSET_ONIL_FRAMES;
    case 2: return e->dir == DIR_LEFT ? ASSET_DAHL_LEFT + frame % ASSET_DAHL_FRAMES
                                      : ASSET_DAHL + frame % ASSET_DAHL_FRAMES;
    case 3: return e->dir == DIR_LEFT ? ASSET_MINVO_LEFT + frame % ASSET_MINVO_FRAMES
                                      : ASSET_MINVO + frame % ASSET_MINVO_FRAMES;
    case 4: return e->dir == DIR_LEFT ? ASSET_KONDORIA_LEFT + frame % ASSET_KONDORIA_FRAMES
                                      : ASSET_KONDORIA + frame % ASSET_KONDORIA_FRAMES;
    case 5: return e->dir == DIR_LEFT ? ASSET_OVAPI_LEFT + frame % ASSET_OVAPI_FRAMES
                                      : ASSET_OVAPI + frame % ASSET_OVAPI_FRAMES;
    case 6: return e->dir == DIR_LEFT ? ASSET_PASS_LEFT + frame % ASSET_PASS_FRAMES
                                      : ASSET_PASS + frame % ASSET_PASS_FRAMES;
    case 7: return e->dir == DIR_LEFT ? ASSET_PONTAN_LEFT + frame % ASSET_PONTAN_FRAMES
                                      : ASSET_PONTAN + frame % ASSET_PONTAN_FRAMES;
    default: return e->dir == DIR_LEFT ? ASSET_BALLOOM_LEFT + frame % ASSET_BALLOOM_FRAMES
                                       : ASSET_BALLOOM + frame % ASSET_BALLOOM_FRAMES;
    }
}

static unsigned enemy_death_asset(const Enemy *e)
{
    switch (e->kind) {
    case 1: return ASSET_ONIL_DEATH;
    case 2: return ASSET_DAHL_DEATH;
    case 3: return ASSET_MINVO_DEATH;
    case 4: return ASSET_KONDORIA_DEATH;
    case 5: return ASSET_OVAPI_DEATH;
    case 6: return ASSET_PASS_DEATH;
    case 7: return ASSET_PONTAN_DEATH;
    default: return ASSET_BALLOOM_DEATH;
    }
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
    unsigned base = p->dir == DIR_UP ? ASSET_PLAYER_UP
                  : p->dir == DIR_DOWN ? ASSET_PLAYER_DOWN : ASSET_PLAYER_SIDE;
    unsigned f = p->moving ? walk[(p->anim / 8u) & 3] : 0;
    if (g->mode == MODE_DYING) {
        unsigned d = (unsigned)(90 - g->mode_timer) * ASSET_PLAYER_DEATH_FRAMES / 90u;
        draw_at(ASSET_PLAYER_DEATH + d, p->x, p->y, 0, 0);
        return;
    }
    /* sprites laterais olham para a direita; esquerda = espelho */
    draw_at(base + f, p->x, p->y, p->dir == DIR_LEFT, 0);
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
    case ITEM_BOMBS:     return ASSET_PU_BOMBS;
    case ITEM_FLAMES:    return ASSET_PU_FLAMES;
    case ITEM_SPEED:     return ASSET_PU_SPEED;
    case ITEM_WALLPASS:  return ASSET_PU_WALLPASS;
    case ITEM_DETONATOR: return ASSET_PU_DETONATOR;
    case ITEM_BOMBPASS:  return ASSET_PU_BOMBPASS;
    case ITEM_FLAMEPASS: return ASSET_PU_FLAMEPASS;
    case ITEM_MYSTERY:   return ASSET_PU_MYSTERY;
    default:             return ASSET_PU_BOMBS;
    }
}
