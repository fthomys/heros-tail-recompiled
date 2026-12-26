# Running

```
make run                                    # the first version in work/, Europe before USA
make run GAME=usa ARGS="--window-size 3"
```

`--name=value` is the same as `--name value`.

| Option | Meaning |
|---|---|
| `--game DIR` | the unpacked disc, the folder with `default.xbe` |
| `--library FILE` | the translated code of that disc; default `gen/<version>/game.dll` (`.so`, `.dylib`) |
| none of these | the [launcher](../launcher/README.md) opens |
| `--prepare`, `--play` | set a disc up and play it, as the launcher does, without its window |
| `--home DIR` | where the launcher keeps the discs and the translated code; default the user folder |
| `--user-dir DIR` | the user folder with settings, shaders and `Console/`, the console's hard disk with the saved games; default `%LOCALAPPDATA%\Heros Tail Recompiled`, `~/Library/Application Support/Heros Tail Recompiled` or `~/.local/share/heros-tail-recompiled` |
| `--headless` | no window |
| `--mute` | no sound |
| `--shots DIR` | save the picture once a second |
| `--dump-threads N` | print the call stack of every thread every `N` seconds (Windows) |
| `--gpu NAME` | `vulkan`, `direct3d12` (Windows) or `metal` (macOS); default Vulkan where there is one |
| `--software` | draw on the CPU with the toolkit's renderer, slow (Windows) |
| `--save-textures` | write every texture of the disc to `Textures of the game` in the user folder and end ([texture packs](../user/texture-packs.md)) |
| `--texture-pack NAME` | draw this folder of `Texture packs` for this run |
| `--test-library FILE` | run the library that `tools/translator.py --check` makes |

## Settings

They are in `settings.ini` in the user folder (`runtime/settings.c`) and take effect while
the game runs. Most can be changed in the game, under Options and then More Options. Each is an option as well, which
then counts for this run only. The defaults
give the picture of the Xbox.

| Setting | Default | Meaning |
|---|---|---|
| `--window-size N` | 2 | the window, 1 to 8 times 640x480 |
| `--fullscreen N` | 0 | 1 for a borderless window as large as the screen, 2 for full screen; F11 or Alt+Enter switches between the window and the one used last |
| `--render-scale N` | 1 | the picture is drawn 1 to 8 times larger than on the Xbox; 0 for as large as the window |
| `--anti-aliasing N` | 1 | smooth edges with 2, 4 or 8 samples a pixel; 1 is off |
| `--anisotropy N` | 1 | textures stay sharp at an angle, 2 to 16; 1 is off |
| `--texture-packs N` | 0 | 1 draws all [texture packs](../user/texture-packs.md), any larger number a single one; F9 switches |
| `--write-textures N` | 0 | 1 writes what the game draws to `Textures of the game` |
| `--vsync N` | 1 | 0 shows each picture at once, which can tear |
| `--sound-mode N` | 0 | 1 stereo, 2 surround 5.1, 3 Pro Logic II, 4 mono; 0 gives surround to a device with six channels or more and to headphones with Windows' spatial sound on, stereo to the rest. The console tells the game the same |
| `--language N` | 0 | on the European disc 1 English, 2 German, 3 French, 4 Spanish, 5 Italian, 6 Dutch; 0 is the computer's. A language chosen in the game's options is kept here |
| `--button-pictures N` | 0 | the buttons in texts: 1 Xbox, 2 PlayStation 2 and 3, 3 GameCube, 4 keys, 5 Xbox One and Series, 6 Xbox 360, 7 Switch, 8 PlayStation 4, 9 PlayStation 5; 0 is what is in use |
| `--shoulder-buttons N` | 1 | the game's L and R are LB and RB, or L1 and R1, and black and white are the triggers; 0 is the other way round, as on the Xbox. A GameCube controller always has L and R on its triggers, and Z is BACK |
| `--mouse-camera N` | 1 | 0 leaves the camera to the game and the mouse free |
| `--mouse-speed N` | 100 | percent, 10 to 400 |
| `--mouse-invert N` | 0 | 1 looks down when the mouse moves away |
| `--camera-return N` | 3 | seconds without the mouse until the game turns the camera again; 0 is never |
| `--charge-camera N` | 1 | 0 keeps the camera behind Spyro during a charge, as in the original; with 1 the mouse turns it then too |
| `--frame-rate N` | 0 | frames a second: 0 the disc's 50 or 60, else 60 to 1000, where 1000 is without a limit. The game keeps its speed; `tools/pace.py` measures it at each |
| `--skip-intro N` | 0 | 1 goes straight to the title, without the logos and the legal text |
| `--disc N` | 0 | which disc `--play` takes, 1 Europe, 2 USA; the one played last |
| `--log-level N` | 3 | what the [launcher's log](../launcher/README.md#the-log) keeps |
| `--graphics N` | 0 | 1 for Vulkan, 2 for Direct3D 12; 0 chooses, Vulkan first. If the chosen one does not work, the other is taken. `--gpu` wins over it |

### Keys

The game has a page for them under More Options. A new key takes the place of an act's first one; if it belonged to
another act, the two change places. Escape leaves the key as it was. Escape, F9 and F11 cannot be had.

`settings.ini` has two for each act, `key-jump` and `key-jump-2`, as SDL's numbers for the place on the keyboard, 0 for
none and from 513 on for the mouse: left, middle, right, back, forward, wheel up, wheel down.

| Act | Key | | Act | Key |
|---|---|---|---|---|
| move | W, A, S, D | | breath: fire, electric, water, ice | 1, 2, 3, 4 |
| walk slowly | left Alt | | next breath, breath before | mouse wheel |
| jump, glide, thrust | Space | | turn the camera | mouse, arrows |
| attack | left mouse button | | camera behind the figure | C |
| aim, held | right mouse button | | counts | Tab |
| charge, boost | left Shift | | atlas | M |
| the strong attack | F, middle button | | pause | Escape |
| talk, use, shield | E | | brake | left Ctrl |

In menus these do not change:

| | Key | Mouse |
|---|---|---|
| choose | arrows, W, A, S, D | the pointer, the wheel |
| confirm, change a value | Enter, Space | left button; bars can be drawn |
| back | Escape, Backspace | right button |
| the map: move it | W, A, S, D, arrows | hold the left button and pull |
| status, tasks, help from the map | E, F, Enter | their labels |
| page before, next | Page Up, Page Down | their labels |

### Controller

What each button does can be changed too, on a page under More Options. The new button is asked for; if another act had
it, the two change places. Any key leaves it as it was. `settings.ini` has a number for each act: 0 is the usual button,
else SDL's number for it and 1, 101 for the left trigger and 102 for the right one.

| Setting | Usual button | | Setting | Usual button |
|---|---|---|---|---|
| `pad-jump` | A | | `pad-counts` | LT |
| `pad-charge` | B | | `pad-atlas` | View |
| `pad-breath` | X | | `pad-pause` | Menu |
| `pad-use` | Y | | `pad-camera` | the right stick pressed |
| `pad-aim` | LB | | `pad-fire`, `pad-electric` | D-pad left, up |
| `pad-special` | RB | | `pad-water`, `pad-ice` | D-pad right, down |

These are the names on an Xbox controller of today. `shoulder-buttons` puts aiming, the strong attack and the counts back
to their usual places when it is changed. The buttons in the game's texts follow. All of this counts in menus too: what
jumps confirms, what charges goes back.

## Environment

Any `RECOMP_*` variable of
[the toolkit](../../xboxrecomp/docs/runtime/environment-variables.md) set in
the environment wins over the program's own defaults.
Our own are in [testing.md](testing.md#environment).
