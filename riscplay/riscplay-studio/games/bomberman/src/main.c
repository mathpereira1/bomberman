/* Bomberman para Riscplay (DRV32 / RV32I).
 * Laco principal: logica a 60 Hz fixos (pelo relogio de centesimos),
 * independente de quanto a PPU demora para desenhar. */
#include "platform.h"
#include "game.h"
#include "render.h"
#include "sound.h"

static Game game;

int main(void)
{
    uint32_t start, done = 0, due, steps;
    gfx_init();
    sound_init();
    start = time_cs();
    game_init(&game, (uint16_t)(start * 2654435761u >> 16));
    for (;;) {
        /* 100 centesimos = 60 quadros de logica */
        do due = (time_cs() - start) * 3u / 5u; while (due <= done);
        steps = due - done;
        if (steps > 4) { done = due - 4; steps = 4; }   /* nao tenta recuperar atrasos longos */
        while (steps--) {
            game_tick(&game, input_read());
            sound_update(&game);   /* musica do modo atual + efeitos deste quadro */
            sound_tick();          /* avanca 1/60 s */
            done++;
        }
        render_game(&game);
    }
}
