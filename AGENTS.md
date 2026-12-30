# StarWarrior

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How the game works

`docs/map.md` has the original's rules, and every rule in the code comes from there. Read it before you change `src/rules/`.

| Path | What it is |
|---|---|
| `src/game.h` | what the parts share, with the plan of the banks and pages |
| `src/splash/` | bank 22: the Stale Pixels splash, the first thing that `main` calls. It runs once, and its bank is free after it. `keys.bin` and `keys.h` go in git |
| `src/main.c` | the splash, the start-up, the two menus, the games |
| `src/sys.c` | main memory: the interrupt, the clock, the keys, the loads |
| `src/sound.c`, `src/fx.h` | main memory: the effects on the three AY chips |
| `src/state.c` | main memory: the state `s` and the maze, which both banks read |
| `src/rules/` | bank 16: the rules |
| `src/view/` | bank 17: `view.c` makes the sprites and numbers of a frame, `draw.c` has Layer 2, the letters and the menus' texts |

### Rules

The rules have no hardware in them, so `test/rules` builds them for the computer and runs them beside the original. They set the state and never draw. The view reads the state and never changes it.

`screen` is the original's screen with 1 bit for each pixel. It is there because shots and bombs hit by pixels, and nobody sees it. Every random number counts, also those for colours that this game does not show, and so does every step of noise (`hiss`), because they share their bits. Keep both, in their order. `test/rules/run.py` must stay equal.

`rom_row` has the first 32 bytes of a 48K Spectrum's ROM, which a shot above row 16 meets. They come from `C:/machines/next/48.rom`, or from ROM 3 without it, and may not be in the source or the NEX.

`test_level` and `test_lives` are for the tests.

### Time

The original has no clock: each piece of work takes its time. `spend(T_...)` lets that time go by, in units of 16 T-states of 3.5 MHz, and shows a picture at the end of each frame. When it is late, it leaves out a picture and no time. `src/rules/cost.h` has the times, measured with `test/rules/run.py measure`.

### Picture

- Layer 2 shows a backdrop in the pages where it is, so a change of scene copies nothing. `draw_start` draws the walls of the maze and the logo into two of them, once.
- The first space backdrop scrolls, and joins with itself at the top and bottom.
- Each scene has a palette for each of 4 levels. The level's picture of the enemy ships changes with them.
- Everything that moves is a sprite. All patterns are in pattern RAM from the start. The interrupt sends `sprite_bytes` when `picture_ready` is set.
- The rules move a thing by some pixels at a time. `follow` in `view.c` lets the picture go after it in smaller steps.
- The letters are the tilemap, over the sprites. Every text comes from the player's file.
- MMU2 and MMU3 are windows for data. A function puts them back to pages 10 and 11: MMU3 has the tilemap, and a read of the card needs both.

### Our own data

`data/scenes.bin` has the palettes, letters, wall, logo, small sprites and backdrops, in 8K pages. It is in the NEX before the data of SPO/OGE, and `scenes_load` reads it at the start. The programs in `tools/art/` make it, and need Pillow:

```
tools/art/sprites.py                                    # art/game/ and data/sprites.bin
tools/art/scenes.py                                     # data/scenes.bin and src/view/scenes.h
tools/art/loading.py                                    # art/loading/screen.png
tools/masks.py palette sprites art/game/ship.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
```

`sprites.py` and `loading.py` paint over the original's pixels and need the tape in `original/`. `tools/art/sounds.py` makes a WAV of each effect in `src/fx.h`. `tools/map/tables.py` writes `gfx/pictures.json`: change the program, not the file.

### Things to keep in mind

- An array in a bank needs a pointer: `BANK_ARRAY` in `src/game.h`.
- `sp_pal_9bit_load` is in `src/main.lst` and not in `src/disk/disk.lst`, because the bank `view` calls it too.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/StarWarrior.nex`. `make release` builds `build/release/StarWarrior.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.
