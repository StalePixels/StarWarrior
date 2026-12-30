#include <string.h>
#include "rules.h"
#include "cost.h"

uint8_t screen[SCREEN_ROWS * 32], pictures[PICTURES * 32];

#define TOP 16                  /* the first row of the play area */
#define END 191                 /* the row after its last one */

/* The order of work in a pass of the first stage. */
static const char work[] = "mfpbmsmempmpbmembpmempbmsmbpmepmbm";

/* --- random numbers --------------------------------------------------------*/

void random_set(uint16_t seed)
{
    s.seed0 = (uint8_t)seed;
    s.seed1 = (uint8_t)(seed >> 8);
}

uint8_t rnd(void)
{
    uint16_t v = (uint16_t)s.seed1 << 8 | s.seed0;

    v = (uint16_t)(v * 41U);
    s.seed0 = (uint8_t)v;
    return s.seed1 = (uint8_t)(v >> 8);
}

/* A step of the original's noise. It shares its bits with the random number,
 * so what makes a noise changes the numbers. */
static void hiss(void)
{
    uint8_t in = ((s.seed2 & 0x48) + 0x38) & 0x40 ? 1 : 0, c;

    c = s.seed0 >> 7;
    s.seed0 = s.seed0 << 1 | in;
    in = c;
    c = s.seed1 >> 7;
    s.seed1 = s.seed1 << 1 | in;
    s.seed2 = s.seed2 << 1 | c;
}

static void hisses(uint16_t n)
{
    for (; n; --n)
        hiss();
}

/* --- the collision map -----------------------------------------------------*/

/* WORKAROUND(z88dk #3217): the plain form is the array alone.
 * An array in a 16K bank makes z80asm warn "integer range" where the code takes
 * the high byte of its address. Through a pointer it does not. */
static const uint8_t bit_room[8] = { 0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01 };
static const uint8_t *const bit = bit_room;

#define in_area(y) ((uint8_t)((y) - TOP) < END - TOP)
#define cell(y, x) screen[((uint16_t)(y) << 5) + ((x) >> 3)]

static void dot(uint8_t y, uint8_t x)
{
    if (in_area(y))
        cell(y, x) |= bit[x & 7];
}

static void undot(uint8_t y, uint8_t x)
{
    if (in_area(y))
        cell(y, x) &= ~bit[x & 7];
}

static uint8_t lit(uint8_t y, uint8_t x)
{
    return (in_area(y) ? cell(y, x) : rom_row[x >> 3]) & bit[x & 7];
}

/* A picture takes the place of all that is under its 16 x 16 pixels. */
static void put(uint8_t n, uint8_t y, uint8_t x)
{
    const uint8_t *p = pictures + ((uint16_t)n << 5);
    uint8_t rows = 16, shift = x & 7, c0 = x >> 3, c1 = (c0 + 1) & 31, c2 = (c0 + 2) & 31;
    uint8_t keep = (uint8_t)(0xFF00 >> shift);
    uint8_t *to;
    uint16_t v;

    if (y < TOP) {
        if (y + 16 <= TOP)
            return;
        rows = y + 16 - TOP;
        p += (uint8_t)(TOP - y) << 1;
        y = TOP;
    } else if (y >= END)
        return;
    if (rows > END - y)
        rows = END - y;
    to = screen + ((uint16_t)y << 5);
    for (; rows; --rows, to += 32) {
        v = (uint16_t)p[0] << 8 | p[1];
        p += 2;
        to[c0] = (to[c0] & keep) | (uint8_t)(v >> 8 >> shift);
        to[c1] = (uint8_t)(v >> shift);
        to[c2] = (to[c2] & (uint8_t)~keep) | (uint8_t)((uint8_t)v << (8 - shift));
    }
}

/* --- starts ----------------------------------------------------------------*/

static void ships_new(void)
{
    uint8_t n, y = 0xC1;

    for (n = 0; n != SHIPS; ++n, y += 18) {
        s.ships[n].y = y;
        s.ships[n].x = rnd();
        s.ships[n].f = rnd() & 15;
    }
    s.left = SHIPS;
}

static void rocks_new(void)
{
    uint8_t n, y = s.ship.y + 18;

    for (n = 0; n != ROCKS; ++n, y += 14) {
        s.rocks[n].y = y;
        s.rocks[n].x = rnd();
        s.rocks[n].f = rnd();
    }
}

