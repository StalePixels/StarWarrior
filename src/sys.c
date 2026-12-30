/* The clock, the keys, the interrupt and the data of the NEX. */
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <arch/zxn/esxdos.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "file/file.h"
#include "input/input.h"
#include "irq/irq.h"
#include "sprite/sprite.h"
#include "palette/palette.h"
#include "game.h"

/* A frame in units of 16 T-states of 3.5 MHz, as the rules count:
 * the Next has its own video timing. */
#define FRAME_50 4432           /* 311 lines of 228 T-states */
#define FRAME_60 3762           /* 264 lines of 228 T-states */

uint8_t sprite_bytes[SPRITES * 5];
volatile uint8_t picture_ready, ticks;
uint8_t scroll_y, hz60, scenes_bad, held, joystick, front;
uint16_t shown, missed;

static uint8_t vectors[64], seen, sixth;
static uint16_t clock, frame_time;

/* --- the interrupt --------------------------------------------------------- */

static void sprites_send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld hl,_sprite_bytes
    ld bc,0x0057                ; 256 bytes, twice, then 128
    otir
    otir
    ld b,0x80
    otir
    ret
__endasm;
}
/* The same in C:
static void sprites_send(void)
{
    uint16_t n;

    IO_SPRITE_SLOT = 0;
    for (n = 0; n != SPRITES * 5; ++n)
        IO_SPRITE_ATTRIBUTE = sprite_bytes[n];
}
 */

static void frame(void)
{
    if (picture_ready) {
        ZXN_NEXTREGA(REG_LAYER_2_OFFSET_Y, scroll_y);
        sprites_send();
        picture_ready = 0;
    }
    /* at 60 Hz the sound leaves out each sixth interrupt */
    if (hz60 && ++sixth == 6)
        sixth = 0;
    else
        sound_tick();
    ++ticks;
}

/* --- time ------------------------------------------------------------------ */

static void frame_over(void)
{
    ++seen;
    if ((int8_t)(ticks - seen) >= 0) {
        /* late: leave out a picture, and no time */
        ++missed;
        if ((uint8_t)(ticks - seen) > 8)
            seen = ticks;
        return;
    }
    sp_far16(view_frame, VIEW);
    picture_ready = 1;
    ++shown;
    while ((int8_t)(ticks - seen) < 0)
        intrinsic_halt();
}

void frame_next(void)
{
    seen = ticks;
    frame_over();
}

void spend(uint16_t t)
{
    uint16_t to;

    for (;;) {
        to = frame_time - clock;
        if (t < to)
            break;
        t -= to;
        clock = 0;
        frame_over();
    }
    clock += t;
}

/* --- keys ------------------------------------------------------------------ */

uint8_t row(uint8_t high)
{
    return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

static uint8_t stick(void)
{
    uint8_t v, mode = ZXN_READ_REG(REG_PERIPHERAL_1), k = row(ROW_6), out = 0;

    /* the keys of the first Sinclair joystick: 6 left, 7 right, 8 down, 9 up, 0 fire */
    if (k & 0x10)
        out |= K_LEFT;
    if (k & 0x08)
        out |= K_RIGHT;
    if (k & 0x04)
        out |= K_DOWN;
    if (k & 0x02)
        out |= K_UP;
    if (k & 0x01)
        out |= K_FIRE;
    mode = SP_JOY_MODE_1(mode);
    if (mode == SP_JOY_KEMPSTON1 || mode == SP_JOY_MD1) {
        v = sp_joy1_read();
        if (v & (SP_JOY_FIRE2 | SP_JOY_MD_A))
            v |= SP_JOY_FIRE1;
        out |= v & (SP_JOY_DIRS | SP_JOY_FIRE1);        /* the same bits as K_* */
    }
    return out;
}

uint8_t keys_read(void)
{
    uint8_t k, out;

    if (row(ROW_H) & 0x10) {
        /* H holds the game until S */
        sound(S_QUIET);
        held = 1;
        do
            frame_next();
        while (!(row(ROW_A) & 0x02));
        held = 0;
    }
    if (joystick)
        return stick();
    k = row(ROW_6);
    out = 0;
    if (k & 0x10)
        out |= K_LEFT;                  /* 6 */
    if (k & 0x08)
        out |= K_RIGHT;                 /* 7 */
    if (row(ROW_H) & 0x04)
        out |= K_UP;                    /* K */
    if (row(ROW_SPACE) & 0x04)
        out |= K_DOWN;                  /* M */
    if (row(0xDF) & 0x02)
        out |= K_FIRE;                  /* O */
    return out;
}

uint8_t quit_read(uint8_t key)
{
    return row(key == QUIT_SPACE ? ROW_SPACE : ROW_6) & 1;
}

/* --- starts ---------------------------------------------------------------- */

/* data/scenes.bin is before the data of SPO/OGE in the NEX. */
static void scenes_load(void)
{
    uint8_t page, part;
    static uint8_t stream[1024];

    scenes_bad = sp_nex_data_seek(0 - (uint32_t)SCENES_PAGES * 8192);
    for (page = 0; page != SCENES_PAGES; ++page)
        for (part = 0; part != 8; ++part) {
            if (sp_nex_data_read(stream, sizeof stream) != sizeof stream)
                scenes_bad = 1;
            window_b(PAGE_SCENES + page);
            memcpy(WIN_B + ((uint16_t)part << 10), stream, sizeof stream);
            window_b(11);
        }
}

/* The first bytes of the ROM of a 48K Spectrum: NextZXOS has it as a file. ROM 3
 * of the Next is nearly the same. */
static void rom_load(void)
{
    uint8_t h;
    uint16_t n = 0;

    errno = 0;
    h = esx_f_open("C:/machines/next/48.rom", ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (!errno) {
        n = esx_f_read(h, rom_row, sizeof rom_row);
        esx_f_close(h);
    }
    if (n != sizeof rom_row) {
        ZXN_NEXTREG(REG_SPECTRUM_128K_MAPPING, 0x03);
        memcpy(rom_row, SP_PTR(0), sizeof rom_row);
    }
}

static pic_t pic;

void sys_load(void)
{
    uint8_t n;

    scenes_load();
    rom_load();
    if (load_group(GROUP_GAME))
        scenes_bad = 1;
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    for (n = 0; n != PAT_OWN; ++n) {
        pic_get(n, &pic);
        window_b(pic.page);
        sp_spr_8bpp_pattern_upload(n, 1, WIN_B + pic.off);
    }
    window_b(PAGE_SMALL);
    sp_spr_8bpp_pattern_upload(PAT_OWN, OWN_PATTERNS, WIN_B);
    window_b(11);
}

void sys_start(void)
{
    uint8_t *table = vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F));

    hz60 = sp_video_is_60hz();
    frame_time = hz60 ? FRAME_60 : FRAME_50;
    sound_start();
    sp_irq_im2_on(table, frame);
}
