#!/usr/bin/env python3
"""Checks tools/map/map.json against the tape in original/: tools/map/check.py

Each item is decoded to build/map/: a picture to a PNG, a text to a .txt. The
program stops when an item is outside the file, when two items share a byte,
when a text does not end where the next item starts, or when gfx/pictures.json
has another place for an item. It then lists the bytes that are in no item."""
import json
import os
import struct
import sys
import zlib

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import tables  # noqa: E402

OUT = os.path.join(TOP, 'build', 'map')


def png(path, w, h, rows):
    def part(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, h, 1, 0, 0, 0, 0))
                + part(b'IDAT', zlib.compress(b''.join(b'\0' + r for r in rows))) + part(b'IEND', b''))


def text(data):
    """Texts of the original: CD, address, column, row, letters, FF."""
    at, lines = 0, []
    while at < len(data):
        if data[at] != 0xCD or 0xFF not in data[at + 5:]:
            sys.exit(f'a text does not start or end right, at {at}')
        end = data.index(0xFF, at + 5)
        lines.append(f'{data[at + 4]:2} {data[at + 3]:2} {data[at + 5:end].decode("ascii")}')
        at = end + 1
    return lines


def main():
    with open(os.path.join(HERE, 'map.json')) as f:
        items = json.load(f)
    with open(os.path.join(TOP, 'original', 'Star Warrior (Currys).tzx'), 'rb') as f:
        tape = f.read()
    os.makedirs(OUT, exist_ok=True)
    owner = {}
    for it in items:
        data = b''
        for piece in it['pieces']:
            at, n = piece['offset'], piece['length']
            if at + n > len(tape):
                sys.exit(f"{it['id']} is outside the file")
            for k in range(at, at + n):
                if k in owner:
                    sys.exit(f"{it['id']} and {owner[k]} share byte {k}")
                owner[k] = it['id']
            data += tape[at:at + n]
        if 'address' in it and it['kind'] != 'screen' and it['pieces'][0]['offset'] != tables.OFFSET + int(it['address'], 16) - tables.FIRST:
            sys.exit(f"{it['id']}: the address and the offset do not agree")
        name = os.path.join(OUT, it['id'].replace('/', '-'))
        if it['kind'] == 'bitmap':
            w = it['width_bytes']
            png(name + '.png', 8 * w, it['height'], [data[n:n + w] for n in range(0, len(data), w)])
        elif it['kind'] == 'screen':
            png(name + '.png', 256, 192, [data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(192)])
        elif it['kind'] == 'cells':
            if set(data) - {0x07, 0x36}:
                sys.exit(f"{it['id']} has a colour that is not a wall and not open")
            with open(name + '.txt', 'w') as f:
                f.write('\n'.join(''.join('#' if v == 0x36 else '.' for v in data[n:n + 32]) for n in range(0, len(data), 32)) + '\n')
        elif it['kind'] == 'text':
            with open(name + '.txt', 'w') as f:
                f.write('\n'.join(text(data)) + '\n')
    places = {it['address']: it['id'] for it in items if it['kind'] == 'bitmap'}
    for p in tables.tables['pictures']:
        if places.get(p['address']) != p['id']:
            sys.exit(f"{p['id']} is not at {p['address']} in the map")
    with open(os.path.join(TOP, 'gfx', 'pictures.json')) as f:
        if json.load(f) != json.loads(json.dumps(tables.tables)):
            sys.exit('gfx/pictures.json is not from tables.py: run tools/map/tables.py')
    print(f'{len(items)} items decoded')
    start = None
    for k in range(len(tape) + 1):
        free = k < len(tape) and k not in owner
        if free and start is None:
            start = k
        elif not free and start is not None:
            print(f'in no item: {start}:{k - start}' + (', all 0' if not any(tape[start:k]) else ''))
            start = None


if __name__ == '__main__':
    main()
