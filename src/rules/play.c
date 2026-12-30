/* The way into this bank, and its data from the player's file. */
#include <string.h>
#include "game.h"


void *rules_load(void)
{
    uint16_t n;
    const uint8_t *p;

    window_a(DATA_GAME);
    window_b(DATA_GAME + 1);
    memcpy(pictures, WIN_A + DAT_PICTURES, sizeof pictures);
    p = WIN_A + DAT_MAZE;
    for (n = 0; n != LEN_MAZE; ++n)
        maze[2 * 32 + n] = p[n] == MAZE_WALL;
    windows_off();
    return 0;
}

void *rules_play(void)
{
    return (void *)(uint16_t)game_play();
}
