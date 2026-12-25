# Addresses

Functions and variables of the program, for both versions.

## Start

| Europe | USA | What |
|---|---|---|
| 0x0026E189 | 0x0026D329 | entry point |
| 0x0027062C | 0x0026F7CC | XAPI starts the main thread here |
| 0x001B9580 | 0x001B87A0 | `main` ([program.md](program.md#start-up)) |
| 0x001B94F0 | 0x001B8710 | runs the game object from start to end |
| 0x00470F70 | 0x0046FFA0 | address of the game object |
| 0x002EF020 | 0x002EE180 | table of the kernel imports |
| 0x004B82AC | 0x004B72D4 | TLS index |

## Settings of the console

[discs.md](discs.md#tv-standard-and-picture)

| Europe | USA | What |
|---|---|---|
| 0x0026EA41 | 0x0026DBE1 | XAPI: the TV standard, 3 is PAL |
| 0x0026EA6A | 0x0026DC0A | XAPI: the picture, 0x01 wide, 0x08 480p, 0x40 60 Hz on PAL |
| 0x0026EA14 | 0x0026DBB4 | XAPI: the language |
| 0x001D0810 | 0x001CFA70 | the game chooses mode, refresh rate and language from them |
| 0x0034FD60 | 0x0034EDD8 | table from the console's language to the game's |
| 0x0042BDA0 | not looked up | the texts; the byte at +4 is their language |
| 0x000179C0 | not looked up | changes the texts to a language |

## Direct3D

| Europe | USA | What |
|---|---|---|
| 0x00283EC0 | 0x00283020 | makes the pushbuffer, right after the GPU's semaphore; `this` (ecx) is the device, whose word at +0x30 is the semaphore's address |
| 0x0028ADE0 | 0x00289F40 | calls it while it makes the device |
| 0x00288D80 | 0x00287EE0 | `CreateDevice` |
| 0x001D2420 | 0x001D1680 | the game calls `CreateDevice` |
| 0x00287C30 | 0x00286D90 | `GetDisplayFieldStatus`, with the count of vertical blanks; only 0x002C0420 in the film decoder calls it |

## Sound

| Europe | USA | What |
|---|---|---|
| 0x0027073F | 0x0026F8DF | XAPI asks the kernel for the console's sound setting (setting 9); called by the game (0x002366C0) and by DirectSound |
| 0x002B9161 | 0x002B82C1 | DirectSound's interrupt routine, connected in 0x002B916D |
| 0x002B5BD0 | 0x002B4D30 | DirectSound's lock: raises the IRQL to 2 unless it is there already, and remembers the old one |
| 0x00260920 | 0x0025FAB0 | makes the buffer of one speaker ([sound.md](sound.md)) |
| 0x002606F0 | 0x0025F880 | has the mixer write the next part into all five |
| 0x0026AAD0 | 0x00269C70 | the game's mixer |
| 0x0026A700 | 0x002698A0 | its reverb |

## Memory

| Europe | USA | What |
|---|---|---|
| 0x002605D0 | 0x0025F760 | sets up the two pools the game takes its memory from |
| 0x001D8E50 | 0x001D8090 | sets up one pool and fills it with the byte 0x51 |

## Buttons in texts

| Europe | USA | What |
|---|---|---|
| 0x00348E78 | 0x00347F10 | letter of a button to its picture ([archives.md](archives.md#button-pictures)) |

## Levels

[levels.md](levels.md)

| Europe | USA | What |
|---|---|---|
| 0x00446FD0 | 0x00446000 | how many maps there are |
| 0x00446FD8 | 0x00446008 | pointers to them |
| 0x00449A80 | 0x00448AB0 | the map a new game begins on, as a place in that list |
| 0x00348CE0 | 0x00347D78 | the maps of the mode for playing, 35 pairs of hashes |
| 0x000242B0 | 0x00023F30 | makes a map and enters it into the list |
| 0x00024810 | 0x00024490 | finds a map by its hash |
| 0x00024860 | 0x000244E0 | the same, and answers with its place in the list |
| 0x00022080 | 0x00021D00 | empties the place of a saved game for a new one |
| 0x000162F0 | 0x00016110 | switches to the mode for playing |

## Values

| Europe | USA | What |
|---|---|---|
| 0x0031FC88 | 0x0031EDC0 | the only float 4/3 ([program.md](program.md#traces-of-the-developers)) |
