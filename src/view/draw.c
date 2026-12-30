/* Layer 2 and the letters. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "palette/palette.h"
#include "sprite/sprite.h"
#include "view.h"

uint8_t scene;

#define MAP WIN_B                       /* the tilemap: 32 rows of 40 cells of 2 bytes */
#define LETTERS (WIN_B + 0x0C00)        /* the pictures of the letters */
#define ROW0 4                          /* where the 256 x 192 pixels start in the map */
#define COL0 4

/* --- letters --------------------------------------------------------------- */

void letter(uint8_t row, uint8_t col, char c, uint8_t ink)
{
    uint8_t *p = MAP + (uint16_t)(row + ROW0) * 80 + (uint8_t)((col + COL0) << 1);

    p[0] = c - 32;
    p[1] = ink;
}

void number5(uint8_t row, uint8_t col, uint16_t n, uint8_t ink)
{
    uint8_t k;

    for (k = 5; k; ) {
        --k;
        letter(row, col + k, '0' + (uint8_t)(n % 10), ink);
        n /= 10;
    }
}

void text_clear(void)
{
    memset(MAP, 0, 32 * 80);
}

/* The original has its texts in its code: a call of 3 bytes, the column and the
 * row, then the letters up to 0xFF. */
static uint8_t text_get(uint16_t *at, uint8_t *col, uint8_t *row, char *to)
{
    const uint8_t *p;
    uint8_t n = 0;

    window_a(DATA_GAME);
    p = WIN_A + *at;
    if (*p == 0xCD) {
        *col = p[3];
        *row = p[4];
        for (p += 5; *p != 0xFF && n != 32; ++p)
            to[n++] = *p;
        *at = p + 1 - WIN_A;
    }
    windows_off();
    return n;
}

static const uint8_t title_ink[] = { TEXT_WHITE, TEXT_GOLD, TEXT_BLUE, TEXT_WHITE, TEXT_WHITE, TEXT_WHITE, TEXT_WHITE,
                                     TEXT_WHITE, TEXT_GOLD, TEXT_GOLD };

void texts(uint8_t select)
{
    uint16_t at = select ? DAT_SELECT : DAT_TITLE;
    uint8_t n, k, col, row, line = 0, ink;
    char text[32];

    text_clear();
    if (!select)
        text_get(&at, &col, &row, text);        /* the name of the game: the logo has it */
    while ((n = text_get(&at, &col, &row, text)) != 0) {
        row += select ? 9 : 3;
        ink = select ? (line ? TEXT_WHITE : TEXT_BLUE) : title_ink[line];
        for (k = 0; k != n; ++k)
            letter(row, col + k, text[k], ink);
        ++line;
        if (line == sizeof title_ink || select && line == 3)
            break;
    }
}

/* While the player holds the game: the last word of the texts of the title. */
void word_hold(uint8_t on)
{
    const uint8_t *p;
    char text[4];
    uint8_t k;

    window_a(DATA_GAME);
    p = WIN_A + DAT_TITLE + LEN_TITLE - 5;
    for (k = 0; k != 4; ++k)
        text[k] = p[k];
    windows_off();
    for (k = 0; k != 4; ++k)
        letter(12, 14 + k, on ? text[k] : ' ', TEXT_GOLD);
}

/* --- backdrops ------------------------------------------------------------- */

static void colours_load(uint8_t which, uint8_t select)
{
    window_a(PAGE_PALETTES);
    sp_pal_9bit_load(select, 0, WIN_A + ((uint16_t)which << 9), 0);
    windows_off();
}

static const uint8_t scene_page[] = { 0, PAGE_TITLE, PAGE_SPACE, PAGE_ROCKS, PAGE_MAZE };
static const uint8_t scene_palette[] = { 0, PALETTE_TITLE, PALETTE_SPACE, PALETTE_ROCKS, PALETTE_MAZE };

/* Layer 2 shows the pages of the backdrop where they are, so nothing moves. */
void scene_set(uint8_t which, uint8_t level)
{
    if (which == SCENE_TITLE)
        level = 0;
    ZXN_NEXTREGA(REG_DISPLAY_CONTROL, ZXN_READ_REG(REG_DISPLAY_CONTROL) & 0x7F);
    colours_load(scene_palette[which] + (level & 3), RPC_SELECT_LAYER_2_PALETTE_0);
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, scene_page[which] >> 1);
    scroll_y = 0;
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_Y, 0);
    ZXN_NEXTREGA(REG_DISPLAY_CONTROL, ZXN_READ_REG(REG_DISPLAY_CONTROL) | 0x80);
    scene = which;
}

