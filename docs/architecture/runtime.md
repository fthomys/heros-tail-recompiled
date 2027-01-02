# Runtime

The renderer in `runtime/gpu/` is in [renderer.md](renderer.md).

## Files

### Start and disc

| File | Does |
|---|---|
| `main.c` | finds the disc and its library, maps guest memory, starts kernel and sound, calls the game's entry point |
| `options.c` | command line, the toolkit's switches |
| `folders.c` | the user folder: the one the system has for that, or [`portable`](../user/portable.md) beside the program |
| `settings.c` | what the player can change, kept in `settings.ini`; read and changed on any thread |
| `disc.c` | what differs from disc to disc, and which one it is |
| `profiles.c`, `measure.c`, `probe.c` | [graphics profiles](#graphics-profiles), and finding out what this computer can draw on a run through a level |
| `sha256.c` | the hash that recognises a disc, also used by `recomp` |
| `xbe_form.c` | hashes a `default.xbe` without the [places that tools which copy discs change](../game-notes/discs.md#changed-copies); also used by `recomp` |
| `library_host.c` | loads the game library, hands it our functions and sets the hooks |
| `manual_<version>.c` | the hooks of a disc with their addresses |
| `manual.c` | reports calls to unknown addresses and untranslated instructions |
| `version.c` | the project's name and the build line of the log, from `cmake/WriteVersion.cmake` at every build |

### Console

| File | Does |
|---|---|
| `controls.c`, `keys.h` | [keyboard and mouse](#keyboard-and-mouse) |
| `camera_room.c` | how near the camera has to come when the [mouse](#keyboard-and-mouse) turns it to where something is in the way |
| `menu_pointer.c`, `atlas.c`, `shop.c` | the mouse in [menus](#keyboard-and-mouse), in the atlas and the extras, and in the shop |
| `option_pages.c`, `menu_texts.c` | the pages of the [options](#options), their texts in six languages |
| `game_options.c` | keeps the original's options in `settings.ini` |
| `gems.c` | the cheat that lets every [gem](../game-notes/program.md#gems) come to the figure |
| `breath.c` | Spyro breathes on while the button is held |
| `activity.c`, `discord.c` | the level and what is done on the player's [Discord profile](../development/discord.md) |
| `screen_text.c` | lines, sentences and rectangles in the finished picture, in the game's font: for the frame rate, notices, the sentence below a page and the links |
| `links.c` | the buttons for the source code and the Discord server in the [title's menu](#options) |
| `game_menu.c` | puts those pages into the game |
| `volume_bars.c` | a number beside the two volumes in the game's options, unless `volume-percent` is 0. Their rows get a copy of their table with our functions for drawing and for a new value, which run the game's first |
| `engine.c` | names of the game's classes, and calls of its functions |
| `startup.c` | the way past the logos and the legal text |
| `frame_rate.c` | [frame rates](#frame-rates) other than the disc's |
| `pace.c` | how smoothly the game ran, for the [log](../launcher/README.md#the-log) |
| `rate_display.c` | the [frame rate on the screen](#the-frame-rate-on-the-screen), with F3 |
| `shader_screen.c` | what the window shows before the game runs, while [shaders are made](renderer.md#shaders-ahead-of-the-game) |
| `shader_notice.c` | a small line at the top while [shaders are made](renderer.md#shaders-ahead-of-the-game), with how far that is |
| `style.c`, `style_parts.h` | the [style Awakened](#the-style), with F10 |
| `land.c`, `sun_map.c`, `sun.c` | the shape of a level from its file, the map of its [sun](renderer.md#sun-and-shadows), and where that stands |
| `light.c` | reads the game's [lights](renderer.md#light) |
| `bounce.c`, `rays.c` | how open each [corner](renderer.md#corners-and-the-colour-around-them) of a level is, its colour from around, and the light of [lava](renderer.md#lava) |
| `stick_history.c` | what a figure remembers of [the stick](../game-notes/controls.md#where-the-stick-was), by time instead of by frames |
| `saves.c`, `save_convert.c`, `save_import.c`, `save_layout.h` | a file for each place, shared by both discs ([saved-games.md](saved-games.md)) |
| `button_pictures.c` | the [buttons in the game's texts](#keys-and-buttons) as they are on the controller in use, by changing the [table](../game-notes/archives.md#button-pictures) of the letters |
| `prompt_shape.c`, `prompt_art.c` | keys and buttons as Kenney drew them, as lines and as pictures |
| `xbox_words.c` | the four texts that [name the Xbox](../game-notes/archives.md#texts-that-name-the-console): one sentence of each becomes ours, such as "Please don't close the game." |
| `start_word.c` | "START" in the texts as a picture too, where the button has another name or is a key, and always with `button-style` 0. The white button's letter, which no text has, stands for it |
| `key_art.c` | the same as on the disc: draws keys, the mouse and today's buttons from the stone and the font on the player's disc. The names of the keys come from the window's thread, which alone may ask SDL for them |
| `font_places.c` | [whole letters](renderer.md#small-pictures-and-letters) in a larger picture |
| `console.c` | the console's language, its TV standard and picture setting, which have to [fit together](../game-notes/discs.md#tv-standard-and-picture), and its sound setting, which follows the sound mode |
| `imports.c` | the kernel functions we answer instead of the toolkit, by their number in the XBE |
| `guest_threads.c` | ids of the game's threads |
| `files.c` | lets other programs read a file the game opened for itself alone |
| `d3d.c` | tells the GPU where to report its progress |

### Window, controllers, sound

| File | Does |
|---|---|
| `window.c` | the window, F11 for the full screen; shows the renderer's pictures, with VSync or without, in 4:3 or as wide as the window |
| `widescreen.c` | [more of the world](#widescreen) in a wider picture |
| `wide_pages.c` | the [atlas and the shop](#wide-menus) in the width of the picture |
| `button_model.c`, `button_shape.c`, `model_shape.c`, `letters.c` | the [buttons that float](#floating-buttons) in the world |
| `skip.c`, `dialog.c` | [skips](#skipping) films and scenes, and what is said in them line by line |
| `icon.c` | gives the windows the program's [icon](../development/packages.md#pictures) on Linux, and on a Mac when it runs without its app. Elsewhere the system finds it by itself |
| `gamepads.c` | controllers through SDL3, in place of the toolkit's XInput and SDL2; off without a window, so that tests do not follow someone else's controller. Of several, the one that is used goes to port 1. Each of [two touchpads](../development/running.md#controller) is a second D-pad, or the way of a thumb on it goes to `controls.c`. `gamepads_made()` knows the [keys that Steam makes](../development/running.md#controller) of its controller. `pads.h` lists what the buttons do; which button that is follows from `pad-*` in the settings, else from the controller and from `shoulder-buttons`. The GameCube's Z is BACK, which it does not have |
| `pointer.c` | the mouse pointer of ours for launcher and game, from `assets/launcher/pointer.png`; it sparkles where something can be clicked |
| `switch2.c` | the Pro Controller of the Switch 2 on a cable, on Windows: tells SDL which of its buttons is which, starts its reports through WinUSB and centres its sticks |
| `sound_device.c` | the sound device through SDL3 on every system, in place of the toolkit's SDL2 and XAudio2 (patches 0006, 0016) |
| `sound_mix.c` | the sound chip's last stage: DirectSound's mix bins become stereo, surround 5.1, Pro Logic II or mono, as `sound_device.c` chooses from the sound mode and the device; handed over by the toolkit (patch 0015) |
| `sound_spatial.c` | Windows' spatial sound for headphones: surround as six objects around the listener; nothing on other systems |

### Reports and tests

| File | Does |
|---|---|
| `crash.c` | passes trapped sound and USB registers on; names the guest function and call chain of a crash |
| `screenshots.c`, `threads.c` | pictures and call stacks for testing |
| `seek.c` | puts the figure anywhere in a level and says what it does ([testing.md](../development/testing.md#environment)) |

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
| turning | with keys always by the short way. The game's rule for a [stick that is rolled round](../game-notes/controls.md#where-the-stick-was) made full circles of them |
| the camera behind the figure | the mouse adds its way to the turn of the frame and changes the pitch the camera wants. After `camera-return` seconds without the mouse only the game decides. With the option "Camera" at active the game [leaves out slow turns](../game-notes/controls.md#cameras); those of the mouse count. In a charge the original turns the camera itself; with `charge-camera` the bits that say so are taken away for the camera's frame and put back after it |
| something in the camera's way | the game [drops the turn](../game-notes/controls.md#what-is-in-the-cameras-way), and the camera stands still. While the mouse turns it, `camera_room.c` asks the game's own functions beforehand how much room there is in that direction, and gives the camera this distance for one frame, so that it goes on turning and comes closer. Nearer than the game's least distance it also looks more from above, or the figure would fill the picture. What is seen follows slowly and is taken out of anything it would go through. With a controller nothing changes |
| through a figure's eyes | the mouse changes both angles |
| a touchpad that turns the camera | its way is added to the mouse's behind a figure, in the direction of the right stick, so everything here about the mouse's turns counts for it. The controller stays what is in use, with its pictures of buttons |
| the left touchpad | its way is added to the mouse's wherever the left stick aims, a fifth of what is left in each sixtieth of a second, because a thumb does not go evenly |
| guns, cannons | the mouse adds to the angles the game reads from them, and the game keeps its limits |
| Sparx's flight | the mouse asks for the stick that turns him by its angle, as the game has no other way in |
| breath | the wheel goes to the next one that was learned |
| the pointer | belongs to the game while a figure can be moved, and is free otherwise. It disappears when it rests for three seconds |
| menus | ask whether a button was pressed, and keys and clicks answer. `menu_pointer.c` asks the game where the rows of a menu are ([menus.md](../game-notes/menus.md)), chooses the one under the pointer, and turns a click into what the row does: confirming, the next value, a bar that follows, or the answer a question's row stands for. A question has no chosen row, so the one under the pointer gets the game's light only as long as it is there, and none with a controller. A click beside the rows does nothing; where there are none it confirms |
| the atlas | `atlas.c` moves the middle of the map by the way of the hand that holds it, or by the walking keys. A click on a label is the answer when the page asks whether its button was pressed. Pointing at a row of the status or at an ability chooses it. A click elsewhere does nothing. With a teleport pass a click chooses a pad on the map, and one on the chosen pad takes it |
| the shop | pointing chooses nothing there, because the ring of wares would turn away under the hand. `shop.c` knows [where they are](../game-notes/menus.md#the-shop): a click turns the ring to that ware, one on the ware in front buys it. The words and arrows are those of a page, and `atlas.c` finds them; the arrow on the right brings the ware on the right, or makes it one more |
| a key held while a menu opens or closes | does nothing on the other side until it is let go, except for walking |
| the extras | `atlas.c` too: the arrows, the words and the minigames, where pointing chooses a time and a click starts that game. A model turns with the hand that holds it, and the wheel brings it nearer |
| Escape | is START, and B in menus. On a page such as the atlas or the shop it is only B until it is let go, or the pause would open behind it |

The window's thread notes what is down and counts presses, so that one shorter than a frame is not lost; the game's
thread takes both when it reads the controllers.

## Options

The options in the game and the settings of the launcher are the same tree with the same names. A setting stands in one place:

| Page | What |
|---|---|
| Display | display mode, window size, widescreen, VSync, showing the frame rate |
| Graphics | profile, adjusting while playing, render resolution, frame rate, smooth edges, sharp textures, texture pack, renderer on Windows. The launcher adds the graphics test |
| Awakened | the style and its parts |
| Sound | both volumes of the game, speakers. The launcher adds its own sounds |
| Controls | pages for the mouse, for camera and flying, for keys, and for the controller with its buttons; button pictures and style |
| Comfort | skipping scenes and the intro, continuous breath, wide menus |
| only in the game | "Language" in the title on the European disc, "Save Game" in the pause, which are the game's own |
| only in the launcher | Cheats: gems come to you. System: language, updates, portable, log |

"Normal" [is not the same for everybody](../game-notes/controls.md#up-and-down), so the sentence about each axis says what it does there.

What only repairs something has no line: `smooth-menus`, `repair-textures` and `volume-percent` are on and can be turned off in `settings.ini`.

The options of the original (volumes, vibration, camera, axes) are settings of ours too. The game keeps them in its [saved games](../game-notes/saved-games.md#the-options),
where they were lost unless somebody saved. `game_options_frame()` writes the settings into the game's memory in every frame, also after a game was loaded, and takes over
a volume 0.3 seconds after its bar stands still. A `settings.ini` that does not have them yet gets those of the newest saved game (`game_options_adopt()`), and an
imported game brings its own along as long as nobody changed any.

The game's options lead to pages of our own. They are menus and rows of the game's classes
([menus.md](../game-notes/menus.md#how-a-menu-is-made)): the game draws them, moves through them, makes the sounds and
closes them, and `menu_pointer.c` finds their rows like any others.

| Part | How |
|---|---|
| the options themselves | get a list of ours, with the game's descriptions of "Language" and "Save Game" at its end |
| pages | objects like the one of "Language", with four functions of ours in their table: what rows there are, what happens on confirming, any menu's frame, and one that never deletes them |
| settings | `MenuItem_OneOf` with two functions of ours, which read and change a setting |
| volumes | the game's two classes, whose records come from the list that ours takes the place of |
| the sentence below a page | `game_menu_paint()` writes that of the launcher (`text_about()`) in the game's font, for the row that is chosen |
| keys | the same class again, but with the frame of a row that is only confirmed. `controls_catch()` then keeps the next key for the page, until it is let go. After a change the game measures the page anew |
| texts | numbers from 0x2800F000 on, which the game does not use, are answered by `options_text()` |

The game reaches our functions by addresses from 0xFE200000 on, as it does the kernel's. What it reads of ours lies in
memory of its own, because the game empties its heap with every level.

"Source Code" and "Project Discord" at the lower corners of the title's menu are its last rows, without a text of their own: `game_menu_title_frame()` lets the
game lay the menu out as if they were not there and gives them their places, and `links.c` draws them. So up and down, the mouse and A reach them like any row.

"Exit Game" is one more line in the title's menu, added the same way. It leads to a page with a question, whose "Yes" ends
the program. The pause has "Exit to Desktop" below the game's own "Quit", which only leads to the title. Its question says that
what is not saved is lost. The pause menu gets a copy of its table for that, in which the function that answers a row is ours: it takes
our row and leaves all others to the game's.

A new setting needs a line in `option_pages.c`, its name in `menu_texts.c`, a sentence in `launcher/texts.h` that says what one sees, and a row in
`recomplauncher.json`; a language without a text shows the English. A page has room for 12 rows. A row is grey while its `off` function says
so, and a page's "Defaults" sets every setting on it back.

## Keys and buttons

A letter in the game's texts becomes the button or key that does it now. `button-pictures` says of which controller, or else it is what
was used last. `button-style` says how they look:

| | From |
|---|---|
| 0, the usual one | [Kenney's Input Prompts](../../CREDITS.md), whose fonts are built into the program. Letters and signs of their keys are put together for keys they do not have, such as "Strg"; what they lack altogether, such as an umlaut, comes from the launcher's font |
| 1 | the pictures on the disc, and what `key_art.c` makes to match them |

They are drawn while the game runs, as large as the picture is, and shown by the renderer in the place of a button of a console nobody
uses. A change of the style, the controller or the keys is seen at once.

On a keyboard a letter is another key in a menu than while one plays. The hint about the task list has
[one of each](../game-notes/archives.md#buttons-in-texts): `button_pictures.c` marks its X in the byte the game does not look at, and gives
that one the key of the atlas.

## Floating buttons

The [coin with the Y](../game-notes/archives.md#floating-buttons) becomes what does the same now, and changes while it floats. It goes by
the same choices as the [flat pictures](#keys-and-buttons).

| | From |
|---|---|
| `button-style` 0: all that Kenney drew in one piece | the lines of `prompt_shape.c`, what is on the button carved into it |
| `button-style` 1, Xbox: Y and B, PlayStation: the triangle | the disc |
| all others, after a change of keys or buttons too | `button_shape.c`, which says what is carved into what, with letters of the font that is built in for the launcher |

`model_shape.c` makes triangles of that, in the plain colours and with the few corners the disc's have. `button_model.c` writes them, or a copy of
the disc's, into a block of memory the graphics chip can read, and points the game's table to it.

## Skipping

With `skip-scenes` a press goes on with what somebody says, and holding skips a film or a whole scene, also in the middle of a line:

| | On to the next line | Skips all, held |
|---|---|---|
| controller | A | B for 0.7 seconds. A for a second where nobody talks |
| keyboard and mouse | the key for talking, Space, Return, the key for jumping, the left mouse button | the same keys for a second, but not the mouse button |
| also | a short press of B, Escape, Backspace or the right mouse button, without showing the whole line first | these for 0.7 seconds |

`skip.c` says so in the game's font at the bottom right of the picture, or of a film, for three seconds, and again after each press while nobody talks. It
names the key that was used last (`controls_key_for()`), and Space instead of a click. While something is held for longer than a press, a bar grows
below that line from its first letter to its last, and goes back when it is let go. What was down before the scene does not count, and what is
still down after it does nothing in the game until it is let go (`controls_mute()`).

| | How |
|---|---|
| a [line](../game-notes/menus.md#what-somebody-says) in a scene | the first press shows all of it, and the voice goes on: `dialog_draw()` only lets the letters be drawn as if the time were over. Of a line with more rows than the box has room for it shows as many as fit, by ending the text there while it is drawn, and each further press shows the next ones. So nothing goes by unread. One more press stops the voice and goes on to the next line. The scene runs as below until that line begins or this one has gone, so that nothing is lost of what happens between them |
| a line that waits for A | has those two steps already in the game. `dialog_frame()` adds the keys that are no A for the game, and lets B end it |
| a talk in a level | is no [scene](../game-notes/menus.md#what-somebody-says) for the game when the world goes on meanwhile, such as that of the professor's hologram. The same is done as long as a line is open and nobody can be moved |
| a film | is stopped as the game does it with the trailers, the [only ones](../game-notes/program.md#films) it lets one skip |
| a scene | the picture goes dark, the scene runs to its end, because its [script](../game-notes/levels.md#scenes) also does what comes after it, and the picture comes back. A question with an answer to choose stops it |

A scene that is skipped runs unseen and silent. A minute of it takes about 0.15 seconds, and the way to the next line 0.02 to 0.05, both on an M4:

| | |
|---|---|
| time | every frame is a fifteenth of a second long, the most the engine takes, and follows the last one at once |
| the picture | the game's functions that [draw a frame and hand it over](../game-notes/program.md#a-frame) are left out, which are nine tenths of its work. The last picture stays in the window |
| the game's own fades | take their steps while they are drawn, so they get them here |
| loading | the engine takes the game's [orders](../game-notes/program.md#orders-to-the-engine) in every frame, and the scene nearly stands still as long as an archive of the disc is on its way |
| the sound | `sound_device.c` is silent, and at the end the game stops the voices that were begun |

A scene that is not over after 30 seconds of that is shown again, with a line in the log.

While somebody talks, the box says which button or key goes on: with the [text, the colour and the place](../game-notes/menus.md#what-somebody-says)
the game has for lines that wait for A. A question takes the key for talking as "Yes" or whatever is chosen, like A.

## The frame rate on the screen

F3 goes from nothing to the number, then to a box with details, and back (`rate-display`). The game draws both in its own font after its interface,
at the edge of a wide picture. The numbers come from `gpu/timing.c`, which keeps the last 4096 frames, and change twice a second. Only frames count that came to the window: with VSync
and without a limit the game draws more than the screen shows.

| In the box | What |
|---|---|
| the number | frames shown in the last second. Green from 97 % of the wanted rate on, yellow from 75 %, else red. Wanted is `frame-rate`, or what the screen shows if that is less |
| the curve | four seconds, each bar the longest frame of a sixteenth of one. The line is a frame in time; from 1.3 of that on a bar is yellow, from 2.2 red |
| `1% low` | the rate of the slowest hundredth of the last ten seconds' frames |
| `max` | the longest frame of the last second |
| `CPU`, `GPU wait` | how long the renderer works on a frame, and waits for the graphics card. How long the card works SDL does not tell |

The box costs 0.2 to 0.3 ms a frame on an M4.

## Graphics profiles

A profile sets the render resolution, smooth edges and sharp textures at once. Somebody who changes one of the three by hand has the
profile "Custom" until the three fit a profile again.

| Profile | Render resolution | Smooth edges | Sharp textures | Also |
|---|---|---|---|---|
| As on the Xbox | 640x480 | off | off | widescreen off, the disc's frame rate, the [style](#the-style) Original |
| Automatic | as measured | as measured | 16x | widescreen on, the frame rate as measured |
| Low | 2x | off | 4x | |
| Medium | 3x | 2x | 8x | |
| High | 4x | 4x | 16x | |
| Ultra | 6x | 4x | 16x | |
| Epic | 8x | 8x | 16x | |

For Automatic the game plays without a window, as fast as it can (`--measure`, `measure.c`). `probe.c` takes it from the title straight into Dragon Shores
([how](../game-notes/levels.md#a-new-game)), which has the most land, water and grass at once, and lets Spyro run across the meadow there. All frames count as
a sixtieth of a second, however long they take, so the way is the same each time to within a step. No place for saved games is chosen, so none can be touched.

| Part of a trial | Frames |
|---|---|
| the figure stands a little before the beginning, so that the camera comes to be behind it, then at the beginning | 60 |
| it runs to the best view, and on for a moment | 77 |
| it runs on, and these count | 200 |

A trial begins once the shaders are made. One that is a little too slow is run once more, because something else may have used the card, and one that is far too
slow ends early. The best step has to do it a second time, or it is the one below it. Everything is done for the look of the disc and for Awakened, or the player's
own mix, the wanted one first. When Awakened does not reach twice the Xbox's size but the look of the disc does, all of its parts are tried once more at low.
All of it takes 40 to 50 seconds on an M4.

| What | How it is chosen |
|---|---|
| the picture | the best step of `profile_steps[]` that is fast enough for 60 a second. The steps go from cheap to dear, so half of the rest falls away with each one tried |
| its limit | one pixel of the picture for each of the screen, but at least twice the Xbox's |
| the frame rate | 120, when the screen has it and a step does it that is as sharp as the screen: with four lines for five of the screen's, or more. Then it is the best step for that. Else 60, with the sharper picture. More than 120 is left to the player |

What a frame may take, of the time there is for it at this rate (`limits[]`):

| Rate | The card is what the rest waits for | The processor is | The slowest tenth |
|---|---|---|---|
| 60 | 55 % | 85 % | 95 % |
| 120 | 90 % | 100 % | 150 % |

A card gets slower as it gets warm, and it is what a larger picture costs. The processor takes the same time at every size, so it may use more. Which of the two
it is, is told by how long the game waited for the card: up to 5 % of the frame it is the processor, from 33 % on the card, and between them the limit goes over
from one to the other. 120 may be close, as no place in the game is dearer than this one and `measure_watch()` takes it back where it is not kept up.

Each style keeps its own result (`auto-` and `awakened-` in the settings), and Automatic goes over to it with the style. At the end the world stands still at the
best view, and it is drawn in both styles.

The [launcher](../launcher/window.md#measuring) starts it and follows its lines:

| `[MEASURE]` | What follows |
|---|---|
| `look` | the look that is tried now: 0 the disc's, 1 ours, 2 a little of ours |
| `film` | how many frames it has, and a file with the run in this look: every second frame, 640x480, three bytes a pixel |
| `try` | scale and samples of the step that begins |
| `step` | number, how many at most, scale, samples, ms a frame, for how many frames a second that is fast enough: 0, 60 or 120 |
| `found` | the look, scale, samples, frame rate, what was reached, whether it is fast enough |
| `view` | the look and a file with the view in it |
| `done` | both results are in `settings.ini` |

The pictures and films lie in `measure` in the user folder, and the launcher deletes them. A `settings.ini` from before there were profiles keeps its picture and is not
measured by itself.

While Automatic is played, `measure_watch()` looks at each second. After four in a row with less than 93 % of the pictures, and
with the game waiting for the graphics card for a tenth of the time, Automatic goes one step down and stays there: first to 60
pictures a second, then in the picture. Loading or a slow processor do not count, as nobody waits for the card then. `steady` 0 turns
this off.

## The style

`style` says how the game looks. Awakened is ours and made of parts that each have a setting of their own. It is off until
somebody chooses it: the [launcher asks](../launcher/window.md#the-style) once (`style-asked`), also those who come from an older version, whose files name a
style that releases never showed.

| `style` | The parts |
|---|---|
| 0, Original | all off: the picture is that of the game, and nothing of ours runs |
| 1, Awakened | all high |
| 2, Custom | each as its own `style-` setting says: 0 off, 1 low, 2 high |

Changing a part while another style is in use makes Custom out of what is seen, with that part changed. Custom keeps its mix while
another style is in use. F10 goes on to the next style and shows its name for a moment; it leaves Custom out as long as that is the same as
Awakened. The rows are on the page "Awakened" of the options and of the launcher.

The parts stand in `style_parts.h`. A new one needs a line there, its name in `menu_texts.c` and a sentence for the launcher in
`launcher/texts.h`; the setting, its option on the command line and the rows follow from that. `style_part()` answers how strong it is now.

| Part | What |
|---|---|
| `style-sun` | [sun and shadows](renderer.md#sun-and-shadows) |
| `style-light` | the [light](renderer.md#light) of fire, magic, lava and whatever else glows, and [corners and colours](renderer.md#corners-and-the-colour-around-them) |
| `style-grass` | [grass](renderer.md#grass) on the meadows, which moves in the wind and gives way to the figure |
| `style-water` | [water](renderer.md#water) with waves, foam and mirror images, and ice that mirrors too |

## Widescreen

With `widescreen` the picture has the shape of the window, from 4:3 to 32:9, and the window becomes 16:9 when the setting changes.

It is on by default where the screen is wider than 4:3 (`settings_use_screen()`), so also for a new player who cancels the measuring. That counts only while `settings.ini`
does not name it, and not with the profile "As on the Xbox". Going from there to another profile turns it on again on such a screen.

| Part | How |
|---|---|
| the world | the game's own [wide mode](../game-notes/graphics.md#the-camera), but for any shape: `widescreen_camera()` lets the function that makes a camera's matrices see another size of the picture |
| gems on the ground | the game leaves them out by a [test of their own](../game-notes/graphics.md#the-camera) that only knows 4:3. `widescreen_sees()` answers for the shape of the picture |
| plants, rocks and whatever else is placed in the map | the game leaves them out [too early](../game-notes/graphics.md#the-camera) at the sides, and the earlier the wider the picture. `widescreen_ball()` keeps them until they are really outside |
| menus, films, texts, the shop | made for 4:3, and squeezed back to that shape in the middle by the [renderer](renderer.md#widescreen) |
| [the display](../game-notes/menus.md#the-display) | what is at the sides goes to the edges: `widescreen_part()` moves its box while it is drawn, and with it what waits outside |
| what waits above the picture | goes twice as far up while it is drawn, in every shape: the game leaves the [shadows of some numbers](../game-notes/menus.md#the-display) in the first row |
| numbers beside a thing of the world | `widescreen_point()` moves their place away from the middle, as the renderer will squeeze them |
| the mouse in menus | counted from the middle of the picture |

### Wide menus

With `wide-menus`, an experiment that is off, the pages of the game use the width too, up to 16:9. There is as much room beside them as
above, and nothing on them is stretched. `wide_pages_lay()` changes the boxes of a page's [parts](../game-notes/menus.md#the-atlas) while the
interface is drawn and while the mouse is asked, and `wide_pages_take_back()` puts the game's back.

| Part | How |
|---|---|
| frames, texts, the bar behind a row of eggs | wider |
| pictures | keep their shape, their middle goes outwards |
| what belongs to another part | goes along with that |
| eggs and abilities | the places of the models are spread, and the [small windows](renderer.md#widescreen) they are drawn in |
| the map | shows more, and gets larger where its picture would end before the frame does. The game's own function says where that is |
| the display | 80 of the 1280 closer to the edges, as the game leaves twice as much room there as above |

## Frame rates

`frame-rate` counts from the next frame on. The vertical blank changes its rate, and the game is told the same in all places where it
looks ([program.md](../game-notes/program.md#the-length-of-a-frame)), also where it would otherwise make its pictures anew.

| Part | How |
|---|---|
| the length of a frame | in place of the game's average in whole frames a second: a whole number of blanks, or without a limit the time it took |
| films | their clock are the blanks, which are counted down to the disc's rate |
| jumps and falls | the game makes a body faster first and then lets it go the whole frame at that speed, so a jump is lower the longer the frame is. `frame_rate_fall()` takes from the way what a sixtieth would have, for figures and for all other objects. Not in water, where the game takes that speed back to 0 in every frame and makes the next way from the last one: Spyro would lie too deep |
| pickups and eggs that jump out of something, what a boss throws | the game adds a way kept in the object. `frame_rate_move()` knows them by where the call comes from |
| slow figures | the game makes a figure's speed out of how far its place changed. In a short frame that is so little that the rounding of the place keeps a figure drifting. `frame_rate_way()` answers with what was added to the place |
| the stick's past | `stick_history.c` puts into the game's ring what was there so many sixtieths of a second ago |
| what goes by a fixed amount in every frame | the instructions in `config/<version>.frames.json`, which `recomp lift` translates so that they go by the length of the frame |

An instruction in the list is one of these. The length is that of the frame in sixtieths of a second, and 1 at the disc's own rate,
where every one of them does what the disc does:

| `as` | The game | We |
|---|---|---|
| `step` | adds what the instruction reads | times the length |
| `onto` | adds what is on the stack of the x87 to what the instruction reads | times the length |
| `part` | goes this part of the way to another value | 1 - (1 - part) ^ length |
| `divisor` | goes one part in so many of the way | the same |
| `share` | works such a part out itself, 1 / n | as with `part` |
| `inverse` | goes one part in so many of the way, but multiplies that number by the length: the shorter the frame, the larger the part | as with `divisor` |
| `way` | works out how far something goes in this frame | times the length |
| `late` | works out something of the frame before, which is a sixtieth of a second old at 60 | what it was that long ago |
| `speed` | takes the way something went in one frame for its speed | divided by the length |
| `decay` | keeps this much of the value | value ^ length |
| `count` | adds or takes 1 | once in every sixtieth of a second |
| `once` | does something when a counter is at one number, such as in every eighth frame, or adds a step that is counted | only in the frame in which the counter goes on. At 240 it stays at a number for four |

`tools/frame_steps.py` makes the list from the code of the European disc and from what goes on from one frame to the next in the
running game, with the figures and beside an object of each class in every level. What the states of the figures and the functions of the
objects do was read by hand where no run came by, and so was what hangs on the number of a counter. The same instructions of the US disc are found
by those around them. A place no run has reached, whose code alone does not prove it and nobody has read is not in the list and goes
faster above 60. `tools/pace.py` shows how Spyro jumps, runs and comes to a stop at each rate, and how far he and the camera are from
where they are at 60 at the same time, `tools/compare_moves.py` what he does at a pole, in water, against a wall and at a water wheel,
`tools/compare_objects.py` how far and how fast the objects of all levels go, and how many effects are started from where.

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
| `skip_film`, `paint` | before the frame of a film; in place of the game's, which runs inside | [skipping](#skipping) and the line for it |
| `draw_frame`, `hand_over` | in place of the functions that draw a frame and hand the picture over, which run inside | neither is done while a scene is [skipped](#skipping) |
| `dialog_begins`, `line_frame`, `line_drawn` | before a line begins, before its frame; in place of the function that draws its letters | the same for what is said |
| `language_chosen` | before the game changes its language, on the European disc | the choice in its menu goes into `settings.ini`, or the next start would be in the console's language again |
| `read_pads`, `follow`, `follow_frame`, `follow_ball` | in place of the game's, which run inside | the keys and the mouse |
| `direction` | in place of the game's, which runs inside | the keys move the stick, and a figure looks back at it by time |
| `frame_length`, `field_status`, `fall` | in place of the game's, which run inside | [frame rates](#frame-rates) |
| `butterfly_start` | before a butterfly begins | the game forgets to give it a [speed](../game-notes/program.md#the-length-of-a-frame), it gets 0 |
| `cloud_start` | before a cloud of Cloud City begins | the game forgets to say that it has no effect yet, and crashed when the level went at that moment |
| `menu_rows`, `game_menu_answer`, `game_menu_title_confirm`, `text` | before a menu makes its rows; in place of the game's, which run inside | [the options](#options) |
| `menu_frame` | before the frame of a menu | the mouse points at its rows, and the volumes get their number |
| `turret_angle`, `cannon_angle`, `sparx_flight` | in place of the game's, which run inside | the mouse aims |
| `breath_goes_on`, `lightning_goes_on`, `breathing_pose` | before the frame of a breath, and of Spyro standing and breathing | with `continuous-breath` and the button held, the game forgets an effect as its light goes out and begins the next at once, lightning lasts, and breathing out follows on itself ([controls.md](../game-notes/controls.md#breathing)) |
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
