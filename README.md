# Star Warrior Enhancer

A mod of the Spectrum game Star Warrior, by John Edwards, for the ZX Spectrum Next. Shoot the ships, fall through the rocks, and take the crystal out of the maze. The rules and their timing are those of the original. The colours, the backdrops, the movement and the sounds are new. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The title"> <img src="docs/screenshots/ships.png" width="256" height="192" alt="Level 2: the ship fires at green enemy ships"> <img src="docs/screenshots/maze.png" width="256" height="192" alt="The maze: the man, the alien and the crystal">

## Get the game

The game is on SPUN, the Next's package manager: [Star Warrior Enhancer](https://spun.nextbestnetwork.com/catalogue/vs86hn). On a Next with SPUN:

```
.spun get vs86hn
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/vs86hn/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/star_warrior](https://www.stalepixels.com/dev/spooge/star_warrior/).

## Start it

Open `StarWarrior.nex` in the NextZXOS Browser. A key ends the Stale Pixels splash early. The first run downloads the original tape file through the Next's WiFi and saves it as `Star Warrior (Currys).tzx`, beside the NEX. Later runs need no network. You can also put the file there yourself. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## Play

First choose the keyboard with K or the joystick with J. S starts a game.

| | Keyboard | Joystick |
|---|---|---|
| left, right | 6, 7 | left, right, or 6, 7 |
| up, down | K, M | up, down, or 9, 8 |
| fire | O | fire, or 0 |

| Key | What it does |
|---|---|
| H | holds the game |
| S | goes on after H |
| SPACE | ends the game, among the ships |
| 0 | ends the game, among the rocks and in the maze |

To end a game clears the best score, as in the original.

A level has three stages:

1. Shoot all eight ships. When you lose your ship, all eight come back.
2. Fall through the rocks to the planet. The score goes down on the way, so do not wait.
3. Leave the ship, take the crystal from the room below the maze, and bring it back. The alien walks to you, and it shoots.

Each level is faster. There are 3 lives and no more.

## What is different from the original

- Sounds do not stop the picture, and they are new. The original has only noise.
- The joystick can be a Kempston or a Mega Drive one too, as set in NextZXOS.
- The screen says when the game is on hold.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/StarWarrior.nex` and `make release` builds `build/release/StarWarrior.nex`. `make -j4` is faster. The build does not need the original tape file.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
