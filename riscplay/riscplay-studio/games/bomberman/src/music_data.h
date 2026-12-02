/* Trilha sonora do Bomberman (composicoes originais, formato rp_song_t do SDK).
 * Incluido SOMENTE por sound.c.
 *
 * Canais:  pulse 1 = melodia | pulse 2 = harmonia (efeitos podem toma-lo)
 *          triangulo = baixo | ruido = bateria (K = bumbo grave, S = caixa)
 * Cada linha: R(melodia, harmonia, baixo, bateria, duracao em semicolcheias).
 * Todas as vozes sao rearticuladas a cada linha; 0 = silencio.
 * Um compasso 4/4 soma 16 unidades. */
#ifndef BOMBERMAN_MUSIC_DATA_H
#define BOMBERMAN_MUSIC_DATA_H
#include "riscplay_audio.h"

#define R(m, h, b, d, u) {{(m), (h), (b)}, (d), (u)}
#define PAT(notes) {(notes), (uint16_t)(sizeof(notes) / sizeof((notes)[0]))}
#define COUNT(a) (uint16_t)(sizeof(a) / sizeof((a)[0]))

/* Frequencias (Hz, temperamento igual, arredondadas). */
enum {
    C2 = 65, D2 = 73, E2 = 82, F2 = 87, G2 = 98, Ab2 = 104, A2 = 110, Bb2 = 117, B2 = 123,
    C3 = 131, D3 = 147, E3 = 165, F3 = 175, G3 = 196, A3 = 220,
    D4 = 294, E4 = 330, F4 = 349, Fs4 = 370, G4 = 392, Ab4 = 415, A4 = 440, Bb4 = 466, B4 = 494,
    C5 = 523, Db5 = 554, D5 = 587, Eb5 = 622, E5 = 659, F5 = 698, Fs5 = 740, G5 = 784,
    A5 = 880, B5 = 988, C6 = 1047, D6 = 1175
};
#define K 1   /* ruido grave  */
#define S 2   /* ruido agudo  */

/* ---- Tela de titulo (Do maior, 120 BPM, em loop) ----------------------- */
static const rp_note_t title_a[] = {
    /* C */  R(C5, E4, C2, K, 4), R(E5, G4, C3, S, 4), R(G5, C5, C2, K, 2), R(E5, G4, C3, 0, 2), R(G5, C5, G2, S, 4),
    /* Am */ R(A5, C5, A2, K, 4), R(G5, C5, A3, S, 4), R(E5, C5, A2, K, 2), R(C5, A4, A3, 0, 2), R(E5, C5, A2, S, 4),
    /* F */  R(F5, A4, F2, K, 4), R(E5, A4, F3, S, 4), R(D5, A4, F2, K, 2), R(C5, A4, F3, 0, 2), R(D5, F4, F2, S, 4),
    /* G */  R(B4, D4, G2, K, 4), R(D5, G4, G3, S, 4), R(G5, B4, G2, K, 2), R(F5, B4, G3, 0, 2), R(D5, B4, G2, S, 2), R(B4, G4, G3, S, 2),
};
static const rp_note_t title_b[] = {
    /* C */  R(E5, C5, C2, K, 2), R(G5, C5, C3, 0, 2), R(C6, E5, C2, S, 4), R(B5, G5, C3, K, 2), R(G5, E5, C2, 0, 2), R(E5, C5, C3, S, 4),
    /* Em */ R(B5, G5, E2, K, 4), R(G5, E5, E3, S, 4), R(E5, B4, E2, K, 4), R(G5, B4, E3, S, 4),
    /* F G */R(A5, F5, F2, K, 4), R(F5, C5, F3, S, 4), R(G5, D5, G2, K, 4), R(B5, G5, G3, S, 4),
    /* C */  R(C6, E5, C2, K, 6), R(G5, E5, C3, 0, 2), R(C6, G5, C2, S, 8),
};
static const rp_pattern_t title_patterns[] = { PAT(title_a), PAT(title_b) };
static const uint8_t title_order[] = { 0, 1 };
static const rp_song_t song_title = { title_patterns, COUNT(title_patterns), title_order, COUNT(title_order), 120, 1 };

