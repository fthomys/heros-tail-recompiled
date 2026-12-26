# Runtime

The renderer in `runtime/gpu/` is in [renderer.md](renderer.md).

## Files

### Start and disc

| File | Does |
|---|---|
| `main.c` | finds the disc and its library, maps guest memory, starts kernel and sound, calls the game's entry point |
| `options.c` | command line, the user folder, the toolkit's switches |
| `settings.c` | what the player can change, kept in `settings.ini`; read and changed on any thread |
| `disc.c` | what differs from disc to disc, and which one it is |
| `sha256.c` | the hash that recognises a disc, also used by `recomp` |
| `xbe_form.c` | hashes a `default.xbe` without the places that tools which copy discs change; also used by `recomp`. Which places those are in this game is not known yet: no changed copy has been seen |
| `library_host.c` | loads the game library, hands it our functions and sets the hooks |
| `manual_<version>.c` | the hooks of a disc with their addresses |
| `manual.c` | reports calls to unknown addresses and untranslated instructions |
| `version.c` | the project's name and the build line of the log, from `cmake/WriteVersion.cmake` at every build |

### Console

| File | Does |
|---|---|
| `controls.c`, `keys.h` | [keyboard and mouse](#keyboard-and-mouse) |
| `menu_pointer.c`, `atlas.c` | the mouse in [menus](#keyboard-and-mouse) and in the atlas |
| `more_options.c`, `menu_texts.c` | the pages behind [More Options](#more-options), their texts in six languages |
| `game_menu.c` | puts those pages into the game |
| `engine.c` | names of the game's classes, and calls of its functions |
| `startup.c` | the way past the logos and the legal text |
| `frame_rate.c` | [frame rates](#frame-rates) other than the disc's |
| `saves.c`, `save_convert.c`, `save_import.c`, `save_layout.h` | a file for each place, shared by both discs ([saved-games.md](saved-games.md)) |
| `button_pictures.c` | the buttons in the game's texts as they look on the controller in use, by changing the [table](../game-notes/archives.md#button-pictures) of the letters. What the disc has no picture for is drawn by `key_art.c` and shown by the renderer in the place of a button of a console nobody uses |
| `key_art.c` | draws keys, the mouse and today's buttons, as large as the picture is drawn, from the stone and the font on the player's disc. The names of the keys come from the window's thread, which alone may ask SDL for them |
| `console.c` | the console's language, its TV standard and picture setting, which have to [fit together](../game-notes/discs.md#tv-standard-and-picture), and its sound setting, which follows the sound mode |
| `imports.c` | the kernel functions we answer instead of the toolkit, by their number in the XBE |
| `guest_threads.c` | ids of the game's threads |
| `files.c` | lets other programs read a file the game opened for itself alone |
| `d3d.c` | tells the GPU where to report its progress |

### Window, controllers, sound

| File | Does |
|---|---|
| `window.c` | the window, F11 for the full screen; shows the renderer's pictures in 4:3, with VSync or without |
| `gamepads.c` | controllers through SDL3, in place of the toolkit's XInput and SDL2; off without a window, so that tests do not follow someone else's controller. Of several, the one that is used goes to port 1. `pads.h` lists what the buttons do; which button that is follows from `pad-*` in the settings, else from the controller and from `shoulder-buttons`. The GameCube's Z is BACK, which it does not have |
| `switch2.c` | the Pro Controller of the Switch 2 on a cable, on Windows: tells SDL which of its buttons is which, starts its reports through WinUSB and centres its sticks |
| `sound_device.c` | the sound device through SDL3 on every system, in place of the toolkit's SDL2 and XAudio2 (patches 0006, 0016) |
| `sound_mix.c` | the sound chip's last stage: DirectSound's mix bins become stereo, surround 5.1, Pro Logic II or mono, as `sound_device.c` chooses from the sound mode and the device; handed over by the toolkit (patch 0015) |
| `sound_spatial.c` | Windows' spatial sound for headphones: surround as six objects around the listener; nothing on other systems |

### Reports and tests

| File | Does |
|---|---|
| `crash.c` | passes trapped sound and USB registers on; names the guest function and call chain of a crash |
| `screenshots.c`, `threads.c` | pictures and call stacks for testing |

## Hardware

The game brings Microsoft's Direct3D, DirectSound, XMV and XAPI inside its
XBE. They are translated like the rest and talk to the hardware, so the
toolkit answers at register level:

| Hardware | Answered by |
|---|---|
| GPU (NV2A) | the pushbuffer executor, which reads the game's commands (`RECOMP_PB_EXEC`), and our renderer behind it; the 2D blitter is patch 0003. A method that the game handles itself holds the GPU until it has, for 5 s at most (patch 0020) |
| sound chip (APU) | xemu's voice processor (`RECOMP_AC97_READY`), which reads by physical address: blocks of memory the game asks for stay off the pages of the program itself (`RECOMP_CONTIG_AVOID_IMAGE`); the stage after the mix bins is ours (`sound_mix.c`). The chip remembers one selected voice; patch 0019 remembers one for each thread, as DirectSound's DPC runs beside the game here |
| controllers | an emulated USB host with Xbox controllers, fed by SDL3 (`RECOMP_USB`) |
| screen timing | vertical blanks at 50 or 60 Hz, as the disc wants, or as many as `frame-rate` says (`RECOMP_VBLANK_HZ`, patches 0004 and 0017). `KeTickCount` counts every millisecond, as on the console (patch 0018). The GPU waits behind every frame for the next blank (`RECOMP_FLIP_PACING`, patches 0012 and 0013) |

`options.c` sets these switches unless the environment already has them.
All of them are described in
[the toolkit's list](../../xboxrecomp/docs/runtime/environment-variables.md).

## Keyboard and mouse

A key stands for something a figure can do, such as attack or aim, and `controls.c` knows what
that is called for the one that is played ([controls.md](../game-notes/controls.md#what-the-buttons-do)): the left
mouse button is Spyro's breath, Hunter's bow and Sgt. Byrd's missiles.

What the controllers said stays as the game read it. Keys and mouse are asked when the game asks, and both count:

| What | How |
|---|---|
| a figure's actions | the game asks for them by number, and a key answers for the numbers of its act |
| functions that look at the controller themselves | walking, the ball, choosing a breath, some pages: the keys stand in the controller's words for as long as such a function runs (`controls_reads()`), and nobody else sees them. The hooks in `manual_<version>.c` list them ([controls.md](../game-notes/controls.md#who-looks-at-the-controller)) |
| the camera behind the figure | the mouse adds its way to the turn of the frame and changes the pitch the camera wants; the game goes on looking after walls. After `camera-return` seconds without the mouse only the game decides. In a charge the original turns the camera itself; with `charge-camera` the bits that say so are taken away for the camera's frame and put back after it |
| through a figure's eyes | the mouse changes both angles |
| guns, cannons | the mouse adds to the angles the game reads from them, and the game keeps its limits |
| Sparx's flight | the mouse asks for the stick that turns him by its angle, as the game has no other way in |
| breath | the wheel goes to the next one that was learned |
| the pointer | belongs to the game while a figure can be moved, and is free otherwise. It disappears when it rests for three seconds |
| menus | ask whether a button was pressed, and keys and clicks answer. `menu_pointer.c` asks the game where the rows of a menu are ([menus.md](../game-notes/menus.md)), chooses the one under the pointer, and turns a click into what the row does: confirming, the next value, a bar that follows, or the answer a question's row stands for. A click beside the rows does nothing; where there are none it confirms |
| the atlas | `atlas.c` moves the middle of the map by the way of the hand that holds it, or by the walking keys. A click on a label is the answer when the page asks whether its button was pressed. A click elsewhere does nothing |
| a key held while a menu opens or closes | does nothing on the other side until it is let go, except for walking |

The window's thread notes what is down and counts presses, so that one shorter than a frame is not lost; the game's
thread takes both when it reads the controllers.

## More Options

The last line of the game's options leads to pages of our own. They are menus and rows of the game's classes
([menus.md](../game-notes/menus.md#how-a-menu-is-made)): the game draws them, moves through them, makes the sounds and
closes them, and `menu_pointer.c` finds their rows like any others.

| Part | How |
|---|---|
| the line in the options | the game's list of descriptions is copied with one more at its end |
| pages | objects like the one of "Language", with four functions of ours in their table: what rows there are, what happens on confirming, any menu's frame, and one that never deletes them |
| settings | `MenuItem_OneOf` with two functions of ours, which read and change a setting |
| keys | the same class again, but with the frame of a row that is only confirmed. `controls_catch()` then keeps the next key for the page, until it is let go. After a change the game measures the page anew |
| texts | numbers from 0x2800F000 on, which the game does not use, are answered by `options_text()` |

The game reaches our functions by addresses from 0xFE200000 on, as it does the kernel's. What it reads of ours lies in
memory of its own, because the game empties its heap with every level.

"Exit Game" is one more line in the title's menu, added the same way. It leads to a page with a question, whose "Yes" ends
the program.

What the original cannot do at all is switched on the page "Enhancements". A new setting needs a line in `more_options.c` and
its texts in `menu_texts.c`; a language without one shows the English. A row is grey while its `off` function says
so, and a page's "Defaults" sets every setting on it back.

## Frame rates

`frame-rate` counts from the next frame on. The vertical blank changes its rate, and the game is told the same in all places where it
looks ([program.md](../game-notes/program.md#the-length-of-a-frame)), also where it would otherwise make its pictures anew.

| Part | How |
|---|---|
| the length of a frame | in place of the game's average in whole frames a second: a whole number of blanks, or without a limit the time it took |
| films | their clock are the blanks, which are counted down to the disc's rate |
| what goes by a fixed amount in every frame | the instructions in `config/<version>.frames.json`, which `recomp lift` translates so that they go by the length of the frame |

An instruction in the list is one of these. The length is that of the frame in sixtieths of a second, and 1 at the disc's own rate,
where every one of them does what the disc does:

| `as` | The game | We |
|---|---|---|
| `step` | adds what the instruction reads | times the length |
| `onto` | adds what is on the stack of the x87 to what the instruction reads | times the length |
| `part` | goes this part of the way to another value | 1 - (1 - part) ^ length |
| `divisor` | goes one part in so many of the way | the same |
| `decay` | keeps this much of the value | value ^ length |
| `count` | adds or takes 1 | once in every sixtieth of a second |

`tools/frame_steps.py` makes the list from the code of the European disc and from what goes on from one frame to the next in the
running game. The same instructions of the US disc are found by those around them. A place no run has reached, and whose code alone
does not prove it, is not in the list and goes faster above 60. `tools/pace.py` shows how far the figure and the camera are from where
they are at 60 at the same time.

## Threads

The program's main thread belongs to the window, as macOS demands. The
game starts on a thread of its own with a stack of 64 MB, and every further
guest thread is a thread of the system.

## Hooks

A hook runs our code before a function of the game or in its place; what it replaces can
still be called (`library_original()`). `runtime/manual_<version>.c` holds the hooks of a
disc with their addresses, one a line, which `recomp arrange` reads too:

| Hook | Runs | Why |
|---|---|---|
| `new_game` | before the game lays out a new game | `HT_START_MAP` puts another map in as the first one, to look at a level without playing up to it |
| `startup_sequence`, `startup_notice` | before the first of the logos is made, and in each frame of the legal text | `skip-intro` begins with the text, the last part, and ends it at once ([program.md](../game-notes/program.md#start-up)) |
| `language_chosen` | before the game changes its language, on the European disc | the choice in its menu goes into `settings.ini`, or the next start would be in the console's language again |
| `read_pads`, `follow`, `follow_frame`, `follow_ball` | in place of the game's, which run inside | the keys and the mouse |
| `menu_rows`, `game_menu_answer`, `game_menu_title_confirm`, `text` | before a menu makes its rows; in place of the game's, which run inside | [More Options](#more-options) |
| `menu_frame` | before the frame of a menu | the mouse points at its rows |
| `turret_angle`, `cannon_angle`, `sparx_flight` | in place of the game's, which run inside | the mouse aims |
| `controls_figure`, `controls_cannon`, `controls_eyes`, `controls_ease`, `controls_title` | before the game's | who is played, the camera in his eyes, how fast the camera may tilt, that START is awaited |
| `device_made` | before Direct3D makes its pushbuffer | the GPU's semaphore exists, and no command has been sent yet: the toolkit has to know where to report progress |

### A new one

1. Read the code with `show_code.py europe ADDRESS`, `--refs` for who uses it, and `classes.py europe CLASS --functions`.
   Several addresses in one call are much faster than several calls.
2. `find_same.py europe ADDRESS` gives the US address. If it finds none, compare the tables of the class on both discs, or
   look among the functions that use the same variable there.
3. One `HOOK_ENTER` or `HOOK_REPLACE` a line in both `manual_<version>.c`. The logic goes into a file without addresses,
   and a new file into `CMakeLists.txt`.
4. `recompile.py europe usa`, then `build.py`. For changes in `runtime/` alone, `build.py --program` is enough.
5. The finding goes into the [game notes](../game-notes/README.md), with both addresses.

| In a hook | |
|---|---|
| `g_ecx`, `ARGUMENT(n)`, `g_eax` | the object, the arguments, the answer |
| `library_original(address)` | runs what was replaced, and takes the arguments off the stack as the game does |
| `engine_is(object, "Class")`, `engine_call()`, `engine_call_own()` | `engine.h`: whose object it is, a function by address, a function from an object's own table |
| `controls_reads(address)` | for a function that looks at the controller itself. A key that does nothing somewhere means that such a function is missing in the list; those that use the player's number at 0x0044DC60 complete it |

An object of the game may be gone a frame later: its class is only asked while the game uses it. SDL's names of keys may
only be asked on the window's thread.
