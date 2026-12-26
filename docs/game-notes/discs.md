# The discs

| | Europe | USA |
|---|---|---|
| Languages, after the names the images go by | English, French, German, Spanish, Italian, Dutch | none named, probably English |
| `default.xbe` sha256 | `f30c0e8c...` | `cfd42092...` |
| Built (UTC) | 2004-09-24 16:20:47 | 2004-09-10 16:21:10 |
| Certificate version | 2 | 1 |
| Region | Rest of World | North America, Japan, Rest of World |
| Size of the image | 1,640,038,400 bytes | 915,537,920 bytes |

The full hashes are in `config/<version>.json`. Both have the title ID 0x56550034, the
XDK 1.0.5849, and the same 114 kernel imports in the same order. The SHA-1 of every
section matches the one in the header, so nobody changed these two copies.

## Files

Everything but `default.xbe` and `BadDisk_512x512.bmp` is in `Spyro/Binary/_bin_xb/`.

| File | Europe | USA |
|---|---|---|
| `BuildData/Filelist.000` and on, the archives | 7 parts | 3 parts |
| `BuildData/Filelist.bin`, the index | yes | yes |
| `BuildData/Filelist.cfi`, purpose unknown | yes | yes |
| `BuildData/Filelist.txt`, the index as text | no | yes, 432 entries |
| films (`.xmv`): `NVUGlogo`, `eurocom`, `pspyro`, `nspyro`, `pcrash`, `ncrash` | yes | yes |
| film `psierra` | yes | no |

`Filelist.txt` gives the name, length, version, hash and place of each file in the
archives: 323 `.edb` (models, maps, textures), 106 `.sfx` (music and sound), and
`panel.bin`, `titles.bin` and `publisherlevellist.txt`. The European disc needs
`Filelist.bin` read; the hashes of the US disc probably give the names.

`p` and `n` at the start of the films' names probably stand for PAL and NTSC.

The program asks for `d:\Spyro\Binary\_bin_XB\...`, with upper case letters the disc does
not have.

## TV standard and picture

The program asks the console, not the disc (0x001D0810):

| Setting of the console | What the game does |
|---|---|
| TV standard (0x103): PAL | 50 Hz, otherwise 60 |
| picture (8): 60 Hz allowed on a PAL console | 60 Hz on PAL as well |
| picture (8): wide screen | asks Direct3D for a wide picture and notes it in the engine's object, +0x4C |
| picture (8): 480p | asks Direct3D for full frames |

At 60 Hz the European disc plays as the US one does: the same ways and jumps in the same time. At 50 Hz a frame counts for
1.1765 of one at 60 (0x0034FBE4), not for 1.2, so the game and its clock are 2 percent slower than the time.

Direct3D compares the mode with what the console says its cable and TV can do. If the two answers do not
fit together, such as 60 Hz on a PAL console that knows 50 only, `CreateDevice` fails and the
game stops without a message.

## Language

The program reads the console's language (setting 7, 0x0026EA14) and looks it up in the table at 0x0034FD60,
rows of the console's number and the game's: English 1 is 0, Japanese 2 is 8, German 3 is 3, French 4 is 2,
Spanish 5 is 5, Italian 6 is 4, Korean 7 is 7, Chinese 8 is 16, Portuguese 9 is 6. Dutch, 10 in the game, is no
language of the console.

The European disc has text in all six languages, and a menu for them: "Language" is the first line of the options.
Voices are there in English, German and French. The US disc has the menu's code but not that line. 0x000179C0
changes the text to a language, and only the menu calls it. A saved game holds the number too
([saved-games.md](saved-games.md)), but the title does not look there: the game always starts in the console's.