/* ---- Fase (Sol maior, 144 BPM; a versao "corre!" reaproveita os padroes) */
static const rp_note_t stage_a[] = {
    /* G */  R(D5, B4, G2, K, 2), R(B4, G4, G3, 0, 2), R(G4, D4, G2, S, 2), R(B4, G4, G3, 0, 2),
             R(D5, B4, G2, K, 2), R(0, 0, G3, 0, 2),   R(G5, D5, G2, S, 2), R(0, 0, G3, 0, 2),
    /* Em */ R(E5, B4, E2, K, 2), R(D5, B4, E3, 0, 2), R(B4, G4, E2, S, 2), R(G4, E4, E3, 0, 2),
             R(A4, E4, E2, K, 2), R(B4, G4, E3, 0, 2), R(E5, B4, E2, S, 2), R(0, 0, E3, 0, 2),
    /* C */  R(E5, C5, C2, K, 2), R(D5, A4, C3, 0, 2), R(C5, G4, C2, S, 2), R(D5, A4, C3, 0, 2),
             R(E5, C5, C2, K, 2), R(G5, E5, C3, 0, 2), R(E5, C5, C2, S, 2), R(C5, G4, C3, 0, 2),
    /* D */  R(D5, A4, D2, K, 2), R(0, 0, D3, 0, 2),   R(A4, Fs4, D2, S, 2), R(0, 0, D3, 0, 2),
             R(Fs4, D4, D2, K, 2), R(A4, Fs4, D3, 0, 2), R(C5, A4, D2, S, 2), R(A4, Fs4, D3, S, 2),
};
static const rp_note_t stage_b[] = {
    /* C */  R(G5, E5, C2, K, 2), R(0, 0, C3, 0, 2),   R(E5, C5, C2, S, 2), R(G5, E5, C3, 0, 2),
             R(A5, E5, C2, K, 2), R(G5, E5, C3, 0, 2), R(E5, C5, C2, S, 2), R(C5, G4, C3, 0, 2),
    /* G */  R(D5, B4, G2, K, 2), R(0, 0, G3, 0, 2),   R(B4, G4, G2, S, 2), R(D5, B4, G3, 0, 2),
             R(G5, D5, G2, K, 2), R(0, 0, G3, 0, 2),   R(D5, B4, G2, S, 2), R(0, 0, G3, 0, 2),
    /* Am */ R(C5, A4, A2, K, 2), R(0, 0, A3, 0, 2),   R(A4, E4, A2, S, 2), R(C5, A4, A3, 0, 2),
             R(E5, C5, A2, K, 2), R(D5, A4, A3, 0, 2), R(C5, A4, A2, S, 2), R(A4, E4, A3, 0, 2),
    /* D */  R(B4, Fs4, D2, K, 2), R(A4, Fs4, D3, 0, 2), R(Fs4, D4, D2, S, 2), R(A4, Fs4, D3, 0, 2),
             R(D5, A4, D2, K, 4),  R(0, 0, D3, S, 2),    R(0, 0, D3, S, 2),
};
static const rp_note_t stage_c[] = {
    /* F */  R(F5, C5, F2, K, 2), R(C5, A4, F3, 0, 2), R(A4, F4, F2, S, 2), R(C5, A4, F3, 0, 2),
             R(F5, C5, F2, K, 4), R(E5, C5, F3, S, 4),
    /* C */  R(E5, C5, C2, K, 2), R(C5, G4, C3, 0, 2), R(G4, E4, C2, S, 2), R(C5, G4, C3, 0, 2),
             R(E5, C5, C2, K, 4), R(D5, B4, C3, S, 4),
    /* D */  R(D5, A4, D2, K, 2), R(A4, Fs4, D3, 0, 2), R(Fs4, D4, D2, S, 2), R(A4, Fs4, D3, 0, 2),
             R(D5, A4, D2, K, 2), R(Fs5, D5, D3, 0, 2), R(A5, Fs5, D2, S, 2), R(Fs5, D5, D3, 0, 2),
    /* D (virada) */
             R(D5, A4, D2, K, 4), R(D5, A4, D2, S, 4), R(Fs4, D4, D3, S, 2), R(A4, Fs4, D3, S, 2),
             R(C5, A4, D3, S, 2), R(A4, Fs4, D3, S, 2),
};
static const rp_pattern_t stage_patterns[] = { PAT(stage_a), PAT(stage_b), PAT(stage_c) };
static const uint8_t stage_order[] = { 0, 1, 0, 2 };
static const rp_song_t song_stage = { stage_patterns, COUNT(stage_patterns), stage_order, COUNT(stage_order), 144, 1 };
static const rp_song_t song_hurry = { stage_patterns, COUNT(stage_patterns), stage_order, COUNT(stage_order), 188, 1 };

