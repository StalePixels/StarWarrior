#!/usr/bin/env python3
"""Paints the loading screen over the original's: tools/art/loading.py [PREVIEW.png]

It writes art/loading/screen.png, which git ignores. Then run:

    tools/masks.py palette loading art/loading/screen.png
    tools/masks.py make loading"""
import os
import sys

from PIL import Image

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import scenes  # noqa: E402
import sprites  # noqa: E402

W, H, AT = 256, 192, 463

with open(sprites.TAPE, 'rb') as f:
    d = f.read()[AT:AT + 6912]


def on(y, x):
    if not (0 <= y < H and 0 <= x < W):
        return False
    return bool(d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1)


def ink(y, x):
    return d[6144 + (y >> 3) * 32 + (x >> 3)] & 7


scene = scenes.Scene()
sky = scene.ramp('000 001 001 002 102 103')
metal = scene.ramp('100 200 300 410 520 631 742 764 777')
light = scene.ramp('134 356 577')
white = scene.ramp('445 667 777')
star = scene.ramp('112 223 445 777')
scenes.nebula(scene, 52, sky, 6, low=0.25)
scenes.stars(scene, 21, 150, star)


def solid(y, x):
    """The red letters are a pattern of lines: a pixel between two of them is
    part of the letter too."""
    if not (0 <= y < H and 0 <= x < W) or ink(y, x) != 2:
        return False
    return on(y, x) or (on(y, x - 1) and on(y, x + 1)) or (on(y - 1, x) and on(y + 1, x))


rows = [y for y in range(H) if any(solid(y, x) for x in range(W))]
words = []
for y in rows:                                  # the two words, by their rows
    if words and y == words[-1][1] + 1:
        words[-1][1] = y
    else:
        words.append([y, y])
for y in range(H):
    for x in range(W):
        if solid(y, x):
            top, end = next(w for w in words if w[0] <= y <= w[1])
            v = (5, 6, 7, 8, 7, 3, 2, 3, 4, 5, 6)[(y - top) * 11 // (end - top + 1)]
            if not solid(y - 1, x) or not solid(y, x - 1):
                v = 8
            elif not solid(y + 1, x) or not solid(y, x + 1):
                v = 0
            scene.pix[y][x] = metal + v
        # the mark in the top left corner is left over from the original's editor
        elif on(y, x) and ink(y, x) != 2 and y > 7:
            scene.pix[y][x] = light + 2 - (y & 7) // 3 if ink(y, x) == 5 else white + 2
im = Image.new('P', (W, H))
colours = scenes.full(scene, [])
im.putpalette([v * 255 // 7 for c in colours for v in c])
im.putdata([v for row in scene.pix for v in row])
os.makedirs(os.path.join(sprites.TOP, 'art', 'loading'), exist_ok=True)
im.save(os.path.join(sprites.TOP, 'art', 'loading', 'screen.png'))
if len(sys.argv) > 1:
    im.convert('RGB').resize((768, 576), 0).save(sys.argv[1])
