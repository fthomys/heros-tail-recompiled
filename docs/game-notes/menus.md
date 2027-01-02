# Menus

The interface is made of classes that begin with `GUI_`; `tools/classes.py europe GUI_Menu --functions` lists the functions
of one. The addresses for both discs are in [addresses.md](addresses.md#menus).

## Boxes

Everything comes from `GUI_Base` and has a box at +0xC0, in a room of 1280 by 960 and counted from the box its first word
points to. 0x001ABE90 turns it into x, y, width and height on a screen of 640 by 480. Bit 0x10 at +0xB4 means that what is
drawn moves on its own; the place is 0, 0 then.

| Object | What |
|---|---|
| +0xC0 | the box of the one it belongs to, 0 for none |
| +0xCC, +0xD0 | x and y |
| +0xD8, +0xDC | width and height |
| +0xE0 | bit 4: place and size are counted in the width of the one it belongs to, which is 1280 for that |

## The display

Gems, breath, bars and the scroll that offers help are parts of `GUI_Panel`, each a `GUI_PanelItem` with pictures and texts that
belong to it. 0x0019F3C0 draws the first, 0x001B3A30 the others. They keep 160 of the 1280 free at the sides, and one that is not
shown waits outside the picture, above, below or at x 1274 and more. Its description, at +0x300, has the number of the part at
+0x1C, and at +0x2 the side it comes from: 1 left, 2 right, 4 below, otherwise above.

The eggs, dark gems and light gems wait at y -170 with a height of 128. Their numbers stand below them, 20 lines high on a screen of 640 by 480, with a black
shadow two pixels further down, and reach 4.5 lines into the picture. The letters themselves end above it, but the feet of the shadow do not:
once they were shown, black dots stay in the first row, with an `x 0` at 245, 263, 373 and 391. The game does that itself, in its own size
and shape too. A television of the time cut that row off.

## Text on the screen

0x0001DD50 draws an interface, also over a film. Its object is the painter, which everything that draws gets as its argument. There are
several, each with its own table, and in a frame they come in this order:

| Painter | On the US disc | |
|---|---|---|
| 0x00312400 | 0x00311538 | only at a shop pad with a hologram: the shopkeeper in the [upper left corner](graphics.md#a-frame) |
| 0x002F1408 | 0x002F0540 | the whole screen |
| 0x003369B8 | 0x00335AF0 | the whole screen, with the panel, the menus and the text |

What they have in common:

| | |
|---|---|
| 0x0001CDB0 | how the next lines look: the archive 0x01000028, the font 0x07000001, the colour with red in the lowest byte, the size, 4 for the middle. White is 0x80808080 |
| +0x3D8, +0x3EC | the size of the letters; 4 for the middle, 0 for the left |
| +0x3DC to +0x3E8 | x, y, width and height of the box for them, on a screen of 640 by 480 |
| 0x0001CD20 | writes a line in UTF-16 there, with [pictures of buttons](archives.md#button-pictures), and moves the box down |
| +0x120 of its table | measures such a line: two words for the size, the line, the scale |
| 0x0001CA00 | fills a rectangle: four words for the box, and a colour with red in the lowest byte |

`[0x0042BDD4]` is the archive once it is loaded.

## What somebody says

Scenes, talks and Trina's hints share one box. 0x001A36A0 begins a line in it with the speaker, the text, the flags and the length of
the voice, 0x001A37C0 ends it, 0x001A3F30 is its frame and 0x001A3310 draws the letters. A talk with a figure, such as Flame in
Dragon Village, is a [scene](levels.md#scenes) too.

| The box | On the US disc 4 bytes earlier |
|---|---|
| +0x20, +0x30, +0x4C | the room for the letters, as x, y, width and height; the painter that writes them; the text in UTF-16 |
| +0x34 | 2 while the line is typed and then stands, 3 while the box closes, 4 for a question |
| +0x3C | flags |
| +0x40, +0x44 | the text, the speaker |
| +0x54, +0x58, +0x60 | when it ends, how much time is over, when the last letter is there, all in sixtieths of a second |

| Flag | What |
|---|---|
| 1 | ends by itself |
| 2 | takes no button. Without it A brings all letters at once, and the next A ends the line |
| 8 | the time for the letters comes from the text, not from the voice |
| 0x10 | a hint |
| 0x20 | A has brought all letters |

The function at +0xF0 of the painter's table, 0x0001AE10, breaks the text into rows. It takes the text, the room for it, where to write
what it finds, 0, the scale and 1 for the rows that do not fit too:

| What it finds | |
|---|---|
| +0x0, +0x1 | how many rows, how many of them fit, a byte each |
| +0x8 | how many letters, two bytes |
| +0xC | the rows, 16 bytes each, up to 20: where one begins, and at +0x4 how many letters it has, a byte |

The letters are spread evenly over the time in +0x60. As soon as a row is begun that does not fit, 0x0001ABB0 leaves out the first
one.

Lines of scenes have 3, and so have those of talks that are no scene: there the word at 0x004474F8 stays 0 and the world goes on, but the
figure's frame (0x000F9570) does not run until the talk is over. Their voice begins up to 0.2 seconds after them, and they go two seconds after the last letter. 0x00091070
begins lines with 0xC, and hints have 0x213.

Once all of a line that waits for A is there, 0x001A3310 writes the text 0x28000166, "Press ~A.", into the box: in the colour
0x80326480, up to 540 on the right and 411 below, where every box has room for it. With the flag 0x80 it writes 0x28000229 and
0x28000228 instead, on the right and on the left.

## A menu and its rows

`GUI_Menu` has a list of rows, each a `GUI_MenuItem`:

| Menu | What |
|---|---|
| +0x15C | the first row's node: next node at +0x0, the one before at +0x4, the row at +0xC |
| +0x16C | 1 while it runs, 2 while the menu at +0x170 lies over it |
| +0x1A0 | 1 open, 2 answered, 0x20 for a menu whose rows are not marked |
| +0x1A4, +0x1A8 | the answer, the chosen row's number |

| Row | What |
|---|---|
| +0x48 | its number |
| +0xB4 | bit 2 for the violet light behind it. 0x001AF470 gives it to the chosen row, unless the menu has 0x20 at +0x1A0 |
| +0x2EC | bit 1 for one that cannot be chosen, 2 for one that is not drawn. The row of the pause that goes on has 4 and can be chosen |
| +0x2F0 | the value: which one of several, or 0 to 100 as a float for a bar |
| +0x2F4 | of a bar: for how many frames in a row it has moved. The effects are heard (0x1AF0069D) whenever that is a multiple of 8 |

0x001AF330 is a menu's frame. It runs the chosen row's function at +0xA4, which moves on with up and down and hands A to
the menu. Rows with something to change do other things there:

| Class | Frame | What it does |
|---|---|---|
| `MenuItem_OneOf` | 0x00014D60 | left and right change the value through the functions at +0xC0 and +0xC4. A does nothing |
| `MenuItem_Level` | 0x00015980 | left and right move the bar by 1 in every frame, the function at +0xBC sets the volume. The function at +0x5C draws the text and the bar, which lies 24 pixels below the top of the row's box and 6 inside it on every side |

## How a menu is made

The function at +0x30 of a menu makes its rows (0x001AF9B0) from descriptions, 0x48 bytes each. At its end 0x001ABFD0
measures every row and gives it its place, with the four numbers from +0x17C on:

| Menu | What |
|---|---|
| +0x174, +0x178 | the descriptions of the rows, and how many |
| +0x18C, +0x190 | that of the title and of the last line; 0x000148D0 makes these two from a name, a text and the room above and below |

| Description | What |
|---|---|
| +0x00 | 0x002F009C, a table whose function at +0x10 makes the row |
| +0x04 | the row's number |
| +0x10 | the record of its class, whose last word makes the object |
| +0x14, +0x18 | the archive of the texts, 0x0100002D, and the text's number |
| +0x24 | a name nobody sees |
| +0x44 | what the row has at +0x2EC |

`MenuItem_OneOf` shows its text and one of several others behind it, and is as wide as its widest value. It has their
number at +0x2FC and a list of text numbers at +0x300. The functions at +0xB8 and +0xBC set and get the value. Its
subclasses are nothing more than these four things. It keeps its texts and the width at +0x2F4 until the language at +0x314
is another one.

0x00017860 finds a text by its number in the language at 0x0042BDA4 and returns it as UTF-16.

"Language" lays another menu over the options: 0x00022BC0 lets the options wait, their bit 1 at +0x1A0 is taken away, and
0x00014DD0 hangs the new menu below them. The new one's function at +0x48 wakes the options when it closes. The US disc
has that menu too, but nothing opens it.

The options (`OptionsMenu`) have these rows. Everything but the language and saving works by itself wherever its class is used:

| Row | Class | Europe | USA |
|---|---|---|---|
| Language, hidden in the pause | `GUI_MenuItem` | 1004 | none |
| Music volume | `MenuItem_MusicVol` | 1001 | 1001 |
| Volume of the effects | `MenuItem_SFXVol` | 1005 | 1004 |
| Vibration | `MenuItem_Rumble` | 1002 | 1002 |
| Y-axis through a figure's eyes | `MenuItem_CameraAxis` | 1007 | 1006 |
| Y-axis as Sgt. Byrd | `MenuItem_FlyingControl` | 1009 | 1008 |
| Y-axis as Sparx | `MenuItem_SparxYAxis` | 1011 | 1010 |
| Camera | `MenuItem_PassiveCamera` | 1010 | 1009 |
| Save game, hidden in the title | `GUI_MenuItem` | 1008 | 1007 |

A menu has room for 12 rows and a title; with more its box goes beyond the picture.

## The pause

`GUI_PauseMenu` has a list of rows for levels (0x0034F658) and a longer one for minigames (0x0034F730). Its function at +0xA0, 0x001B3210,
goes by their numbers:

| Row | What |
|---|---|
| 2 | goes on |
| 5 | the options |
| 4, 3 | only in a minigame: begin it again, leave it |
| 1 | asks with the `GUI_Confirm` at 0x00450638, then goes to the title |

## Rows that are buttons

`GUI_ButtonMenu`, `GUI_Confirm` and, with bit 1 at +0x1D0, `MemCardMenu` do not choose a row. Each row is a button, and a
table of pairs says which: the button's bit, then the row's number.

| Table | For |
|---|---|
| 0x0034F648 | questions: B or BACK is row 0, "No"; A is row 1, "Yes" |
| 0x00349500 | saving: A, B, X, Y are 1 to 4 |
| 0x003494E0 | saving on the European disc while +0x1C0 is 0: A, Y, B, X in the order of the rows |

## Places for saved games

`MemCardSlotMenu` draws its three rows itself (0x00027370), from numbers in the code: the list is at 8 and 12 percent of the
screen, 32 by 62 percent large, without 30 pixels above and below, and each quarter of its height has one line. The first
says "Choose".

## Pages without a menu

The atlas, the shop and the lists of what was unlocked come from `GUI_ScreenItem`. They have no rows: animated scenes from
the archives say where text goes, and each class counts its own lines.

Whether something was pressed is asked by nearly all of them, and by the menus, through 0x00158060(buttons, 1). It keeps
what was down when it was asked last, so that a press counts once, for the first one that asks.

| Class | Function | What it asks for |
|---|---|---|
| `GUI_StatusItem`, the abilities in the atlas | 0x001B5490 | 0x11, 0x22, 0x44 and 0x88: up, down, left, right |
| `GUI_EggSelector`, the rows of its status | 0x001B6FC0 | the same words of the controller, without asking |
| `GUI_ShopList`, the shop | 0x001A7AB0 | A, and B or BACK. For left and right it looks at the controller itself |
| `GUI_ModelList`, `GUI_ArtList`, `GUI_MGList`, [what was unlocked](#what-was-unlocked) | 0x001B7A40, 0x001B7E00, 0x001B80B0 | left and right, B or BACK; the last one up, down, L, R and A too |
| `GUI_ModelViewer` | 0x001B8780 | the right stick: right and left turn what it shows, up and down change how far away it is |

### The atlas

`GUI_Status` shows one page at a time, made of parts with a box each. 0x001B6060 is its frame, 0x001B5ED0 asks for the
buttons that lead to another page.

| Page | What |
|---|---|
| +0x16C, +0x198 | the page shown, the one asked for |
| +0x178, +0x17C | its parts, and how many |
| +0x1A0 | 0 comes, 1 stands, 2 goes |
| +0x1A4 | 0 when the player opens the atlas, 1 when a teleport pass asks for a shop pad, which A chooses. With 3 A goes to the level shown, not seen in the game |

| Part | What |
|---|---|
| +0x3C | bit 0x40: not shown |
| +0x28C | the number of its text or picture |
| +0x2D8 | 4 once it stands still |
| +0x300 | its description, with its number at +0x14 |

| Page | What | Its labels, by the text's number |
|---|---|---|
| 0x61000010 | the map | 0x280001B5 select (A) with a teleport pass, 0x2800085B close (B), 0x2800085E help (A), 0x2800085D status (Y), 0x2800085C tasks (X) |
| 0x61000023 | status | 0x280001EE map (B), 0x280005AC power-ups (R) |
| 0x61000043 | power-ups | 0x280001EE map (B), 0x280005AD status (L) |
| 0x61000024 | tasks | 0x280001EE map (B) |
| 0x6100002F | help | 0x280001EE map (B) |

Two parts have something to choose. Both say what it is in the part 0x61000013 below:

| Part | Chosen | Where, in 640 by 480 | The texts |
|---|---|---|---|
| `GUI_EggSelector` | +0x330, 0 to 7 | from 184, 92 on, each row 377 x 37 | 0x0034FA00, 8 bytes each |
| the one with 0x61000054 at +0x1C of its description | +0x33C, 0 to 13 | from 102, 89 on, 88 x 100 each: two rows of five and one of four, which begins 40 further right | 0x0034F89C, 24 bytes each |

`GUI_MiniMap` is the map in it:

| Map | What |
|---|---|
| +0xB4 | bit 1 it can be moved, 2 and 0x10 L and R change the level, 4 left and right go through places and the map follows |
| +0xC0 | its box, copied from the part it lies in whenever that is drawn (0x001B0760, with the map at +0x330) |
| +0x2D8 | the zoom: pixels of the 640 by 480 for one unit of the level |
| +0x2DC, +0x2E4 | what is in the middle, x and z of the level. Up on the map is a growing z |
| +0x2FC | with bit 4 at +0xB4 the chosen place. 0x001B0050 and 0x001B0100 go to the next and the one before, 0x001AFE70 finds what it is, 0x001AFEB0 brings the map there |

The places are 32 bytes each from 0x0043BCCC on, their count is at 0x0043BCC8:

| Place | What |
|---|---|
| +0x0, +0x2 | where its map is in the list at 0x00446FD8, and its own number, two bytes each |
| +0x4, +0xC | x and z |
| +0x10 | 1 for what the map shows |
| +0x14 | bit 1: a shop pad that was stepped on |
| +0x18 | 0x4A000012 a shop pad |

0x00021F30 finds the one with a number among those of a level that a function lets through. For a teleport pass that is
0x001AFE10: pads that were stepped on, without the one Spyro stands on (0x0034F5A0). The level shown is at 0x0034F598.
0x61000052 and 0x61000053 are the arrows beside the name of the pad.

The map lies in the part 0x61000051, and its own box begins at 0, 0 of that.
0x001B0CC0 moves it by up to 10 pixels a frame with the left stick, then keeps it inside the picture. In a box that is wider than the
picture it goes to the right end.

Eggs and abilities are models: parts of the kinds 0x61000016 and 0x61000054, at +0x1C of their description, have them in a list at
+0x13C of the object at +0x164, each with its place at +0xC8. 0x001B6B90 makes them, 1.34 times as far apart in the console's wide
screen.

### The shop

`PanelShop` is a page like the atlas, with the frame 0x001A5A70. `GUI_ShopList` is its part for the wares, which lie in a ring of
radius 7. The one in front can be bought. The words and arrows round it are parts of their own.

| List | What |
|---|---|
| +0x314 | the page. At +0x19C and +0x1A0 of that is how long nobody did anything |
| +0x330, +0x334, +0x338 | the wares, 0x2C bytes each with how many are wanted at +0x4; how many there are; the one in front, -1 at first |
| +0x340, +0x344 | wait until the next step while left or right is held |
| +0x350, +0x354 | the angle between two wares, and that of the ring |
| +0x358 | 1 while it asks "Are you sure?" |

Left brings the next ware, which lies on the right, and right the one before. When it asks, they make it one less and one more.
0x61000046 and 0x61000047 are the arrows on the left and right, beside the wares or beside the number. A ware k places further on is
seen at x = 320 + 69 sin a / (1.08 - cos a), with a = 2 pi k / count, measured in a picture.

| Text | What | Button |
|---|---|---|
| 0x28000033, 0x28000039 | "Buy", "Exit" | A, B |
| 0x28000208, 0x28000209 | "Yes", "No" | A, B |

### What was unlocked

`GUI_ModelView`, `GUI_ArtView` and `GUI_MiniGames` have the frame that all pages share, 0x001B5050. Their parts never say that they
stand still. The word at 0x00446FC0 has a bit for each extra, and the byte after it, 0x00446FC2, unlocks every model
and picture. 0x00032D90 sets them all.

| Part | What |
|---|---|
| `GUI_ModelList`, `GUI_ArtList` | +0x330 how many, +0x334 the one shown. The arrows 0x06000057 beside them have no number |
| `GUI_ModelViewer` | +0x330 the angle, +0x334 how far away, from 2 to +0x338 |
| `GUI_MGList` | +0x330 whose games, 0 to 3, by the table 0x0034FAC0 with 12 bytes each: the name, the bits that unlock them, their list. +0x332 the row, 0 to 3, +0x333 1 for hard. Rows are 40 apart; the columns of the times are 110 wide and end at its right edge |

"Select" and "Exit" below the minigames are one text, 0x280005BE.
