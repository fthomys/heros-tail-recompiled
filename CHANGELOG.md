# Changelog

What changed for players in each release.

## v0.1.4 (2026-12-30)

After the update the launcher translates your disc again by itself, which takes a moment.

### Playing

- Above 60 frames a second Sparx often stopped in front of a butterfly and gave up, although health was missing. Now he catches
  it at every frame rate.

## v0.1.3 (2026-12-29)

### Playing

- The game no longer stops for a moment to make shaders, as it did when something appeared for the first time, such as in a new
  level. They are made ahead from the first start on, while the game already runs.
- While that takes longer than a moment, "Compiling shaders" and a percentage stand at the top of the picture. That is mostly
  at the first start.

### Graphics

- The automatic graphics choose more carefully, so that the game stays smooth in heavier places too. Each step is tried for
  longer, the slowest pictures count as well, and the chosen one has to last at the end. The test takes about 15 to 25 seconds
  now.
- Whoever was tested before keeps the old result. "Measure again" in the launcher's settings, under Graphics, makes a new one.

## v0.1.2 (2026-12-28)

Many of these changes are by Saioloria. After the update the launcher translates your disc again by itself, which takes a
moment.

### Playing

- Copies of the disc in which a tool has changed the game's title are recognised.
- When the mouse turns the camera towards a rock or a wall, the camera comes closer instead of standing still. With the option
  "Camera" at active, slow turns of the mouse are no longer lost.
- While somebody talks in a scene, the box shows which button goes on, and the key for talking does it too. A line that is too
  long for the box is shown in parts.
- The pause menu has "Exit to Desktop".
- The answer under the mouse pointer lights up.
- The game's options show both volumes in percent. A bar that is held moves at the same speed at every frame rate, and the
  effects are heard once, not all the time, when the mouse drags their bar.
- On a keyboard the hint about the task list names the right key.

### Picture

- Keys and buttons have new, clearer pictures. "Button style" at classic brings back those of the disc.
- F3 shows the frame rate, and pressed again also how long the last frames took.
- Wide menus, an experiment that is off at first: in widescreen the atlas and the shop get wider, and the display goes closer
  to the edges. It is under Enhancements.
- In larger pictures the game's letters are whole and their edges smooth, and its boxes no longer show a paler rectangle inside.
- The first scenes no longer flash because something in them is still missing.

### Launcher

- The valley, the icons, the logo and the program's icon are new.
- Clouds no longer have hard edges on some graphics cards, and trees and the gate no longer get double outlines when the pointer
  moves.
- The volume at the top right says that it is the launcher's own.

## v0.1.1 (2026-12-28)

- [RecompLauncher](https://recomplauncher.com) can set the game up from your disc image, change its settings, keep its saved
  games and start it. The Windows zip, the AppImage, the tar.gz and the macOS zip have what it needs.
- Installed on its own, the program looks for new versions and installs them as before. Only when RecompLauncher starts it,
  RecompLauncher does that.
- The file `xbox_kernel.log` is now beside the launcher's log, and no longer in whatever folder the program was started from.

Without RecompLauncher everything works as before, updates included.

## v0.1.0 (2026-12-28)

The first public beta. Spyro: A Hero's Tail for the original Xbox runs on Windows, Linux and Macs with Apple silicon,
translated from your own disc and without an emulator. The European and the US version both work.

Nobody has played it through yet. Every level, boss and minigame loads and runs, but each was only tried for a moment.
The [known issues](KNOWN_ISSUES.md) say what else is untested. If something goes wrong, please
[tell us](https://github.com/fthomys/heros-tail-recompiled/issues).

### Playing

- The launcher recognises the image of your disc, prepares it and starts the game. It keeps several discs.
- A keyboard and a mouse play every figure. Controllers of the Xbox, the PlayStation and the Switch are supported, and
  the buttons shown in the game are those of what you play with. Keys and buttons can be changed.
- Holding A, or Space on a keyboard, skips films and scenes. While somebody talks, A shows the whole line first and then
  goes on to the next one.
- Each saved game is a file of its own, with backups. Those of an Xbox and of the European PlayStation 2 version can be
  imported.

### Picture

- Widescreen in the shape of the window, 21:9 included, higher resolutions, smooth edges, and 60, 120, 144, 240 or
  unlimited frames a second.
- The launcher measures what your computer can draw and sets the picture by it. Profiles from Original to Epic are there to
  choose from.
- Texture packs, and a remaster that makes the textures of your own disc four times as large.

### Settings

- The picture, the sound and the controls are set in the launcher or in the game's own options, under More Options, in six
  languages. Smooth icons, repaired textures and skipping can be turned off under Enhancements.
- The launcher says when there is a new version and installs it when you want.
