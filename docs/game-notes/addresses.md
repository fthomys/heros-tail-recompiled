# Addresses

Functions and variables of the program, for both versions.

## Start

| Europe | USA | What |
|---|---|---|
| 0x0026E189 | 0x0026D329 | entry point |
| 0x0027062C | 0x0026F7CC | XAPI starts the main thread here |
| 0x001B9580 | 0x001B87A0 | `main` ([program.md](program.md#start-up)) |
| 0x001B94F0 | 0x001B8710 | runs the game object from start to end |
| 0x00013130 | 0x00013040 | makes the first part of the logos and the legal text |
| 0x00013050 | 0x00012F70 | counts how long the legal text stays |
| 0x00470F70 | 0x0046FFA0 | address of the game object |
| 0x002EF020 | 0x002EE180 | table of the kernel imports |
| 0x004B82AC | 0x004B72D4 | TLS index |

## Settings of the console

[discs.md](discs.md#tv-standard-and-picture)

| Europe | USA | What |
|---|---|---|
| 0x0026EA41 | 0x0026DBE1 | XAPI: the TV standard, 3 is PAL |
| 0x0026EA6A | 0x0026DC0A | XAPI: the picture, 0x01 wide, 0x08 480p, 0x40 60 Hz on PAL |
| 0x0026EA14 | 0x0026DBB4 | XAPI: the language |
| 0x001D0810 | 0x001CFA70 | the game chooses mode, refresh rate and language from them |
| 0x0034FD60 | 0x0034EDD8 | table from the console's language to the game's |
| 0x0042BDA0 | not looked up | the texts; the byte at +4 is their language |
| 0x000179C0 | not looked up | changes the texts to a language |

## The length of a frame

[program.md](program.md#the-length-of-a-frame)

| Europe | USA | What |
|---|---|---|
| 0x001B92A0 | 0x001B84C0 | measures it |
| 0x001C1C30 | 0x001C0EC0 | works out all that follows from it |
| 0x0034FBC8 to 0x0034FC00 | 0x0034EC40 to 0x0034EC78 | the rates and what follows from them |
| 0x004713C0 | 0x004703F0 | points to the engine's device |
| 0x001D19C0 | 0x001D0C20 | makes the pictures anew for another rate |
| 0x000F0D10, 0x0031CD04 | 0x000F0440, 0x0031BE3C | Spyro's jump, what it gathers in a frame |
| 0x0043DCD8 | 0x0043CD08 | seconds played |

## Direct3D

| Europe | USA | What |
|---|---|---|
| 0x00283EC0 | 0x00283020 | makes the pushbuffer, right after the GPU's semaphore; `this` (ecx) is the device, whose word at +0x30 is the semaphore's address |
| 0x0028ADE0 | 0x00289F40 | calls it while it makes the device |
| 0x00288D80 | 0x00287EE0 | `CreateDevice` |
| 0x001D2420 | 0x001D1680 | the game calls `CreateDevice` |
| 0x00287C30 | 0x00286D90 | `GetDisplayFieldStatus`, with the count of vertical blanks; only 0x002C0420 in the film decoder calls it |

## Sound

| Europe | USA | What |
|---|---|---|
| 0x0027073F | 0x0026F8DF | XAPI asks the kernel for the console's sound setting (setting 9); called by the game (0x002366C0) and by DirectSound |
| 0x002B9161 | 0x002B82C1 | DirectSound's interrupt routine, connected in 0x002B916D |
| 0x002B5BD0 | 0x002B4D30 | DirectSound's lock: raises the IRQL to 2 unless it is there already, and remembers the old one |
| 0x00260920 | 0x0025FAB0 | makes the buffer of one speaker ([sound.md](sound.md)) |
| 0x002606F0 | 0x0025F880 | has the mixer write the next part into all five |
| 0x0026AAD0 | 0x00269C70 | the game's mixer |
| 0x0026A700 | 0x002698A0 | its reverb |

## Memory

| Europe | USA | What |
|---|---|---|
| 0x002605D0 | 0x0025F760 | sets up the two pools the game takes its memory from |
| 0x001D8E50 | 0x001D8090 | sets up one pool and fills it with the byte 0x51 |

## Controls

[controls.md](controls.md). The functions that look at the controller themselves stand in the same order behind `READS` in
`runtime/manual_europe.c` and `manual_usa.c`.

| Europe | USA | What |
|---|---|---|
| 0x001D2FA0 | 0x001D2200 | reads all controllers |
| 0x00470F68 | 0x0046FF98 | points to what they said |
| 0x0044DC60 | 0x0044CC90 | which one plays |
| 0x000C5240 | 0x000C4A20 | takes a figure's direction from the left stick |
| 0x000C51C0 | 0x000C49A0 | whether an action is held |
| 0x000C81D0 | 0x000C79B0 | whether it was just pressed |
| 0x000C5200 | 0x000C49E0 | what was let go and pressed again since an action was used |
| 0x000C5A80 | 0x000C5260 | whether to look through the figure's eyes |
| 0x00021010 | 0x00020C90 | a frame of the game's loop: START, BACK, black |
| 0x00012450 | 0x000123C0 | counts how long nothing was pressed |
| 0x001444E0 | 0x00143BE0 | how far to turn the follow camera |
| 0x00145240 | 0x00144940 | a frame of the follow camera |
| 0x000EB290 | 0x000EA9E0 | Spyro's charge |
| 0x000FC970 | 0x000FC080 | probably his charge under water |
| 0x0013A0F0 | 0x001397B0 | the same for the camera behind the ball |
| 0x0013EDA0 | 0x0013E3E0 | a frame of the camera in a figure's eyes |
| 0x0007E1D0 | 0x0007DAF0 | brings a value closer to another one |
| 0x000F9570 | 0x000F8C80 | a frame of Spyro at a gun |
| 0x000A9AE0 | 0x000A93A0 | where a part of the gun points |
| 0x000F7490 | 0x000F6BA0 | a frame of Spyro in a cannon |
| 0x0007E500 | 0x0007DE20 | where a part of the cannon points |
| 0x00115160 | 0x00114AB0 | a frame of Sparx's flight |
| 0x0034FBE4 | 0x0034EC5C | how long this frame is, 1 at full speed |
| 0x00348530, 0x00348538 | 0x00347610, 0x00347618 | up and down turned around in a figure's eyes, for Sparx |
| 0x00033550 | 0x00033190 | a frame of the title, which waits for START |
| 0x0043DCE0 | 0x0043CD10 | Spyro's breath |
| 0x0043DD08 | 0x0043CD38 | what he has learned |

## Menus

[menus.md](menus.md)

| Europe | USA | What |
|---|---|---|
| 0x001AF330 | 0x001AE640 | a frame of a menu |
| 0x001AF470 | 0x001AE780 | chooses a row by its number |
| 0x001ABE90 | 0x001AB100 | where something is on the screen |
| 0x00158060 | 0x00157550 | whether something was pressed, asked by menus and pages |
| 0x001B6060 | 0x001B5200 | a frame of the atlas |
| 0x001B0CC0 | 0x001B0010 | moves the map in it |
| 0x001B0050, 0x001B0100 | 0x001AF370, 0x001AF420 | the next place on the map, the one before |
| 0x001AFE70 | 0x001AF190 | finds what a place is |
| 0x001B5490 | 0x001B4640 | a frame of a line of the atlas |
| 0x001A7AB0 | 0x001A6D50 | the shop |
| 0x001B7A40, 0x001B7E00, 0x001B80B0 | 0x001B6BF0, 0x001B6FB0, 0x001B7260 | `GUI_ModelList`, `GUI_ArtList`, `GUI_MGList`: what was unlocked |
| 0x001B8780 | 0x001B79A0 | `GUI_ModelViewer`, turns what it shows |
| 0x00154C40 | 0x001542E0 | plays a sound: 0x1AF00010 for another row, 0x1AF00017 for a change |
| 0x00014D60 | 0x00014C60 | a frame of a row with one of several values |
| 0x00015980 | 0x000157A0 | a frame of a row with a bar |
| 0x000149C0, 0x00015280 | 0x000148E0, 0x00013E90 | makes the rows of the options, answers the one that was confirmed |
| 0x00032100, 0x000333C0 | 0x00031D80, 0x00033000 | the same in the title's menu |
| 0x001AF9B0 | 0x001AECC0 | makes the rows of any menu |
| 0x001ABFD0 | 0x001AB240 | measures a menu and gives its rows their places |
| 0x001AEF30 | 0x001AE260 | a frame of a row that is only confirmed |
| 0x00017860 | 0x00017610 | finds a text by its number |
| 0x0042BDA4 | 0x0042ADD4 | the language |
| 0x002F009C | 0x002EF1FC | table of functions of a row's description |
| 0x000148D0 | 0x00014890 | makes the description of a title |
| 0x00012680, 0x00014280 | 0x000125F0, 0x00014210 | make a menu in memory |
| 0x00015330 | 0x00015150 | makes a `MenuItem_OneOf` |
| 0x00022BC0, 0x00014DD0 | 0x00022840, 0x000260F0 | lets a menu wait, lays another over it |
| 0x0034F648 | 0x0034E6C0 | the buttons of questions |
| 0x00349500 | 0x00348578 | the buttons for saving |
| 0x003494E0 | none | the same in the order of the rows |

## Buttons in texts

| Europe | USA | What |
|---|---|---|
| 0x00348E78 | 0x00347F10 | letter of a button to its picture ([archives.md](archives.md#button-pictures)) |

## Pictures

| Europe | USA | What |
|---|---|---|
| 0x00426648 | 0x004256C0 | format of a picture in an archive to that of the graphics chip ([archives.md](archives.md#pictures)) |

## Levels

[levels.md](levels.md)

| Europe | USA | What |
|---|---|---|
| 0x00446FD0 | 0x00446000 | how many maps there are |
| 0x00446FD8 | 0x00446008 | pointers to them |
| 0x00449A80 | 0x00448AB0 | the map a new game begins on, as a place in that list |
| 0x00348CE0 | 0x00347D78 | the maps of the mode for playing, 35 pairs of hashes |
| 0x000242B0 | 0x00023F30 | makes a map and enters it into the list |
| 0x00024810 | 0x00024490 | finds a map by its hash |
| 0x00024860 | 0x000244E0 | the same, and answers with its place in the list |
| 0x00022080 | 0x00021D00 | empties the place of a saved game for a new one |
| 0x00016980 | 0x00016790 | the steps of saving and loading ([saved-games.md](saved-games.md)) |
| 0x00021FE0 | 0x00021C60 | the checksum of all maps |
| 0x000165D0 | 0x000163E0 | copies a game's state |
| 0x00026BD0 | 0x000267A0 | draws what is known of a place |
| 0x00023010 | 0x00022C90 | the number of a map's title |
| 0x00029F10 | 0x00029B60 | gives a level its bits and makes its objects |
| 0x00028750 | 0x000283A0 | finds a kind of object |
| 0x004474A4, 0x004474A8 | 0x004464D4, 0x004464D8 | the table of the kinds, how many there are |
| 0x0034EF68, 0x0034F578 | 0x0034DFE0, 0x0034E5F0 | the maps' edges and squares, how many rows |
| 0x000162F0 | 0x00016110 | switches to the mode for playing |

## Values

| Europe | USA | What |
|---|---|---|
| 0x0031FC88 | 0x0031EDC0 | the only float 4/3 ([program.md](program.md#traces-of-the-developers)) |
