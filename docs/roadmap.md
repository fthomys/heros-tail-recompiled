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
- [x] Saving, saving by itself and loading, on the US disc
- [x] All six languages of the European disc, menus and subtitles. The first start is in the computer's,
      the choice in the game's options is kept ([discs.md](game-notes/discs.md#language))
- [ ] The keyboard and mouse without a controller
- [x] Every level, boss and minigame loads and runs, each for 20 seconds steered by a script
      (`tools/levels.py`)
- [x] Even frames: none left out in 23 and 33 seconds of the Dragon Swamp, with a window
- [ ] The whole game played through

## 4. Linux and macOS

- [x] The CI builds the program and the translator on Linux (no game there)
- [x] The same on Windows
- [ ] The same on macOS
- [ ] The CI runs the tests that need no disc
- [ ] The game runs on Linux
- [ ] The game runs on a Mac with Apple silicon
- [ ] `--software` there: the toolkit's window for it is SDL2 and left out
- [ ] Macs with an Intel processor, later. Patch 0009 does not compile there

## 5. Launcher and packages

- [ ] A launcher that takes the player's disc image, recognises the version and translates it
      on their machine
- [ ] A compiler and the translator in the package, so players install nothing else.
      `tools/translator.py` puts them together and checks them without a game
- [ ] Packages for Windows, Linux and macOS with every license text, a nightly, a release
- [ ] One log for the launcher, the preparing and the game
- [ ] Saved games in the launcher
- [ ] Icons of our own

## 6. Better than the original, each switchable

Nothing of this before the game can be played as it was. Order and defaults are still to be
decided.

- [ ] Higher render resolutions, smooth edges, sharper textures at an angle. The renderer and
      the settings have them, untried with this game
- [ ] Widescreen without stretching, the interface in place. The game has a wide mode of its own,
      which it takes from the console's setting ([discs.md](game-notes/discs.md#tv-standard-and-picture))
- [ ] 60 Hz on the European disc, which the game offers itself, and frame rates above that
- [ ] Keyboard, mouse camera and keys of one's own choice
- [ ] A quick start, straight to the title screen
- [ ] Texture packs, and a remaster from the player's own disc
- [ ] Button pictures that match the controller in use, keys for the keyboard. The disc has those of the
      PlayStation 2 and the GameCube ([archives.md](game-notes/archives.md#button-pictures))
- [ ] The developers' menu for cheats and debugging
      ([program.md](game-notes/program.md#traces-of-the-developers))
- [ ] Saved games as on a PC: one file per place with level, playing time and date in its name, backups,
      the same places for both discs
- [ ] Importing saved games from an Xbox and from the PlayStation 2 version, whose file is nearly the
      same ([saved-games.md](game-notes/saved-games.md)). The chosen file is only read
- [ ] The game on the player's Discord profile
- [ ] Dolby Digital 5.1, which the Xbox made for its digital output, in place of Pro Logic II, which this
      version never had
- [ ] Sound modes by ear: surround 5.1, spatial sound on headphones

## Android

- [ ] The app, after everything above
