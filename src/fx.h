/* The sound effects, for sound.c. tools/art/sounds.py reads the same lines to
 * make a preview of each one, so a line keeps its form.
 *
 * An effect is a row of parts. In a part, 50 times a second:
 *   ticks   how many times
 *   tone    the period of the tone, and what each tick adds to it
 *   noise   the period of the noise, in 1/8, and what each tick adds
 *   volume  of the tone and of the noise, in 1/8, and what each tick adds
 * A part with 0 ticks ends the effect, and with 255 the effect starts again. */
#ifndef FX_H
#define FX_H

typedef struct {
    uint8_t ticks;
    uint16_t tone;
    int16_t tone_step;
    uint8_t noise;
    int8_t noise_step;
    uint8_t loud, hiss;
    int8_t step;
} part_t;

static const part_t fx[] = {
    /* 0 S_FIRE */
    { 2, 60, 10, 16, 0, 112, 64, 0 },
    { 12, 85, 26, 32, 8, 104, 40, -8 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 3 S_BOOM */
    { 3, 900, 200, 40, 16, 120, 120, 0 },
    { 24, 1500, 90, 90, 6, 104, 112, -4 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 6 S_BURST */
    { 4, 300, 150, 16, 24, 120, 120, 0 },
    { 30, 1000, 60, 110, 3, 112, 120, -1 },
    { 44, 2800, 20, 200, 1, 88, 96, -2 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 10 S_CLIMB */
    { 80, 1400, -14, 200, -1, 64, 72, 0 },
    { 20, 280, -4, 120, 0, 64, 72, -3 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 13 S_LAND */
    { 40, 500, 30, 100, 3, 64, 80, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 15 S_TOUCH */
    { 9, 2400, 160, 220, 2, 104, 104, -10 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 17 S_LEAVE */
    { 40, 1700, -32, 220, -3, 64, 88, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 19 S_BOLT */
    { 3, 200, -30, 0, 0, 96, 0, 0 },
    { 9, 120, 40, 0, 0, 88, 0, -8 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 22 S_GEM */
    { 3, 210, 0, 0, 0, 104, 0, -6 },
    { 3, 167, 0, 0, 0, 104, 0, -6 },
    { 3, 140, 0, 0, 0, 104, 0, -6 },
    { 3, 105, 0, 0, 0, 104, 0, -6 },
    { 3, 83, 0, 0, 0, 104, 0, -6 },
    { 14, 70, 0, 0, 0, 112, 0, -8 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 29 S_CAUGHT */
    { 6, 260, 36, 60, 10, 112, 48, 0 },
    { 6, 420, -24, 120, -10, 104, 40, 0 },
    { 255, 0, 0, 0, 0, 0, 0, 0 },
    /* 32 S_OVER */
    { 50, 420, 6, 0, 0, 96, 0, 0 },
    { 50, 560, 9, 0, 0, 96, 0, 0 },
    { 70, 840, 14, 0, 0, 96, 0, 0 },
    { 90, 1700, 24, 200, 0, 104, 72, -1 },
    { 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 37 the hum of the engine */
    { 25, 3300, 8, 240, 0, 40, 24, 0 },
    { 25, 3500, -8, 240, 0, 40, 32, 0 },
    { 255, 0, 0, 0, 0, 0, 0, 0 },
};

#define FX_HUM 37

/* For each S_*, up to S_OVER: its first part, and the chip that plays it. */
static const uint8_t fx_first[] = { 0, 3, 6, 10, 13, 15, 17, 19, 22, 29, 0, 32 };
static const uint8_t fx_chip[] = { 0, 1, 1, 2, 2, 1, 2, 0, 0, 1, 1, 1 };

#endif
