/* Inside the bank view. */
#ifndef VIEW_H
#define VIEW_H

#include "game.h"

/* draw.c */
extern uint8_t scene;                   /* SCENE_* */
#define SCENE_NONE 0
#define SCENE_TITLE 1
#define SCENE_SPACE 2
#define SCENE_ROCKS 3
#define SCENE_MAZE 4
void scene_set(uint8_t which, uint8_t level);
void draw_start(void);
void text_clear(void);
void letter(uint8_t row, uint8_t col, char c, uint8_t ink);
void number5(uint8_t row, uint8_t col, uint16_t n, uint8_t ink);
void texts(uint8_t select);             /* the texts of a menu, from the file */
void word_hold(uint8_t on);

/* The inks of the letters: the order of INKS in tools/art/scenes.py. */
#define TEXT_WHITE 0x00
#define TEXT_BLUE 0x10
#define TEXT_GOLD 0x20
#define TEXT_RED 0x30

#endif
