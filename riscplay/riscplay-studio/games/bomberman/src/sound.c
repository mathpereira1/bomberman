/* Musica + efeitos sonoros do Bomberman.
 *
 * Usa a API de canais do SDK (riscplay_audio.h) e o formato rp_song_t, mas com
 * um sequenciador proprio: o player do SDK so aceita UM efeito por vez, e aqui
 * uma explosao (ruido) e um inimigo morrendo (pulse 2) precisam soar juntos.
 *
 *   pulse 1   melodia
 *   pulse 2   harmonia  <- emprestado pelos efeitos tonais
 *   triangulo baixo
 *   ruido     bateria   <- emprestado pelos efeitos de ruido
 *
 * Enquanto um efeito ocupa um canal, a musica simplesmente pula aquele canal;
 * ao terminar, o canal volta para a musica na proxima nota. */
#include "sound.h"
#include "riscplay_audio.h"
#include "music_data.h"

#define APU(a)           (*(volatile uint32_t *)(uintptr_t)(a))
#define APU_SQ2_PERIOD   APU(0x208u)   /* clock 37,125 MHz / Hz */
#define APU_NOISE_PERIOD APU(0x224u)   /* maior = ruido mais grave */

#define TICK_US 16667u                 /* 1 quadro de logica */

/* Mixagem da musica (0..15). */
enum { VOL_MELODY = 10, VOL_HARMONY = 6, VOL_BASS = 12, VOL_DRUMS = 6 };
enum { DUTY_MELODY = 2, DUTY_HARMONY = 1 };

/* ---- Musica ------------------------------------------------------------ */

static const rp_song_t *const songs[MUSIC_COUNT] = {
    0, &song_title, &song_intro, &song_stage, &song_hurry,
    &song_clear, &song_death, &song_gameover
};

static const rp_song_t *song;
static uint8_t song_id;
static uint16_t order_i, note_i;
static uint32_t wait_us;
static uint8_t busy;                   /* canais tomados por efeitos: bit = 1 << canal */

static const rp_note_t *next_row(void)
{
    while (song) {
        const rp_pattern_t *p;
        if (order_i >= song->order_count) {
            if (!song->loop) { song = 0; break; }
            order_i = 0;
        }
        p = &song->patterns[song->order[order_i]];
        if (note_i < p->count) return &p->notes[note_i++];
        order_i++;
        note_i = 0;
    }
    return 0;
}

/* Toca uma linha (ou silencia, com n = 0) nos canais livres. */
static void play_row(const rp_note_t *n)
{
    uint8_t ch;
    for (ch = 0; ch < 3; ++ch)
        if (!(busy & (1u << ch))) riscplay_audio_note_on(ch, n ? n->frequency_hz[ch] : 0);
    if (!(busy & (1u << RP_NOISE))) riscplay_audio_noise(n ? n->noise : 0);
}

static void music_tick(void)
{
    uint32_t left = TICK_US;
    while (song) {
        const rp_note_t *n;
        if (wait_us > left) { wait_us -= left; return; }
        left -= wait_us;
        n = next_row();
        play_row(n);
        if (!n) { wait_us = 0; return; }
        wait_us = 15000000u / song->bpm * (n->units ? n->units : 1u);   /* us por semicolcheia */
    }
}

void sound_music(uint8_t id)
{
    if (id >= MUSIC_COUNT) id = MUSIC_NONE;
    if (id == song_id) return;
    song_id = id;
    song = songs[id];
    order_i = note_i = 0;
    wait_us = 0;                       /* primeira nota no proximo sound_tick */
    play_row(0);
}

/* ---- Efeitos ------------------------------------------------------------ */

/* Um passo: valor inicial (Hz no pulse, periodo no ruido; 0 = pausa),
 * variacao por quadro, volume, queda de volume (em 1/8 por quadro), duracao. */
