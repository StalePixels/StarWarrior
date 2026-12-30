# Tests

Each test takes paths from variables of the shell, and names one that is missing. The tape is in `original/`. Results are in `build/test/`.

| Variable | What it is |
|---|---|
| `SW_ROM` | `48.rom`, the ROM of a 48K Spectrum. NextZXOS has it in `machines/next` |
| `PINESY_HARNESS` | the folder of pinesy-harness |
| `SW_IMAGES` | a folder for the SD card images |

## The rules

```
test/rules/run.py
test/rules/run.py measure
```

`host.c` runs the rules of `src/rules` on the computer, and beside them the original's code in a Z80 (`z80.c`, by Nicolas Allemand, under the licence in `LICENSE`) with the slow RAM of a 48K Spectrum. A player made by the program gives both the same keys. At each read of the keys, all of the state must be the same: places, scores, random numbers, and the pixels of the first stage. The time of each stage may differ by 3%. `measure` gives the time of the original's routines, for `src/rules/cost.h`.

## The program

```
make release
test/next/run.py
test/next/run.py menus same-1
```

It starts the NEX from NextZXOS on an SD card image in MAME.

| Test | What it checks |
|---|---|
| `menus` | the start-up, both menus, a game, the hold, the end by SPACE |
| `splash` | a key ends the splash early, and the game starts. The other tests let it run to its end |
| `end` | the joystick keys, a game to its end, the title again |
| `same-1` to `same-4` | games with the keys of `test/rules`: at each read of the keys, the state in the program is that of the rules on the computer. It also says how many frames had a new picture |
| `sixty-1` | the first of them at 60 Hz |
| `download` | the start with no tape on the card. It uses the real server |

`tools/map/check.py` decodes every item of `tools/map/map.json`.
