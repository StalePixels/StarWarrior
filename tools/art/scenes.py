#!/usr/bin/env python3
"""Draws the backdrops, the walls, the letters and the logo, and packs them with
the small sprites into data/scenes.bin. usage: tools/art/scenes.py [PREVIEW_FOLDER]

Nothing here comes from the original. data/scenes.bin has, in 8K pages:

    0       palettes: 512 bytes each, at PALETTE_* * 512
    1       the letters, 64 tiles of 32 bytes; the wall, 32 x 32 pixels; the logo, 8 letters of 20 x 24
    2       the small sprites, 256 bytes each
    3 to 26 the backdrops, 6 pages each: title, space, rocks, maze"""
import math
import os
import random
import sys

from PIL import Image

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sprites  # noqa: E402

TOP = sprites.TOP
W, H = 256, 192


def c3(text):
    return [tuple(int(v) for v in c) for c in text.split()]


class Scene:
    """A backdrop, with a palette of its own. ramp() adds colours and returns
    the index of the first."""

    def __init__(self):
        self.colours = [(0, 0, 0)]
        self.pix = [[0] * W for _ in range(H)]

    def ramp(self, text):
        at = len(self.colours)
        self.colours += c3(text)
        assert len(self.colours) < 0xE0
        return at

    def dot(self, x, y, c):
        if 0 <= y < H:
            self.pix[y][x % W] = c


def waves(seed, count, low, high, wrap_x=True):
    """A smooth field that joins with itself at all edges, from -1 to 1."""
    r = random.Random(seed)
    parts = []
    for _ in range(count):
        a, b = r.randint(-high, high), r.randint(-high, high)
        if abs(a) + abs(b) < low:
            a = low
        parts.append((a * 2 * math.pi / W, b * 2 * math.pi / H, r.uniform(0, 6.3), 1 / (1 + 0.6 * (abs(a) + abs(b)))))
    total = sum(p[3] for p in parts)

    def at(x, y):
        return sum(w * math.sin(a * x + b * y + c) for a, b, c, w in parts) / total * 1.8
    return at


def bands(v, steps):
    return max(0, min(steps - 1, int(v * steps)))


def stars(s, seed, count, ramp, free=lambda x, y: True, big=12):
    r = random.Random(seed)
    for n in range(count):
        x, y = r.randrange(W), r.randrange(H)
        if not free(x, y):
            continue
        s.dot(x, y, ramp + r.choice((0, 0, 1, 1, 2)))
        if n < big:
            s.dot(x, y, ramp + 3)
            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                s.dot(x + a, (y + b) % H, ramp + 1)


def ball(s, cx, cy, radius, ramp, steps, light=(-0.6, -0.7), belts=None, rim=None):
    lx, ly = light
    for y in range(int(cy - radius) - 1, int(cy + radius) + 2):
        for x in range(int(cx - radius) - 1, int(cx + radius) + 2):
            dx, dy = (x - cx) / radius, (y - cy) / radius
            d = dx * dx + dy * dy
            if d > 1 or not 0 <= x < W:
                continue
            z = math.sqrt(1 - d)
            v = max(0, dx * lx + dy * ly + z * 0.45) / 1.1
            if belts:
                v += belts(dx, dy, z)
            s.dot(x, y, ramp + bands(v, steps))
            if rim is not None and d > (1 - 1.6 / radius) ** 2 and v > 0.2:
                s.dot(x, y, rim)


def nebula(s, seed, ramp, steps, low=0.25, gain=0.75, free=lambda x, y: True):
    f, g = waves(seed, 9, 1, 3), waves(seed + 1, 14, 3, 8)
    for y in range(H):
        for x in range(W):
            if free(x, y):
                v = f(x, y) * 0.75 + g(x, y) * 0.35
                s.pix[y][x] = ramp + bands((v - low + 0.35) * gain, steps)


SPACE = ['000 001 001 002 012 013', '000 001 101 102 202 203', '000 010 011 011 021 022', '000 100 100 200 201 211']


def space():
    s = Scene()
    n = s.ramp(SPACE[0])
    nebula(s, 11, n, 6)
    stars(s, 5, 130, s.ramp('112 223 334 556'))
    ball(s, 206, 60, 13, s.ramp('001 012 013 123 134 245'), 6)
    ball(s, 44, 140, 7, s.ramp('100 201 211 312 422'), 5)
    return s, [[(n, c)] for c in SPACE]