typedef struct { uint16_t value; int16_t slide; uint8_t vol, fade, frames; } SfxStep;
typedef struct { const SfxStep *steps; uint8_t count, noise, prio, duty; } SfxDef;
typedef struct { const SfxDef *def; uint8_t step, t; } SfxSlot;

#define SFX(steps, noise, prio, duty) {(steps), (uint8_t)(sizeof(steps) / sizeof((steps)[0])), (noise), (prio), (duty)}

static const SfxStep st_step[]    = { {500, 0, 5, 0, 2} };                          /* passo: clique curto */
static const SfxStep st_explode[] = { {1200, 420, 15, 3, 40} };                     /* estrondo que desce */
static const SfxStep st_bomb[]    = { {220, -14, 12, 10, 6} };                      /* "tum" grave */
static const SfxStep st_item[]    = { {784, 0, 12, 0, 3}, {988, 0, 12, 0, 3},
                                      {1175, 0, 12, 0, 3}, {1568, 0, 12, 6, 14} };  /* arpejo subindo */
static const SfxStep st_enemy[]   = { {1100, -55, 11, 5, 14} };                     /* zap descendo */
static const SfxStep st_door[]    = { {523, 0, 11, 0, 5}, {659, 0, 11, 0, 5}, {784, 0, 11, 0, 5},
                                      {1047, 0, 11, 0, 5}, {1319, 0, 11, 4, 20} };  /* porta liberada */
static const SfxStep st_pause[]   = { {988, 0, 10, 0, 5}, {0, 0, 0, 0, 3}, {1319, 0, 10, 5, 12} };

static const SfxDef fx_step    = SFX(st_step,    1, 0, 0);
static const SfxDef fx_explode = SFX(st_explode, 1, 2, 0);
static const SfxDef fx_bomb    = SFX(st_bomb,    0, 1, 2);
static const SfxDef fx_item    = SFX(st_item,    0, 2, 2);
static const SfxDef fx_enemy   = SFX(st_enemy,   0, 2, 0);
static const SfxDef fx_door    = SFX(st_door,    0, 3, 2);
static const SfxDef fx_pause   = SFX(st_pause,   0, 3, 1);

static SfxSlot slots[2];               /* 0 = pulse 2, 1 = ruido */

static void sfx_apply(unsigned s)
{
    const SfxSlot *sl = &slots[s];
    const SfxStep *st = &sl->def->steps[sl->step];
    int32_t v = (int32_t)st->value + (int32_t)st->slide * sl->t;
    int32_t vol = (int32_t)st->vol - (((int32_t)st->fade * sl->t) >> 3);
    if (!st->value || v <= 0 || vol < 0) vol = 0;
    if (s == 0) {
        if (v > 0) APU_SQ2_PERIOD = 37125000u / (uint32_t)v;
        riscplay_audio_set_volume(RP_PULSE2, (uint8_t)vol);
    } else {
        if (v > 0) APU_NOISE_PERIOD = (uint32_t)v;
        riscplay_audio_set_volume(RP_NOISE, (uint8_t)vol);
    }
}

static void sfx_start(const SfxDef *d)
{
    unsigned s = d->noise;
    SfxSlot *sl = &slots[s];
    if (sl->def && d->prio < sl->def->prio) return;   /* efeito mais importante tocando */
    sl->def = d;
    sl->step = 0;
    sl->t = 0;
    if (s == 0) {
        busy |= 1u << RP_PULSE2;
        riscplay_audio_set_adsr(RP_PULSE2, 0, 0, 15, 0);   /* volume controlado pelos passos */
        riscplay_audio_set_duty(RP_PULSE2, d->duty);
        sfx_apply(0);
        riscplay_audio_note_on(RP_PULSE2, d->steps[0].value ? d->steps[0].value : 1000u);
    } else {
        busy |= 1u << RP_NOISE;
        riscplay_audio_set_adsr(RP_NOISE, 0, 0, 15, 0);
        sfx_apply(1);
        riscplay_audio_noise(2);
    }
    sfx_apply(s);                      /* note_on/noise reescrevem o periodo */
}

