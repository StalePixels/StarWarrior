#!/usr/bin/env python3
"""Makes a WAV of each effect of src/fx.h in build/sounds/, as the AY plays it:
tools/art/sounds.py"""
import os
import re
import struct
import wave

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RATE, CLOCK = 44100, 1773400 / 16
NAMES = ['fire', 'boom', 'burst', 'climb', 'land', 'touchdown', 'leave', 'bolt', 'crystal', 'caught', None, 'over']
# how long an effect that starts again plays
LONG = {'caught': 120, 'hum': 150}
text = open(os.path.join(TOP, 'src', 'fx.h')).read()
parts = [[int(v) for v in m.split(',')] for m in re.findall(r'^    \{ (-?\d+(?:, -?\d+){7}) \},$', text, re.M)]
first = [int(v) for v in re.search(r'fx_first\[\] = \{ ([^}]*) \}', text).group(1).split(',')]
hum = int(re.search(r'FX_HUM (\d+)', text).group(1))
LEVEL = [0, .0137, .0205, .0291, .0423, .0618, .0847, .1369, .1691, .2647, .3527, .4499, .5704, .6873, .8482, 1]


def ticks(at, limit):
    start, n = at, 0
    while n < limit:
        count, tone, tone_step, noise, noise_step, loud, hiss, step = parts[at]
        if not count:
            return
        if count == 255:
            at = start
            continue
        for _ in range(count):
            yield tone & 0xFFF, noise >> 3 & 31, LEVEL[loud >> 3], LEVEL[hiss >> 3]
            n += 1
            tone, noise = tone + tone_step, noise + noise_step & 255
            loud, hiss = max(0, loud + step), max(0, hiss + step)
        at += 1


def sound(at, limit):
    out, phase, level, bits, wait = [], 0.0, 1, 1, 0.0
    for tone, noise, loud, hiss in ticks(at, limit):
        for _ in range(RATE // 50):
            phase += CLOCK / RATE / max(1, tone)
            if phase >= 1:
                level ^= int(phase) & 1
                phase %= 1
            wait += CLOCK / RATE / max(1, noise) / 2
            while wait >= 1:
                wait -= 1
                bits = bits >> 1 | ((bits ^ bits >> 3) & 1) << 16
            out.append((level * loud + (bits & 1) * hiss) * 0.45)
    return out


def main():
    folder = os.path.join(TOP, 'build', 'sounds')
    os.makedirs(folder, exist_ok=True)
    for name, at in [(n, a) for n, a in zip(NAMES, first) if n] + [('hum', hum)]:
        data = sound(at, LONG.get(name, 10000))
        slow, clean = 0.0, []
        for v in data:                          # no constant level
            slow += (v - slow) * 0.004
            clean.append(int(max(-1, min(1, v - slow)) * 32000))
        with wave.open(os.path.join(folder, name + '.wav'), 'wb') as f:
            f.setnchannels(1)
            f.setsampwidth(2)
            f.setframerate(RATE)
            f.writeframes(struct.pack(f'<{len(clean)}h', *clean))
        print(f'{name}: {len(data) / RATE:.2f} s')


if __name__ == '__main__':
    main()
