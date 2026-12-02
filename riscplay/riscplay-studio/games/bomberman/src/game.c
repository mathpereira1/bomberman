#include "game.h"
#include "platform.h"   /* so para os bits BTN_* */

static const int8_t DX[4] = {0, 1, 0, -1};
static const int8_t DY[4] = {-1, 0, 1, 0};

static uint16_t rnd(Game *g)
{
    uint16_t x = g->rng;           /* xorshift16 */
    x ^= (uint16_t)(x << 7);
    x ^= (uint16_t)(x >> 9);
    x ^= (uint16_t)(x << 8);
    g->rng = x ? x : 0xACE1u;
    return g->rng;
}

static int in_map(int cx, int cy) { return cx >= 0 && cy >= 0 && cx < MAP_W && cy < MAP_H; }

static int bomb_at(const Game *g, int cx, int cy)
{
    int i;
    for (i = 0; i < MAX_BOMBS; ++i)
        if (g->bombs[i].active && g->bombs[i].cx == cx && g->bombs[i].cy == cy) return i;
    return -1;
}

int game_cell_has_bomb(const Game *g, int cx, int cy) { return bomb_at(g, cx, cy) >= 0; }

static int item_is_powerup(uint8_t item)
{
    return item >= ITEM_BOMBS && item <= ITEM_MYSTERY;
}

static int solid_for_player(const Game *g, int cx, int cy)
{
    int b;
    if (!in_map(cx, cy)) return 1;
    if (g->tile[cy][cx] == T_WALL) return 1;
    if (g->tile[cy][cx] == T_BRICK && !g->player.wallpass) return 1;
    b = bomb_at(g, cx, cy);
    return b >= 0 && !g->bombs[b].owner_inside && !g->player.bombpass;
}

static int solid_for_enemy(const Game *g, int cx, int cy)
{
    return !in_map(cx, cy) || g->tile[cy][cx] != T_EMPTY || bomb_at(g, cx, cy) >= 0;
}

/* ---- Fase ------------------------------------------------------------ */

static uint8_t random_powerup(Game *g);
static void detonate_bombs(Game *g);

static int pick_free_brick(Game *g)
{
    int x, y, n = 0, k;
    for (y = 0; y < MAP_H; ++y)
        for (x = 0; x < MAP_W; ++x)
            if (g->tile[y][x] == T_BRICK && !g->item[y][x]) ++n;
    if (!n) return -1;
    k = rnd(g) % n;
    for (y = 0; y < MAP_H; ++y)
        for (x = 0; x < MAP_W; ++x)
            if (g->tile[y][x] == T_BRICK && !g->item[y][x] && k-- == 0) return y * MAP_W + x;
    return -1;
}

