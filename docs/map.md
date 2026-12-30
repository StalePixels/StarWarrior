# Star Warrior: map of the original

The original is `Star Warrior (Currys).tzx`, 16623 bytes, CRC32 A5AD4975: a game by John Edwards for a 48K Spectrum, published by Visions. `tools/map/map.json` has each part of the file, and `tools/map/check.py` decodes them all.

## From the file to memory

The tape has standard blocks only: a BASIC loader (69), the loading screen (463:6912) and one block of code (7406:9216). The code loads at 0x9B00. Its first instructions move all of it to 0x5B00 and jump to 0x6000, so

```
offset in the file = 7406 + (address - 0x5B00)
```

Nothing is packed or changed. These ranges are in no item: 7443:1243 is a copy of the system variables and a BASIC loader of another time, which nothing uses, and the others are zeros. The routine at 0x5B0E is an old form of the one at 0x7D00.

## Data

| What | Address | Form |
|---|---|---|
| pictures | 0x7530 | 25 pictures of 16 x 16, 32 bytes each, top row first, a set bit is ink |
| maze | 0x7918 | 22 rows of 32 colours, from row 2 of the screen. 0x36 is a wall, 0x07 is open |
| texts of the title | 0x70EE | 11 texts |
| texts of the control menu | 0x7252 | 3 texts |

A text is a CALL (3 bytes), the column, the row, the letters, then 0xFF.

| Pictures | What they are |
|---|---|
| 0 | the player's ship |
| 3 to 6 | an explosion. 4 and 5 are the same |
| 8 | nothing, to rub a thing out |
| 10 to 13 | a rock that turns |
| 14 to 16 | the man |
| 17 | the alien of the maze |
| 18, 19 | the crystal |
| 20 | the two words at the end |
| 21 to 24 | the enemy ships of levels 0 to 3 |

1 is a copy of 21. 2, 7 and 9 are empty.

A picture takes the place of all 16 x 16 pixels under it. It is drawn from row 16 to row 190. A part that goes out at the right comes in at the left, in the same rows. Letters come from the ROM.

## Time

Interrupts are off from the start of a game, and nothing waits for a clock: each piece of work takes its own time, in the slow RAM of a 48K Spectrum. `src/rules/cost.h` has these times. A pass of the first stage takes about 10 frames, with 6 moves of the player's ship and 5 of the enemy's.

## Random numbers

The seed is the 16 bits of FRAMES (0x5C78). A number is the high byte of `seed * 41`, which is also the new seed.

The noise at 0x67A0 uses the same bytes. It moves the 24 bits from 0x5C78 one to the left, and puts in bit 6 of `(top byte & 0x48) + 0x38`. So each step of a sound changes the random numbers. Bit 4 of the top byte says if the speaker changes.

## Keys

| | Keyboard | Joystick |
|---|---|---|
| left, right | 6, 7 | 6, 7 |
| up, down | K, M | 9, 8 |
| fire | O | 0 |

The joystick is the first one of a Sinclair Interface 2. K or J in the first menu chooses. S starts a game. H holds it, at each read of the keys, until S. SPACE ends a game in the first stage, and 0 in the other two: that goes back to the first menu and clears the best score. Two opposite keys cancel each other.

## A game

A game has 3 lives and starts at level 0. A level has three stages. After the third, the level goes up by 1 and the first stage starts again. No life is ever added.

A new level gives new places to the 8 enemy ships, the stars and the bombs, and puts the ship at x 0x78, y 0xAC. It also takes 768 random numbers for the colours of the screen.

The score shows at the top left, the best score in the middle, and the lives at the right.

### Stage 1: enemy ships

Order of work in a pass, with `m` the shot, `f` the fire key, `p` the player, `b` the bombs, `s` the stars and `e` the enemy ships:

```
m f p b m s m e m p m p b m e m b p m e m p b m s m b p m e p m b m
```

From level 1 on, there is one more `e` at the end.