/* ---- Vinhetas (sem loop) --------------------------------------------- */
/* Inicio de fase: ~2 s, cabe nos 120 quadros de MODE_STAGE_INTRO. */
static const rp_note_t intro_notes[] = {
    R(G4, E4, C3, K, 2), R(C5, G4, C3, 0, 2), R(E5, C5, C3, S, 2), R(G5, E5, G2, 0, 2),
    R(E5, C5, C3, K, 2), R(G5, E5, 0, 0, 2),  R(C6, G5, C2, S, 6), R(0, 0, 0, 0, 2),
};
/* Fase concluida: ~2,3 s (MODE_STAGE_CLEAR dura 2,5 s). */
static const rp_note_t clear_notes[] = {
    R(C5, E4, C3, K, 1), R(E5, G4, 0, 0, 1), R(G5, C5, 0, 0, 1), R(C6, E5, C3, S, 3),
    R(A5, F5, F2, K, 2), R(C6, A5, F3, 0, 2), R(D6, B5, G2, K, 2), R(B5, G5, G3, 0, 2),
    R(G5, D5, G2, S, 2), R(C6, G5, C3, K, 7),
};
/* Morte: descida cromatica, ~1,5 s (MODE_DYING dura 90 quadros). */
static const rp_note_t death_notes[] = {
    R(E5, C5, C3, K, 2), R(Eb5, B4, B2, 0, 2), R(D5, Bb4, Bb2, 0, 2), R(Db5, A4, A2, 0, 2),
    R(C5, Ab4, Ab2, 0, 3), R(0, 0, 0, K, 4),
};
/* Fim de jogo: ~3,6 s (MODE_GAME_OVER dura 4 s). */
static const rp_note_t gameover_notes[] = {
    R(E5, C5, A2, K, 4), R(D5, B4, G2, 0, 4), R(C5, A4, F2, 0, 4), R(B4, Ab4, E2, 0, 4),
    R(A4, E4, A2, K, 8),
};
static const rp_pattern_t intro_patterns[]    = { PAT(intro_notes) };
static const rp_pattern_t clear_patterns[]    = { PAT(clear_notes) };
static const rp_pattern_t death_patterns[]    = { PAT(death_notes) };
static const rp_pattern_t gameover_patterns[] = { PAT(gameover_notes) };
static const uint8_t single_order[] = { 0 };
static const rp_song_t song_intro    = { intro_patterns,    1, single_order, 1, 150, 0 };
static const rp_song_t song_clear    = { clear_patterns,    1, single_order, 1, 150, 0 };
static const rp_song_t song_death    = { death_patterns,    1, single_order, 1, 150, 0 };
static const rp_song_t song_gameover = { gameover_patterns, 1, single_order, 1, 100, 0 };

#undef R
#undef PAT
#undef COUNT
#undef K
#undef S
#endif