static void build_stage(Game *g)
{
    int x, y, i, n, tries, cell;
    for (y = 0; y < MAP_H; ++y) {
        for (x = 0; x < MAP_W; ++x) {
            int border = x == 0 || y == 0 || x == MAP_W - 1 || y == MAP_H - 1;
            int pillar = (x % 2 == 0) && (y % 2 == 0);
            int spawn = x + y <= 4;                          /* canto do jogador livre */
            int logo = x * TILE + TILE > LOGO_X && x * TILE < LOGO_X + UFABC_WIDTH &&
                       y * TILE + TILE > LOGO_Y && y * TILE < LOGO_Y + UFABC_HEIGHT;
            g->tile[y][x] = (border || pillar) ? T_WALL
                          : (!spawn && !logo && rnd(g) % 100 < 30) ? T_BRICK : T_EMPTY;
            g->item[y][x] = ITEM_NONE;
            g->fire[y][x] = 0;
            g->burn[y][x] = 0;
        }
    }
    g->powerups_spawned = 0;
    cell = pick_free_brick(g);
    if (cell >= 0) g->item[cell / MAP_W][cell % MAP_W] = ITEM_DOOR;

    for (i = 0; i < MAX_BOMBS; ++i) g->bombs[i].active = 0;
    n = 3 + g->stage;
    if (n > MAX_ENEMIES) n = MAX_ENEMIES;
    g->enemies_left = 0;
    for (i = 0; i < MAX_ENEMIES; ++i) {
        Enemy *e = &g->enemies[i];
        e->alive = 0;
        if (i >= n) continue;
        for (tries = 0; tries < 300; ++tries) {
            x = 1 + rnd(g) % (MAP_W - 2);
            y = 1 + rnd(g) % (MAP_H - 2);
            if (g->tile[y][x] == T_EMPTY && x + y > 8) break;
        }
        if (tries == 300) continue;
        e->alive = 1; e->dying = 0; e->sub = 0;
        e->kind = (uint8_t)(rnd(g) % ENEMY_KINDS);
        e->x = (int16_t)(x * TILE); e->y = (int16_t)(y * TILE);
        e->dir = (uint8_t)(rnd(g) & 3);
        g->enemies_left++;
    }
    g->player.x = TILE; g->player.y = TILE;
    g->player.dir = DIR_DOWN; g->player.moving = 0; g->player.sub = 0; g->player.anim = 0;
    g->time_left = STAGE_SECONDS;
    g->second_frames = 0;
}

/* Volta o aluno aos atributos iniciais: jogo novo e toda vez que ele morre. */
static void reset_powerups(Game *g)
{
    g->player.max_bombs = 1;
    g->player.range = 1;
    g->player.speed = SPEED_BASE;
    g->player.wallpass = 0;
    g->player.bombpass = 0;
    g->player.flamepass = 0;
    g->player.detonator = 0;
    g->player.mystery_frames = 0;
}

static void new_game(Game *g)
{
    g->stage = 1;
    g->lives = START_LIVES;
    g->score = 0;
    reset_powerups(g);
}

static void set_mode(Game *g, uint8_t mode, uint16_t frames)
{
    g->mode = mode;
    g->mode_timer = frames;
}

void game_init(Game *g, uint16_t seed)
{
    uint8_t *p = (uint8_t *)g;
    unsigned i;
    for (i = 0; i < sizeof *g; ++i) p[i] = 0;
    g->rng = seed ? seed : 0xACE1u;
    new_game(g);
    set_mode(g, MODE_TITLE, 0);
}

/* ---- Bombas e chamas ------------------------------------------------- */

static int horizontal(uint8_t k) { return k == FIRE_H || k == FIRE_END_LEFT || k == FIRE_END_RIGHT; }

static void set_fire(Game *g, int cx, int cy, uint8_t kind)
{
    uint8_t old = g->fire[cy][cx] ? g->fire_kind[cy][cx] : FIRE_NONE;
    if (old == FIRE_CENTER) kind = FIRE_CENTER;
    else if (old != FIRE_NONE && old != kind) {
        if (horizontal(old) != horizontal(kind)) kind = FIRE_CENTER;      /* cruzamento */
        else if (old == FIRE_H || old == FIRE_V) kind = old;              /* meio vence ponta */
    }
    g->fire[cy][cx] = FIRE_FRAMES;
    g->fire_kind[cy][cx] = kind;
}

static void explode(Game *g, int index)
{
    static const uint8_t mid[4] = {FIRE_V, FIRE_H, FIRE_V, FIRE_H};
    static const uint8_t end[4] = {FIRE_END_UP, FIRE_END_RIGHT, FIRE_END_DOWN, FIRE_END_LEFT};
    Bomb *b = &g->bombs[index];
    int d, r, x, y, other;
    b->active = 0;
    set_fire(g, b->cx, b->cy, FIRE_CENTER);
    for (d = 0; d < 4; ++d) {
        for (r = 1; r <= g->player.range; ++r) {
            x = b->cx + DX[d] * r;
            y = b->cy + DY[d] * r;
            if (!in_map(x, y) || g->tile[y][x] == T_WALL) break;
            if (g->tile[y][x] == T_BRICK) {
                if (!g->burn[y][x]) g->burn[y][x] = BURN_FRAMES;
                break;
            }
            other = bomb_at(g, x, y);
            if (other >= 0) { g->bombs[other].timer = 1; break; }        /* reacao em cadeia */
            if (g->item[y][x] >= ITEM_BOMBS) g->item[y][x] = ITEM_NONE;  /* chama destroi item */
            set_fire(g, x, y, r == g->player.range ? end[d] : mid[d]);
        }
    }
    g->sfx |= SFX_EXPLODE;
}

