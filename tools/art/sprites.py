#!/usr/bin/env python3
"""Paints the sprites. usage: tools/art/sprites.py [SHEET.png]

The game's own pictures come from the tape in original/. This program paints
them into art/game/, which git ignores. Then run:

    tools/masks.py palette sprites art/game/ship.png
    tools/masks.py make

The small sprites of data/sprites.bin have no picture in the original. They are
drawn here from nothing, 256 bytes each, and scenes.py packs them."""
import os
import sys

from PIL import Image

sys.dont_write_bytecode = True
TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(TOP, 'tools', 'map'), os.path.join(TOP, 'tools')]
from tables import NAMES, OFFSET, FIRST  # noqa: E402

CLEAR = 0xE3
TAPE = os.path.join(TOP, 'original', 'Star Warrior (Currys).tzx')

# Ramps of 8 colours, dark to light, each colour in 3 bits: red, green, blue.
RAMPS = {
    'steel': '001 112 223 334 445 556 667 777',
    'red': '100 200 300 410 510 621 732 754',
    'cyan': '012 023 134 145 256 367 577 777',
    'green': '010 020 130 140 251 362 573 775',
    'orange': '100 210 320 430 540 650 762 775',
    'violet': '102 203 304 415 526 637 747 767',
    'rock': '100 211 311 322 432 543 654 765',
    'fire': '200 400 510 630 740 750 763 777',
    'blue': '001 002 013 124 235 346 457 677',
    'suit': '112 223 334 445 556 667 677 777',
    'slime': '010 021 031 141 251 461 672 774',
    'gold': '110 210 320 431 541 652 763 776',
}
AT = {name: 8 * n for n, name in enumerate(RAMPS)}


