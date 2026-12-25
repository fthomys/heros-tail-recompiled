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

## Traces of the developers

| Found in the XBE | What it could be good for |
|---|---|
| `d:\Spyro\Albert\Spyro.ini`, not on the disc | the developers' settings, perhaps a level to start in |
| `MenuItem_CheatNoDeath`, `MenuItem_CheatScanMode`, `Kill Player Cheat`, `DebugWnd` | a menu for cheats and debugging |
| the float 4/3, once: 0x0031FC88 | probably the shape of the camera's picture |
| the float 1/50 stands there 19 times, 1/60 twice, in both versions | perhaps a fixed time step |