static void place_bomb(Game *g)
{
    Player *p = &g->player;
    int cx = (p->x + TILE / 2) / TILE, cy = (p->y + TILE / 2) / TILE;
    int i, count = 0, slot = -1;
    if (bomb_at(g, cx, cy) >= 0 || g->fire[cy][cx]) return;
    for (i = 0; i < MAX_BOMBS; ++i) {
        if (g->bombs[i].active) ++count;
        else if (slot < 0) slot = i;
    }
    if (count >= p->max_bombs || slot < 0) return;
    g->bombs[slot].active = 1;
    g->bombs[slot].cx = (uint8_t)cx;
    g->bombs[slot].cy = (uint8_t)cy;
    g->bombs[slot].timer = FUSE_FRAMES;
    g->bombs[slot].owner_inside = 1;
    g->sfx |= SFX_BOMB;
}

/* ---- Movimento ------------------------------------------------------- */

/* Um passo de 1 pixel. Se o jogador estiver fora do alinhamento, ele
 * "escorrega" para o centro do corredor antes de avancar (como no NES). */
static void player_step(Game *g, int dx, int dy)
{
    Player *p = &g->player;
    if (dx) {
        int row = (p->y + TILE / 2) / TILE, off = p->y - row * TILE;
        int nx = p->x + dx;
        int col = dx > 0 ? (nx + TILE - 1) / TILE : nx / TILE;
        if (solid_for_player(g, col, row)) return;
        if (off) { p->y += off > 0 ? -1 : 1; return; }
        p->x = (int16_t)nx;
    } else {
        int col = (p->x + TILE / 2) / TILE, off = p->x - col * TILE;
        int ny = p->y + dy;
        int row = dy > 0 ? (ny + TILE - 1) / TILE : ny / TILE;
        if (solid_for_player(g, col, row)) return;
        if (off) { p->x += off > 0 ? -1 : 1; return; }
        p->y = (int16_t)ny;
    }
}

static void move_player(Game *g)
{
    Player *p = &g->player;
    int dx = 0, dy = 0, i;
    if (g->buttons & BTN_UP)         { dy = -1; p->dir = DIR_UP; }
    else if (g->buttons & BTN_DOWN)  { dy = 1;  p->dir = DIR_DOWN; }
    else if (g->buttons & BTN_LEFT)  { dx = -1; p->dir = DIR_LEFT; }
    else if (g->buttons & BTN_RIGHT) { dx = 1;  p->dir = DIR_RIGHT; }
    p->moving = (uint8_t)(dx || dy);
    if (p->moving) {
        if ((p->anim & 15u) == 0) g->sfx |= SFX_STEP;   /* passo a cada 16 quadros andando */
        p->anim++;
        p->sub += p->speed;
        while (p->sub >= 16) { p->sub -= 16; player_step(g, dx, dy); }
    }
    /* Depois de sair da propria bomba, ela vira obstaculo. */
    for (i = 0; i < MAX_BOMBS; ++i) {
        Bomb *b = &g->bombs[i];
        int bx = b->cx * TILE - p->x, by = b->cy * TILE - p->y;
        if (b->active && b->owner_inside && (bx >= TILE || bx <= -TILE || by >= TILE || by <= -TILE))
            b->owner_inside = 0;
    }
}