static void bombs_new(void)
{
    uint8_t n;

    for (n = 0; n != BOMBS; ++n) {
        s.bombs[n].y = 0xFD;
        s.bombs[n].x = rnd();
    }
}

/* The original gives every cell of the screen a random colour. */
static void colours_new(void)
{
    uint16_t n;

    for (n = 768; n; --n)
        rnd();
}

/* --- lives -----------------------------------------------------------------*/

static void life_lost(void)
{
    --s.lives;
    bombs_new();
    memset(screen, 0, sizeof screen);
    spend(T_LIFE);
    if (s.lives)
        return;
    if (s.best < s.score)
        s.best = s.score;
    s.over = 1;
}

/* The ship is hit. It becomes 60 points of light. */
static void burst(void)
{
    uint8_t stage = s.stage, k, n, r;
    spot_t *p;

    sound(S_BURST);
    put(PIC_N_BLANK, s.ship.y, s.ship.x);
    for (p = s.sparks, n = SPARKS; n; --n, ++p) {
        p->y = s.ship.y + (rnd() & 15);
        p->x = s.ship.x + (rnd() & 15);
    }
    s.stage = STAGE_BURST;
    for (k = SPARKS; k; --k) {
        for (p = s.sparks, n = SPARKS; n; --n, ++p) {
            undot(p->y, p->x);
            if (rnd() & 0x80)
                p->y -= 2;
            r = rnd();
            if (r < 0x6E)
                p->x -= 2;
            else if (r >= 0x91)
                p->x += 2;
            dot(p->y, p->x);
            rnd();                      /* its colour */
            hiss();
        }
        spend(T_SPARKS);
    }
    s.stage = stage;
    ships_new();
    rocks_new();
    life_lost();
}

/* --- the first stage: ships ------------------------------------------------*/

static void boom_step(void)
{
    if (!s.boom)
        return;
    if (!--s.boom) {
        put(PIC_N_BLANK, s.boom_at.y, s.boom_at.x);
        spend(T_PUT);
        return;
    }
    if (s.shot_at.y < (uint8_t)(s.boom_at.y + 3))
        s.shot = 0;
    ++s.score;
    hisses(2);
    rnd();                              /* the colour */
    hiss();
    s.boom_pic = rnd() & 3;
    put(PIC_N_BOOM + s.boom_pic, s.boom_at.y, s.boom_at.x);
    spend(T_BOOM);
}

static void shot_step(void)
{
    uint8_t y, n, hit;
    mob_t *p;

    if (!s.shot)
        return;
    hiss();
    undot(s.shot_at.y + 4, s.shot_at.x);
    y = s.shot_at.y - 2;
    hit = lit(y, s.shot_at.x);
    if (y < 10) {
        s.shot = 0;
        spend(T_SHOT);
        return;
    }
    s.shot_at.y = y;
    dot(y, s.shot_at.x);
    spend(T_SHOT);
    if (!hit)
        return;
    hiss();
    for (p = s.ships, n = SHIPS; n; --n, ++p) {
        if ((uint8_t)(y - p->y) >= 15 || (uint8_t)(s.shot_at.x - p->x) >= 15 || p->f & DEAD)
            continue;
        p->f |= DEAD;
        if (s.boom) {
            put(PIC_N_BLANK, s.boom_at.y, s.boom_at.x);
            spend(T_PUT);
        }
        --s.left;
        s.boom = 21;
        s.boom_at.y = p->y;
        s.boom_at.x = p->x;
        sound(S_BOOM);
    }
    spend(T_SHOT_HIT);
}

static void fire(void)
{
    uint8_t k = keys_read();

    spend(T_KEYS);
    if (!(k & K_FIRE) || s.shot)
        return;
    s.shot_at.x = s.ship.x + 7;
    s.shot_at.y = s.ship.y - 5;
    s.shot = 1;
    sound(S_FIRE);
    hisses(30);
    spend(T_FIRE);
}

static void ship_step(void)
{
    uint8_t k = keys_read();

    if (k & K_RIGHT)
        ++s.ship.x;
    if (k & K_LEFT)
        --s.ship.x;
    if (k & K_DOWN)
        ++s.ship.y;
    if (k & K_UP)
        --s.ship.y;
    if (s.ship.y == 0xB1)
        s.ship.y = 0xB0;
    if (s.ship.y == 0x5F)
        s.ship.y = 0x60;
    put(PIC_N_SHIP, s.ship.y, s.ship.x);
    spend(T_SHIP);
}

