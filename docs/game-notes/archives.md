# Archives

`Spyro/Binary/_bin_xb/BuildData` holds everything but the films. `Filelist.bin` says where a file lies in
`Filelist.000` and the ones after it. `tools/textures.py` reads both.

| `Filelist.bin` | |
|---|---|
| 0x08 | how many files, 432 on the US disc and 643 on the European one |
| 0x14 | the files: length, hash, version, a word of flags, number of places, then offset and number of the `Filelist` for each place |

Only the US disc has `Filelist.txt` with their names. The hashes are the same on both. European files that are not on the
US disc are German and French voices.

A file `.edb` begins with `GEOM` (as `MOEG`), version 240. Its table of pictures is at 0xC4: number as 16 bits, 16 bits
that were not looked into, then an offset counted from 0xC8. A row has 28 bytes: hash, two halves of 16 bits, and the
place of the picture's header. A place behind the end of the file belongs to a picture that is somewhere else.

| Header of a picture | |
|---|---|
| 0x00, 0x02 | width and height, 16 bits each |
| 0x13 | format: 2 and 3 are DXT1, 4 is DXT3, 6 has 32 bits a pixel |
| 0x24 | size in bytes |
| 0x28 | where the pixels begin, counted from here |

This was worked out on `panel.edb`; other formats have not been met yet. The layout is close to that of the GameCube
version.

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

The texts only name a button by a letter. The table at 0x00348E78 turns it into a picture, ten rows of 20 bytes: letter,
picture, archive, width, height. Only the middle of the picture is shown, as much as that.

| Letter | Picture |
|---|---|
| A, B, X, Y, L, R | that button |
| E | B |
| W, K, S | white, black, BACK (32 x 24, all others 16 x 16) |