static void enemy_tick(Game *g, Enemy *e)
{
    int cx, cy, d, n;
    uint8_t options[4];
    if (e->dying) {
        if (--e->dying == 0) e->alive = 0;
        return;
    }
    e->sub += ENEMY_SPEED;
    if (e->sub < 16) return;
    e->sub -= 16;
    if (!(e->x & (TILE - 1)) && !(e->y & (TILE - 1))) {
        cx = e->x / TILE; cy = e->y / TILE;
        if (solid_for_enemy(g, cx + DX[e->dir], cy + DY[e->dir]) || (rnd(g) & 7) == 0) {
            for (n = 0, d = 0; d < 4; ++d)
                if (!solid_for_enemy(g, cx + DX[d], cy + DY[d])) options[n++] = (uint8_t)d;
            if (!n) return;
            e->dir = options[rnd(g) % n];
        }
    }
    e->x += DX[e->dir];
    e->y += DY[e->dir];
}

/* Bombas, chamas, tijolos e inimigos: continuam ate durante a morte. */
static void world_tick(Game *g)
{
    int i, x, y;
    if (g->player.mystery_frames) g->player.mystery_frames--;
    for (i = 0; i < MAX_BOMBS; ++i)
        if (g->bombs[i].active && --g->bombs[i].timer == 0) explode(g, i);
    for (y = 0; y < MAP_H; ++y) {
        for (x = 0; x < MAP_W; ++x) {
            if (g->fire[y][x]) g->fire[y][x]--;
            if (g->burn[y][x] && --g->burn[y][x] == 0) {
                g->tile[y][x] = T_EMPTY;
                if (g->item[y][x] == ITEM_NONE &&
                    g->powerups_spawned < POWERUP_PER_STAGE_LIMIT &&
                    rnd(g) % 100 < POWERUP_CHANCE_PERCENT) {
                    g->item[y][x] = random_powerup(g);
                    g->powerups_spawned++;
                }
            }
        }
    }
    for (i = 0; i < MAX_ENEMIES; ++i) {
        Enemy *e = &g->enemies[i];
        if (!e->alive) continue;
        enemy_tick(g, e);
        if (!e->dying && g->fire[(e->y + TILE / 2) / TILE][(e->x + TILE / 2) / TILE]) {
            e->dying = 40;
            g->score += 100;
            g->sfx |= SFX_ENEMY;
            if (--g->enemies_left == 0 && g->mode == MODE_PLAYING) g->sfx |= SFX_DOOR;   /* porta liberada */
        }
    }
}

static void kill_player(Game *g)
{
    g->sfx |= SFX_DIE;
    set_mode(g, MODE_DYING, 90);
}

static void play_tick(Game *g)
{
    Player *p = &g->player;
    int cx, cy, i, item;
    if (g->pressed & BTN_X) place_bomb(g);
    if (g->pressed & BTN_CIRCLE && p->detonator) detonate_bombs(g);
    move_player(g);
    world_tick(g);

    cx = (p->x + TILE / 2) / TILE;
    cy = (p->y + TILE / 2) / TILE;
    if (g->fire[cy][cx] && !p->flamepass && !p->mystery_frames) { kill_player(g); return; }
    for (i = 0; i < MAX_ENEMIES; ++i) {
        const Enemy *e = &g->enemies[i];
        int ex = e->x - p->x, ey = e->y - p->y;
        if (e->alive && !e->dying && !p->mystery_frames && ex < 11 && ex > -11 && ey < 11 && ey > -11) { kill_player(g); return; }
    }
    item = g->tile[cy][cx] == T_EMPTY ? g->item[cy][cx] : ITEM_NONE;
    if (item_is_powerup((uint8_t)item)) {
        if (item == ITEM_BOMBS && p->max_bombs < MAX_BOMBS) p->max_bombs++;
        if (item == ITEM_FLAMES && p->range < 8) p->range++;
        if (item == ITEM_SPEED) p->speed = SPEED_FAST;
        if (item == ITEM_WALLPASS) p->wallpass = 1;
        if (item == ITEM_DETONATOR) p->detonator = 1;
        if (item == ITEM_BOMBPASS) p->bombpass = 1;
        if (item == ITEM_FLAMEPASS) p->flamepass = 1;
        if (item == ITEM_MYSTERY) p->mystery_frames = MYSTERY_FRAMES;
        g->item[cy][cx] = ITEM_NONE;
        g->score += 1000;
        g->sfx |= SFX_ITEM;
    } else if (item == ITEM_DOOR && g->enemies_left == 0) {
        int ox = p->x - cx * TILE, oy = p->y - cy * TILE;
        if (ox < 5 && ox > -5 && oy < 5 && oy > -5) {
            g->sfx |= SFX_CLEAR;
            set_mode(g, MODE_STAGE_CLEAR, 150);
        }
    }
    if (++g->second_frames >= 60) {
        g->second_frames = 0;
        if (g->time_left && --g->time_left == 0) kill_player(g);
    }
}