/* A bomb that is below the screen starts again under one of the ships. When
 * that ship is dead, it goes on and comes back at the top. */
static void bomb_new(spot_t *b)
{
    mob_t *p = s.ships + (rnd() & 7);

    if (p->f & DEAD)
        return;
    b->y = p->y + 16;
    b->x = p->x + 7;
}

static void bombs_step(void)
{
    uint8_t n, r, hit = 0, fall = 2;
    spot_t *b;

    boom_step();
    if (s.level)
        fall = s.level < 2 ? 3 : 4;
    for (b = s.bombs, n = BOMBS; n; --n, ++b) {
        undot(b->y, b->x);
        r = rnd();
        if (r < 0x32)
            ++b->x;
        else if (r >= 0xCE)
            --b->x;
        b->y += fall;
        if (b->y < 0xC0 && lit(b->y, b->x)) {
            uint16_t d = ((uint16_t)b->y << 8 | b->x) - ((uint16_t)s.ship.y << 8 | s.ship.x);

            if ((uint8_t)(d >> 8) < 15 && (uint8_t)d < 15)
                hit = 1;
        }
        dot(b->y, b->x);
        if (b->y >= 0xC2)
            bomb_new(b);
    }
    spend(T_BOMBS);
    if (hit)
        burst();
    else
        boom_step();
}

static void stars_step(void)
{
    uint8_t n;
    spot_t *p;

    for (p = s.stars, n = STARS; n; --n, ++p) {
        undot(p->y, p->x);
        ++p->y;
        dot(p->y, p->x);
    }
    spend(T_STARS);
}

/* The ship touches a thing of 16 x 16 pixels. */
static uint8_t touches(mob_t *p)
{
    return (uint8_t)(s.ship.y - p->y + 12) < 26 && (uint8_t)(s.ship.x - p->x + 12) < 26;
}

static void ships_step(void)
{
    uint8_t n;
    mob_t *p;

    for (p = s.ships, n = SHIPS; n; --n, ++p) {
        p->y += 2;
        if (p->f & DEAD)
            continue;
        if (!(p->f & 1))
            ++p->x;
        if (!(p->f & 2))
            --p->x;
        if (rnd() < 0x64)
            p->f = rnd() & 15;
        put(PIC_N_ENEMY + s.enemy, p->y, p->x);
        spend(T_ENEMY);
    }
    spend(T_ENEMIES);
    boom_step();
    for (p = s.ships, n = SHIPS; n; --n, ++p)
        if (touches(p) && !(p->f & DEAD)) {
            ships_new();
            burst();
            return;
        }
}

/* Returns 1 when the player ends the game. */
static uint8_t space(void)
{
    const char *w;
    uint8_t n;
    spot_t *p;

    ships_new();
    memset(screen, 0, sizeof screen);
    colours_new();
    for (p = s.stars, n = STARS; n; --n, ++p) {
        p->y = rnd();
        p->x = rnd();
    }
    bombs_new();
    s.ship.x = 0x78;
    s.ship.y = 0xAC;
    s.stage = STAGE_SPACE;
    spend(T_SPACE);
    for (;;) {
        for (w = work; *w; ++w) {
            switch (*w) {
            case 'm': shot_step(); break;
            case 'f': fire(); break;
            case 'p': ship_step(); break;
            case 'b': bombs_step(); break;
            case 's': stars_step(); break;
            default: ships_step();
            }
            if (s.over)
                return 0;
        }
        if (s.level) {
            ships_step();
            if (s.over)
                return 0;
        }
        if (!s.left)
            return 0;
        if (quit_read(QUIT_SPACE))
            return 1;
    }
}

/* --- the second stage: rocks -----------------------------------------------*/

static void rocks_step(void)
{
    uint8_t n;
    mob_t *p = s.rocks;

    for (n = 0; n != ROCKS; ++n, ++p) {
        ++p->y;
        if (rnd() < 0xC8)
            ++p->y;
        if (p->f & 0x40)
            p->x += 2;
        else
            p->x -= 2;
        s.rock_pic[n] = rnd() & 3;
        spend(T_ROCK);
    }
    spend(T_ROCKS);
    for (p = s.rocks, n = ROCKS; n; --n, ++p)
        if (touches(p)) {
            burst();
            return;
        }
}

