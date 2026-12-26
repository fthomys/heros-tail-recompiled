# Roadmap

What is planned, in order: `[x]` done, `[ ]` open. Tick a box in the
commit that finishes it and add what it leaves open. The owner decides
the order. A box counts for both discs unless it says otherwise.

## 1. Translate and build: done

- [x] Unpack the European and the US disc and recognise them by hash
- [x] The toolkit with our patches, the program and the translator build on Windows with
      Visual Studio 2026
- [x] Translate both discs to C, every code section included
- [x] The C code is the toolkit's to the last byte (`tools/compare_stages.py`), and what the
      instructions do is the processor's (`tools/lift_test.py`)
- [x] The library of each disc compiles
- [x] The instructions even the toolkit leaves out looked at: code, or data read as code
      ([coverage.md](coverage.md#without-a-translation))
- [x] Functions that are reached only through a pointer, as far as `tools/find_seeds.py` is sure of
      them; a run shows the rest
- [x] One command for everything (`make`)

## 2. Boot to the menu

- [x] C runtime, kernel imports, the game's own threads
- [x] Direct3D device with the TV standard of the disc: 50 Hz on the European one, 60 Hz on the US one
- [x] The engine starts and reads its archives
- [x] The first pictures with our renderer: company logos and the title logo with the legal text
- [x] The logo films play
- [x] The title screen: the world in 3D, shadows, glow, text
- [ ] What our renderer draws compared with `--software`
- [x] The controller is found and steers the title screen, the menus and the game
- [x] Sound and music, measured in recordings from the logos to Dragon Village: nothing too loud, no gaps
      but one while a film ends
- [x] The same by ear, on the European disc
- [ ] Music that goes on for longer than a few minutes

## 3. Playable from start to end

- [x] A new game: its place is saved, the level loads, the first scene plays
- [x] Dragon Village, with Spyro in the player's hands
- [x] Full speed, at 50 Hz on the European disc and 60 Hz on the US one, measured in the Dragon Swamp
- [x] Saving, saving by itself and loading
- [x] The discs do not overwrite each other's saved games
- [x] All six languages of the European disc, menus and subtitles. The first start is in the computer's,
      the choice in the game's options is kept ([discs.md](game-notes/discs.md#language))
- [x] The keyboard and the mouse: every figure's own acts, the camera, aiming
      through a figure's eyes, the menus. Keys of one's own choice are in `settings.ini` so far
- [x] The mouse points in menus: rows, values, bars, questions and places for saved games. In the atlas, the shop and
      other lists the wheel turns the pages
- [ ] The mouse points at the lines of the atlas and the shop
- [ ] No key becomes a button of the controller any more; the game's own questions are answered instead
  - [x] the atlas: the hand moves the map, its labels can be clicked
  - [x] the figures' actions and walking, the ball, the cameras
  - [x] confirming, going back and changing values in menus
  - [ ] seen at work: Hunter, swimming, the shop, the cannons, the wheel through the breaths
- [x] The mouse aims the guns and steers Sparx. The cannons on their pedestals work the same way and were not tried
- [x] The mouse turns the camera while charging too, which the original does not allow. `charge-camera` switches it
- [ ] Keyboard and mouse played by hand: the feel of the mouse, its capture and return, and whether a key's picture in a
      hint is ever empty again
- [ ] "START to Continue" in the pause menu names the key. It is plain text and no button picture
- [x] Every level, boss and minigame loads and runs, each for 20 seconds steered by a script
      (`tools/levels.py`)
- [x] Even frames: none left out in 23 and 33 seconds of the Dragon Swamp, with a window
- [ ] The whole game played through

## 4. Linux and macOS

- [x] The CI builds the program and the translator on Linux (no game there)
- [x] The same on Windows
- [x] The same on macOS, with an Apple chip
- [ ] The CI runs the tests that need no disc. `sound-check`, `pads-check` and `check.py` do, `lift_test.py` is missing
- [ ] The game runs on Linux
- [x] The game runs on a Mac with Apple silicon, tried on an M4 with keyboard and mouse, and by script on every level
- [ ] On a Mac: the sound by ear, a controller, and F11, which macOS keeps for the desktop. Alt+Enter does the same
- [ ] `--software` there: the toolkit's window for it is SDL2 and left out
- [ ] Macs with an Intel processor, later. Patch 0009 does not compile there

## 5. Launcher and packages

- [x] A launcher that takes the player's disc image, recognises the version and translates it
      on their machine, for any number of discs. Tried on a Mac only
- [x] A still picture of its valley for computers without a graphics card
- [ ] A compiler and the translator in the package, so players install nothing else.
      `tools/translator.py` puts them together and checks them without a game
- [ ] Packages for Windows, Linux and macOS with every license text, a nightly, a release
- [x] Setting a disc up and playing it without a window (`--prepare`, `--play`)
- [x] One log for the launcher, the preparing and the game
- [x] Saved games in the launcher: importing, and bringing back what was saved over
- [ ] Icons of our own

## 6. Better than the original, each switchable

Nothing of this before the game can be played as it was. Order and defaults are still to be
decided.

- [ ] Higher render resolutions, smooth edges, sharper textures at an angle. The renderer and
      the settings have them, untried with this game
- [ ] Widescreen without stretching, the interface in place. The game has a wide mode of its own,
      which it takes from the console's setting ([discs.md](game-notes/discs.md#tv-standard-and-picture))
- [x] Frame rates of 60, 120, 144, 240 and without a limit on both discs, changed in the menu while the game runs
- [x] Above 60 the same speed for what the game does by a fixed amount in every frame
      ([how](architecture/runtime.md#frame-rates))
- [ ] The same for what no run has reached so far, found by playing above 60
- [ ] Frame rates above 60 played by hand, on a screen that shows them
- [ ] Our settings in the game's own options, behind a line "More Options" (working title), drawn by the game so
      that it looks like the original team's work:
  - [x] how the game builds its options written down in the [game notes](game-notes/menus.md#how-a-menu-is-made)
  - [x] pages for Display, Graphics, Sound, Controls, Keys and Enhancements
  - [ ] pages for Performance and System once there is something for them
  - [x] the game's own pages, fonts, cursor, movements, sounds and button pictures, loaded from the player's copy
        while it runs
  - [x] on and off, choices, greyed-out lines, back to the defaults
  - [x] changing keys; the pressed key does nothing else
  - [x] changing the buttons of a controller, but for the four breaths, which the launcher has as well
  - [ ] sliders, headings, long lists that scroll
  - [x] with the keyboard and the mouse: left click chooses, right click goes back, and the hints show what is in use
  - [ ] the same with a controller, and changing its buttons, tried only with one that SDL plays
  - [x] a change counts at once where possible and is kept; what needs a new start says so on the screen
  - [x] nothing of ours gets into the game's saved games, and the game's font has every character in all six languages
  - [x] every page tried from the title and from the pause
- [x] "Exit Game" in the title's menu, which ends the program after a question
- [x] A quick start, straight to the title screen (`skip-intro`)
- [x] [Texture packs](user/texture-packs.md): every texture written out as PNG, packs drawn in their place, F9
      switches
- [ ] The name of the chosen pack in the picture, in the game's font. So far the title bar of the window has it
- [x] A [remaster of the textures](launcher/remaster.md) from the player's own disc. Tried on a Mac only
- [ ] The seven textures the original draws scrambled, put right
      ([archives.md](game-notes/archives.md#pictures))
- [x] Button pictures that match the controller in use: those of the PlayStation 2 and the GameCube are on
      the disc ([archives.md](game-notes/archives.md#button-pictures)). Not seen yet with such a controller,
      only with `--button-pictures`
- [x] Keys and mouse buttons in the hints for the keyboard, made of the disc's stone and in the game's font
- [x] LB, RB, LT, RT and View in the hints for today's Xbox controllers, the Switch's buttons, and Select, Share or
      Create for the PlayStation. Not seen yet with such controllers either
- [ ] The developers' menu for cheats and debugging
      ([program.md](game-notes/program.md#traces-of-the-developers))
- [x] Saved games as on a PC: one file per place with level, playing time and date in its name, backups,
      the same places for both discs
- [x] Importing saved games from an Xbox and from the PlayStation 2 version, in the launcher or by a folder
      ([saved-games.md](architecture/saved-games.md#importing))
- [x] Importing from images of whole PlayStation 2 memory cards
- [ ] The game on the player's Discord profile
- [ ] Dolby Digital 5.1, which the Xbox made for its digital output, in place of Pro Logic II, which this
      version never had
- [ ] Sound modes by ear: surround 5.1, spatial sound on headphones

## Android

- [ ] The app, after everything above
