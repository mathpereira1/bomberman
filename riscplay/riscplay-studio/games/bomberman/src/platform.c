/* console.h define funcoes (nao so prototipos): inclua-o em UM unico .c. */
#include "console.h"
#include "platform.h"

/* Dois framebuffers na SDRAM, os mesmos enderecos dos exemplos do professor. */
static const uint32_t framebuffers[2] = {0xA080u, 0x18180u};
static unsigned back;
static unsigned cached = 0xFFFFu;   /* asset cuja paleta/pixels ja estao no buffer da PPU */

static void fill_framebuffer(uint32_t fb, uint32_t rgb)
{
    /* Igual a set_backgound(), mas com cor RGB livre em vez da paleta NES. */
    uint32_t rs1 = UINT32_C(0x30000000) | (fb << 7);
    uint32_t rs2 = UINT32_C(0xFF000000) | rgb;
    asm volatile(".insn r 0x2B, 0x0, 0x00, x0, %0, %1" : : "r"(rs1), "r"(rs2) : "memory");
}

void gfx_init(void)
{
    back = 0;
    cached = 0xFFFFu;
    clear_collision();
    fill_framebuffer(framebuffers[0], 0);
    fill_framebuffer(framebuffers[1], 0);
    ppu_finished_all_operations();
    set_frame_buffer(framebuffers[1], 0);
}

void gfx_begin(uint32_t rgb)
{
    fill_framebuffer(framebuffers[back], rgb);
}

void gfx_draw(unsigned id, int x, int y, int flip_x, int flip_y)
{
    const Asset *a;
    if (id >= ASSET_COUNT) return;
    a = &assets[id];
    if (x >= SCREEN_W || y >= SCREEN_H || x + a->width <= 0 || y + a->height <= 0) return;
    if (cached != id) {
        /* Cada troca de sprite custa paleta (256 palavras) + pixels: agrupe desenhos iguais. */
        load_pallet_from_sdram(a->palette);
        copy_sprite_from_sdram_to_buffer(a->pixels, (uint32_t)a->width * a->height, 0);
        cached = id;
    }
    /* id de colisao 0: o jogo usa colisao por grade, nao a da PPU. */
    render_sprite(0, framebuffers[back], a->width, a->height, x, y,
                  flip_x ? 1u : 0u, flip_y ? 1u : 0u);
}

void gfx_draw_parts(const AssetPart *parts, unsigned count, int x, int y)
{
    unsigned i;
    for (i = 0; i < count; ++i)
        gfx_draw(parts[i].asset, x + parts[i].x, y + parts[i].y, 0, 0);
}

void gfx_end(void)
{
    ppu_finished_all_operations();
    set_frame_buffer(framebuffers[back], 0);
    back ^= 1u;
}

uint16_t input_read(void)
{
    return (uint16_t)get_ps2_controller_state();
}

uint32_t time_cs(void)
{
    return get_time();
}