def title():
    s = Scene()
    n = s.ramp('000 001 001 002 102 103 203')
    nebula(s, 23, n, 7, low=0.2)
    stars(s, 9, 150, s.ramp('112 223 445 777'))
    p = s.ramp('000 001 012 013 024 135 246 357')
    edge = s.ramp('467 577')
    wave = waves(4, 8, 2, 6)
    ball(s, 128, 430, 262, p, 8, light=(-0.35, -0.75),
         belts=lambda dx, dy, z: 0.10 * wave(dx * 330, dy * 900), rim=edge)
    ball(s, 217, 62, 19, s.ramp('100 201 311 412 523 634 745'), 7,
         belts=lambda dx, dy, z: 0.07 * math.sin(dy * 11 + dx * 2))
    # a ring round the small planet, behind it at the top
    ring = s.ramp('312 423 645')
    for k in range(720):
        a = k * math.pi / 360
        for q, c in ((27, 0), (28, 1), (29, 2), (31, 0)):
            x, y = q * math.cos(a), q * 0.26 * math.sin(a)
            px, py = round(217 + x * 0.96 + y * 0.28), round(62 + y * 0.96 - x * 0.28)
            if math.sin(a) > 0 or (px - 217) ** 2 + (py - 62) ** 2 > 361:
                s.dot(px, py, ring + c)
    return s, [[]]


ROCKS = ['100 210 310 320 431 541 652', '010 020 021 131 142 253 364', '101 201 202 312 413 524 635', '001 011 012 123 134 245 356']
AIR = ['211 422', '032 254', '213 435', '113 246']


