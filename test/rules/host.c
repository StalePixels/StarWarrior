/* Runs the rules beside the original, which runs in a Z80 with the memory and
 * the slow RAM of a 48K Spectrum. A player made by this program gives both the
 * same keys. Each time that the game reads the keys, the state must be the same.
 *
 * usage: host TAPE ROM SEED LEVEL LIVES READS [measure] [easy] [trace=FILE]
 *
 * easy: one enemy ship is enough for the first stage.
 * measure: also the time of the original's routines, in T-states.
 * trace: the keys and the state at each read, for test/next/same.lua. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "rules.h"

static uint8_t mem[65536];
static z80 z;
static unsigned long slow;              /* T-states lost to the ULA */
static uint8_t keys;
static long reads, reads_max;
static FILE *trace;
static unsigned long mine, his_last, stage_mine[8], stage_his[8];
static int measure, easy, bad;

#define word(a) (mem[a] | mem[(a) + 1] << 8)
static unsigned long now(void) { return z.cyc + slow; }

static void wait_ula(uint16_t a)
{
    static const uint8_t lost[8] = { 6, 5, 4, 3, 2, 1, 0, 0 };
    unsigned long t;

    if ((a & 0xC000) != 0x4000)
        return;
    t = now() % 69888;
    if (t >= 14335 && t < 14335 + 192 * 224 && (t - 14335) % 224 < 128)
        slow += lost[(t - 14335) % 224 % 8];
}
static uint8_t rd(void *u, uint16_t a) { (void)u; wait_ula(a); return mem[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; wait_ula(a); if (a >= 0x4000) mem[a] = v; }
static uint8_t in(z80 *p, uint8_t port)
{
    uint8_t v = 0xFF, row = p->b;

    if (port != 0xFE) return v;
    if (!(row & 0x10)) { if (keys & K_RIGHT) v &= ~8; if (keys & K_LEFT) v &= ~16; }
    if (!(row & 0x80) && keys & K_DOWN) v &= ~4;
    if (!(row & 0x40) && keys & K_UP) v &= ~4;
    if (!(row & 0x20) && keys & K_FIRE) v &= ~2;
    return v;
}
static void out(z80 *p, uint8_t port, uint8_t v) { (void)p; (void)port; (void)v; }

/* --- the time of the original's routines -----------------------------------*/

static struct { uint16_t at, sp; const char *name; int on; unsigned long from, n, sum, low, high; } part[] = {
    { 0x6570, 0, "shot", 0 }, { 0x653F, 0, "fire", 0 }, { 0x6500, 0, "ship", 0 }, { 0x66EE, 0, "bombs", 0 },
    { 0x645A, 0, "stars", 0 }, { 0x6689, 0, "ships", 0 }, { 0x67FD, 0, "boom", 0 }, { 0x6959, 0, "rocks", 0 },
    { 0x6A05, 0, "fall", 0 }, { 0x69D5, 0, "climb", 0 }, { 0x6CAC, 0, "alien", 0 }, { 0x6DC3, 0, "bolt", 0 },
    { 0x6372, 0, "put", 0 }, { 0x68E6, 0, "print", 0 }, { 0x6AAC, 0, "burst", 0 }, { 0x6F98, 0, "landing", 0 },
    { 0x6F23, 0, "touch", 0 }, { 0x71D0, 0, "keys", 0 }, { 0x6F68, 0, "caught", 0 }, { 0x68D8, 0, "clear", 0 },
    { 0x7027, 0, "colours", 0 }, { 0x6448, 0, "newstars", 0 }, { 0x6E72, 0, "score", 0 }, { 0x6D9C, 0, "alienfire", 0 },
    { 0x7008, 0, "gem", 0 }, { 0x6B52, 0, "cells", 0 }, { 0x6483, 0, "cells3", 0 }, { 0x67C0, 0, "click", 0 },
    { 0x67A0, 0, "hiss", 0 } };
#define PARTS (int)(sizeof part / sizeof *part)

static void step(void)
{
    int n;

    if (measure)
        for (n = 0; n != PARTS; ++n) {
            if (part[n].on && z.sp > part[n].sp) {
                unsigned long t = now() - part[n].from;
                part[n].on = 0;
                part[n].sum += t;
                if (!part[n].n++ || t < part[n].low) part[n].low = t;
                if (t > part[n].high) part[n].high = t;
            }
            if (!part[n].on && z.pc == part[n].at) {
                part[n].on = 1;
                part[n].sp = z.sp;
                part[n].from = now();
            }
        }
    z80_step(&z);
}

static int until(uint16_t a, uint16_t b)
{
    unsigned long end = now() + 200000000UL;

    step();
    while (z.pc != a && z.pc != b)
        if (step(), now() > end) { printf("the original does not come back, pc %04X\n", z.pc); exit(1); }
    return z.pc == a;
}

/* --- the comparison --------------------------------------------------------*/

static void same(const char *what, int k, long a, long b)
{
    if (a == b || bad > 20) return;
    ++bad;
    printf("read %ld stage %d level %d: %s %d: original %02lX, rules %02lX\n", reads, s.stage, s.level, what, k, a, b);
}

static void compare(void)
{
    int n, y, x;

    same("seed", 0, word(0x5C78) | mem[0x5C7A] << 16, s.seed0 | s.seed1 << 8 | s.seed2 << 16);
    same("score", 0, word(0x6E3E), s.score);
    same("best", 0, word(0x64FB), s.best);
    same("lives", 0, mem[0x64FF], s.lives);
    same("level", 0, mem[0x60C4], s.level);
    same("enemy", 0, (mem[0x641F] - 0x54) / 4, s.enemy);
    if (s.stage < STAGE_LAND) {
        /* among the rocks the original reads the keys before it writes the new row */
        same("ship y", 0, mem[0x64FE], (uint8_t)(s.ship.y - (s.stage == STAGE_ROCKS)));
        same("ship x", 0, mem[0x64FD], s.ship.x);
        same("boom", 0, mem[0x67FA], s.boom);
        for (n = 0; n != STARS; ++n)
            same("star", n, mem[0x6420 + 2 * n] << 8 | mem[0x6421 + 2 * n], s.stars[n].y << 8 | s.stars[n].x);
    }
    if (s.stage == STAGE_SPACE) {
        same("shot", 0, mem[0x656E] != 0, s.shot);
        if (s.shot) same("shot at", 0, word(0x656C), s.shot_at.y << 8 | s.shot_at.x);
        same("left", 0, mem[0x6667], s.left);
        for (n = 0; n != SHIPS; ++n) {
            same("enemy y", n, mem[0x6603 + 3 * n], s.ships[n].y);
            same("enemy x", n, mem[0x6604 + 3 * n], s.ships[n].x);
            same("enemy f", n, mem[0x6605 + 3 * n], s.ships[n].f);
        }
        for (n = 0; n != BOMBS; ++n)
            same("bomb", n, mem[0x66DA + 2 * n] << 8 | mem[0x66DB + 2 * n], s.bombs[n].y << 8 | s.bombs[n].x);
        for (y = 16; y != 191; ++y)
            for (x = 0; x != 32; ++x)
                same("pixels", y << 8 | x, mem[0x4000 | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x], screen[y * 32 + x]);
    }
    if (s.stage == STAGE_ROCKS)
        for (n = 0; n != ROCKS; ++n) {
            same("rock y", n, mem[0x690E + 3 * n], s.rocks[n].y);
            same("rock x", n, mem[0x690F + 3 * n], s.rocks[n].x);
        }
    if (s.stage == STAGE_MAZE) {
        same("man", 0, word(0x6B96), s.man.y << 8 | s.man.x);
        same("man picture", 0, mem[0x6B98] / 4, s.man_pic);
        same("got", 0, mem[0x6B99], s.got);
        same("alien", 0, word(0x6CA8), s.alien.y << 8 | s.alien.x);
        same("bolt", 0, mem[0x6D9B], s.bolt_time);
        if (s.bolt_time) same("bolt at", 0, word(0x6D98), s.bolt.y << 8 | s.bolt.x);
    }
}

/* --- the player ------------------------------------------------------------*/

static uint16_t far[192][256];

static int wall(int y, int x)
{
    int c = x >> 3, d = (c + 1) & 31;
    return maze[(y >> 3) * 32 + c] | maze[(y >> 3) * 32 + d] | maze[(y >> 3) * 32 + 32 + c] | maze[(y >> 3) * 32 + 32 + d];
}

static void way(int ty, int tx)
{
    static uint16_t q[192 * 256];
    int a = 0, b = 0, n;
    static const int dy[4] = { 0, 0, 1, -1 }, dx[4] = { 1, -1, 0, 0 };

    memset(far, 0xFF, sizeof far);
    far[ty][tx] = 0;
    q[b++] = ty << 8 | tx;
    while (a != b) {
        int y = q[a] >> 8, x = q[a++] & 255;
        for (n = 0; n != 4; ++n) {
            int v = y + dy[n], w = (x + dx[n]) & 255;
            if (v < 0x1D || v > 0xAE || far[v][w] != 0xFFFF || wall(v, w)) continue;
            far[v][w] = far[y][x] + 1;
            q[b++] = v << 8 | w;
        }
    }
}

static uint32_t luck = 1;
static uint8_t chance(void) { luck = luck * 1103515245u + 12345u; return luck >> 16; }

static uint8_t think(void)
{
    static uint8_t held;
    int n;

    if (s.stage == STAGE_MAZE) {
        static const int dy[4] = { 0, 0, 1, -1 }, dx[4] = { 1, -1, 0, 0 };
        static int to = -1;
        if (to != s.got) { to = s.got; if (to) way(0x1E, 0x08); else way(0xAC, 0x7A); }
        for (n = 0; n != 4; ++n) {
            int v = s.man.y + dy[n], w = (s.man.x + dx[n]) & 255;
            if (v < 192 && far[v][w] < far[s.man.y][s.man.x]) return 1 << n;
        }
        return chance() & 15;
    }
    if (!(chance() & 7)) held = chance() & 15;
    if (s.stage == STAGE_SPACE && chance() & 3)
        for (n = 0; n != SHIPS; ++n)
            if (!(s.ships[n].f & DEAD)) {
                int8_t d = s.ships[n].x - s.ship.x;
                held = d > 2 ? K_RIGHT : d < -2 ? K_LEFT : 0;
                break;
            }
    return held | (chance() & 1 ? K_FIRE : 0);
}

/* --- what the rules call ---------------------------------------------------*/

static void done(void)
{
    static const char *name[8] = { "space", "climb", "rocks", "land", "maze", "leave", "burst", "over" };
    int n;

    printf("%ld reads, score %u, best %u, level %u, %d different\n", reads, s.score, s.best, s.level, bad);
    for (n = 0; n != 8; ++n)
        if (stage_his[n]) printf("time in %-6s original %11lu, rules %11lu, %+.2f%%\n", name[n], stage_his[n], stage_mine[n],
                                 100.0 * ((double)stage_mine[n] / stage_his[n] - 1));
    if (measure)
        for (n = 0; n != PARTS; ++n)
            if (part[n].n) printf("%-10s %8lu times, %9lu low, %9lu mean, %9lu high\n", part[n].name, part[n].n, part[n].low, part[n].sum / part[n].n, part[n].high);
    exit(bad != 0);
}

void spend(uint16_t t) { mine += 16UL * t; }
void sound(uint8_t n) { (void)n; }
uint8_t quit_read(uint8_t key) { (void)key; return 0; }

static void account(void)
{
    static unsigned long mine_last;
    unsigned long t = now();

    stage_mine[s.stage] += mine - mine_last;
    stage_his[s.stage] += t - his_last;
    mine_last = mine;
    his_last = t;
}

static state_t keys_were;

uint8_t keys_read(void)
{
    if (!until(0x71D0, 0x70DE)) { printf("read %ld: the original's game is over\n", reads); ++bad; done(); }
    account();
    compare();
    if (bad || ++reads == reads_max) done();
    keys_were = s;
    keys = think();
    if (trace) {
        const uint8_t *p = (const uint8_t *)&keys_were;
        int n;
        fprintf(trace, "%d ", keys);
        for (n = 0; n != (int)sizeof s; ++n) fprintf(trace, "%02x", p[n]);
        fputc('\n', trace);
    }
    /* a player this bad needs help to see the other stages */
    if (easy && s.stage == STAGE_SPACE && s.left > 1) s.left = mem[0x6667] = 1;
    return keys;
}

int main(int argc, char **argv)
{
    static uint8_t tape[20000];
    FILE *f;
    int n, level;
    uint16_t seed;

    if (argc < 7 || !(f = fopen(argv[1], "rb"))) return 2;
    if (fread(tape, 1, sizeof tape, f) != 16623) return 2;
    fclose(f);
    if (!(f = fopen(argv[2], "rb")) || fread(mem, 1, 16384, f) != 16384) return 2;
    fclose(f);
    seed = atoi(argv[3]);
    level = atoi(argv[4]);
    reads_max = atol(argv[6]);
    for (n = 7; n < argc; ++n) {
        if (!strcmp(argv[n], "measure")) measure = 1;
        if (!strcmp(argv[n], "easy")) easy = 1;
        if (!strncmp(argv[n], "trace=", 6)) {
            if (!(trace = fopen(argv[n] + 6, "w"))) return 2;
            fprintf(trace, "%d %d %d %d\n", seed, level, atoi(argv[5]), easy);
        }
    }
    luck = seed + 1;
    memcpy(mem + 0x5B00, tape + 7406, 0x2400);
    memcpy(rom_row, mem, 32);
    memcpy(pictures, tape + 7406 + 0x7530 - 0x5B00, sizeof pictures);
    for (n = 0; n != 704; ++n) maze[64 + n] = tape[7406 + 0x7918 - 0x5B00 + n] == MAZE_WALL;
    z80_init(&z);
    z.read_byte = rd; z.write_byte = wr; z.port_in = in; z.port_out = out;
    z.pc = 0x600C; z.sp = 0xFF00;
    mem[0x641F] = 0x54;
    mem[0x5C78] = seed; mem[0x5C79] = seed >> 8; mem[0x5C7A] = seed >> 3;
    random_set(seed);
    s.seed2 = seed >> 3;
    /* both start at this level, with these lives */
    until(0x6023, 0);
    mem[0x60C4] = level;
    mem[0x64FF] = atoi(argv[5]);
    mem[0x641F] = 0x54 + 4 * (level & 3);
    test_level = level;
    test_lives = atoi(argv[5]);
    his_last = now();
    if (game_play()) return 1;
    until(0x70DE, 0);
    account();
    same("score", 0, word(0x6E3E), s.score);
    same("best", 0, word(0x64FB), s.best);
    printf("the game ended\n");
    done();
}
