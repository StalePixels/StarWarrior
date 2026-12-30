#!/usr/bin/env python3
"""Runs scenarios of test/next on NextZXOS in MAME, with pinesy-harness.

usage: test/next/run.py [--debug] [NAME ...]        no NAME: all of them

same-N and sixty-N play game N of GAMES with the keys that the rules on this computer had,
and compares the state at each read of the keys. That needs SW_ROM, as
test/rules/run.py. It runs the release build. The scenarios run at the same time, 4 at most. These
variables are needed:
  PINESY_HARNESS   the folder of pinesy-harness
  SW_IMAGES        a folder for the SD card images
The results are in build/test/next/NAME."""
import concurrent.futures
import glob
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(os.path.dirname(HERE))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'rules'))
import run as rules  # noqa: E402

# seed, level, lives, key reads: each of the easy ones is a whole level and more
GAMES = {'same-1': (1264, 0, 200, 1200, 'easy'), 'same-2': (1264, 1, 200, 1550, 'easy'), 'same-3': (682, 2, 200, 1400, 'easy'),
         'same-4': (777, 3, 200, 1500), 'sixty-1': (1264, 0, 200, 1200, 'easy')}


def setting(name, what):
    return os.environ.get(name) or sys.exit(f'{name} is not set: {what}')


def run(name, build):
    out = os.path.join(TOP, 'build', 'test', 'next', name)
    os.makedirs(out, exist_ok=True)
    env = dict(os.environ, SW_NEX=f'{TOP}/build/{build}/StarWarrior.nex', SW_MAP=f'{TOP}/build/{build}/tmp/StarWarrior.map',
               SW_TAPE=f'{TOP}/original/Star Warrior (Currys).tzx', PINESY_HARNESS_RUNS=out,
               PINESY_HARNESS_IMAGES=os.path.join(setting('SW_IMAGES', 'a folder for the SD card images'), name))
    kind = name.split('-')[0]
    if name in GAMES:
        env['SW_TRACE'] = os.path.join(out, 'trace.txt')
        rules.play(os.path.join(rules.OUT, 'host'), GAMES[name], 'trace=' + env['SW_TRACE'])
    probe = os.path.join(HERE, ('same' if name in GAMES else kind) + '.lua')
    if os.path.exists(probe):
        env.update(PINESY_HARNESS_PROBE=probe, SW_OUT=os.path.join(out, 'out.txt'))
        open(env['SW_OUT'], 'w').close()
    got = subprocess.run([sys.executable, os.path.join(setting('PINESY_HARNESS', 'the folder of pinesy-harness'), 'run.py'),
                          os.path.join(HERE, kind + '.scn')], env=env, capture_output=True, text=True)
    with open(os.path.join(out, 'harness.txt'), 'w') as f:
        f.write(got.stdout + got.stderr)
    text = open(env['SW_OUT']).read() if 'SW_OUT' in env else ''
    bad = got.returncode or 'FAIL' in text or ('SW_OUT' in env and 'PASS' not in text)
    return name, bad, text


def main(args):
    build = 'release'
    if '--debug' in args:
        args.remove('--debug')
        build = 'debug'
    names = args or sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(HERE, '*.scn')) if not p.endswith(('same.scn', 'sixty.scn'))) + sorted(GAMES)
    if GAMES.keys() & set(names):
        rules.build()
    worst = 0
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for name, bad, text in pool.map(lambda n: run(n, build), names):
            print(text, end='')
            print(f'{name}: {"FAILED, see build/test/next/" + name if bad else "passed"}')
            worst |= bool(bad)
    return worst


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
