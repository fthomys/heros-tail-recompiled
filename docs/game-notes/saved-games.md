# Saved games

What we make of it is in [architecture](../architecture/saved-games.md). On the Xbox everything is in one file, `UDATA/56550034/<folder>/Saved Games`, 138240 bytes. The PlayStation 2 version
(`BESLES-52569` on the memory card, Europe) has the same in `DATA0`, 137412 bytes. `tools/saves.py` shows what is in both.

## The file

| Offset | What | Xbox | PlayStation 2, Europe |
|---|---|---|---|
| 0x00 | time the program was built, text of 32 bytes, filled up with 0x51 | `17:19:28`, USA `17:19:54` | `12:39:42` |
| 0x20 | the day, the same way | `Sep 24 2004`, USA `Sep 10 2004` | `Oct  6 2004` |
| 0x40 | 3, the number of places | | |
| 0x44 | the number of each place, three words. 0 for an empty one | | |
| 0x50 | size of a game's state | 0xB248 | 0xB270 |
| 0x54 | 16 minigames of 12 bytes: the map's hash ([levels.md](levels.md#the-maps)) and two words | | |
| 0x118 | the options. The first is the language ([discs.md](discs.md#language)); 0x00348524 in memory | 9 words | 10 words |
| | the three places, one after the other | from 0x13C, 0xB250 bytes each | from 0x140, 0xB280 bytes each |
| | the end | rests of memory up to 0x21A00, then its signature: HMAC-SHA1 over everything before, with the key the kernel gives the game, zeros in ours | 4 bytes |

| In a place | Xbox | PlayStation 2 |
|---|---|---|
| its number, drawn by lot when a game is saved into it | 0x0 | 0x0 |
| 1 when there is a game in it, a byte | 0x4 | 0x4 |
| the state | 0x8 | 0x10 |

| In the state | What |
|---|---|
| 0x0000 | a checksum of the names and hashes of all maps (0x00021FE0): 0x427FB6DA, USA 0x427FB5C2, PlayStation 2 0x41B44FCE |
| 0x0008 | the map, by its place in the list ([levels.md](levels.md#the-maps)), in another order on the [PlayStation 2](#the-playstation-2) |
| 0x0010 | how many marks there are, then 256 of them of 32 bytes: an object of a level (the map in the lower half of the word, the object's number in the upper), its place and a text |
| 0x2018 | when the game was begun: the year in 2 bytes, then month, day, hour and minute in one each |
| 0x2020 | seconds played, a float |
| 0x2028 | the figures: the breath, what was learned, where they stood last (0x2088) and on which map (0x20B0) |
| 0x2144 | 88 bytes of tasks |
| 0x21A0 | 0x4000 bytes of [bits](#objects), then how many of them are in use, then 0xFFFFFFFF |
| 0x6428 | 200 records of 100 bytes, one for each map |

| In a map's record | What |
|---|---|
| +0x00 | where the figure starts: a hash such as 0x4A000003, or an object of the level by its number. 0xFFFFFFFF before the first visit |
| +0x08, +0x0C, +0x10 | what there is to collect in it, three kinds. 0xFFFFFFFF in a level that does not count |
| +0x5C, +0x60 | the first of its bits and how many. 0x7FFFFFFF before the first visit |

0x000165D0 copies a state and shows how it is divided.

## Objects

The bits begin with the explored parts of 15 maps, one bit for a square, row by row along x. The table at 0x0034EF68 has 30 rows of
52 bytes with the edges of a map and the size of a square; the size of a map is the length divided by the square, rounded down,
and 1. Then come 2 bits for each of 40 places on the maps.

Behind them each level gets its bits at the first visit (0x00029F10), so they lie in the order the levels were visited in, without
gaps. Every object of a level has some, in the order of the level's list: as many as its kind says, and one more. A kind that
needs none has none. In a new game each object has 1, whatever its kind.

| In a level's archive | What |
|---|---|
| 0x84 | the maps in it: how many, then where they are. 16 bytes each, with the hash at 0x0 and the place of the map at 0x8 |
| +0x58 of a map | its objects: how many, where their list is, and at 0xC where the kinds are |
| an object | the number of its kind in 2 bytes, at 0xC its place |
| a kind | two words, looked up by 0x00028750 in the table at `[0x004474A4]` |

The discs have the same maps and kinds. They differ in 33 places of 11 levels, where the US disc has 34 objects the
other one lacks and the European one 23, and in the squares of one map (row 8 of the table), 16 instead of 20 units wide on the European disc. That is 280 bits, and also
the difference between their checksums. The PlayStation 2 version for Europe has the objects and squares of the European disc.

## The PlayStation 2

The version for Europe has the objects and squares of the European Xbox disc. Its state is 40 bytes longer, because places in it
begin at multiples of 16:

| On the Xbox | Farther behind by |
|---|---|
| 0x0000 to 0x2027 | 0 |
| 0x2028 to 0x213F, the figures | 8 |
| 0x2140 | 16 |
| from 0x2144 on | 28, with 12 bytes more at the end |

It counts its maps in another order. These are certain, by what there is to collect, by the number of bits and by the places of marks:

| PlayStation 2 | Xbox | PlayStation 2 | Xbox | PlayStation 2 | Xbox |
|---|---|---|---|---|---|
| 17 | 32 | 24 | 24 | 42 | 41 |
| 18 | 30 | 28 | 38 | 43 | 27 |
| 19 | 31 | 29 | 34 | 44 | 28 |
| 20 | 20 | 30 | 25 | 45 | 29 |
| 21 | 21 | 31 | 35 | 58 | 45 |
| 22 | 22 | 33 | 36 | 59 | 46 |
| 23 | 23 | 38 | 40 | 62 | 33 |

The others were not visited in the games we have. Most can be told by their number of bits, which `save_layout.h` lists.

### Memory cards

The image of a card (`.ps2`) has pages of 512 bytes, two to a cluster, with 16 bytes of checks behind each page or without.
A card of 8 MB has 8192 clusters, which makes 8,650,752 or 8,388,608 bytes.

| In the first page | What |
|---|---|
| 0x00 | `Sony PS2 Memory Card Format ` |
| 0x28, 0x2A | bytes of a page, pages of a cluster, 2 bytes each |
| 0x30 | how many clusters |
| 0x34 | where those of files begin. The clusters of files and folders, and the words of the table, count from there |
| 0x3C | the root folder |
| 0x50 | up to 32 clusters, counted from the beginning of the card, with the numbers of those that hold the table |

The table has a word for each cluster: 0xFFFFFFFF at the end of a file, else the next one with the highest bit set. A folder
is a file of entries of 512 bytes: 0x00 the mode (0x8000 there, 0x20 a folder, 0x10 a file), 0x04 its length, in entries for
a folder, 0x10 its first cluster, 0x40 its name. The root has its own length only in its first entry.

## Loading

The file goes to 0x28C of the object at `[0x004472FC]`, so that the places begin at 0x3C8. 0x00016980 goes through the steps of
saving and loading, and takes a file only if

- there are 3 places at 0x40,
- the checksum of the maps is the program's in every place, the empty ones too,
- the number of each place is the one at the beginning of the file.

The day and time of the program are not compared. A game of the other disc fails at the checksum. Then the game says "Old
save incompatible writing new save" and does so without asking, as soon as "Load Game" is chosen.

0x00026BD0 draws what is known of a place: a picture and the name of the map, the start and the time played.
