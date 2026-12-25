# Roadmap

A milestone is done when it is reached on both discs. Improvements wait until the game
can be played as it was.

## M0: Scaffolding

- [x] The toolkit as a submodule at v0.19.0, with patches 0001 to 0020
- [x] `tools/build.py --program` builds the program and `recomp`, without warnings in `runtime/` and `recomp/`
- [x] `make check` finds nothing
- [ ] CI builds the program and `recomp` on Linux

## M1: Translating

- [ ] `recomp lift` knows what this game uses and `recomp` does not have yet: scalar SSE (`mulss`, `addss`, `subss`, `divss`, `cvtsi2ss`), its comparisons (`comiss`, `ucomiss`) and the conditions that read them, `lahf`, `pushfd`, `popfd`, `cmovcc`, `ffree`
- [ ] `tools/compare_stages.py` finds no difference to the toolkit
- [ ] The library of each disc compiles
- [ ] The instructions that even the toolkit leaves out (`sti`, `cli`, `sgdt`, `aam`, `ljmp` and the like) are looked at: code, or data read as code?

## M2: Start

- [ ] The entry point runs and threads start
- [ ] Direct3D makes its device
- [ ] The game opens `Filelist.bin`
- [ ] The refresh rate of each disc is confirmed (`refresh` in `config/`)

## M3: First picture

- [ ] Logos or the title, drawn by our renderer
- [ ] What the renderer reports as not supported is listed and compared with `--software`

## M4: Menu

- [ ] The films play
- [ ] Title and main menu follow the controller
- [ ] Sound, and music that goes on

## M5: First level

- [ ] New game to Dragon Village, with Spyro in the player's hands
- [ ] Full speed at 50 and 60 Hz

## M6: Playable

- [ ] Saving and loading
- [ ] Keyboard and mouse
- [ ] Every level loads (`tools/levels.py`, to be written)
- [ ] All six languages of the European disc
- [ ] Tools that measure stutters and speed in a level

## M7: Played through

- [ ] Once from start to end, without a hang

## M8: Linux and macOS

- [ ] CI builds every system
- [ ] The game runs on real machines

## M9: For players

- [ ] A launcher that prepares the player's own disc
- [ ] Packages with every license text, nightly builds, a release

## M10: Improvements

Each can be switched off. Which ones, in which order and with which defaults is still to
be decided.

- [ ] Higher resolution, smooth edges and sharp textures: the settings exist, untried with this game
- [ ] Wide screen
- [ ] 60 frames a second and more
- [ ] Texture packs

## M11: Android