- **Player:** 1 pixel for each key. y stays in 0x60 to 0xB0, and x goes round.
- **Fire:** one shot at a time, from x + 7, y - 5.
- **Shot:** goes up 2 pixels. It ends above row 10. When the pixel that it comes to is set, each living ship with its corner less than 15 pixels up and left of the shot is hit. The shot itself goes on.
- **Above row 16** the shot tests bytes 0 to 31 of the ROM in the place of pixels.
- **Explosion:** a hit starts 21 steps, in the place of an earlier one. A step runs in `b`, twice, and in `e`. All but the last add 1 to the score, take 2 random numbers and 3 steps of noise. A shot that is above the explosion's row + 3 ends.
- **Enemy ships:** start at y 0xC1 + 18 n, x and flags by random numbers. Each goes down 2, dead ones too. Bit 0 clear is 1 to the right, bit 1 clear 1 to the left. A random number below 0x64 gives new flags (`random & 15`).
- **Bombs:** 10, first at y 0xFD. A random number below 0x32 is 1 to the right, from 0xCE on 1 to the left. They fall 2, on level 1 3, and from level 2 on 4. A bomb on a set pixel, less than 15 below and right of the player's corner, ends the ship. From row 0xC2 on, a bomb goes under one of the 8 ships (x + 7, y + 16), or falls on when that one is dead.
- **Stars:** 20, 1 down each time. Their pixels count for shots and bombs.
- **Touch:** a living ship within 12 pixels of the player on both axes, +13 on one side, ends the ship.

The stage is over when all 8 are dead. A lost life brings back all 8.

### Stage 2: rocks

The ship goes up to y 0x13, and each pixel adds 2 to the score. Then there are 15 rocks from y + 18 on, 14 apart. A step of the rocks is 1 down, and 1 more when a random number is below 0xC8. Bit 6 of a rock's flags says 2 right or 2 left.

A pass is two times rocks and player, then 1 off the score. The ship falls 1, the up key takes 2 back, and y does not go above 0x11. The stage is over at y 0xC0. A rock that touches the ship as above ends it, and the rocks start again below it.

### Stage 3: the maze

The ship comes down at x 0 from row 0 to 0x1A. The man starts at x 0x10, y 0x1E. A thing is in a wall when one of the 2 x 2 cells from its corner is a wall. The man moves 1 pixel for each key, and does not go above y 0x1D.

- **Alien:** starts at x 0x78, y 0x80, to the left. It moves 1. At a wall, and when a random number is below 0x12, it takes a new direction and moves again: toward the man, along x when a random number is 0x80 or more, and else along y. When that is a wall, each more try is random. It stays below y 0x30.
- **Its shot:** when there is none and a random number is below 0x14. It starts at x + 7, y + 3, goes 1 at a time in the alien's direction, and lasts 255 steps or to a wall. It can leave the screen at the top, and comes round to the rows below it.
- **The man is caught** by the shot, or when the alien is less than 8 away on both axes. He starts again. The alien stays, and so does the crystal when he has it.
- **Crystal:** at x 0x7A, y 0xAC. He takes it at x 0x72 to 0x83, y 0xA6 to 0xB1, for 100 points. From level 1 on, the alien and its shot move twice in a pass until then.
- **The way out:** x below 0x10, y 0x1A to 0x22, with the crystal. The ship goes up, and the level is complete.

### The end

A lost ship becomes 60 points that fly for 60 steps, up by chance and to both sides. The last life compares the score with the best one. The words at the end go from x 0x32, y 0x10 down and right for 70 steps, with stars. Then the title comes back, and the best score stays.

## Faults

- The sound of a caught man has a counter that does not count. Each of its 50 parts lasts until the top byte of the noise is 0, so its length is by chance, from about 2 to 5 seconds.
- 0 is fire on the joystick and also ends the game among the rocks and in the maze.
- A shot under the numbers can hit or not by the bytes of the ROM.
- The score goes down among the rocks.
- Only the lowest digit of the lives has a place. A game never has more than 3.

## Sounds

All of the original's sounds are noise or clicks of the speaker, made by the code: there is no data for a sound and no tune. A sound stops the game.

| Sound | When |
|---|---|
| noise that gets shorter, 30 steps | the player fires |
| one step of noise | each move of the shot, an explosion, a point of the lost ship, the alien |
| a high tone with noise | the ship comes down or goes up beside the maze |
| a tone, 6000 clicks | it stands |
| clicks | the alien's shot flies |
| 100 clicks | the crystal |
| noise by chance | the man is caught |
| noise that gets higher, then a tone of 45000 clicks | the end |
