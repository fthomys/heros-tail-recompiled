# Roadmap

What is planned, in order: `[x]` done, `[ ]` open. Tick a box in the
commit that finishes it and add what it leaves open. The owner decides
the order. A box counts for both discs unless it says otherwise.

## 1. Translate and build

- [x] Unpack the European and the US disc and recognise them by hash
- [x] The toolkit with our patches, the program and the translator build on Windows with
      Visual Studio 2026
- [x] Translate both discs to C, every code section included
- [x] The C code is the toolkit's to the last byte (`tools/compare_stages.py`), and what the
      instructions do is the processor's (`tools/lift_test.py`)
- [x] The library of each disc compiles
- [x] The instructions even the toolkit leaves out looked at: code, or data read as code
      ([coverage.md](coverage.md#without-a-translation))
- [ ] Functions that are reached only through a pointer (`tools/find_seeds.py`)
- [ ] One command for everything (`make`)

## 2. Boot to the menu

- [ ] C runtime, kernel imports, the game's own threads
- [ ] Direct3D device with the TV standard of the disc, and the refresh rate of each confirmed
      (`refresh` in `config/`)
- [ ] The engine starts and reads its archives (`Filelist.bin`)
- [ ] The main loop runs
- [ ] The first picture with our renderer: company logos or the title. What it reports as not
      supported is compared with `--software`
- [ ] The films
- [ ] The controller is found, title screen and main menu follow it
- [ ] Sound, and music that goes on

## 3. Playable from start to end

- [ ] A new game to Dragon Village, with Spyro in the player's hands
- [ ] Full speed, at 50 Hz on the European disc and 60 Hz on the US one
- [ ] Saving and loading
- [ ] All six languages of the European disc
- [ ] The keyboard and mouse without a controller
- [ ] Every level loads and runs (`tools/levels.py`, not written yet)
- [ ] Even frames, measured in a level
- [ ] The whole game played through

## 4. Linux and macOS

- [ ] The CI builds the program and the translator on Linux (no game there)
- [ ] The same on Windows and macOS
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
- [ ] Widescreen without stretching, the interface in place
- [ ] Frame rates of 60 and more
- [ ] Keyboard, mouse camera and keys of one's own choice
- [ ] A quick start, straight to the title screen
- [ ] The language chosen by the player on the European disc
- [ ] Texture packs, and a remaster from the player's own disc
- [ ] Button pictures that match the controller in use
- [ ] The developers' menu for cheats and debugging
      ([program.md](game-notes/program.md#traces-of-the-developers))
- [ ] Saved games as on a PC: one file per place, backups, the same for both discs
- [ ] The game on the player's Discord profile
- [ ] Sound modes by ear: surround 5.1, spatial sound on headphones, Pro Logic II

## Android

- [ ] The app, after everything above
