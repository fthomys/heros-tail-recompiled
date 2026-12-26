# Credits

*Spyro: A Hero's Tail* was developed by Eurocom and published by Vivendi
Universal Games. Hero's Tail Recompiled contains none of it: every player brings
their own disc.

## Code this project builds on

| What | Where | License |
|---|---|---|
| [The Found Expedition](https://github.com/fthomys/the-found-expedition) by fthomys: the translator, the runtime with its renderer, the build, the tools and the toolkit patches began as copies of its parts | `recomp/`, `runtime/`, `cmake/`, `tools/`, `patches/xboxrecomp/` | GPL-3.0-or-later |
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) 0.19.0 by sp00nznet and contributors: the x86 to C translator, the Xbox kernel replacement and the graphics, sound and USB models | submodule `xboxrecomp/` | MIT, with the parts below |
| APU and NV2A code from [xemu](https://github.com/xemu-project/xemu) (espes, Jannik Vogel, Matt Borgerson) | `xboxrecomp/src/apu/`, `xboxrecomp/src/nv2a/`, files listed in `xboxrecomp/NOTICE` | LGPL-2.1-or-later |
| [SDL3](https://www.libsdl.org/) 3.4.22 by Sam Lantinga and contributors: window, input and the graphics card | downloaded by the build | zlib |
| [glslang](https://github.com/KhronosGroup/glslang) 16.7.0 by the Khronos Group and contributors: compiles shaders while the game runs | downloaded by the build | BSD 3-clause and others, see its `LICENSE.txt` |
| [SPIRV-Cross](https://github.com/KhronosGroup/SPIRV-Cross) 1.4.370 by the Khronos Group and contributors: translates shaders for Direct3D 12 and Metal | downloaded by the build | Apache-2.0 |
| [Capstone](https://www.capstone-engine.org/) 5.0.9: the disassembler of the translator | downloaded by the build | BSD 3-clause |
| [stb_image](https://github.com/nothings/stb) 2.34 and stb_truetype 1.28 by Sean Barrett and contributors: read the launcher's pictures and font | `third_party/stb/` | public domain or MIT |
| [Galindo](https://fonts.google.com/specimen/Galindo) by Brian J. Bonislawsky (Astigmatic): the launcher's font | `third_party/fonts/menu.ttf` | OFL-1.1 |
| [Titan One](https://fonts.google.com/specimen/Titan+One) by Rodrigo Fuenzalida: the letters of the launcher's emblem, only for making its picture | `third_party/fonts/title.ttf` | OFL-1.1 |

OpenSSL (Apache-2.0) is linked on Linux and macOS.

For the [remaster](docs/launcher/remaster.md) the launcher downloads Real-ESRGAN by Xintao Wang and contributors, and a model
by Kim2091, Venomalia, FoolhardyVEVO or Philip Hofmann, when the player asks for it. None of them comes with the program;
their licenses are in the table there and on the page itself.

## Our own

Everything outside `xboxrecomp/` and `third_party/` is licensed GPL-3.0-or-later ([LICENSE](LICENSE)). The launcher's
pictures in `assets/` are rendered from scenes of our own ([how](docs/launcher/valley.md#making-the-pictures)).