static uint8_t is_wall(uint8_t r, uint8_t c)
{
    if (r > 23 || c > 31)
        return 1;
    return maze[((uint16_t)r << 5) + c];
}

/* One cell of the maze. MMU2 has its place in the backdrop, MMU3 the wall. */
static void wall_draw(uint8_t r, uint8_t c)
{
    uint8_t *to = WIN_A + ((uint16_t)(r & 3) << 11) + ((uint16_t)c << 3), *p;
    const uint8_t *from;
    uint8_t y;

    if (!is_wall(r, c)) {
        if (r > 5 && is_wall(r - 1, c)) {               /* the shadow of the wall above */
            memset(to, MAZE_CAVE_FIRST, 8);
            memset(to + 256, MAZE_CAVE_FIRST, 8);
            memset(to + 512, MAZE_CAVE_FIRST, 8);
        }
        return;
    }
    from = WIN_B + MARK_WALL + ((uint16_t)(r & 3) << 8) + ((c & 3) << 3);
    for (y = 0, p = to; y != 8; ++y, p += 256, from += 32)
        memcpy(p, from, 8);
    if (!is_wall(r, c - 1))
        for (y = 0, p = to; y != 8; ++y, p += 256)
            p[0] = MAZE_WALL_FIRST + 5;
    if (!is_wall(r, c + 1))
        for (y = 0, p = to + 7; y != 8; ++y, p += 256)
            p[0] = MAZE_WALL_FIRST;
    if (!is_wall(r - 1, c)) {
        memset(to, MAZE_WALL_FIRST + 6, 8);
        memset(to + 256, MAZE_WALL_FIRST + 5, 8);
    }
    if (!is_wall(r + 1, c)) {
        memset(to + 6 * 256, MAZE_WALL_FIRST + 1, 8);
        memset(to + 7 * 256, MAZE_WALL_FIRST, 8);
    }
}

/* The name of the game, in our own large letters, over the backdrop of the title. */
static void logo_draw(void)
{
    char have[8];
    uint16_t at = DAT_TITLE;
    uint8_t n, k, i, y, w, col, row, x = 12;
    char text[32];
    const uint8_t *from;
    uint8_t *to;

    strcpy(have, LOGO_LETTERS);
    n = text_get(&at, &col, &row, text);
    for (k = 0; k != n; ++k) {
        if (text[k] == ' ') {
            if (k && text[k - 1] == ' ')
                x += 12;
            continue;
        }
        for (i = 0; have[i] && have[i] != text[k]; ++i)
            ;
        if (!have[i])
            continue;
        window_a(PAGE_TITLE);
        window_b(PAGE_MARKS);
        from = WIN_B + MARK_LOGO + (uint16_t)i * 480;
        for (y = 0; y != 24; ++y) {
            to = WIN_A + ((uint16_t)(y + 6) << 8) + x;
            for (w = 20; w; --w, ++to, ++from)
                if (*from != PIC_TRANSPARENT)
                    *to = *from;
        }
        windows_off();
        x += 20;
    }
}

void draw_start(void)
{
    uint8_t r, c;

    for (r = 2; r != 24; ++r) {
        window_a(PAGE_MAZE + (r >> 2));
        window_b(PAGE_MARKS);
        for (c = 0; c != 32; ++c)
            wall_draw(r, c);
    }
    windows_off();
    logo_draw();

    text_clear();
    window_a(PAGE_MARKS);
    memcpy(LETTERS, WIN_A + MARK_LETTERS, 2048);
    windows_off();
    colours_load(PALETTE_LETTERS, RPC_SELECT_TILEMAP_PALETTE_0);

    ZXN_NEXTREG(REG_TILEMAP_BASE_ADDRESS, 0x20);        /* 0x6000 */
    ZXN_NEXTREG(REG_TILE_DEFINITIONS_BASE_ADDRESS, 0x2C);       /* 0x6C00 */
    ZXN_NEXTREG(REG_TILEMAP_TRANSPARENCY_INDEX, 0);
    ZXN_NEXTREG(REG_TILEMAP_CONTROL, RTC_ENABLE_TILEMAP);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, PIC_TRANSPARENT);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    /* sprites on, the lowest number on top. The letters are over the sprites,
     * and the sprites over Layer 2 */
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x51);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, PIC_TRANSPARENT);
}
