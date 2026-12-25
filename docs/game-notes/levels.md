# Levels

A level is a map, a class of the engine with one object per level. Each object enters itself into a list when it
is made: the pointers from 0x00446FD8 on, their number at 0x00446FD0, 200 at most.

| In a map | What |
|---|---|
| +0xC8 | its place in the list |
| +0xDC | its hash, such as 0x01000037 for Dragon Village |
| +0xE0 | a second hash that tells maps with the same first one apart, mostly 0 |
| virtual function at +0x80 | its name, such as `Dragon Village (Hub Realm1A)` |
| virtual function at +0x84 | the short one, such as `Realm1A` |

The game's mode for playing has a list of 35 maps of its own, pairs of a map's hash and a second hash, at
0x00348CE0. It begins with 0x01000037.

## The maps

65 on both discs, in the same places and with the same names. `HT_START_MAP` takes a hash from here
([testing.md](../development/testing.md#environment)), and `tools/levels.py` reads this table.

| Place | Hash | Name in the program |
|---|---|---|
| 22 | `0x01000037` | Dragon Village (Hub Realm1A) |
| 21 | `0x01000039` | Dragon Swamp (Realm1B) |
| 20 | `0x0100003A` | Dragon Shores (Realm1C) |
| 25 | `0x01000087` | Gnasty Gnorc (Realm1Z) |
| 27 | `0x0100003B` | The Beach (Hub Realm2A) |
| 32 | `0x0100005A` | Sunken City (Realm2B) |
| 30 | `0x0100005B:0x0500000C` | Cloud City (Realm2C) |
| 31 | `0x0100005B:0x0500000B` | Cloud City Ball Gadget (Realm2C) |
| 33 | `0x010000EC` | Watery Tomb (Realm2Z) |
| 34 | `0x01000038` | Frostbite Village (Hub Realm3A) |
| 36 | `0x0100005C` | Mountain Pass (Realm3B) |
| 35 | `0x01000059` | Ice Citadel (Realm3C) |
| 37 | `0x010000E5` | Red's Chamber (Realm3Z) |
| 41 | `0x0100005D` | Stormy Beach (Realm4A) |
| 45 | `0x0100005E` | Volcano Ascent (Realm4B) |
| 46 | `0x0100005F:0x0500000B` | Volcano Descent 1 (Realm4C) |
| 47 | `0x0100005F:0x0500000C` | Volcano Descent 2 (Realm4C) |
| 48 | `0x0100005F:0x0500000D` | Volcano Descent 3 (Realm4C) |
| 38 | `0x010000A1` | Mine & Foundry (Realm4D) |
| 40 | `0x010000A2` | Professors Laboratory (Realm4E) |
| 39 | `0x010000ED` | MechaRed (Realm4Z) |
| 52 | `0x01000092` | Swamp Attack (MR1_Spy) |
| 49 | `0x010000D3` | Blinky MiniGame (MR1_Blk) |
| 50 | `0x01000093` | SrgBird MiniGame (MR1_Sgt) |
| 51 | `0x01000094` | Sparx MiniGame (MR1_Spx) |
| 56 | `0x01000098` | Turtle MiniGame (MR2_Spy) |
| 53 | `0x010000C9` | Blinky MiniGame (MR2_Blk) |
| 54 | `0x010000D7` | SrgBird MiniGame (MR2_Sgt) |
| 55 | `0x010000D6` | Sparx MiniGame (MR2_Spx) |
| 60 | `0x010000BE` | Spyro MiniGame (MR3_Spy) |
| 57 | `0x010000D4` | Blinky MiniGame (MR3_Blk) |
| 58 | `0x0100009A` | SrgBird MiniGame (MR3_Sgt) |
| 59 | `0x010000C8` | Sparx MiniGame (MR3_Spx) |
| 64 | `0x010000BF` | Spyro MiniGame (MR4_Spy) |
| 61 | `0x010000D5` | Blinky MiniGame (MR4_Blk) |
| 62 | `0x010000A3` | SrgBird MiniGame (MR4_Sgt) |
| 63 | `0x010000B4` | Sparx MiniGame (MR4_Spx) |
| 2 | `0x0100015C` | Credits |

The other 27 were for the developers or belong to no level: Titles (19, 0x01000029), Shop (10, 0x0100003D),
Rock Golem (26, 0x0100001A, called Boss1), Playroom (6), Model Viewer (7), Platform Area (16), TestBeach (17), Ball
Gadget Test Level (18), eight named `test_` and two letters, and eleven without a name.

## A new game

The first scene and the professor's laboratory come before Dragon Village, close to two minutes together. START
and A do not skip the first one, A and X not the second.

0x00022080 empties the place of a saved game. Among other things it copies the start, a place in the list of maps,
from 0x00449A80. Nothing in the program writes that address directly.

The title menu has code that starts on a chosen map (0x00033100), and another place reads `GeoHashCode` and
`MapHashCode` from the section `StartOptions` of a settings file (0x00011EC0), both left over from the developers.
Whether they can still be reached is not known.

## Classes

The engine knows its classes by records of four words, such as `Map_DragonVillage` at 0x002F78FC:

| Word | What |
|---|---|
| 0 | the record of the class it comes from |
| 1 | the name |
| 2 | the size of an object |
| 3 | the function that makes one |

Every class's table of functions begins with one that only returns the record. `tools/classes.py` finds them that way and
lists them all.
