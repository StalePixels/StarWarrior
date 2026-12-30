/* The picture of the state: once a frame, the sprites and the numbers. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "view.h"

/* --- the list of sprites --------------------------------------------------- */

static uint8_t *out;
static uint8_t used, blink;             /* blink counts frames */


/* A sprite with its top left corner at a place of the 256 x 192 pixels. A
 * thing that goes out at the right comes in at the left, so it can be two. */
static void put(uint8_t y, uint8_t x, uint8_t pattern, uint8_t flags)
{
    uint8_t *p;
    uint8_t twice = x > 240;

    if (y >= 192)
        return;                         /* below, or in the rows above the play area */
    y += 32;
    pattern |= 0xC0;
    for (;;) {
        if (used == SPRITES)
            return;
        ++used;
        p = out;
        out += 5;
        *p++ = x + 32;
        *p++ = y;
        *p++ = flags | (twice != 2 && x >= 224);
        *p++ = pattern;
        *p = 0;
        if (twice != 1)
            return;
        twice = 2;                      /* x + 32 has wrapped: the same, on the left */
    }
}

/* With the size of its pixels: 0x0A is twice, 0x14 four times. */
static void put_large(uint8_t y, uint8_t x, uint8_t pattern, uint8_t size)
{
    if (used == SPRITES)
        return;
    put(y, x > 240 ? 240 : x, pattern, 0);
    out[-1] = size;
}

/* --- smooth movement -------------------------------------------------------
 *
 * The rules move a thing by some pixels at a time. The picture goes after it by
 * half of the way in each frame, and jumps when it is far. */

static uint8_t follow(uint8_t at, uint8_t to)
{
    int8_t d = to - at;

    if (d > 12 || d < -12)
        return to;
    if (d > 0)
        return at + ((uint8_t)(d + 1) >> 1);
    return at - ((uint8_t)(1 - d) >> 1);
}

static spot_t see_ship, see_man, see_alien, see_bolt;
BANK_ARRAY(spot_t, see_ships, SHIPS);
BANK_ARRAY(spot_t, see_rocks, ROCKS);
BANK_ARRAY(spot_t, see_bombs, BOMBS);
BANK_ARRAY(spot_t, see_stars, STARS);
static uint8_t see_stage, fresh;        /* fresh: the scene is new, so everything jumps */

static void see(spot_t *a, const spot_t *to)
{
    if (fresh) {
        *a = *to;
        return;
    }
    a->y = follow(a->y, to->y);
    a->x = follow(a->x, to->x);
}

/* --- the parts of a picture ------------------------------------------------ */

static void stars(void)
{
    uint8_t n;

    for (n = 0; n != STARS; ++n) {
        see(see_stars + n, s.stars + n);
        put(see_stars[n].y, see_stars[n].x, PAT_OWN + OWN_STAR1 + (n & 3 ? (n & 1) : 2), 0);
    }
}

static void explosion(void)
{
    if (s.boom)
        put(s.boom_at.y, s.boom_at.x, PAT_BOOM + s.boom_pic, (blink >> 1 & 3) << 2);
}

static void player(uint8_t flame)
{
    see(&see_ship, &s.ship);
    put(see_ship.y, see_ship.x, PAT_SHIP, 0);
    if (flame)
        put(see_ship.y + 14, see_ship.x + 1, PAT_OWN + (blink & 2 ? OWN_FLAME1 : OWN_FLAME2), 0);
}

static void ships(void)
{
    uint8_t n;

    for (n = 0; n != SHIPS; ++n) {
        /* the state of a ship is not in the order of a spot_t only: y, x, then f */
        see(see_ships + n, (const spot_t *)&s.ships[n]);
        if (!(s.ships[n].f & DEAD))
            put(see_ships[n].y, see_ships[n].x, PAT_ENEMY + s.enemy, 0);
    }
}

static void bombs(void)
{
    uint8_t n;

    for (n = 0; n != BOMBS; ++n) {
        see(see_bombs + n, s.bombs + n);
        put(see_bombs[n].y - 2, see_bombs[n].x - 2, PAT_OWN + ((blink >> 2) + n & 1 ? OWN_BOMB1 : OWN_BOMB2), 0);
    }
}

static void rocks(void)
{
    uint8_t n;

    for (n = 0; n != ROCKS; ++n) {
        see(see_rocks + n, (const spot_t *)&s.rocks[n]);
        put(see_rocks[n].y, see_rocks[n].x, PAT_ROCK + s.rock_pic[n], 0);
    }
}

static void sparks(void)
{
    uint8_t n;

    for (n = 0; n != SPARKS; ++n)
        put(s.sparks[n].y, s.sparks[n].x, PAT_OWN + OWN_SPARK1 + (uint8_t)(n + (blink >> 2)) % 3, 0);
}

static void dock(uint8_t flame)
{
    put(s.dock, 0, PAT_SHIP, 0);
    if (flame)
        put(s.dock + 14, 1, PAT_OWN + (blink & 2 ? OWN_FLAME1 : OWN_FLAME2), 0);
}

