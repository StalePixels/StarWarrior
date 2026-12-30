/* The sound effects, on the three AY chips. Each chip plays one effect: channel
 * A has its tone and channel B its noise. A new effect on a chip stops the one
 * before it. When the third chip has nothing to play, it hums. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game.h"
#include "fx.h"

#define CHIPS 3

typedef struct {
    const part_t *first, *part;         /* part 0: silence */
    uint8_t left;                       /* ticks of this part. 0: it has not started */
    uint16_t tone;
    uint8_t noise;
    int16_t loud, hiss;
} voice_t;

static voice_t voice[CHIPS];
volatile uint8_t humming;

static void ay(uint8_t reg, uint8_t v)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, v);
}

void sound_start(void)
{
    uint8_t n;

    ZXN_NEXTREGA(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | 0x02);      /* 3 chips */
    for (n = 0; n != CHIPS; ++n) {
        z80_outp(0xFFFD, 0xFF - n);     /* the chip, on both sides */
        ay(7, 0x2E);                    /* tone on A, noise on B */
        ay(8, 0);
        ay(9, 0);
        ay(10, 0);
    }
}

void sound(uint8_t n)
{
    uint8_t k = n < S_OVER + 1 ? fx_chip[n] : 0;
    voice_t *v = voice + k;

    intrinsic_di();
    if (n == S_QUIET) {
        for (k = 0; k != CHIPS; ++k)
            voice[k].part = 0;
        humming = 0;
    } else if (n == S_FREE) {
        v->part = 0;
    } else {
        v->first = v->part = fx + fx_first[n];
        v->left = 0;
    }
    intrinsic_ei();
}

static void voice_tick(voice_t *v)
{
    const part_t *p = v->part;

    if (p && !v->left) {
        if (p->ticks == 255)
            p = v->part = v->first;
        if (!p->ticks) {
            p = v->part = 0;
        } else {
            v->left = p->ticks;
            v->tone = p->tone;
            v->noise = p->noise;
            v->loud = p->loud;
            v->hiss = p->hiss;
        }
    }
    if (!p) {
        ay(8, 0);
        ay(9, 0);
        return;
    }
    ay(0, (uint8_t)v->tone);
    ay(1, (uint8_t)(v->tone >> 8) & 15);
    ay(6, v->noise >> 3);
    ay(8, (uint8_t)v->loud >> 3);
    ay(9, (uint8_t)v->hiss >> 3);
    v->tone += p->tone_step;
    v->noise += p->noise_step;
    v->loud += p->step;
    if (v->loud < 0)
        v->loud = 0;
    v->hiss += p->step;
    if (v->hiss < 0)
        v->hiss = 0;
    if (!--v->left)
        ++v->part;
}

void sound_tick(void)
{
    uint8_t n;

    if (humming && !voice[2].part) {
        voice[2].first = voice[2].part = fx + FX_HUM;
        voice[2].left = 0;
    }
    for (n = 0; n != CHIPS; ++n) {
        z80_outp(0xFFFD, 0xFF - n);
        voice_tick(voice + n);
    }
}
