#!/usr/bin/env python3
"""Runs the rules beside the original on this computer: test/rules/run.py [measure]

SW_ROM is the ROM of a 48K Spectrum, 48.rom, for the original. The tape is in
original/. The games run at the same time. `measure` also gives the time of the
original's routines, for src/rules/cost.h. The time of a stage may differ by 3%."""
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(TOP, 'build', 'test')
TAPE = os.path.join(TOP, 'original', 'Star Warrior (Currys).tzx')
# seed, level, lives, key reads, and "easy": see host.c
GAMES = [(1, 0, 3, 20000), (777, 0, 200, 9000), (909, 3, 200, 9000), (777, 0, 60, 20000, 'easy'), (4242, 0, 90, 60000, 'easy'),
         (31000, 3, 90, 60000, 'easy'), (5150, 1, 90, 60000, 'easy'), (909, 2, 90, 60000, 'easy')]


def build():
    os.makedirs(OUT, exist_ok=True)
    host = os.path.join(OUT, 'host')
    src = [os.path.join(HERE, 'host.c'), os.path.join(HERE, 'z80.c')] + [os.path.join(TOP, 'src', p) for p in ('rules/rules.c', 'state.c')]
    subprocess.run(['cc', '-O2', '-Wall', f'-I{TOP}/src/rules', f'-I{TOP}/src', f'-I{HERE}', *src, '-o', host], check=True)
    return host


def play(host, game, *more):
    rom = os.environ.get('SW_ROM') or sys.exit('SW_ROM is not set: the file 48.rom of a 48K Spectrum')
    got = subprocess.run([host, TAPE, rom, *map(str, game), *more], capture_output=True, text=True)
    return got.returncode, got.stdout


def main(args):
    host = build()
    worst = 0
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        for game, (bad, text) in zip(GAMES, pool.map(lambda g: play(host, g, *args), GAMES)):
            slow = [line for line in text.splitlines() if line.startswith('time in') and 'over' not in line
                    and abs(float(line.split()[-1].rstrip('%'))) > 3]
            print('game', *game, '-', 'FAILED' if bad or slow else 'the same')
            if bad or slow or args:
                print(text)
            worst |= bool(bad or slow)
    return worst


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