static void fall_step(void)
{
    uint8_t k;

    ++s.ship.y;
    k = keys_read();
    if (k & K_RIGHT)
        ++s.ship.x;
    if (k & K_LEFT)
        --s.ship.x;
    if (k & K_UP)
        s.ship.y -= 2;
    if (s.ship.y == 0x10)
        s.ship.y = 0x11;
    spend(T_FALL);
}

static uint8_t rocks(void)
{
    memset(screen, 0, sizeof screen);
    s.stage = STAGE_CLIMB;
    sound(S_CLIMB);
    spend(T_CLEAR);
    while (s.ship.y != 0x13) {
        --s.ship.y;
        boom_step();
        stars_step();
        hiss();
        s.score += 2;
        spend(T_CLIMB);
    }
    rocks_new();
    s.stage = STAGE_ROCKS;
    do {
        rocks_step();
        if (s.over)
            return 0;
        fall_step();
        rocks_step();
        if (s.over)
            return 0;
        fall_step();
        if (s.score)
            --s.score;
        stars_step();
        if (quit_read(QUIT_ZERO))
            return 1;
    } while (s.ship.y < 0xC0);
    return 0;
}

/* --- the third stage: the maze ---------------------------------------------*/

/* A thing of 16 x 16 pixels is over a wall when one of 2 x 2 cells is. */
static uint8_t blocked(uint8_t y, uint8_t x)
{
    const uint8_t *row;
    uint8_t c = x >> 3, d = (c + 1) & 31;

    if (y >= 0xBF)
        return y != 0xBF;
    row = maze + ((uint16_t)(y >> 3) << 5);
    return row[c] | row[d] | row[32 + c] | row[32 + d];
}

/* A direction is a bit that is set: 1 left, 2 right, 4 up, 8 down. */
static void go(spot_t *p, uint8_t dir)
{
    switch (dir) {
    case 1: --p->x; break;
    case 2: ++p->x; break;
    case 4: --p->y; break;
    case 8: ++p->y; break;
    }
}

/* The alien or its shot has the man. */
static void caught(void)
{
    uint8_t n;
    uint16_t t;

    sound(S_CAUGHT);
    /* The original's counter has no effect: each turn of its sound goes on
     * until the top byte of the noise is 0, so its length is by chance. */
    for (n = 50; n; --n) {
        t = T_CAUGHT;
        do {
            hiss();
            t += T_CAUGHT_HISS + n;
            if (t > 0x3000) {
                spend(t);
                t = 0;
            }
        } while (s.seed2);
        hiss();
        spend(t);
    }
    sound(S_FREE);
    s.bolt_time = 0;
    s.man.y = 0x1E;
    s.man.x = 0x10;
    life_lost();
}

static void bolt_step(void)
{
    spot_t to;

    if (!s.bolt_time)
        return;
    spend(T_BOLT);
    if (!--s.bolt_time)
        return;
    to = s.bolt;
    go(&to, s.bolt_dir);
    /* above the top it comes round to the rows below the screen, with no wall */
    if (to.y < SCREEN_ROWS && maze[((uint16_t)(to.y >> 3) << 5) + (to.x >> 3)]) {
        s.bolt_time = 0;
        return;
    }
    s.bolt = to;
    if ((uint8_t)(s.man.x - to.x + 8) < 8 && (uint8_t)(s.man.y - to.y + 8) < 8)
        caught();
}

static void alien_step(void)
{
    uint8_t second = 0, r, c;
    spot_t to;

    for (;;) {
        to = s.alien;
        hiss();
        go(&to, s.alien_dir);
        if (to.y == 0x2F)
            to.y = 0x30;
        if (!blocked(to.y, to.x)) {
            s.alien = to;
            spend(T_ALIEN);
            if (rnd() >= 0x12)
                return;
        }
        if (!second) {
            /* to the man, along one of the two axes */
            second = 1;
            r = rnd();
            if (r >= 0x80)
                c = s.alien.x >= s.man.x ? 1 : 2;
            else
                c = s.alien.y >= s.man.y ? 4 : 8;
            s.alien_dir = c;
        } else {
            r = rnd() & 3;
            s.alien_dir = r ? 1 << (r - 1) : 8;
        }
        spend(T_TURN);
    }
}

