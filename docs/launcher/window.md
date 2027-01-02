# The window

It opens in front of a [valley](valley.md), has 1920x1080 design pixels and keeps its shape at every size. The menus are
crooked boxes of dark leather with a ragged edge; what is chosen has a violet light behind it and a gem beside it.

| Page | What it holds |
|---|---|
| Main | playing, or choosing a disc image while there is no disc; the ways to the other pages; a [newer version](updates.md) when there is one; the Discord server of the project behind its logo at the bottom right; the build |
| Discs | a tab for each disc somebody has: playing it, translating it again, how far it is while it is translated, cancelling. The last tab adds one |
| Saved games | a tab for each of the three places: level, playing time and dates, importing a game, and what was saved over there, to be brought back. What it takes the place of goes to the backups ([saved-games.md](../architecture/saved-games.md)) |
| Settings | the [pages of the options in the game](../architecture/runtime.md#options) with all their rows and names, both keys of each act, and what only the launcher has: the graphics test, its own sounds, and System with the language, the updates, [Portable](#portable) and what the log keeps |
| Textures | the texture packs with their size, choosing and deleting one; the [remaster](remaster.md); writing out the game's own textures |
| Tools | the log, the user folder, the project's page, its Discord server |
| What went wrong | the reason in plain words, the exact one below it, and the log. For an unknown version of the game a report instead |

What is written keeps to these heights, in every language. A box in front of the page is as high as its text (`box_message_open()`):

| What | Height |
|---|---|
| lines of a text to read | 1.5 times the size of the letters |
| a heading | the size of its letters |
| free between a text and a bar or a button | the letters of a text to read, 31 pixels |
| buttons below each other | 100 pixels from one to the next |
| where a column begins | its heading, texts, bars and buttons all at the same edge |

In the valley, the gate plays the disc that is named on the board beside it; the board says so while the gate is pointed
at. With more than one disc there is a stone for each in front of the gate: choosing one gives the gate its colours,
choosing it again plays it. While the first disc is translated, the gate shows the percentage, while another one is, its
stone does. The first one leads back to the valley from whatever page it was added on, as the valley wakes up meanwhile.

At each start, and after a change of the smooth edges, the launcher has the graphics driver make [all shaders](../architecture/renderer.md#shaders-ahead-of-the-game)
of the game. That mostly takes a moment; when it takes longer the gate says how far it is. Nobody has to wait for it.

Playing closes whatever page is open.

After an update a disc may have to be [translated again](../architecture/game-library.md#when-a-disc-is-translated-again). The launcher sees that as it opens and begins by
itself, before it measures or anything else: the valley withers and wakes up as for a first disc, and a line under the gate says why. With another disc that is ready it
waits until its stone is chosen. Whoever cancels gets "Translate again" where "Play" stands otherwise, and so does whoever closed the launcher on the way: a disc that
is unpacked is never asked for again.

## Measuring

Once there is a disc and the valley is awake, but only the first time and not after updates, a box shows how the computer is tried out for the profile
[Automatic](../architecture/runtime.md#graphics-profiles): a film of Spyro on his run, and beside it each step with its render resolution and smooth edges, and for how
many frames a second it is fast enough, first for the look of the disc and then for [Awakened](../architecture/runtime.md#the-style). It takes less than a minute and
can be cancelled; a new player then gets it again with the next start. "Graphics test" in the settings under Graphics does the same at any time and chooses that
profile.

The film was drawn before the trials, on the same way that is run in each of them. Drawing the page anew for it would take the graphics card away from the game: at 10
pictures a second that cost a whole step. So the page is kept as one picture, and only the film changes in it (`ui_again()`), 30 times a second for 0.4 ms each on an M4.

How many pictures a second the screen has is what the system says, or what the window saw itself when that was more (`ui_screen_rate()`): Gamescope can say 60 for
a screen that does 120.

## The style

Then the box asks how the game should look. The same moment stands there in both styles, with a line between them that is dragged with the mouse or moved with
left and right: it goes as long as they are held, from side to side in a second, and slower with a stick that is tilted less. The pictures were just drawn from the player's own disc: we have none of the game to show, so the question cannot come earlier. Below it is what
this computer manages with each, and what follows from that:

| Result | What the box says |
|---|---|
| Awakened is smooth at twice the Xbox's size or more | that both are smooth |
| only with its parts at low | that it takes a little less light and grass; choosing it makes that the player's own mix |
| not even then | that the original is recommended. Awakened can be taken all the same |

The original is the chosen button, unless Awakened is in use already and smooth. Whoever comes back after an update from a version that did not ask yet is asked once
as well (`style-asked`), and a profile other than Automatic stays as it is then. Cancelling counts as the original.

While the remaster works, nothing can be measured, as both need the graphics card.

## Choosing

An entry is chosen with the mouse, with the arrow keys or Tab and Enter, or with a controller; the hints at the bottom
show the keys or buttons of what was used last, and those of a controller that is there before anything was used. In a box in front of the page
the wooden buttons say it themselves to whoever has a controller in hand: the chosen one shows A, the one that goes back B. Left and right change a value.
A stick, a D-pad or the touchpad that is one goes on while it is held, and stops at the end of its column. Escape, the
right mouse button or a click on the wooden button at the bottom right go back.
Lists that do not fit are moved by the wheel, and follow what is chosen.

The settings are those of the options in the game and lie in the same `settings.ini`, so a change in one shows in the
other. Both take their rows from `option_pages.c`. A line with only an arrow to the right leads to a page behind it, such as "Keys"
under Controls; going back leads out of it again, and so does its tab. "Texture pack" leads to the page Textures, the one
place where packs are chosen, and back.

The mouse pointer is a dragon's paw. Its gem sparkles over whatever can be clicked, in the menus of the game too.

## Portable

The switch under System moves the [user folder](../user/portable.md) beside the program or back, and then starts the launcher anew. It is only there while the folder is
one of these two, so not with `--user-dir` or [RecompLauncher](recomplauncher.md), and cannot be pressed while something works in that folder. `move.c` renames the
folder. Where that does not go, as from one drive to another, it copies everything with its times into `portable.new`, gives that its name once it is whole, and only then
deletes the old one. So whoever cancels, or pulls the plug, still has everything in one of both places. It never moves anything to where files are already.

## Sounds

A click sounds like wood: choosing something, going back, changing a value, a switch going on or off. Pointing at
something makes no sound. The slider at the top right of every page is the volume (`launcher-volume`); the loudspeaker beside it
turns it off and on. It is for the pointer, keys and controllers have the same in the settings under Sound.
The slider says "Launcher", because the game has a volume of its own.
`tools/launcher_sounds.py` computes the sounds in `assets/launcher/sounds/`; nothing is recorded or taken from the game.

## Texts

In the six languages of the game, in `texts.h`; what the menu in the game says as well comes from `menu_texts.c`. The
window starts in the language of the computer, the choice is kept as `language`.

## Files

| File in `runtime/launcher/` | Does |
|---|---|
| `launcher.c` | the main page, tools, what went wrong, the file dialog, hiding while the game runs, test scripts |
| `discs.c` | the discs somebody has, how each looks, their page |
| `saves_page.c` | the saved games |
| `settings_page.c` | the settings, and asking for a key or a button |
| `measure_box.c` | the box in which the computer is [measured](#measuring) and the [style](#the-style) chosen |
| `move.c`, `portable_box.c` | moves the user folder; the box about it |
| `update.c`, `update_box.c` | finds, loads and installs a [newer version](updates.md); the box about it |
| `textures_page.c` | the texture packs, the remaster, writing out |
| `pack_list.c` | counts the texture packs, compares them with the disc, deletes them |
| `remaster.c`, `upscale.c`, `checkpoint.c` | the remaster: the way through it, a texture before and after the upscaler, a model from PyTorch |
| `system_tools.c` | programs every system has, such as `curl`, unpacking, deleting a folder |
| `boxes.c` | what pages are made of: boxes, tabs, lines, lists, buttons, hints, boxes with a message |
| `ui.c` | the window, the text, input, and drawing the parts of the menus |
| `scene.c`, `scene_shaders.h` | the valley |
| `sounds.c` | plays the sound of a click |
| `art.c` | the pictures and sounds of `assets/launcher/` and the font, built into the program |
| `texts.h` | the texts |
| `scene_places.h`, `kit_places.h`, `pointer_places.h` | where everything is in the pictures, written by `tools/launcher_art.py`. The logos of Discord and GitHub are made by `tools/launcher_links.py` |
