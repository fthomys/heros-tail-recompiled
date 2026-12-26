# Saved games

The user folder holds a file for each of the game's three places, shared by both discs:

| In the user folder | What |
|---|---|
| `Saved games/1 - Dragon Village - 2h55 - 2026-12-26.sav` | a place. The number at the start says which one, the rest of the name is for people: the level in the game's language, the time played, the day it was saved |
| `Saved games/Backups/` | what was replaced, with the time in front, the newest 100 |
| `Saved games/Import/` | for games [from elsewhere](#importing) |
| `Console/` | what the game expects on the console's hard disk, its own file among it |

The game still reads and writes its own file ([saved-games.md](../game-notes/saved-games.md)). `saves.c` makes it from ours before
the game starts. After the game wrote it, every place that changed goes into its file; the new one is complete before the old
one is copied to the backups and replaced. Two files with the same number are allowed, the newer one counts.

| Case | What happens |
|---|---|
| no `.sav` file yet | the places of the game's own file are taken over, then those of `Console/Saved Games of <version>`, where a build of 2026-12-26 put them |
| a place of the other disc | `save_convert.c` makes it fit. Our file stays as it is until the game saves again |
| the game's own file cannot be read | it is left alone, for the game to say what is wrong |

## Converting

What differs between the discs is in the [game notes](../game-notes/saved-games.md#objects). `save_layout.h` lists the objects that
only one of them has; `tools/save_layout.py` makes it from both discs. An object the other disc does not have is as in a new game
afterwards. Of the one map whose explored part is finer on the European disc, squares are taken over by their middle, so its edges
can change a little. Everything else comes back as it was.

## Importing

The [launcher](../launcher/window.md) imports a game into a place of the player's choice. Files in `Saved games/Import/` are
also looked through at every start of the game, in folders inside it too. `save_import.c` goes by their content, not
by their names, and only reads them:

| File | From |
|---|---|
| `Saved Games` | an Xbox, or `Console/` of this program |
| `DATA0` in `BESLES-52569` | a PlayStation 2, European version, or a folder that PCSX2 uses as a memory card |
| `.psu` | a folder copied from a PlayStation 2's memory card |
| `.ps2` | the image of a whole memory card, as PCSX2 keeps it ([`save_card.c`](../game-notes/saved-games.md#memory-cards)). Tried with one that [mymcplus](https://git.sr.ht/~thestr4ng3r/mymcplus) made |

Of a file in the folder each game goes into the next free place, and `Import/Imported.txt` notes it, so that it comes only once. When no place is free, the
log says so and the next start tries again.

A game of the PlayStation 2 is brought into the form of the European disc, whose levels have the same objects. Its options are not
taken over. It is refused when it has been to a level that cannot be told
([the maps of the PlayStation 2](../game-notes/saved-games.md#the-playstation-2)).

## A `.sav` file

It is little-endian:

| Offset | Content |
|---|---|
| 0x00 | `HTSAVE01` |
| 0x08 | size of this header, 0x180 |
| 0x0C | size of the state, 0xB248 |
| 0x10 | CRC-32 of everything from 0x14 on |
| 0x14 | the map, by its place in the game's list |
| 0x18 | when it was saved, 8 bytes, in nanoseconds since 1970 (UTC) |
| 0x20 | title of the level, UTF-8 |
| 0x80 | what the game's file has for all places, from its 0x54 to 0x13C: the minigames and the options |
| 0x180 | the state as it is in the game's file, of the disc it was saved on |
