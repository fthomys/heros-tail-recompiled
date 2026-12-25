# Levels

A level is a map, a class of the engine with one object per level. Each object enters itself into a list when it
is made: the pointers from 0x00446FD8 on, their number at 0x00446FD0, 200 at most.

| In a map | What |
|---|---|
| +0xC8 | its place in the list |
| +0xDC | its hash, such as 0x01000037 for Dragon Village |
| +0xE0 | a second hash, which a search can ask for too. Not looked into |
| virtual function at +0x80 | its name, such as `Dragon Village (Hub Realm1A)` |
| virtual function at +0x84 | the short one, such as `Realm1A` |

The game's mode for playing has a list of 35 maps of its own, pairs of a map's hash and a second hash, at
0x00348CE0. It begins with 0x01000037.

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