static void detonate_bombs(Game *g)
{
    int i;
    for (i = 0; i < MAX_BOMBS; ++i)
        if (g->bombs[i].active) g->bombs[i].timer = 1;
}

static uint8_t random_powerup(Game *g)
{
    uint8_t pool[8];
    int pool_size = 0;

    pool[pool_size++] = ITEM_BOMBS;
    pool[pool_size++] = ITEM_FLAMES;
    pool[pool_size++] = ITEM_SPEED;

    if (g->stage >= 3) {
        pool[pool_size++] = ITEM_WALLPASS;
        pool[pool_size++] = ITEM_BOMBPASS;
    }
    if (g->stage >= 4) pool[pool_size++] = ITEM_MYSTERY;
    if (g->stage >= 6) {
        pool[pool_size++] = ITEM_DETONATOR;
        pool[pool_size++] = ITEM_FLAMEPASS;
    }

    return pool[rnd(g) % pool_size];
}

void game_tick(Game *g, uint16_t buttons)
{
    g->pressed = buttons & (uint16_t)~g->buttons;
    g->buttons = buttons;
    g->frame++;
    g->sfx = 0;
    switch (g->mode) {
    case MODE_TITLE:
        if (g->pressed & BTN_X) {
            g->rng ^= (uint16_t)(g->frame * 40503u);   /* semente depende de quando apertou */
            rnd(g);
            new_game(g);
            g->sfx |= SFX_START;
            set_mode(g, MODE_STAGE_INTRO, 120);
        }
        break;
    case MODE_STAGE_INTRO:
        if (--g->mode_timer == 0) { build_stage(g); set_mode(g, MODE_PLAYING, 0); }
        break;
    case MODE_PLAYING:
        if (g->pressed & BTN_TRIANGLE) set_mode(g, MODE_PAUSED, 0);
        else play_tick(g);
        break;
    case MODE_PAUSED:
        if (g->pressed & BTN_TRIANGLE) set_mode(g, MODE_PLAYING, 0);
        break;
    case MODE_DYING:
        world_tick(g);
        if (--g->mode_timer == 0) {
            if (g->lives == 0) set_mode(g, MODE_GAME_OVER, 240);
            else {
                g->lives--;
                reset_powerups(g);           /* morrer perde os power-ups */
                g->sfx |= SFX_START;
                set_mode(g, MODE_STAGE_INTRO, 120);
            }
        }
        break;
    case MODE_STAGE_CLEAR:
        if (--g->mode_timer == 0) {
            g->score += (uint32_t)g->time_left * 10u;
            g->stage++;
            g->sfx |= SFX_START;
            set_mode(g, MODE_STAGE_INTRO, 120);
        }
        break;
    case MODE_GAME_OVER:
        if (--g->mode_timer == 0 || (g->pressed & BTN_X)) set_mode(g, MODE_TITLE, 0);
        break;
    }
}
