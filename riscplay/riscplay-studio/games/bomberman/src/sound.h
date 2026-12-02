/* Musica e efeitos sonoros. Chame sound_init() uma vez e, a cada quadro de
 * logica (60 Hz), sound_update(&game) seguido de sound_tick(). */
#ifndef SOUND_H
#define SOUND_H
#include <stdint.h>
#include "game.h"

enum {
    MUSIC_NONE, MUSIC_TITLE, MUSIC_INTRO, MUSIC_STAGE, MUSIC_HURRY,
    MUSIC_CLEAR, MUSIC_DEATH, MUSIC_GAMEOVER, MUSIC_COUNT
};

#define HURRY_SECONDS 30   /* musica acelera quando o tempo da fase chega aqui */

void sound_init(void);
void sound_update(const Game *g);   /* escolhe a musica pelo modo e toca os eventos g->sfx */
void sound_tick(void);              /* avanca musica e efeitos em 1/60 s */
void sound_music(uint8_t id);       /* troca a musica (nao reinicia se ja estiver tocando) */

#endif
