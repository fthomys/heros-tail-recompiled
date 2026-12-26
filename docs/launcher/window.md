# The window

It opens in front of a [valley](valley.md), has 1920x1080 design pixels and keeps its shape at every size. The menus are
crooked boxes of dark leather with a ragged edge; what is chosen has a violet light behind it and a gem beside it.

| Page | What it holds |
|---|---|
| Main | playing, or choosing a disc image while there is no disc; the ways to the other pages; the build |
| Discs | a tab for each disc somebody has: playing it, translating it again, how far it is while it is translated, cancelling. The last tab adds one |
| Saved games | a tab for each of the three places: level, playing time and dates, importing a game, and what was saved over there, to be brought back. What it takes the place of goes to the backups ([saved-games.md](../architecture/saved-games.md)) |
| Settings | the pages of the menu in the game with all their rows ([running.md](../development/running.md#settings)), both keys of each act, all buttons of the controller, and System with the language and what the log keeps |
| Textures | the texture packs with their size, choosing and deleting one; the [remaster](remaster.md); writing out the game's own textures |
| Tools | the log, the user folder, the project's page |
| What went wrong | the reason in plain words, the exact one below it, and the log. For an unknown version of the game a report instead |

In the valley, the gate plays the disc that is named on the board beside it. With more than one disc there is a stone for
each in front of the gate: choosing one gives the gate its colours, choosing it again plays it. While the first disc is
translated, the gate shows the percentage, while another one is, its stone does.

## Choosing

An entry is chosen with the mouse, with the arrow keys or Tab and Enter, or with a controller; the hints at the bottom
show the keys or buttons of what was used last. Left and right change a value, Escape or the right mouse button go back.
Lists that do not fit are moved by the wheel, and follow what is chosen.

The settings are those of the menu in the game and lie in the same `settings.ini`, so a change in one shows in the
other. Both take their rows from `more_options.c`.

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
| `textures_page.c` | the texture packs, the remaster, writing out |
| `pack_list.c` | counts the texture packs, compares them with the disc, deletes them |
| `remaster.c`, `upscale.c`, `checkpoint.c` | the remaster: the way through it, a texture before and after the upscaler, a model from PyTorch |
| `system_tools.c` | programs every system has, such as `curl`, unpacking, deleting a folder |
| `boxes.c` | what pages are made of: boxes, tabs, lines, lists, buttons, hints |
| `ui.c` | the window, the text, input, and drawing the parts of the menus |
| `scene.c`, `scene_shaders.h` | the valley |
| `art.c` | the pictures of `assets/launcher/` and the font, built into the program |
| `texts.h` | the texts |
| `scene_places.h`, `kit_places.h` | where everything is in the pictures, written by `tools/launcher_art.py` |
