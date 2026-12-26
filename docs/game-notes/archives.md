# Archives

`Spyro/Binary/_bin_xb/BuildData` holds everything but the films. `Filelist.bin` says where a file lies in
`Filelist.000` and the ones after it. `tools/textures.py` reads both.

| `Filelist.bin` | |
|---|---|
| 0x08 | how many files, 432 on the US disc and 643 on the European one |
| 0x14 | the files: length, hash, version, a word of flags, number of places, then offset and number of the `Filelist` for each place |

`Filelist.cfi` has their names, from 0x0E on: the length in a byte, the path on the computer the game was made on, then nine
words, the seventh of which is the hash. The number of names is at 0x0A. The US disc has the same as text in
`Filelist.txt`. The hashes are the same on both discs. European files that are not on the US disc are German and French
voices.

[eurochef](https://github.com/cohaereo/eurochef) reads the files of this engine on other consoles.

## Pictures

A file `.edb` begins with `GEOM` (as `MOEG`), version 240. Its table of pictures is at 0xC4: number as 16 bits, 16 bits
that were not looked into, then an offset counted from 0xC8. A row has 28 bytes: hash, two halves of 16 bits, and the
place of the picture's header. A place behind the end of the file belongs to a picture that is somewhere else. A hash
that begins with 0x86 counts within its file, and the same picture can have another one on the other disc.

| Header of a picture | |
|---|---|
| 0x00, 0x02 | width and height, 16 bits each |
| 0x0C | number of frames: 1, or 2 to 24 in the 37 pictures that move |
| 0x12 | number of levels |
| 0x13 | format |
| 0x18 | about the average colour: red, green, blue, alpha |
| 0x24 | size of the first level in bytes |
| 0x28 | for each frame where its pixels begin, counted from this word itself |

The smaller levels follow each first one. The table at 0x00426648 turns the format into that of the graphics chip:

| Format | On the chip | Pictures on the US disc |
|---|---|---|
| 0 | 0x05, R5G6B5 | 1 |
| 1 | 0x03, X1R5G5B5 | 6 |
| 2, 3 | 0x0C, DXT1 | 4690 and 108 |
| 4 | 0x0E, DXT3 | 525 |
| 5 | 0x04, A4R4G4B4, swizzled | 4 |
| 6 | 0x06, A8R8G8B8, swizzled | 407 |

Formats 0 and 1 lie in the file row by row, but these formats of the chip are swizzled. The original therefore draws these
seven pictures scrambled: `realm1a` 0x86000039, `realm2a` 0x86000002, 0x8600004D and 0x860000AD, `realm2b` 0x86000002 and
0x86000015, `realm3a` 0x86000093.

Most pictures are in several archives: the 5741 rows of the US disc have 2282 different ones, 2390 with all frames, and 2382
of those are on the European disc too.

## Button pictures

`panel.edb` (0x01000028) has the display's pictures, and the buttons of all three consoles, on both discs:

| Console | Pictures |
|---|---|
| PlayStation 2 | 0x0600005C circle, 5D cross, 5E L1, 5F L2, 60 R1, 61 R2, 62 square, 63 triangle |
| Xbox | 0x06000064 A, 65 B, 66 L, 67 R, 68 X, 69 Y, 7D BACK, 7E black, 7F white |
| GameCube | 0x06000075 A, 76 B, 77 L, 78 R, 79 X, 7A Y, 7B Z |
| none | 0x06000080, a plate of stone like that of L1 with nothing on it |

A loaded archive is found through the list at `[0x0034FC2C]`, pairs of a hash and an object, their number before it. The
object's word at +0x14 is where the file lies, as it is on the disc.

## Fonts

The table at 0xB8 has rows of 16 bytes, whose third word is where a font lies in the file. `panel.edb` has the font of all
texts (0x07000001, picture 0x8600008E) and one of digits (0x07000002). From +4 on there is a word for each 256
characters of UTF-16, then one for each character; each says how far it is from itself to what it means, 0 for
nothing. A character has its place in the picture as four floats from 0 to 1, then width, height and the space after it
as 16 bits each.

## Buttons in texts

The texts only name a button by a letter behind `~`, such as `~A Select ~E Exit`. The table at 0x00348E78 turns it into a picture, ten rows of 20 bytes: letter,
picture, archive, width, height. Only the middle of the picture is shown, as much as that.

| Letter | Picture |
|---|---|
| A, B, X, Y, L, R | that button |
| E | B |
| W, K, S | white, black, BACK (32 x 24, all others 16 x 16) |
