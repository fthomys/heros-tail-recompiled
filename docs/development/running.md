# Running

```
make run                                    # the first version in work/, Europe before USA
make run GAME=usa ARGS="--window-size 3"
```

`--name=value` is the same as `--name value`.

| Option | Meaning |
|---|---|
| `--game DIR` | the unpacked disc, the folder with `default.xbe` |
| `--library FILE` | the translated code of that disc; default `gen/<version>/game.dll` (`.so`, `.dylib`) |
| `--user-dir DIR` | the user folder with settings, shaders and `Console/`, the console's hard disk with the saved games; default `%LOCALAPPDATA%\Heros Tail Recompiled`, `~/Library/Application Support/Heros Tail Recompiled` or `~/.local/share/heros-tail-recompiled` |
| `--headless` | no window |
| `--mute` | no sound |
| `--shots DIR` | save the picture once a second |
| `--dump-threads N` | print the call stack of every thread every `N` seconds (Windows) |
| `--gpu NAME` | `vulkan`, `direct3d12` (Windows) or `metal` (macOS); default Vulkan where there is one |
| `--software` | draw on the CPU with the toolkit's renderer, slow (Windows) |
| `--test-library FILE` | run the library that `tools/translator.py --check` makes |

## Settings

They are in `settings.ini` in the user folder (`runtime/settings.c`) and take effect while
the game runs. Each is an option as well, which then counts for this run only. The defaults
give the picture of the Xbox.

| Setting | Default | Meaning |
|---|---|---|
| `--window-size N` | 2 | the window, 1 to 8 times 640x480 |
| `--fullscreen N` | 0 | 1 for a borderless window as large as the screen, 2 for full screen; F11 or Alt+Enter switches between the window and the one used last |
| `--render-scale N` | 1 | the picture is drawn 1 to 8 times larger than on the Xbox; 0 for as large as the window |
| `--anti-aliasing N` | 1 | smooth edges with 2, 4 or 8 samples a pixel; 1 is off |
| `--anisotropy N` | 1 | textures stay sharp at an angle, 2 to 16; 1 is off |
| `--vsync N` | 1 | 0 shows each picture at once, which can tear |
| `--sound-mode N` | 0 | 1 stereo, 2 surround 5.1, 3 Pro Logic II, 4 mono; 0 gives surround to a device with six channels or more and to headphones with Windows' spatial sound on, stereo to the rest. The console tells the game the same |
| `--language N` | 0 | on the European disc 1 English, 2 German, 3 French, 4 Spanish, 5 Italian, 6 Dutch; 0 is the computer's. A language chosen in the game's options is kept here |
| `--graphics N` | 0 | 1 for Vulkan, 2 for Direct3D 12; 0 chooses, Vulkan first. If the chosen one does not work, the other is taken. `--gpu` wins over it |

## Environment

Any `RECOMP_*` variable of
[the toolkit](../../xboxrecomp/docs/runtime/environment-variables.md) set in
the environment wins over the program's own defaults.
Our own are in [testing.md](testing.md#environment).
