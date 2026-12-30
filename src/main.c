/* The start-up, then the menus and the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"
#include "splash/splash.h"

/* The game takes its first random number from the time that the player waits. */
static uint16_t luck;

static uint8_t menu(uint8_t which, uint8_t half_row, uint8_t keys)
{
    uint8_t k;

    front = which;
    while (row(half_row) & keys)
        frame_next();
    do {
        frame_next();
        luck = luck * 5 + ticks + 1;
        k = row(half_row) & keys;
    } while (!k);
    return k;
}

int main(void)
{
    intrinsic_di();
    sp_far16(splash_show, SPLASH);
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    sys_load();
    sp_far16(rules_load, RULES);
    sp_far16(view_start, VIEW);
    sys_start();
    for (;;) {
        /* the end of a game by the player goes back to here, with no best score */
        s.best = 0;
        joystick = menu(FRONT_SELECT, ROW_H, 0x0C) & 0x08;      /* K or J */
        do {
            menu(FRONT_TITLE, ROW_A, 0x02);                     /* S */
            front = FRONT_NONE;
            s.seed0 = (uint8_t)luck;
            s.seed1 = (uint8_t)(luck >> 8);
        } while (!(uint8_t)(uint16_t)sp_far16(rules_play, RULES));
    }
}
