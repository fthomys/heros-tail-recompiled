# The program

## What it is made of

| Part | Evidence |
|---|---|
| EngineX, Eurocom's own engine | source path `\Game\EngineX\EXAudioBase.cpp` |
| EuroSound, its sound | strings of the program |
| Direct3D 8, D3DX, XGraphics, DirectSound, XMV, XAPI, C runtime of XDK 5849 | library table of the XBE |

The build path is `c:\Game\Spyro\Code\Xb\Release\Spyro.exe`. No library is built with
link-time code generation, so each function of the XDK is where the linker put it, whole.

## Sections

Only `.text`, `.rdata` and `.data` differ in size between the versions. From `D3D` to `XPP`
every address of the US version is 0xEA0 lower; in `.text` and `.data` the distance changes.

| Section | Europe | USA | Size (Europe) | What |
|---|---|---|---|---|
| `.text` | 0x00011000 | 0x00011000 | 0x272DFC | game, engine, XAPI, C runtime |
| `D3D` | 0x00283E00 | 0x00282F60 | 0x131AC | Direct3D |
| `D3DX` | 0x00296FC0 | 0x00296120 | 0x1CAE8 | D3DX |
| `XGRPH` | 0x002B3AC0 | 0x002B2C20 | 0x20DC | XGraphics |
| `DSOUND` | 0x002B5BA0 | 0x002B4D00 | 0x9F34 | DirectSound |
| `XMV` | 0x002BFAE0 | 0x002BEC40 | 0x27DDC | video decoder with its tables |
| `XPP` | 0x002E78C0 | 0x002E6A20 | 0x775C | controllers and memory cards over USB |
| `.rdata` | 0x002EF020 | 0x002EE180 | 0x591E0 | constants, kernel import table at its start |
| `.data` | 0x00348200 | 0x003472E0 | 0x170A38 | variables |
| `DOLBY` | 0x004B8C40 | 0x004B7C60 | 0x7180 | program for the sound chip's DSP, not x86 |

## Start-up

| Step | Function | What happens |
|---|---|---|
| 1 | 0x0026E189 | entry point; XAPI starts the main thread at 0x0027062C |
| 2 | 0x001B9580 | `main`: calls step 3, then jumps to itself for good |
| 3 | 0x001B94F0 | takes the game object from 0x00470F70 and calls its virtual methods +0x08, +0x0C and +0x10 to start, then +0x68 again and again until its word at +0x08 is set, then +0x14, +0x18 and +0x1C to end |
| 4 | 0x001D2420 | makes the Direct3D device, with the mode of 0x001D0810. If that fails, step 3 returns and only the loop of step 2 is left |

Before the title comes `BootupTitleSequence`, which shows a list of parts one after the other:

| Place | What |
|---|---|
| 0x0042B8E4 | the list, 8 bytes each: the film `eurocom`, then `psierra` (`NVUGlogo` on the US disc), then `TitleScreen`, the legal text |
| +0x7C, +0x8C | the part it is at, and how many there are. 0x00013130 makes the first one |
| +0x78 | 1 while a part runs, 2 while it changes to the next. After the last one the sequence ends |
| +0x2D8 of `TitleScreen` | for how many frames it stays, 500 at first, counted by 0x00013050 |

## Films

A `MoviePlayer` shows one, and 0x00012300 is its frame:

| Object | What |
|---|---|
| +0x78 | the engine, the object at `[0x0042CAE8]`. Its functions at +0xC4, +0xB4 and +0xBC open a film, show its next picture and stop it; the byte at +0x8E says that it is over |
| +0x84 | the name of the film |
| +0x8C | 1 waits, 2 plays, 3 ends |
| +0x90 | 1 when any button ends it. Only the title does that, with its trailers; the two before it cannot be skipped |

## Traces of the developers

