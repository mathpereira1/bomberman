/* Bomberman para Riscplay (DRV32 / RV32I).
 * Laco principal: logica a 60 Hz fixos (pelo relogio de centesimos),
 * independente de quanto a PPU demora para desenhar. */
#include "platform.h"
#include "game.h"
#include "render.h"
#include "riscplay_audio.h"

static Game game;

/* Sons originais simples (troque a vontade). */
static void play_sfx(uint8_t sfx)
{
    if (sfx & SFX_DIE)          riscplay_audio_sfx_noise(1, 600, 12);
    else if (sfx & SFX_EXPLODE) riscplay_audio_sfx_noise(2, 280, 13);
    else if (sfx & SFX_CLEAR)   riscplay_audio_sfx_tone(1046, 400, 11);
    else if (sfx & SFX_ITEM)    riscplay_audio_sfx_tone(1318, 150, 11);
    else if (sfx & SFX_START)   riscplay_audio_sfx_tone(784, 250, 10);
    else if (sfx & SFX_BOMB)    riscplay_audio_sfx_tone(220, 60, 9);
}

int main(void)
{
    uint32_t start, done = 0, due, steps;
    unsigned ms_phase = 0;
    gfx_init();
    riscplay_audio_init();
    riscplay_audio_all_off();
    start = time_cs();
    game_init(&game, (uint16_t)(start * 2654435761u >> 16));
    for (;;) {
        /* 100 centesimos = 60 quadros de logica */
        do due = (time_cs() - start) * 3u / 5u; while (due <= done);
        steps = due - done;
        if (steps > 4) { done = due - 4; steps = 4; }   /* nao tenta recuperar atrasos longos */
        while (steps--) {
            game_tick(&game, input_read());
            if (game.sfx) play_sfx(game.sfx);
            riscplay_audio_update_ms(ms_phase == 2 ? 16u : 17u);   /* media 16,67 ms */
            if (++ms_phase == 3) ms_phase = 0;
            done++;
        }
        render_game(&game);
    }
}
