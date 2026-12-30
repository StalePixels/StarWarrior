/* What the parts of the program share. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"
#include "view/scenes.h"

/* --- banks and pages ------------------------------------------------------- */
#define RULES SP_BANK16(16)
#define VIEW SP_BANK16(17)
#define SPLASH SP_BANK16(22)     /* only for splash_show, at the start. Free after it, with old bytes in it */

#define PAGE_SCENES 49          /* data/scenes.bin: 27 pages, 49 to 75 */
#define PAGE_PALETTES PAGE_SCENES
#define PAGE_MARKS (PAGE_SCENES + 1)
#define PAGE_SMALL (PAGE_SCENES + 2)
#define PAGE_TITLE (PAGE_SCENES + 3)    /* 6 pages each. Layer 2 shows them where they are */
#define PAGE_SPACE (PAGE_TITLE + 6)
#define PAGE_ROCKS (PAGE_SPACE + 6)
#define PAGE_MAZE (PAGE_ROCKS + 6)
/* 76 and 77 have the original's data, 78 the pictures (gfx/pictures.json) */

/* What is in PAGE_MARKS. */
#define MARK_LETTERS 0          /* 64 tiles of 32 bytes */
#define MARK_WALL 2048          /* 32 x 32 pixels */
#define MARK_LOGO 3072          /* letters of 20 x 24 pixels */

/* MMU2 and MMU3 are the windows for data. MMU3 is back at the tilemap, and
 * MMU2 at the system variables, when a function returns. */
#define WIN_A SP_PTR(0x4000)
#define WIN_B SP_PTR(0x6000)
#define window_a(page) ZXN_WRITE_MMU2(page)
#define window_b(page) ZXN_WRITE_MMU3(page)
#define windows_off() do { ZXN_WRITE_MMU2(10); ZXN_WRITE_MMU3(11); } while (0)

/* WORKAROUND(z88dk #3217): the plain form is  static type name[size];
 * An array in a 16K bank makes z80asm warn "integer range" where the code takes
 * the high byte of its address. Through a pointer it does not. */
#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *const name = name##_room

/* The patterns of the sprites: the pictures in the order of gfx/pictures.json,
 * then our own small ones, OWN_* in view/scenes.h. */
#define PAT_SHIP 0
#define PAT_BOOM 1
#define PAT_ROCK 5
#define PAT_MAN 9
#define PAT_ALIEN 12
#define PAT_GEM 13
#define PAT_OVER 15
#define PAT_ENEMY 16
#define PAT_OWN 20
#define OWN_PATTERNS 13

/* --- main memory: sys.c ---------------------------------------------------- */
#define SPRITES 128
extern uint8_t sprite_bytes[SPRITES * 5];       /* what the next picture has */
extern volatile uint8_t picture_ready;          /* the interrupt sends it and clears this */
extern uint8_t scroll_y;                        /* of Layer 2, 0 to 191, sent with the sprites */
extern volatile uint8_t ticks;                  /* interrupts */
extern uint8_t hz60;
extern uint8_t scenes_bad;
extern uint8_t held;                            /* the player holds the game */
extern uint8_t joystick;                        /* the keys 6 to 0 and the joystick */
extern uint8_t front;                           /* not a game but a menu: FRONT_* */
#define FRONT_NONE 0
#define FRONT_SELECT 1
#define FRONT_TITLE 2
extern uint16_t shown, missed;                  /* pictures, and frames without a new one */

void sys_load(void);
void sys_start(void);
void frame_next(void);          /* one picture, then the end of its frame */
#define ROW_A 0xFD              /* the high byte of the port of a half row of keys */
#define ROW_6 0xEF
#define ROW_H 0xBF
#define ROW_SPACE 0x7F
uint8_t row(uint8_t high);      /* the 5 keys of a half row that are down */

/* --- main memory: sound.c -------------------------------------------------- */
void sound_start(void);
void sound_tick(void);          /* the interrupt calls it 50 times a second */
extern volatile uint8_t humming;

/* --- bank rules ------------------------------------------------------------ */
void *rules_load(void);
void *rules_play(void);         /* returns 1 when the player ended the game */

/* --- bank view ------------------------------------------------------------- */
void *view_start(void);         /* once: the walls, the logo, the letters, the patterns */
void *view_frame(void);         /* makes the picture of the state */

#endif
