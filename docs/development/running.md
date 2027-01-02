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
| `--user-dir DIR` | the user folder with settings, shaders and `Console/`, the console's hard disk with the saved games; default [`portable`](../user/portable.md) beside the program when there is one, else `%LOCALAPPDATA%\Heros Tail Recompiled`, `~/Library/Application Support/Heros Tail Recompiled` or `~/.local/share/heros-tail-recompiled` |
| `--headless` | no window |
| `--mute` | no sound |
| `--shots DIR` | save the picture once a second |
| `--dump-threads N` | print the call stack of every thread every `N` seconds (Windows) |
| `--gpu NAME` | `vulkan`, `direct3d12` (Windows) or `metal` (macOS); default Vulkan where there is one |
| `--software` | draw on the CPU with the toolkit's renderer, slow (Windows) |
| `--save-textures` | write every texture of the disc to `Textures of the game` in the user folder and end ([texture packs](../user/texture-packs.md)) |
| `--make-shaders` | make [all shaders](../architecture/renderer.md#shaders-ahead-of-the-game) for these settings and end, so that the driver has them |
| `--measure SCREEN` | find out what this computer can draw for a screen such as `2560x1440@60`, for the profile "automatic", in both styles, and end. Leaves pictures and films in `measure` in the user folder |
| `--texture-pack NAME` | draw this folder of `Texture packs` for this run |
| `--test-library FILE` | run the library that `tools/translator.py --check` makes |

## Settings

They are in `settings.ini` in the user folder (`runtime/settings.c`) and take effect while
the game runs. Most can be changed in the game's [options](../architecture/runtime.md#options) and in the launcher. Each is an option as well, which
then counts for this run only. The defaults
give the picture of the Xbox until the launcher has [measured](../launcher/window.md#measuring) the computer.

| Setting | Default | Meaning |
|---|---|---|
| `--window-size N` | 2 | the window, 1 to 8 times 640x480, or as high and 16:9 with `--widescreen` |
| `--widescreen N` | [as the screen](../architecture/runtime.md#widescreen), 0 with `--headless` | 1 fills a window wider than 4:3 and shows more of the world to the left and right. The display moves to the edges, menus and films keep their shape |
| `--fullscreen N` | 1 | 1 for a borderless window as large as the screen, 2 for full screen, 0 for a window; F11 or Alt+Enter switches between the window and the one used last |
| `--profile N` | 1 | the next three at once ([which](../architecture/runtime.md#graphics-profiles)): 0 as on the Xbox, 1 automatic, 2 low, 3 medium, 4 high, 5 ultra, 6 epic, 7 what was chosen one by one |
| `--render-scale N` | 1 | the picture is drawn 1 to 8 times larger than on the Xbox; 0 for as large as the window |
| `--anti-aliasing N` | 1 | smooth edges with 2, 4 or 8 samples a pixel; 1 is off |
| `--anisotropy N` | 1 | textures stay sharp at an angle, 2 to 16; 1 is off |
| `--style N` | 0 | the [look of the game](../architecture/runtime.md#the-style): 0 as on the disc, 1 Awakened, 2 one's own mix of its parts; F10 switches |
| `--style-asked N` | 0 | 1 once somebody was [asked](../launcher/window.md#the-style) for it. While a `settings.ini` does not name this one, its style is taken for 0 |
| `--style-sun N` | 2 | [sun and shadows](../architecture/renderer.md#sun-and-shadows) in the style Custom: 0 off, 1 low, 2 high. Given as an option it chooses that style |
| `--style-light N` | 2 | the same for the [light](../architecture/renderer.md#light) of fire, magic, lava and whatever else glows, and corners |
| `--style-grass N` | 2 | the same for the [grass](../architecture/renderer.md#grass) on the meadows |
| `--style-water N` | 2 | the same for [water and ice](../architecture/renderer.md#water) |
| `--rate-display N` | 0 | 1 shows the frame rate at the upper left of the game, 2 also [how long the frames took](../architecture/runtime.md#the-frame-rate-on-the-screen); F3 switches |
| `--steady N` | 1 | 0 keeps automatic graphics as they were measured, also when the game stutters |
| `--measure-next N` | 0 | 1 measures the computer once more before the next game that [RecompLauncher](../launcher/recomplauncher.md) starts |
| `--auto-scale N`, `--auto-anti-aliasing N`, `--auto-frame-rate N` | 0, 1, 60 | what was measured for the profile "automatic"; the first is 0 until then |
| `--awakened-scale N`, `--awakened-anti-aliasing N`, `--awakened-frame-rate N` | 0, 1, 60 | the same with a style that is not the original |
| `--texture-packs N` | 0 | 1 draws all [texture packs](../user/texture-packs.md), any larger number a single one; F9 switches |
| `--write-textures N` | 0 | 1 writes what the game draws to `Textures of the game` |
| `--vsync N` | 1 | 0 shows each picture at once, which can tear |
| `--sound-mode N` | 0 | 1 stereo, 2 surround 5.1, 3 Pro Logic II, 4 mono; 0 gives surround to a device with six channels or more and to headphones with Windows' spatial sound on, stereo to the rest. The console tells the game the same |
| `--music-volume N`, `--effects-volume N` | 50, 90 | the game's two volumes, in percent |
| `--launcher-volume N` | 20 | how loud a click is in the launcher, in percent; 0 is off. The game has its own volume in its options |
| `--language N` | 0 | on the European disc 1 English, 2 German, 3 French, 4 Spanish, 5 Italian, 6 Dutch; 0 is the computer's. A language chosen in the game's options is kept here |
| `--button-pictures N` | 0 | the buttons in texts: 1 Xbox, 2 PlayStation 2 and 3, 3 GameCube, 4 keys, 5 Xbox One and Series, 6 Xbox 360, 7 Switch, 8 PlayStation 4, 9 PlayStation 5; 0 is what is in use |
| `--button-style N` | 0 | 0 draws those buttons and keys, and the ones that float, as [Kenney's](../architecture/runtime.md#keys-and-buttons) plain signs; 1 as on the disc, with what it does not have made to match |
| `--shoulder-buttons N` | 1 | the game's L and R are LB and RB, or L1 and R1, and black and white are the triggers; 0 is the other way round, as on the Xbox. A GameCube controller always has L and R on its triggers, and Z is BACK |
| `--mouse-camera N` | 1 | 0 leaves the camera to the game and the mouse free. With 1 rocks and walls do not stop the mouse's turn, the camera comes [closer](../architecture/runtime.md#keyboard-and-mouse) |
| `--mouse-speed N` | 100 | percent, 10 to 400 |
| `--mouse-invert N` | 0 | 1 looks down when the mouse moves away |
| `--stick-invert N` | 0 | with the right stick to the right one looks to the left, as in the original; with 1 to the right |
| `--touchpad-left N`, `--touchpad-right N` | 2, 1 | what the [touchpads](#controller) of a Steam Controller or a Steam Deck do: 1 turns the camera, 2 is a D-pad, 0 nothing |
| `--touchpad-speed N`, `--touchpad-aim-speed N` | 100 | of the camera and of aiming, percent, 10 to 400 |
| `--touchpad-invert-x N` | 0 | the thumb turns the camera as the right stick does, also with `stick-invert`; with 1 the other way |
| `--touchpad-invert-y N` | 0 | 1 looks down when the thumb goes up |
| `--vibration N` | 1 | 0 keeps the controller still |
| `--active-camera N` | 0 | the game's option "Camera": 1 is [active](../game-notes/controls.md#cameras) and goes behind the figure while it walks too |
| `--first-person-invert N`, `--byrd-invert N`, `--sparx-invert N` | 0 | 1 changes over [up and down](../game-notes/controls.md#up-and-down) through a figure's eyes, as Sgt. Byrd and as Sparx |
| `--own-pointer N` | 1 | the paw as the mouse pointer, in the launcher and in menus; 0 is the system's |
| `--camera-return N` | 3 | seconds without the mouse until the game turns the camera again; 0 is never |
| `--charge-camera N` | 1 | 0 keeps the camera behind Spyro during a charge, as in the original; with 1 the mouse turns it then too |
| `--frame-rate N` | 0 | frames a second: 0 the disc's 50 or 60, else 60 to 1000, where 1000 is without a limit. The game keeps its speed; `tools/pace.py` measures it at each |
| `--volume-percent N` | 1 | the two volumes in the game's options have a number beside their bars; 0 leaves the bars alone, as in the original. No menu has this one and the next two |
| `--smooth-menus N` | 1 | small pictures and letters get [smooth edges](../architecture/renderer.md#small-pictures-and-letters) when the picture is larger than on the Xbox; 0 leaves them as blocks |
| `--repair-textures N` | 1 | the [six textures](../game-notes/archives.md#pictures) that the original draws scrambled and the paler rectangle inside its boxes are put right; 0 leaves them |
| `--wide-menus N` | 0 | 1 lets the atlas and the shop use a [wide picture](../architecture/runtime.md#wide-menus) and brings the display closer to its edges. An experiment |
| `--skip-scenes N` | 1 | holding B, Space or E [skips](../architecture/runtime.md#skipping) films and scenes, a press goes on to the next line; 0 plays them to the end, as in the original |
| `--collect-gems N` | 0 | a cheat: 1 lets every [gem](../game-notes/program.md#gems) around fly to the figure by itself. Only in the launcher |
| `--skip-intro N` | 0 | 1 goes straight to the title, without the logos and the legal text |
| `--continuous-breath N` | 1 | Spyro breathes for as long as the button is held; with 0 he stops to inhale, as in the original |
| `--disc N` | 0 | which disc `--play` takes, 1 Europe, 2 USA; the one played last |
| `--updates N` | 0 | where the launcher of a package looks for [new versions](../launcher/updates.md): 1 nowhere, 2 stable, 3 nightly; 0 is where the package came from |
| `--discord N` | 1 | 0 keeps the game off the player's [Discord profile](discord.md) |
| `--log-level N` | 3 | what the [launcher's log](../launcher/README.md#the-log) keeps |
| `--graphics N` | 0 | 1 for Vulkan, 2 for Direct3D 12; 0 chooses, Vulkan first. If the chosen one does not work, the other is taken. `--gpu` wins over it |

### Keys

The options have a page for them under Controls. A new key takes the place of an act's first one; if it belonged to
another act, the two change places. Escape leaves the key as it was. Escape, F3, F9, F10 and F11 cannot be had.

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
| confirm, change a value | Enter, Space | left button; bars can be drawn, and the one of the effects is heard once it is let go |
| back | Escape, Backspace | right button |
| the map: move it | W, A, S, D, arrows | hold the left button and pull |
| status, tasks, help from the map | E, F, Enter | their labels |
| a teleport pass: which pad | left, right, Enter | the pad on the map or the arrows; the chosen pad or "Select Shop Pad" |
| the shop | left, right, Enter, Escape | the wares, "Buy", "Exit", the arrows |
| extras: another model or picture | left, right | the arrows |
| a model: turn it, how near it is | up, down for how near | hold the left button and pull, the wheel |
| page before, next | Page Up, Page Down | their labels |

### Controller

What each button does can be changed too, under Controls and Controller. The new button is asked for; if another act had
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

The Steam Controller and the Steam Deck have a touchpad for each thumb. `touchpad-left` and `touchpad-right` say what it is. Their
page in the options is only there together with such a controller. A single touchpad, as on a PlayStation's controller, is a button like
any other.

| Number | What a touchpad does |
|---|---|
| 0 | nothing. Pressing it is a button that can be given to an act, as with 1 |
| 1, the right one at first | what the mouse does for the camera behind a figure, with its own speed and directions, also with `mouse-camera` at 0. `camera-return` and `charge-camera` count for it too. At 100 percent the whole touchpad is 143 degrees. In menus pressing it is A, unless it was given to an act |
| 2, the left one at first | a second D-pad where it is pressed: up, down, left or right of the middle. Less is enough than it takes to click, and touching it does nothing. It works in the launcher too |

Where the left stick aims, through a figure's eyes, at guns, in cannons and as Sparx, the way of a thumb on the left touchpad aims as
well, unless it is at 0. At 100 percent the whole touchpad is 72 degrees then. The right one aims as little as the right stick.

Steam, when it runs beside the game, makes keys and a mouse of all this controller does, such as Enter of A, and everything
would count twice. A game that is started through Steam gets what the layout chosen there makes of it. Beside it this is left out:

| What | As long as |
|---|---|
| keys and mouse buttons that go down | a button, a trigger or a stick of the controller is used, and for 0.3 seconds after that. Hands that only hold it do not count |
| the mouse and its wheel | a thumb is on a touchpad that does something or on the right stick, and for a second after that. In the launcher, where the right thumb may point, only while one is on a touchpad that is a D-pad, and for 0.3 seconds. While the controller is in use the pointer also stays in the game's window |

## Environment

Any `RECOMP_*` variable of
[the toolkit](../../xboxrecomp/docs/runtime/environment-variables.md) set in
the environment wins over the program's own defaults.
Our own are in [testing.md](testing.md#environment).