| Found in the XBE | What it could be good for |
|---|---|
| `d:\Spyro\Albert\Spyro.ini`, not on the disc | the developers' settings, perhaps a level to start in |
| `MenuItem_CheatNoDeath`, `MenuItem_CheatScanMode`, `Kill Player Cheat`, `DebugWnd` | a menu for cheats and debugging |
| the float 1/50 stands there 19 times, 1/60 twice, in both versions | not looked into. The [length of a frame](#the-length-of-a-frame) is measured |

## The length of a frame

The game measures how many vertical blanks went by since the last frame (0x001B92A0), smooths the frames a second it gets from
that by a tenth, and hands them in whole numbers to 0x001C1C30, which fills in:

| Place | What |
|---|---|
| 0x0034FBC8, 0x0034FBCC, 0x0034FBD0 | the rate of the screen, half of it, the one wanted. 0x001D0810 sets them |
| 0x0034FBD8 | frames a second |
| 0x0034FBDC | seconds a frame |
| 0x0034FBE4, 0x0034FBEC | the length of a frame: 1 at 60 a second, 1.1765 at 50, where 1.2 would be right |
| 0x0034FBE0, 0x0034FBE8 | the same upside down |
| +0x84 of the device at `[0x004713C0]` | the rate again, for the measuring |
| +0x980 of the device | the wanted rate it was set up for. When 0x0034FBD0 is another one, the pictures are made anew, for which a level has no memory left |

202 functions multiply by the length of a frame. Many others do something by a fixed amount in every frame, which goes too fast when
there are more of them. `config/<version>.frames.json` lists the ones that are known ([what they are](../architecture/runtime.md#frame-rates)).
Among them:

| Where | What it does in every frame |
|---|---|
| 0x0007E1D0, 0x0009C2F0, 0x00200E80, 0x000EAD20, 0x00060980 | bring a value, the last one a place, closer to another one: by one part in so many or by a part, and not by more than a step. The callers give both for one frame; some multiply them by its length, some only one of the two |
| 0x000DDA80, 0x000DDC10, 0x00102DD0, 0x0010EBC0, 0x00120970, 0x00129FD0, 0x0012D510 | bring the speed of a figure, +0x6B0, closer to how far the stick is out. They multiply the length of the frame into the divisor, which is upside down: at 240 frames a second Spyro would be as fast as the stick says at once, where he takes a third of a second at 60. 0x00104100, 0x00104550 and 0x00126CBE do it with +0x6D4 and +0x6D8 |
| 0x000C5240 | remembers [where the stick was](controls.md#where-the-stick-was) |
| 0x000CD160 | lets a body fall: +0x7C is its speed in units a second, 20 at most, +0x80 what gravity takes from that, +0x94 how far it goes in this frame. +0x150 counts the frames since it touched the ground; after ten of them a figure falls |
| 0x000EF5B0, 0x00101540, 0x00108B90, 0x00109690, 0x0010BAC0, 0x0012C7E0, 0x00126740, 0x001280A0 | draw a figure to its place by a tenth of what is left |
| 0x0002DB90 | lets an object live for a frame, by the function at +0x40 of its table. The item it moves is at +0x4: its place at +0xC8 of that, its angles at +0xD8 |
| 0x0001B8C0, 0x0001B950 | add a way to an item's place and angles to its angles. Many who call them in every frame give the way of a sixtieth of a second |
| 0x0001B9E0 | is to every other object what 0x000CD160 is to figures. How fast it falls in the end is at +0x88, 0 for no limit |
| 0x0005D1D0 | the pillars that come out of a wall in Dragon Swamp (`LavaFlamers`): +0x434 is their speed, +0x430 how far out they are, +0x42C where they stop, +0x41C the direction |
| 0x00155360, 0x00155A10 | bring a value and an angle closer to another one by one part in so many, which nearly every caller gives for one frame |
| 0x00150F80 | moves on along a path by a way. Platforms, birds, boulders and what swings on a rope give a fixed one, those who walk the way of their animation (0x00077C40) |
| 0x00155A80 | moves a place towards another one by a way, given in the same two manners |
| 0x00021010 | counts the frames at 0x0042BDCC and 0x0043B9B0. Platforms nod and turn by that, bubbles and sparks appear in every fourth or eighth. 0x000379F0 starts such an effect |
| 0x000F3B70 | Spyro at a pole: turns by +0x6D8, then flies off for so many frames as +0x770 says, with his own fall at +0x938 |
| 0x000E0B50 | flowing water, which takes a figure along |
| 0x0007E180 | brings a value closer to another one by a step. Most callers multiply the step by the length of the frame, some do not |
| 0x000C7730 | moves a figure on: what it wants to go in this frame is at +0x824 to +0x850, and what became of it goes to +0x854. +0x6B4 is how much of the way to a new speed it gets in a frame |
| 0x000EC310 | Spyro falls, and goes on by a tenth of +0x6B0 in every frame |
| 0x000FEB20, 0x000FF5E0, 0x000FAE10 | water: he keeps 0.8 to 0.95 of his speed, and is lifted by 0.03 of how much deeper he is than 0.8. How fast he falls, +0x7C of the body, goes back to 0 in every frame |
| 0x000EC7C0, 0x0010A530, 0x00123B50, 0x001315B0 | count at +0x770 100 frames, the last one 200, until a figure that died comes back |
| 0x0003F190, 0x0004B3E0 | waits of enemies. They begin as so many of the frames a second at 0x0034FBD8, but go down by the length of the frame, which fits only at 60 |
| 0x00145240, 0x0013A290 and the other cameras | go a part of the way to where they should be, turn and zoom. 0x00143F10 brings the camera behind the figure closer to its place by 1 / +0x2F4, 4 by itself, its height by 1 / (+0x2F4 + +0x2FC), and what it looks at by 1 / +0x2F8. A camera that went less than 0.005 in a frame has arrived for them. When something is in the way, the first one comes closer by 0.04 times +0x240 |
| 0x000F0D10, 0x0010CC40 | Spyro and Hunter gather speed for a jump, as long as the button is down on the ground |
| 0x00022CD0 | counts the frames of a loop at +0x70, by which texts blink. The game's own is at 0x0043BA28: small animals and gems do some things in every second frame of it |
| 0x001746F0 | a butterfly, the ones that come out of small animals too: it flies round a point, 5 degrees further in every second frame, at +0x4A8 or +0x4B0, and goes there by +0x4BC. The one that is there from the beginning (`OneOffButterfly`, started by 0x00174D80) never gets a first value for +0x4BC: it takes what is in memory, which the game fills with 0x51 when it sets up its pools, which as a speed is 56 billion |
| 0x0017D340 | thieves and others that chase or flee (`ChaseEnemyBase`): turn round in 12 frames, which +0x4E2 counts, by +0x4CC in each |
| 0x0017AC70, 0x001776A0 | gems that come out of something wait for +0x8C frames, then jump for +0x6C frames, by +0x70, +0x7C and +0x74 in each. +0x7C gets smaller by 0.003. Those that fly to the figure hop first: their height gets 0.04 times a speed in every frame, and so it is with the other things to pick up (0x00092B90, the speed is at +0x41C) |
| 0x0004A810, 0x0015C800 | a platform of ice (`FallingIciclePlatform`) and the bomb of a bird fall by a speed that is the way of one frame, at +0x4B8 and +0x400. It grows by 0.0015 and 0.03 |
| 0x00066D00 | a barrel that rolls (`Obstacle_MG1_Spx`) loses +0x40C / +0x414 of its speed in a second. It takes a 60th of that in every frame, whatever the rate: 0x0034FBC0 is always 60 |
| 0x000B7260, 0x000B7610 | `Ineptune` counts the frames at +0x594: waits until there are 180, and throws in the one in which it is 180 |
| 0x00144780, 0x0013DA20 | the camera shakes: +0x3A4 counts the frames, +0x3A0 is how long one swing takes, +0x3A8 how far it goes, +0x3AC how long it lasts |
| 0x000DFC80 | tilts a figure with the ground: +0x8D4 goes towards +0x8C4 by 0x00060980, by 0.032 at most |
| 0x0009FAC0 | Sparx after a butterfly, which he looks for within 15 units while at least one of his five units of life is missing (the word at 0x0043DCE4, 0x20 each, 0xA0 are all). He eats it once he is closer than 0.1. When it is on the side of the camera, or after 100 frames, he goes 1.1 or 1.05 times as fast as he went in the frame before, and after 500 more he gives up |
| 0x000A2190 | Sparx flies round Spyro, a tenth of the way to where he should be, but not further than a limit. 0x000A4010 is what he does as long as nothing else is to be done |
| 0x0010FE40, 0x00113FC0, 0x00115160 | the game that Sparx has for himself: his way back to the middle, the camera and what it looks at go by parts |
| 0x000A85B0 | rising air carries a figure, in Spyro's state 0x3A (0x000ED520). It takes 0.95 of the way of the last frame, 0.15 at least, and adds 0.05 of where the air wants him. Only how far he rises, +0x6D0, is multiplied by the length of the frame |
| 0x0001305D | takes one from the time of the legal text |

A figure's speed is kept nowhere. 0x00052DA0 answers with how far its place is from that of the last frame, at +0x874, and the
functions of the states multiply it by +0x718, which makes it the way in a sixtieth. Whoever compares the way with a speed and leaves that
out goes by the frame: 0x000EADC0, whether a charge ends at a wall, never said yes at 240 frames a second. The same goes for 0x000EF2C0, whether Spyro
is slow enough to stand, 0x000DF510, how sharply he turns while he glides, 0x001782F0, from how far away he takes a gem, and
0x0009FAC0, how fast Sparx flies after a butterfly: at 240 frames a second he stood still before it.

The engine's particles go in steps of a fixed time, as many as fit into the frame.

## From the GameCube version

Seen there, not checked in this one:

| | |
|---|---|
| Quick start | its disc has a `Cheats.txt` with `StartLevel=`, `StartMap=` and `StartPoint=`. Neither Xbox disc has it, and whether the program would read one was not tried |
