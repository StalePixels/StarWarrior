/* The rules of the game. They have no hardware in them, so test/rules builds
 * them for the computer. docs/map.md has each rule. The drawing reads this
 * state and never changes it. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define SHIPS 8
#define ROCKS 15
#define BOMBS 10
#define STARS 20
#define SPARKS 60

/* The numbers of the pictures in the table of the original. */
#define PIC_N_SHIP 0
#define PIC_N_BOOM 3            /* 4 of them */
#define PIC_N_BLANK 8
#define PIC_N_ROCK 10           /* 4 of them */
#define PIC_N_MAN 14            /* 3 of them */
#define PIC_N_ALIEN 17
#define PIC_N_GEM 18            /* 2 of them */
#define PIC_N_OVER 20
#define PIC_N_ENEMY 21          /* 4 of them */

typedef struct { uint8_t y, x; } spot_t;
typedef struct { uint8_t y, x, f; } mob_t;
#define DEAD 0x80               /* in f of an enemy ship */

/* What the picture shows. */
#define STAGE_SPACE 0
#define STAGE_CLIMB 1           /* the ship flies up, to the top of the rocks */
#define STAGE_ROCKS 2
#define STAGE_LAND 3            /* the ship comes down beside the maze */
#define STAGE_MAZE 4
#define STAGE_LEAVE 5
#define STAGE_BURST 6           /* the ship is in pieces */
#define STAGE_OVER 7

/* The keys, as the rules want them. */
#define K_RIGHT 1
#define K_LEFT 2
#define K_DOWN 4
#define K_UP 8
#define K_FIRE 16

/* The words are first, so the computer and the Next have the same places. */
typedef struct {
    uint16_t score, best;
    uint8_t seed0, seed1, seed2;        /* the random number, and the noise */
    uint8_t lives, level, left;         /* left: enemy ships to shoot */
    uint8_t stage, over;
    uint8_t enemy;                      /* 0 to 3: the picture of the enemy ships */
    spot_t ship;
    uint8_t shot;                       /* the player's shot flies */
    spot_t shot_at;
    uint8_t boom;                       /* steps that an explosion still has */
    spot_t boom_at;
    uint8_t boom_pic;                   /* 0 to 3 */
    mob_t ships[SHIPS];
    mob_t rocks[ROCKS];
    uint8_t rock_pic[ROCKS];
    spot_t bombs[BOMBS];
    spot_t stars[STARS];
    spot_t sparks[SPARKS];
    spot_t man, alien, bolt;
    uint8_t man_pic, alien_dir;
    uint8_t bolt_time, bolt_dir;        /* bolt_time 0: no bolt */
    uint8_t gem_pic, got;               /* got: the man has the crystal */
    uint8_t dock;                       /* the row of the ship beside the maze */
    spot_t end_at;                      /* the text at the end of a game */
} state_t;

extern state_t s;

/* The collision map: the pixels of the original's screen, 32 bytes a row, and
 * its first 32 bytes of ROM, which a shot above the play area meets. */
#define SCREEN_ROWS 192
extern uint8_t screen[SCREEN_ROWS * 32];
extern uint8_t rom_row[32];

/* From the player's file: 25 pictures of 32 bytes, and the maze, 22 rows of
 * 32 cells from row 2. */
#define PICTURES 25
extern uint8_t pictures[PICTURES * 32];
extern uint8_t maze[24 * 32];           /* 1: a wall */
#define MAZE_WALL 0x36

/* --- what the rules need from the program ----------------------------------*/

/* The original's time goes by, in units of 16 T-states of 3.5 MHz. */
void spend(uint16_t t);
/* The keys that are down, K_*. It also does the hold. */
uint8_t keys_read(void);
#define QUIT_SPACE 0
#define QUIT_ZERO 1
uint8_t quit_read(uint8_t key);

/* Something happened that has a sound. */
enum { S_FIRE, S_BOOM, S_BURST, S_CLIMB, S_LAND, S_TOUCH, S_LEAVE, S_BOLT, S_GEM,
       S_CAUGHT, S_FREE, S_OVER, S_QUIET };
void sound(uint8_t n);

/* --- the game --------------------------------------------------------------*/

/* The level and the lives that a game starts with, for the tests: 0 and 3. */
extern uint8_t test_level, test_lives;

/* A whole game, from 3 lives to none. Returns 1 when the player ended it. */
uint8_t game_play(void);

void random_set(uint16_t seed);
uint8_t rnd(void);

#endif