static void sfx_end(unsigned s)
{
    slots[s].def = 0;
    if (s == 0) {
        riscplay_audio_note_on(RP_PULSE2, 0);
        riscplay_audio_set_volume(RP_PULSE2, VOL_HARMONY);
        riscplay_audio_set_duty(RP_PULSE2, DUTY_HARMONY);
        riscplay_audio_set_adsr(RP_PULSE2, 2, 3, 7, 1);
        busy &= (uint8_t)~(1u << RP_PULSE2);
    } else {
        riscplay_audio_noise(0);
        riscplay_audio_set_volume(RP_NOISE, VOL_DRUMS);
        riscplay_audio_set_adsr(RP_NOISE, 0, 1, 0, 0);
        busy &= (uint8_t)~(1u << RP_NOISE);
    }
}

static void sfx_tick(void)
{
    unsigned s;
    for (s = 0; s < 2; ++s) {
        SfxSlot *sl = &slots[s];
        if (!sl->def) continue;
        if (sl->t >= sl->def->steps[sl->step].frames) {
            sl->t = 0;
            if (++sl->step >= sl->def->count) { sfx_end(s); continue; }
        }
        sfx_apply(s);
        sl->t++;
    }
}

/* ---- Interface ------------------------------------------------------------ */

void sound_init(void)
{
    riscplay_audio_init();             /* ADSR padrao do SDK, envelopes ligados */
    riscplay_audio_all_off();
    riscplay_audio_set_volume(RP_PULSE1, VOL_MELODY);
    riscplay_audio_set_volume(RP_PULSE2, VOL_HARMONY);
    riscplay_audio_set_volume(RP_TRIANGLE, VOL_BASS);
    riscplay_audio_set_volume(RP_NOISE, VOL_DRUMS);
    riscplay_audio_set_duty(RP_PULSE1, DUTY_MELODY);
    riscplay_audio_set_duty(RP_PULSE2, DUTY_HARMONY);
    slots[0].def = slots[1].def = 0;
    busy = 0;
    song = 0;
    song_id = MUSIC_NONE;
}

void sound_update(const Game *g)
{
    static uint8_t last_mode = 0xFFu;
    uint8_t ev = 0, m;
    uint16_t sfx = g->sfx;

    switch (g->mode) {
    case MODE_TITLE:       m = MUSIC_TITLE; break;
    case MODE_STAGE_INTRO: m = MUSIC_INTRO; break;
    case MODE_PLAYING:     m = g->time_left <= HURRY_SECONDS ? MUSIC_HURRY : MUSIC_STAGE; break;
    case MODE_DYING:       m = MUSIC_DEATH; break;
    case MODE_STAGE_CLEAR: m = MUSIC_CLEAR; break;
    case MODE_GAME_OVER:   m = MUSIC_GAMEOVER; break;
    default:               m = MUSIC_NONE; break;      /* pausa: silencio; ao voltar a musica recomeca */
    }
    if (last_mode != 0xFFu && (g->mode == MODE_PAUSED) != (last_mode == MODE_PAUSED)) ev = 1;
    last_mode = g->mode;
    sound_music(m);

    /* SFX_START, SFX_DIE e SFX_CLEAR ficam por conta das vinhetas acima.
     * Em cada canal, do menos para o mais importante. */
    if (sfx & SFX_STEP)    sfx_start(&fx_step);
    if (sfx & SFX_EXPLODE) sfx_start(&fx_explode);
    if (sfx & SFX_BOMB)    sfx_start(&fx_bomb);
    if (sfx & SFX_ITEM)    sfx_start(&fx_item);
    if (sfx & SFX_ENEMY)   sfx_start(&fx_enemy);
    if (sfx & SFX_DOOR)    sfx_start(&fx_door);
    if (ev)                sfx_start(&fx_pause);
}

void sound_tick(void)
{
    sfx_tick();
    music_tick();
}
