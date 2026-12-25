# Saved games

On the Xbox everything is in one file, `UDATA/56550034/<folder>/Saved Games`, 138240 bytes on the US disc. The
PlayStation 2 version (`BESLES-52569` on the memory card, Europe) has the same in `DATA0`, 137412 bytes.

| Offset | What | Xbox, USA | PlayStation 2, Europe |
|---|---|---|---|
| 0x00 | time the program was built, text of 32 bytes, filled up with 0x51 | `17:19:54` | `12:39:42` |
| 0x20 | the day, the same way | `Sep 10 2004` | `Oct  6 2004` |
| 0x40 | 3, the number of places | | |
| 0x44 | differs from file to file. Not looked into | | |
| 0x50 | size of a place | 0xB248 | 0xB270 |
| 0x54 | 16 minigames of 12 bytes: the map's hash ([levels.md](levels.md#the-maps)) and two words | | |
| 0x118 | the options, eight words. The first is the language ([discs.md](discs.md#language)); 0x00348524 in memory | | |

The three places follow one another; where exactly the first begins has not been found out yet. What is in them lies
at nearly the same distances in both versions, although a place of the PlayStation 2 is 40 bytes longer. That was
read from one Xbox file with one new game and two files of the PlayStation 2.

In memory a place takes 0xB250 bytes, from 0x3C8 of the game object at `[0x004472FC]` on (0x00016E54).