def rgb(c):
    return tuple(int(v) * 255 // 7 for v in c)


def palette():
    out = [(0, 0, 0)] * 256
    for name, ramp in RAMPS.items():
        for n, c in enumerate(ramp.split()):
            out[AT[name] + n] = rgb(c)
    out[CLEAR] = (255, 0, 255)
    return out


def original(n):
    with open(TAPE, 'rb') as f:
        d = f.read()
    at = OFFSET + 0x7530 - FIRST + 32 * n
    return [[d[at + 2 * y + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(16)] for y in range(16)]


def outside(p):
    """The pixels that are behind the thing: clear, and joined to the edge."""
    out, todo = set(), [(y, x) for y in range(16) for x in range(16) if y in (0, 15) or x in (0, 15)]
    while todo:
        y, x = todo.pop()
        if (y, x) in out or not (0 <= y < 16 and 0 <= x < 16) or p[y][x]:
            continue
        out.add((y, x))
        todo += [(y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)]
    return out


def pit(p, y, x):
    """A clear pixel inside a thing is a mark, but not when it is part of the
    original's checker pattern, which stands for a grey."""
    return not p[y][x] and all(p[v][w] for v in (y - 1, y + 1) for w in (x - 1, x + 1) if 0 <= v < 16 and 0 <= w < 16)


def solid(p):
    """Paints a thing with light from the top left: ramp(y, x) names its material."""
    out = outside(p)

    def clear(y, x):
        return (y, x) in out or not (0 <= y < 16 and 0 <= x < 16)

    def paint(material):
        rows = [[CLEAR] * 16 for _ in range(16)]
        for y in range(16):
            for x in range(16):
                if clear(y, x):
                    continue
                v = 4
                v += 2 * (clear(y - 1, x) or clear(y, x - 1)) + (clear(y - 2, x) or clear(y - 1, x - 1))
                v -= 2 * (clear(y + 1, x) or clear(y, x + 1)) + (clear(y + 2, x) or clear(y + 1, x + 1))
                v -= 2 * pit(p, y, x)
                name, more = material(y, x)
                rows[y][x] = AT[name] + max(0 if name != 'steel' else 1, min(7, v + more))
        return rows
    return paint


def ship(p):
    def of(y, x):
        far = abs(x - 7)
        if far <= 1 and 5 <= y <= 9:
            return 'cyan', 1
        if far >= 6:
            return 'red', 1
        if y >= 12:
            return 'orange', 0
        return 'steel', 1
    return solid(p)(of)


def enemy1(p):
    def of(y, x):
        r = (y - 7.5) ** 2 + (x - 7) ** 2
        return ('red', 2) if r < 7 else ('steel', 0) if r < 34 else ('gold', 2)
    return solid(p)(of)


def enemy2(p):
    def of(y, x):
        far = abs(x - 7)
        return ('red', 2) if far <= 1 and 7 <= y <= 9 else ('gold', 1) if y >= 11 else ('green', 0)
    return solid(p)(of)


def enemy3(p):
    def of(y, x):
        if y < 3:
            return 'gold', 1
        if 3 <= y <= 7 and 3 <= x <= 11 and not p[y][x]:
            return 'cyan', 4
        return ('violet', 0) if y >= 9 else ('orange', 1)
    return solid(p)(of)


def enemy4(p):
    def of(y, x):
        if 6 <= y <= 8 and not p[y][x] and 5 <= x <= 10:
            return 'fire', 5
        r = abs(x - 7.5) + abs(y - 7.5)
        return ('violet', 1) if r < 7 else ('slime', 1)
    return solid(p)(of)


def rock(p):
    return solid(p)(lambda y, x: ('rock', 1 - max(-1, min(3, (x + y - 11) // 3))))


def man(p):
    def of(y, x):
        return ('gold', 2) if y == 2 and p[y][x] else ('suit', 2) if y < 6 else ('orange', 1)
    return solid(p)(of)


def alien(p):
    rows = solid(p)(lambda y, x: ('slime', 0))
    # an eye, of our own: the original has a gap there
    for y, x, c in ((3, 6, 'fire'), (3, 7, 'fire'), (4, 6, 'fire'), (4, 7, 'fire'), (4, 5, 'fire'), (5, 6, 'fire')):
        rows[y][x] = AT[c] + 7
    rows[4][6] = AT['red'] + 2
    rows[4][7] = AT['red'] + 2
    return rows


def gem(p):
    return [[(AT['cyan'] + (7 if p[y][x] and abs(y - 4) + abs(x - 4) < 2 else 5 if y + x < 9 else 3)) if p[y][x] else CLEAR
             for x in range(16)] for y in range(16)]


def boom(p):
    rows = [[CLEAR] * 16 for _ in range(16)]
    for y in range(16):
        for x in range(16):
            r = ((y - 7.5) ** 2 + (x - 7.5) ** 2) ** 0.5
            near = sum(p[v][w] for v in range(max(0, y - 1), min(16, y + 2)) for w in range(max(0, x - 1), min(16, x + 2)))
            if p[y][x]:
                rows[y][x] = AT['fire'] + max(1, min(7, 8 - int(r * 0.8)))
            elif r < 6 and near >= 5:
                rows[y][x] = AT['fire'] + max(0, 5 - int(r * 0.8))
    return rows


def over(p):
    return [[AT['fire'] + 7 - (y % 8) // 2 * 2 + (y % 8 == 7) if p[y][x] else CLEAR for x in range(16)] for y in range(16)]


PAINT = {'ship': ship, 'enemy1': enemy1, 'enemy2': enemy2, 'enemy3': enemy3, 'enemy4': enemy4, 'alien': alien, 'over': over}


def painted(n):
    name = NAMES[n]
    how = PAINT.get(name) or {'boom': boom, 'rock': rock, 'man': man, 'gem': gem}[name[:-1]]
    return how(original(n))


# Our own small sprites. A letter is a ramp and a digit is the step in it, so a
# pixel is two characters. '..' is clear. The rest of the 16 x 16 pixels is clear.
KEYS = {'S': 'steel', 'R': 'red', 'C': 'cyan', 'G': 'green', 'O': 'orange', 'V': 'violet', 'F': 'fire', 'B': 'blue', 'L': 'slime'}
OWN = [
    ('flame1', 5, 0, 'F6F7F6 F5F7F5 F3F6F3 ..F4.. ..F2..'),
    ('flame2', 5, 0, 'F5F7F5 F4F7F4 F3F6F3 F1F5F1 ..F3.. ..F1..'),
    ('shot', 7, 0, 'C7 C7 C6 C6 C5 C4 C3 C2'),
    ('bomb1', 0, 0, '..R5R5.. R5F7F6R4 R5F6F4R3 R4F4R3R2 ..R3R2..'),
    ('bomb2', 0, 0, '..F4F4.. F4F7F7F3 F4F7F6F2 F3F5F3F1 ..F2F1..'),
    ('star1', 0, 0, 'B5'),
    ('star2', 0, 0, 'S5'),
    ('star3', 0, 0, '..B4.. B4S7B4 ..B4..'),
    ('spark1', 0, 0, 'F7F6 F6F4'),
    ('spark2', 0, 0, 'F5F4 F4F2'),
    ('spark3', 0, 0, 'C7C5 C5C3'),
    ('bolt1', 0, 0, '..V5.. V5V7V4 ..V4..'),
    ('bolt2', 0, 0, 'V4..V4 ..V7.. V4..V4'),
]


def own(at_x, at_y, text):
    rows = [[CLEAR] * 16 for _ in range(16)]
    for y, line in enumerate(text.split()):
        for x in range(len(line) // 2):
            c = line[2 * x:2 * x + 2]
            if c != '..':
                rows[at_y + y][at_x + x] = AT[KEYS[c[0]]] + int(c[1])
    return rows


def png(rows, path):
    im = Image.new('P', (16, 16))
    im.putpalette([v for c in palette() for v in c])
    im.putdata([v for r in rows for v in r])
    im.save(path)


def main():
    os.makedirs(os.path.join(TOP, 'art', 'game'), exist_ok=True)
    all_ = []
    for n, name in NAMES.items():
        all_.append(painted(n))
        png(all_[-1], os.path.join(TOP, 'art', 'game', name + '.png'))
    small = [own(x, y, text) for _, x, y, text in OWN]
    with open(os.path.join(TOP, 'data', 'sprites.bin'), 'wb') as f:
        for rows in small:
            f.write(bytes(v for r in rows for v in r))
    if len(sys.argv) > 1:
        pal, z = palette(), 5
        pairs = [(original(n), all_[k]) for k, n in enumerate(NAMES)] + [(None, r) for r in small]
        sheet = Image.new('RGB', (10 * 17 * z, (2 * 2 + 2) * 17 * z), (60, 60, 60))
        for k, (old, new) in enumerate(pairs):
            for y in range(16):
                for x in range(16):
                    row = k // 10
                    for up, rows in ((0, old), (1, new)):
                        if not rows:
                            continue
                        v = rows[y][x]
                        c = ((255,) * 3 if v else (0,) * 3) if not up else (8, 8, 36) if v == CLEAR else pal[v]
                        line = 2 * row + up if row < 2 else 4 + row - 2
                        x0, y0 = ((k % 10) * 17 + x) * z, (line * 17 + y) * z
                        sheet.paste(c, (x0, y0, x0 + z, y0 + z))
        sheet.save(sys.argv[1])


if __name__ == '__main__':
    main()
