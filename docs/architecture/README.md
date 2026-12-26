# Architecture

Hero's Tail Recompiled turns the x86 code of the Xbox game into C on the
player's machine and compiles it into a library, which a native program loads.

```
work/*.iso -> tools/recompile.py -> gen/<version>/src/*.c -> recomp compile -> gen/<version>/game.dll
                (recomp/)                                     (clang)            |
runtime/, toolkit's src/, SDL3 ------> CMake --------------> heros-tail-recompiled <+
```

| | Program | Game library |
|---|---|---|
| Holds | our code and the toolkit | the translated code of one disc |
| Built by | the system's compiler, with CMake | clang, on the computer of whoever has the disc |
| May be published | yes | never |
| One for | each system | each version of the disc |

| Page | What |
|---|---|
| [translating.md](translating.md) | `recomp`: from the disc image to C, stage by stage |
| [game-library.md](game-library.md) | one program and a library per disc, and when a disc is translated again |
| [runtime.md](runtime.md) | the files of `runtime/`, the hardware, the hooks |
| [renderer.md](renderer.md) | drawing on the graphics card, shaders ahead of the game |
| [texture-packs.md](texture-packs.md) | how a texture is recognised, written out and replaced |
| [saved-games.md](saved-games.md) | a file for each place, shared by both discs |

## Repository

| Folder | What |
|---|---|
| `config/` | one file per disc: sha256 of its `default.xbe` and what else identifies it, addresses the analysis needs to be told (`*.seeds.json`), and the instructions that go [by the length of a frame](runtime.md#frame-rates) (`*.frames.json`) |
| `recomp/` | the translator in C ([translating.md](translating.md)) |
| `runtime/` | the program around the game ([runtime.md](runtime.md)) |
| `runtime/launcher/`, `assets/launcher/` | the [launcher](../launcher/README.md) and its pictures |
| `runtime/gpu/` | the renderer ([renderer.md](renderer.md)) |
| `runtime/library/` | what a game library has instead of a C library |
| `patches/xboxrecomp/` | fixes to the toolkit, applied to a copy of it in `build/toolkit` (`tools/toolkit.py`) |
| `tools/` | translating, building, running, checking ([testing.md](../development/testing.md)) |
| `packaging/` | the manifest of the Windows programs |
| `third_party/` | the launcher's font, and what reads pictures and fonts ([credits](../../CREDITS.md)) |
| `xboxrecomp/` | the toolkit, an unmodified submodule: translator, Xbox kernel, GPU, sound, USB |
| `docs/` | this documentation |
| `work/`, `gen/`, `build/` | the disc images with each disc unpacked in `work/<version>/`, the translated code, the programs; ignored by git |
