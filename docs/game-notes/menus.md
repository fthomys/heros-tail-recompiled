# Menus

The interface is made of classes that begin with `GUI_`; `tools/classes.py europe GUI_Menu --functions` lists the functions
of one. The addresses for both discs are in [addresses.md](addresses.md#menus).

## Boxes

Everything comes from `GUI_Base` and has a box at +0xC0, in a room of 1280 by 960 and counted from the box its first word
points to. 0x001ABE90 turns it into x, y, width and height on a screen of 640 by 480. Bit 0x10 at +0xB4 means that what is
drawn moves on its own; the place is 0, 0 then.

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
| +0x2EC | 1 for one that cannot be chosen, 2 for one that is not drawn |
| +0x2F0 | the value: which one of several, or 0 to 100 as a float for a bar |

0x001AF330 is a menu's frame. It runs the chosen row's function at +0xA4, which moves on with up and down and hands A to
the menu. Rows with something to change do other things there:

| Class | Frame | What it does |
|---|---|---|
| `MenuItem_OneOf` | 0x00014D60 | left and right change the value through the functions at +0xC0 and +0xC4. A does nothing |
| `MenuItem_Level` | 0x00015980 | left and right move the bar, the function at +0xBC sets the volume. The bar begins 6 pixels inside the row's box |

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
| `GUI_StatusItem`, the lines of the atlas | 0x001B5490 | 0x11, 0x22, 0x44 and 0x88: up, down, left, right |
| `GUI_ShopList`, the shop | 0x001A7AB0 | A, and B or BACK |
| `GUI_ModelList`, `GUI_ArtList`, `GUI_MGList`, what was unlocked | 0x001B7A40, 0x001B7E00, 0x001B80B0 | not looked at closely |
| `GUI_ModelViewer` | 0x001B8780 | the right stick, which turns what it shows |

### The atlas

`GUI_Status` shows one page at a time, made of parts with a box each. 0x001B6060 is its frame, 0x001B5ED0 asks for the
buttons that lead to another page.

| Page | What |
|---|---|
| +0x16C, +0x198 | the page shown, the one asked for |
| +0x178, +0x17C | its parts, and how many |
| +0x1A0 | 0 comes, 1 stands, 2 goes |
| +0x1A4 | 0 when the player opens the atlas. With 1 and 3 A does something else on the map, not looked at closely |

| Part | What |
|---|---|
| +0x3C | bit 0x40: not shown |
| +0x28C | the number of its text or picture |
| +0x2D8 | 4 once it stands still |
| +0x300 | its description, with its number at +0x14 |

| Page | What | Its labels, by the text's number |
|---|---|---|
| 0x61000010 | the map | 0x2800085B close (B), 0x2800085E help (A), 0x2800085D status (Y), 0x2800085C tasks (X) |
| 0x61000023 | status | 0x280001EE map (B), 0x280005AC power-ups (R) |
| 0x61000043 | power-ups | 0x280001EE map (B), 0x280005AD status (L) |
| 0x61000024 | tasks | 0x280001EE map (B) |
| 0x6100002F | help | 0x280001EE map (B) |

`GUI_MiniMap` is the map in it:

| Map | What |
|---|---|
| +0xB4 | bit 1 it can be moved, 2 and 0x10 L and R change the level, 4 left and right go through places and the map follows |
| +0x2D8 | the zoom: pixels of the 640 by 480 for one unit of the level |
| +0x2DC, +0x2E4 | what is in the middle, x and z of the level. Up on the map is a growing z |
| +0x2FC | with bit 4 at +0xB4 the chosen place. 0x001B0050 and 0x001B0100 go to the next and the one before, 0x001AFE70 finds what it is |

0x001B0CC0 moves it by up to 10 pixels a frame with the left stick, then keeps it inside the picture.
