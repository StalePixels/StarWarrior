#!/usr/bin/env python3
"""Writes gfx/pictures.json. usage: tools/map/tables.py

The pictures are 16 x 16 pixels, one after the other from 0x7530. The names
are in the order of their numbers in the rules (src/rules/rules.h)."""
import json
import os

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NAMES = {0: 'ship', 3: 'boom1', 4: 'boom2', 5: 'boom3', 6: 'boom4', 10: 'rock1', 11: 'rock2', 12: 'rock3',
         13: 'rock4', 14: 'man1', 15: 'man2', 16: 'man3', 17: 'alien', 18: 'gem1', 19: 'gem2', 20: 'over',
         21: 'enemy1', 22: 'enemy2', 23: 'enemy3', 24: 'enemy4'}
FIRST, OFFSET, LENGTH = 0x5B00, 7406, 9216

tables = {
    'regions': [{'name': 'game', 'page': 76, 'first': hex(FIRST), 'pieces': [{'file': 1, 'offset': OFFSET, 'length': LENGTH}]}],
    'groups': [{'name': 'game', 'region': 'game', 'page': 78, 'pages': 1, 'pictures': ['game']}],
    'sets': [{'name': 'sprites', 'first': 0, 'count': 256}],
    'pictures': [{'id': f'game/{name}', 'region': 'game', 'address': hex(0x7530 + 32 * n), 'kind': 'bitmap',
                  'width_bytes': 2, 'height': 16, 'sets': ['sprites']} for n, name in NAMES.items()],
    'data': [{'id': 'pictures', 'region': 'game', 'address': '0x7530', 'length': 25 * 32},
             {'id': 'maze', 'region': 'game', 'address': '0x7918', 'length': 704},
             {'id': 'title', 'region': 'game', 'address': '0x70EE', 'length': 198},
             {'id': 'select', 'region': 'game', 'address': '0x7252', 'length': 60}],
}
if __name__ == '__main__':
    with open(os.path.join(TOP, 'gfx', 'pictures.json'), 'w') as f:
        json.dump(tables, f, indent=1)
        f.write('\n')