static void cave(void)
{
    see(&see_man, &s.man);
    see(&see_alien, &s.alien);
    see(&see_bolt, &s.bolt);
    put(see_man.y, see_man.x, PAT_MAN + s.man_pic, 0);
    if (s.bolt_time)
        put(see_bolt.y - 1, see_bolt.x - 1, PAT_OWN + (blink & 4 ? OWN_BOLT1 : OWN_BOLT2), 0);
    put(see_alien.y, see_alien.x, PAT_ALIEN, 0);
    if (!s.got)
        put(0xAC, 0x7A, PAT_GEM + s.gem_pic, 0);
    dock(0);
}

/* --- the numbers ----------------------------------------------------------- */

static uint16_t told_score, told_best;
static uint8_t told_lives, told_hold;

static void numbers(void)
{
    if (fresh || told_score != s.score)
        number5(0, 0, told_score = s.score, TEXT_WHITE);
    if (fresh || told_best != s.best)
        number5(0, 15, told_best = s.best, TEXT_GOLD);
    if (fresh || told_lives != s.lives)
        letter(0, 31, '0' + (told_lives = s.lives) % 10, TEXT_BLUE);
}

/* --- the menus ------------------------------------------------------------- */

/* Through a pointer, as BANK_ARRAY in game.h. */
static const uint8_t wave_room[16] = { 0, 1, 2, 3, 4, 4, 5, 5, 5, 5, 4, 4, 3, 2, 1, 0 };
static const uint8_t *const wave = wave_room;

static void menu(void)
{
    uint8_t t = blink >> 3;

    put_large(146 + (wave[t & 15] >> 1), 18, PAT_SHIP, 0x0A);
    put_large(174 + (wave[t & 15] >> 1), 20, PAT_OWN + (blink & 2 ? OWN_FLAME1 : OWN_FLAME2), 0x0A);
    put_large(56 + wave[t & 15], 18, PAT_ENEMY, 0x0A);
    put_large(100 + wave[t + 8 & 15], 18, PAT_ENEMY + 2, 0x0A);
    put_large(84 + wave[t + 8 & 15], 212, PAT_ENEMY + 1, 0x0A);
    put_large(126 + wave[t & 15], 212, PAT_ENEMY + 3, 0x0A);
}

/* --- a frame --------------------------------------------------------------- */

static uint8_t shown_front;

static uint8_t scene_of(uint8_t stage)
{
    switch (stage) {
    case STAGE_SPACE:
    case STAGE_CLIMB:
        return SCENE_SPACE;
    case STAGE_ROCKS:
        return SCENE_ROCKS;
    case STAGE_LAND:
    case STAGE_MAZE:
    case STAGE_LEAVE:
        return SCENE_MAZE;
    }
    return scene;                       /* a burst and the end stay where they are */
}

void *view_start(void)
{
    draw_start();
    return 0;
}

void *view_frame(void)
{
    uint8_t want;
    static uint8_t level;

    ++blink;
    out = sprite_bytes;
    used = 0;
    fresh = 0;
    if (front) {
        if (shown_front != front) {
            if (scene != SCENE_TITLE)
                scene_set(SCENE_TITLE, 0);
            sp_spr_clip_set(0, 255, 0, 191);
            texts(front == FRONT_SELECT);
        }
        menu();
    } else {
        want = scene_of(s.stage);
        if (shown_front) {
            text_clear();
            /* as in the original, nothing shows in the rows of the numbers */
            sp_spr_clip_set(0, 255, 16, 191);
            fresh = 1;
        }
        if (want != scene || level != s.level) {
            scene_set(want, s.level);
            level = s.level;
            fresh = 1;
        }
        if (see_stage != s.stage) {
            see_stage = s.stage;
            fresh = 1;
        }
        numbers();
        if (told_hold != held)
            word_hold(told_hold = held);
        if (scene == SCENE_SPACE && blink % 3 == 0 && !held)
            scroll_y = scroll_y ? scroll_y - 1 : 191;
        switch (s.stage) {
        case STAGE_SPACE:
            humming = !held;
            player(1);
            if (s.shot)
                put(s.shot_at.y - 2, s.shot_at.x - 7, PAT_OWN + OWN_SHOT, 0);
            explosion();
            ships();
            bombs();
            stars();
            break;
        case STAGE_CLIMB:
            player(1);
            explosion();
            stars();
            break;
        case STAGE_ROCKS:
            humming = !held;
            player(0);
            rocks();
            stars();
            break;
        case STAGE_LAND:
        case STAGE_LEAVE:
            humming = 0;
            dock(1);
            if (!s.got)
                put(0xAC, 0x7A, PAT_GEM + s.gem_pic, 0);
            put(s.alien.y, s.alien.x, PAT_ALIEN, 0);
            break;
        case STAGE_MAZE:
            humming = 0;
            cave();
            break;
        case STAGE_BURST:
            sparks();
            if (scene == SCENE_ROCKS)
                rocks();
            else {
                ships();
                bombs();
            }
            stars();
            break;
        case STAGE_OVER:
            humming = 0;
            put_large(s.end_at.y, s.end_at.x - 24, PAT_OVER, 0x14);
            stars();
            break;
        }
    }
    shown_front = front;
    memset(out, 0, (uint16_t)(SPRITES - used) * 5);
    /* a hidden sprite keeps its fifth byte */
    for (; used != SPRITES; ++used, out += 5)
        out[3] = 0x40;
    return 0;
}
