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

## Traces of the developers

| Found in the XBE | What it could be good for |
|---|---|
| `d:\Spyro\Albert\Spyro.ini`, not on the disc | the developers' settings, perhaps a level to start in |
| `MenuItem_CheatNoDeath`, `MenuItem_CheatScanMode`, `Kill Player Cheat`, `DebugWnd` | a menu for cheats and debugging |
| the float 4/3, once: 0x0031FC88 | probably the shape of the camera's picture ([below](#from-the-gamecube-version)) |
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
| 0x0007E1D0, 0x0009C2F0, 0x00200E80 | bring a value closer to another one: by one part in so many or by a part, and not by more than a step. The callers give both for one frame; some multiply them by its length, some only one of the two |
| 0x00145240, 0x0013A290 and the other cameras | go a part of the way to where they should be, turn and zoom |
| 0x000F0D10 | Spyro gathers speed for a jump, as long as the button is down on the ground |
| 0x00022CD0 | counts an object's age at +0x70, by which texts blink |
| 0x0001305D | takes one from the time of the legal text |

The engine's particles go in steps of a fixed time, as many as fit into the frame.

## From the GameCube version

Seen there, not checked in this one:

| | |
|---|---|
| Widescreen | the shape of the picture, 4/3, and its reciprocal, 0.75, both had to change. With only the finished matrix stretched, grass and objects at the sides vanish, because the game goes on sorting out for 4:3. A 16:9 switch in it works only by half; the display and full-screen menus need care of their own. The reciprocal has not been looked for here |
| Quick start | its disc has a `Cheats.txt` with `StartLevel=`, `StartMap=` and `StartPoint=`. Neither Xbox disc has it, and whether the program would read one was not tried |