static void alien_fire(void)
{
    if (s.bolt_time || rnd() >= 0x14)
        return;
    s.bolt.x = s.alien.x + 7;
    s.bolt.y = s.alien.y + 3;
    s.bolt_dir = s.alien_dir;
    s.bolt_time = 0xFF;
    sound(S_BOLT);
}

static void dock_step(void)
{
    hisses(4 + 255);
    spend(T_DOCK);
}

static void man_step(void)
{
    uint8_t k = keys_read();
    spot_t to = s.man;

    if (k & K_RIGHT)
        ++to.x;
    if (k & K_LEFT)
        --to.x;
    if (k & K_DOWN)
        ++to.y;
    if (k & K_UP)
        --to.y;
    if (to.y == 0x1C)
        to.y = 0x1D;
    if (!blocked(to.y, to.x))
        s.man = to;
    spend(T_MAN);
}

static void gem_take(void)
{
    uint8_t n;

    if ((uint8_t)(s.man.y - 0xA6) >= 12 || (uint8_t)(s.man.x - 0x72) >= 18)
        return;
    s.got = 1;
    sound(S_GEM);
    for (n = 100; n; --n) {
        ++s.score;
        spend(T_GEM);
    }
}

static uint8_t planet(void)
{
    s.alien.y = 0x80;
    s.alien.x = 0x78;
    s.alien_dir = 1;
    s.man_pic = 0;
    s.got = 0;
    s.enemy = (s.enemy + 1) & 3;
    s.man.y = 0x1E;
    s.man.x = 0x10;
    s.stage = STAGE_LAND;
    sound(S_LAND);
    spend(T_PLANET);
    for (s.dock = 0; s.dock != 0x1A; ++s.dock)
        dock_step();
    sound(S_TOUCH);
    spend(T_TOUCH);
    s.stage = STAGE_MAZE;
    for (;;) {
        man_step();
        bolt_step();
        if (s.over)
            return 0;
        alien_step();
        if ((uint8_t)(s.man.x - s.alien.x + 8) < 16 && (uint8_t)(s.man.y - s.alien.y + 8) < 16)
            caught();
        if (s.over)
            return 0;
        bolt_step();
        if (s.over)
            return 0;
        if (rnd() < 0x14 && ++s.man_pic == 3)
            s.man_pic = 0;
        alien_fire();
        bolt_step();
        if (s.over)
            return 0;
        spend(T_MAZE);
        if (!s.got) {
            rnd();                      /* the colour of the crystal */
            s.gem_pic = rnd() < 0x80;
            spend(T_CRYSTAL);
            if (s.level) {
                alien_step();
                bolt_step();
                if (s.over)
                    return 0;
            }
            gem_take();
        }
        if (s.got && s.man.x < 0x10 && (uint8_t)(s.man.y - 0x1A) < 9)
            break;
        if (quit_read(QUIT_ZERO))
            return 1;
    }
    s.stage = STAGE_LEAVE;
    sound(S_LEAVE);
    for (; s.dock; --s.dock)
        dock_step();
    ++s.level;
    return 0;
}

/* --- the game --------------------------------------------------------------*/

static void end(void)
{
    uint8_t n;
    uint16_t c;

    s.stage = STAGE_OVER;
    sound(S_OVER);
    colours_new();
    s.end_at.y = 0x10;
    s.end_at.x = 0x32;
    spend(T_END);
    for (n = 70; n; --n) {
        c = (uint16_t)n << 1;
        hisses(c);
        rnd();                          /* the colour */
        put(PIC_N_OVER, s.end_at.y, s.end_at.x);
        spend(T_END_STEP + (c * c >> 1) + c * T_END_HISS);
        stars_step();
        stars_step();
        ++s.end_at.y;
        ++s.end_at.x;
    }
    for (n = 0; n != 16; ++n)
        spend(T_END_TONE);
}

uint8_t game_play(void)
{
    uint8_t quit;

    s.score = 0;
    s.lives = test_lives;
    s.level = test_level;
    s.over = 0;
    s.enemy = test_level & 3;
    s.shot = 0;
    s.boom = 0;
    s.bolt_time = 0;
    for (;;) {
        quit = space();
        if (!quit && !s.over)
            quit = rocks();
        if (!quit && !s.over)
            quit = planet();
        if (s.over || quit)
            break;
    }
    sound(S_QUIET);
    if (quit)
        return 1;
    end();
    return 0;
}