def rocks():
    s = Scene()
    n = s.ramp('000 001 001 002 012')
    nebula(s, 31, n, 5, low=0.3)
    stars(s, 77, 140, s.ramp('112 223 334 556'))
    p, a = s.ramp(ROCKS[0]), s.ramp(AIR[0])
    wave, small = waves(8, 9, 2, 6), waves(9, 12, 6, 14)

    def belts(dx, dy, z):
        return 0.16 * wave(dx * 420, dy * 1300) + 0.09 * small(dx * 420, dy * 1300)
    for grow, c in ((7, 0), (3, 1)):
        for y in range(H):
            for x in range(W):
                if (x - 128) ** 2 + (y - 392) ** 2 < (242 + grow) ** 2:
                    s.pix[y][x] = a + c
    ball(s, 128, 392, 242, p, 7, light=(-0.3, -0.75), belts=belts)
    # craters on the ground
    r = random.Random(3)
    for _ in range(26):
        x, y = r.randrange(8, 248), r.randrange(160, 190)
        if (x - 128) ** 2 + (y - 392) ** 2 > 232 ** 2:
            continue
        w = r.randint(3, 8)
        for dy in range(-w // 2, w // 2 + 1):
            for dx in range(-w, w + 1):
                d = (dx / w) ** 2 + (dy / (w * 0.45)) ** 2
                if d <= 1:
                    s.dot(x + dx, y + dy, p + (1 if d < 0.55 else 2 if dy < 0 else 5))
    return s, [[(p, ROCKS[k]), (a, AIR[k])] for k in range(4)]


SKY = ['101 201 302 412 522 632 742', '001 002 013 024 135 246 356', '010 011 021 032 143 254 365', '100 200 300 410 520 630 741']
CAVE = ['000 100 101 201', '000 001 011 012', '000 010 011 021', '000 001 101 102']
WALL = ['100 210 211 321 432 543 654', '001 012 112 223 334 445 667', '010 020 121 231 342 453 565', '101 201 302 312 423 534 645']


def maze():
    s = Scene()
    k = s.ramp(SKY[0])
    c = s.ramp(CAVE[0])
    w = s.ramp(WALL[0])
    assert w == MAZE_WALL
    hill = waves(6, 6, 1, 5)
    for y in range(40):
        for x in range(W):
            s.pix[y][x] = k + min(6, y * 7 // 40)
    stars(s, 14, 24, s.ramp('445 556 667 777'), lambda x, y: y < 18, big=0)
    # a far sun, then two rows of hills, darker than the sky
    ball(s, 188, 22, 9, s.ramp('740 750 763 775'), 4, light=(-0.4, -0.5))
    for far, base, step in ((0, 27, 2), (90, 33, 0)):
        for x in range(W):
            top = round(base - 6 * hill(x + far, far * 2) - 2 * abs((x // 3 + far) % 14 - 7) / 7)
            for y in range(max(12, top), 40):
                s.pix[y][x] = k + step
    rock = waves(40, 8, 2, 5)
    for y in range(40, H):
        for x in range(W):
            s.pix[y][x] = c + bands(0.42 + 0.36 * rock(x, y), 4)
    return s, [[(k, SKY[n]), (c, CAVE[n]), (w, WALL[n])] for n in range(4)]


MAZE_WALL = 12          # the first index of the wall's 7 colours: MAZE_WALL in src/view


def wall():
    """32 x 32 pixels of cut stone, 16 x 8 each block. The program draws the
    light and the dark edges where the wall ends."""
    rows = [[0] * 32 for _ in range(32)]
    r = random.Random(12)
    for by in range(4):
        for bx in range(-1, 3):
            face = r.choice((3, 3, 2, 3))
            x0, y0 = bx * 16 + (by & 1) * 8, by * 8
            for y in range(8):
                for x in range(16):
                    v = 1 if y == 7 or x == 15 else 4 if y == 0 or x == 0 else face
                    if 0 <= x0 + x < 32:
                        rows[y0 + y][x0 + x] = v
    return [v + MAZE_WALL for row in rows for v in row]


# --- letters -----------------------------------------------------------------

GLYPHS = {
    'A': '.####. ##..## ##..## ###### ##..## ##..## ##..##', 'B': '#####. ##..## ##..## #####. ##..## ##..## #####.',
    'C': '.####. ##..## ##.... ##.... ##.... ##..## .####.', 'D': '####.. ##.##. ##..## ##..## ##..## ##.##. ####..',
    'E': '###### ##.... ##.... #####. ##.... ##.... ######', 'F': '###### ##.... ##.... #####. ##.... ##.... ##....',
    'G': '.####. ##..## ##.... ##.### ##..## ##..## .#####', 'H': '##..## ##..## ##..## ###### ##..## ##..## ##..##',
    'I': '.####. ..##.. ..##.. ..##.. ..##.. ..##.. .####.', 'J': '..#### ....## ....## ....## ##..## ##..## .####.',
    'K': '##..## ##.##. ####.. ###... ####.. ##.##. ##..##', 'L': '##.... ##.... ##.... ##.... ##.... ##.... ######',
    'M': '##...## ###.### ####### ##.#.## ##...## ##...## ##...##', 'N': '##..## ###.## ###### ##.### ##..## ##..## ##..##',
    'O': '.####. ##..## ##..## ##..## ##..## ##..## .####.', 'P': '#####. ##..## ##..## #####. ##.... ##.... ##....',
    'Q': '.####. ##..## ##..## ##..## ##.### ##.##. .###.#', 'R': '#####. ##..## ##..## #####. ####.. ##.##. ##..##',
    'S': '.####. ##..## ##.... .####. ....## ##..## .####.', 'T': '###### ..##.. ..##.. ..##.. ..##.. ..##.. ..##..',
    'U': '##..## ##..## ##..## ##..## ##..## ##..## .####.', 'V': '##..## ##..## ##..## ##..## ##..## .####. ..##..',
    'W': '##...## ##...## ##...## ##.#.## ####### ###.### ##...##', 'X': '##..## ##..## .####. ..##.. .####. ##..## ##..##',
    'Y': '##..## ##..## .####. ..##.. ..##.. ..##.. ..##..', 'Z': '###### ....## ...##. ..##.. .##... ##.... ######',
    '0': '.####. ##..## ##.### ###### ###.## ##..## .####.', '1': '..##.. .###.. ..##.. ..##.. ..##.. ..##.. .####.',
    '2': '.####. ##..## ....## ..###. .##... ##.... ######', '3': '.####. ##..## ....## ..###. ....## ##..## .####.',
    '4': '...##. ..###. .####. ##.##. ###### ...##. ...##.', '5': '###### ##.... #####. ....## ....## ##..## .####.',
    '6': '.####. ##.... ##.... #####. ##..## ##..## .####.', '7': '###### ....## ...##. ..##.. ..##.. .##... .##...',
    '8': '.####. ##..## ##..## .####. ##..## ##..## .####.', '9': '.####. ##..## ##..## .##### ....## ....## .####.',
    '.': '...... ...... ...... ...... ...... ..##.. ..##..',
}


def letters():
    """Tiles 32 to 95 of ASCII, as tiles 0 to 63, with 4 bits a pixel: 0 clear, 1 the
    shadow, 2 to 8 a colour for each row."""
    out = bytearray()
    for n in range(64):
        g = GLYPHS.get(chr(32 + n))
        rows = [[0] * 8 for _ in range(8)]
        if g:
            for y, line in enumerate(g.split()):
                for x, v in enumerate(line):
                    if v == '#' and y < 6:
                        rows[y + 1][x + 1] = 1
            for y, line in enumerate(g.split()):
                for x, v in enumerate(line):
                    if v == '#':
                        rows[y][x] = 2 + y
        for r in rows:
            out += bytes(r[x] << 4 | r[x + 1] for x in range(0, 8, 2))
    return bytes(out)


LOGO = 'STARWIO'
LOGO_FIRST = 0xE8       # of 8 colours


def logo():
    """The letters of the logo, 20 x 24, from 9 x 12 squares of 2 pixels."""
    shapes = {
        'S': '.#######. ######### ###...### ###...... ########. ######### .######## ......### ###...### ######### .#######. .........',
        'T': '######### ######### ######### ...###... ...###... ...###... ...###... ...###... ...###... ...###... ...###... .........',
        'A': '.#######. ######### ###...### ###...### ###...### ######### ######### ###...### ###...### ###...### ###...### .........',
        'R': '########. ######### ###...### ###...### ######### ########. ######... ###.###.. ###.####. ###..#### ###...### .........',
        'W': '###...### ###...### ###...### ###...### ###.#.### ######### ######### ######### ####.#### ###...### ##.....## .........',
        'I': '.#######. .#######. ...###... ...###... ...###... ...###... ...###... ...###... ...###... .#######. .#######. .........',
        'O': '.#######. ######### ###...### ###...### ###...### ###...### ###...### ###...### ###...### ######### .#######. .........'}
    out = bytearray()
    for ch in LOGO:
        rows = shapes[ch].split()
        assert len(rows) == 12 and all(len(r) == 9 for r in rows), ch

        def is_on(y, x):
            return 0 <= y < 24 and 0 <= x < 18 and rows[y // 2][x // 2] == '#'
        for y in range(24):
            for x in range(20):
                if is_on(y, x):
                    # bright metal above a dark line, warm below it
                    v = (5, 5, 6, 6, 7, 3, 2, 3, 4, 5, 5)[y // 2]
                    if not is_on(y - 1, x) or not is_on(y, x - 1):
                        v = 7
                    elif not is_on(y + 1, x) or not is_on(y, x + 1):
                        v = 1
                    out.append(LOGO_FIRST + v)
                else:
                    out.append(LOGO_FIRST if is_on(y - 1, x - 1) or is_on(y - 2, x - 2) else sprites.CLEAR)
    return bytes(out)


LOGO_RAMP = '001 210 420 640 750 764 776 777'
INKS = {'white': '223 777 777 667 667 556 445 445', 'blue': '001 577 467 357 356 246 135 135',
        'gold': '100 776 775 763 652 541 430 430', 'red': '100 765 754 732 621 510 410 410'}


def nine(colours):
    """The 9-bit form of the framework."""
    out = bytearray()
    for r, g, b in colours:
        out += bytes((r << 5 | g << 2 | b >> 1, b & 1))
    return bytes(out)


def full(scene, change):
    colours = list(scene.colours) + [(0, 0, 0)] * (256 - len(scene.colours))
    for at, text in change:
        for n, c in enumerate(c3(text)):
            colours[at + n] = c
    for n, c in enumerate(c3(LOGO_RAMP)):
        colours[LOGO_FIRST + n] = c
    colours[sprites.CLEAR] = (7, 0, 7)
    return colours


def main():
    made = [title(), space(), rocks(), maze()]
    palettes, names = b'', []
    for (scene, changes), name in zip(made, ('TITLE', 'SPACE', 'ROCKS', 'MAZE')):
        names.append((name, len(palettes) // 512))
        for change in changes:
            palettes += nine(full(scene, change))
    names.append(('LETTERS', len(palettes) // 512))
    tiles = [(0, 0, 0)] * 256
    for k, ink in enumerate(INKS.values()):
        for n, c in enumerate(c3(ink)):
            tiles[16 * k + 1 + n] = c
    palettes += nine(tiles)
    with open(os.path.join(TOP, 'data', 'sprites.bin'), 'rb') as f:
        small = f.read()
    marks = letters() + bytes(wall()) + logo()
    pages = [palettes, marks, small]
    for scene, _ in made:
        data = bytes(v for row in scene.pix for v in row)
        pages += [data[n:n + 8192] for n in range(0, len(data), 8192)]
    out = b''
    for p in pages:
        assert len(p) <= 8192
        out += p.ljust(8192, b'\0')
    with open(os.path.join(TOP, 'data', 'scenes.bin'), 'wb') as f:
        f.write(out)
    with open(os.path.join(TOP, 'src', 'view', 'scenes.h'), 'w') as f:
        f.write('/* Written by tools/art/scenes.py. */\n#ifndef SCENES_H\n#define SCENES_H\n\n')
        f.write(f'#define SCENES_PAGES {len(pages)}\n#define MAZE_WALL_FIRST {MAZE_WALL}\n#define MAZE_CAVE_FIRST 8\n#define LOGO_LETTERS "{LOGO}"\n')
        for name, n in names:
            f.write(f'#define PALETTE_{name} {n}\n')
        for k, (name, *_) in enumerate(sprites.OWN):
            f.write(f'#define OWN_{name.upper()} {k}\n')
        f.write('\n#endif\n')
    if len(sys.argv) > 1:
        for (scene, changes), name in zip(made, ('title', 'space', 'rocks', 'maze')):
            for k, change in enumerate(changes[:2]):
                im = Image.new('P', (W, H))
                im.putpalette([v * 255 // 7 for c in full(scene, change) for v in c])
                im.putdata([v for row in scene.pix for v in row])
                im.save(os.path.join(sys.argv[1], f'{name}{k}.png'))


if __name__ == '__main__':
    main()
