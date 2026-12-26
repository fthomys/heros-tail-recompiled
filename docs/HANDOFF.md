# Handoff

For whoever continues the recompilation, on a Mac first. It holds what the other pages do not say: where the work
stopped, what was never tried, and what was learned on the way. State of 2026-12-26, commit `bfab352`.

What stays true moves to the page it belongs to when it is used. Delete this file once nothing is left in it.

## Where it stands

| | |
|---|---|
| Windows | both discs run: title, menus, levels, sound, saving, keyboard, mouse, controllers |
| Linux | the CI builds the program and the translator. The game has not run there |
| macOS | both discs run without a window on an M4, from the logos into the first scene of a new game, at 50 and 60 Hz. Sound, keyboard, mouse and controllers are not checked there |
| Playing | every level was run for 20 seconds by a script. Nobody has played the game through |

The [roadmap](roadmap.md) is the checklist. Last finished: the pages behind "More Options", texture packs, "Exit Game",
and keys that answer the game's questions instead of becoming buttons
([runtime.md](architecture/runtime.md#keyboard-and-mouse)).

## Start on a Mac

Needed first: a Mac with an Apple chip, Xcode's command line tools, Python 3.10 or newer, Homebrew.

```
git clone --recurse-submodules https://github.com/fthomys/heros-tail-recompiled.git
cd heros-tail-recompiled
make deps
# copy the disc images into work/
make GAME=usa
make run GAME=usa
```

With a clone that is there already: `git pull --ff-only`, then `git submodule update --init`.

Git does not have these, so they are carried over by hand:

| What | Where | Needed |
|---|---|---|
| the disc images, 1.64 GB and 0.92 GB | `work/` | always. One is enough to begin; the US one is smaller and reaches its menu sooner |
| copies of saved games of the PlayStation 2 | `work/saves/ps2/` | only for importing saves |
| settings and saves of the program | the [user folder](development/running.md) | only to go on with a saved game |

`gen/` and `build/` stay behind: they are made anew, and a `game.dll` is of no use on a Mac.

`make deps` puts Python's packages into `.venv`. The tools are then called with `.venv/bin/python tools/...`.
For Claude Code, copy `.claude/memory/*` into its memory folder of the new checkout, as `CLAUDE.md` says.

### In this order

1. With the window: title, menu, first level, sound, keyboard and mouse, then a controller, on both discs.
2. The CI: a third row in `.github/workflows/build.yml` with an ARM runner and `MACOSX_DEPLOYMENT_TARGET=11.0`, the
   version `recomp/compile.c` names. With `HT_WARNINGS_AS_ERRORS` Apple's clang stops at a comment in the toolkit's
   `kernel.h`, which is not our code.
3. Then tick the [roadmap](roadmap.md#4-linux-and-macos) and correct [setup.md](development/setup.md) and the badge in
   the README, which call macOS untried and planned.

`.venv/bin/python tools/run.py usa --seconds 60` runs without a window. The log, a picture a second and `sheet.png` are
in `build/runs/usa/`.

### What is prepared for it

`game.dylib` with Apple's clang, the memory pages and Metal's shaders have worked with this game on an M4. A bundled
clang was not tried there.

| Part | Where |
|---|---|
| `game.dylib`, with Apple's clang or with a bundled one and lld | `recomp/compile.c`, `runtime/library/library.c`, `runtime/library/program.c` |
| memory pages of 16 KB under the trap for GPU registers | patch 0010 |
| trapped accesses to the sound and USB registers, decoded for arm64 | the toolkit, called from `runtime/crash.c` |
| Metal's shaders | `shader_to_msl()` in `runtime/gpu/shader_cross.c` |
| OpenSSL from Homebrew | `cmake/OpenSSL.cmake` |
| the window on the main thread | `runtime/window.c` |

### Where trouble is likely

| Where | What to look at |
|---|---|
| Memory at the start | the guest wants its addresses mapped. Linux reserves all 4 GB at once (`RECOMP_EXT_VMA=1` in `runtime/options.c`), macOS does not. Set it if mapping fails |
| Trapped registers | macOS reports them as `SIGBUS`, and that is normal. In `lldb`: `process handle SIGBUS SIGSEGV --stop false --notify false --pass true` |
| Order of memory accesses | guest threads really run at the same time. An ARM processor may show another thread's writes in another order, an x86 one does not. A search of the toolkit for explicit fences found none. Suspect this for faults that come and go: sound that hangs, a wait that never ends |
| SSE | this game computes a lot with it. `recomp_types.h` takes Intel's headers only on x86, so ARM uses its other branch. Converting floats to whole numbers is written out (`recomp_cvt_si32`, `recomp_fist`) and gives the same everywhere. `tools/lift_test.py` needs an x86-64 processor and cannot check it on a Mac |
| Metal | `HT_GPU_DEBUG=1` turns on SDL's checks. Compare with `--anti-aliasing 1` and `--render-scale 1`, which are the defaults |
| Retina | the window asks for full density, and `point()` in `window.c` converts the pointer. Look whether the row under the pointer is the one that is chosen |
| Trackpad | every wheel event is one press, three at most waiting. A swipe sends many, so breaths and rows may run through too fast |
| Keys | macOS may keep F9 and F11 for itself; Alt+Enter also switches the full screen. "Walk slowly" is the left Option key |

Not on a Mac: `--software`, `--dump-threads` and with it `run.py --threads`. `sample PID` or `bt all` in `lldb` show the
threads instead. Macs with an Intel processor are no target yet: patch 0009 does not compile there.

## Open

### Known faults

| Fault | What is known |
|---|---|
| The mouse does not turn the camera while charging | seen while playing, not looked into. The mouse's way is added in `controls_follow()`, in place of 0x001444E0, and is dropped if no camera takes it within four frames. First find out whether that function runs during a charge, and whether the right stick turns the camera then: if it does not, the original holds it still and this is an addition. `HT_KEYS` with `W+Left_Shift` and `mouse`, against `RECOMP_PAD_SCRIPT` with `lup+b` and `rright` |
| "START to Continue" in the pause menu | plain text, not a button picture, so it says START with a keyboard too, where the key is Escape |
| A key picture was once empty | an M in a hint. The names of keys were asked for on the wrong thread and are copies now. It never came back, so the cause is likely and not proven |
| Seven textures are scrambled | the original draws them so ([archives.md](game-notes/archives.md#pictures)) |

### Never tried

- Hunter, swimming, the shop, the cannons, the wheel through the breaths, with the keys as they work now
- A real controller since the keys were rebuilt; the scripted one works. Button pictures of Switch, PlayStation and
  GameCube controllers were only seen with `--button-pictures`
- More Options with a controller
- The sound modes by ear, music for longer than a few minutes
- Saving on the European disc

### Next

After the Mac: the camera while charging, then saved games of our own, one file per place with level, playing time and
date, backups, and importing from the Xbox and the PlayStation 2. The order is the owner's to change.

| For | Where to begin |
|---|---|
| The mouse on the lines of the atlas and the shop | the lines are `GUI_StatusItem` (frame 0x001B5490) and ask 0x00158060 for 0x11, 0x22, 0x44 and 0x88, up, down, left and right. The shop is `GUI_ShopList` (0x001A7AB0, asks for A, and for B or BACK). Lists of what was unlocked: `GUI_ModelList` 0x001B7A40, `GUI_ArtList` 0x001B7E00, `GUI_MGList` 0x001B80B0. `GUI_ModelViewer` (0x001B8780) turns with the right stick. `HT_MENUS=1` lists the parts of the atlas; `atlas.c` shows how a click becomes an answer |
| Choosing a place on the map by click | with bit 4 at +0xB4 of `GUI_MiniMap` the chosen place is at +0x2FC, 0x001B0050 and 0x001B0100 go to the next and the one before, 0x001AFE70 finds what it is |
| Saved games | [saved-games.md](game-notes/saved-games.md). It rests on three files, so more are needed before anything is written |
| Widescreen | see [below](#not-on-the-other-pages) |
| Dolby Digital 5.1 | `runtime/sound_mix.c`, and [sound.md](game-notes/sound.md): the game fills one buffer for each of five speakers |
| 60 Hz on Europe | the game offers it itself ([discs.md](game-notes/discs.md#tv-standard-and-picture)), `runtime/console.c` answers for the console |

## Not on the other pages

About the game, and not checked in this version unless it says so:

- **Widescreen.** In the GameCube version the shape of the picture, 4/3, and its reciprocal, 0.75, both had to change.
  With only the finished matrix stretched, grass and objects at the sides vanish, because the game goes on sorting out for
  4:3. That version has a 16:9 switch that works only by half; display and full-screen menus need care of their own.
  Here 4/3 stands once, at 0x0031FC88 (USA 0x0031EDC0). The reciprocal has not been looked for.
- **Quick start.** The GameCube disc has a `Cheats.txt` with `StartLevel=`, `StartMap=` and `StartPoint=`. Neither Xbox disc
  has it. Whether the Xbox program would read one, or the `Spyro.ini` it names, was never tried.
- **Frame rate.** 0x0034FBE4 is the length of a frame, 1 at full speed, and many things are multiplied by it. Others may
  count frames, and 1/50 stands in the program 19 times. Not looked into.
- **Archives.** [eurochef](https://github.com/cohaereo/eurochef) reads this engine's files on other consoles. Read about it
  there; its code only after a look at the license, and with a line in `CREDITS.md`.

## How to do it

### Look into the game and hook it

1. `show_code.py europe ADDRESS` for the code, `--refs` for who uses it, `classes.py europe CLASS --functions` for a class.
   Several addresses in one call are much faster than several calls.
2. `find_same.py europe 0x...` gives the US address. If it finds none, look among the functions that use the same
   variable there.
3. One `HOOK_ENTER` or `HOOK_REPLACE` a line in both `runtime/manual_<version>.c`. The logic goes into a file without
   addresses.
4. `recompile.py europe usa`, then `build.py`. Without the first, the log says that the library has no such hook.
   For changes in `runtime/` alone, `build.py --program --no-test` is enough.
5. Write the finding into the [game notes](game-notes/README.md), with both addresses.

| In a hook | |
|---|---|
| `g_ecx`, `ARGUMENT(n)`, `g_eax` | the object, the arguments, the answer |
| `library_original(address)` | runs what was replaced, and takes the arguments off the stack as the game does |
| `engine_is(object, "Class")`, `engine_call()`, `engine_call_own()` | `runtime/engine.h`: whose object it is, a function by address, a function from an object's own table |
| `controls_reads(address)` | for a function that looks at the controller itself. A key that does nothing somewhere means that such a function is missing in the list ([controls.md](game-notes/controls.md#who-looks-at-the-controller)) |

### Test without a window

Measured on a computer with 16 threads; a Mac may be faster or slower.

| | Europe | USA |
|---|---|---|
| the title's menu is there | 33 s | 23 s |
| a level is there, with A or Return every 2 s from then on | about 58 s | about 44 s |
| a minigame, after its page of explanations | about 68 s | about 50 s |

- START does not skip the films before the title.
- `HT_START_MAP` saves the way: 0x0100003A begins in a quiet cave with one enemy, 0x01000039 near an abyss, 0x01000037 with
  two minutes of film.
- `HT_KEYS` counts from the start of the program, `RECOMP_PAD_SCRIPT` from the first time the game asks a controller, about a
  second later.
- `compare_controls.py` belongs to every change of the controls, `levels.py` to changes of the renderer or the translation.
- Two cores for each game, five or six at once at most, and a quarter of the cores left free. More of them make the
  title come late, and the script then presses into the void.
- No windows and no message boxes from tests, and `--user-dir` always, so that no player's saves are touched.

### What cost time

- An object of the game may be gone a frame later. The class of a figure is asked only while the game uses it; asking
  in a menu crashed after leaving a level.
- SDL's names of keys may only be asked on the window's thread.
- A press can be taken away: whoever talks first removes it for the rest of the frame (0x0008F930). An answer of ours has to
  go with it.
- Searching for users of the controller's object misses functions that got the pointer elsewhere. Those of 0x0044DC60, the
  number of the player's controller, complete the list.
- Colours and alpha count to 0x80, and memory full of 0x51 was never written ([graphics.md](game-notes/graphics.md),
  [sound.md](game-notes/sound.md)).
- The CI on Linux finds what Visual Studio lets pass. A new file in `runtime/` also needs its line in `CMakeLists.txt`.

## Decided

| | |
|---|---|
| Order | the original first and complete, then improvements, each switchable. Windows, Linux, macOS, Android last |
| Controls | a key stands for what a figure can do and answers when the game asks for that; it is no button of a controller. A click does what it points at and never stands in for Enter |
| The game's L and R | on LB and RB of today's controllers, not on the triggers |
| Additions in the game | in its own font, menus and sounds, no overlay of ours. "More Options" is a working title |
| Saved games | a system of our own and the import come after the game is playable; a chosen file is only read |
| Sound | Dolby Digital 5.1 as the goal; Pro Logic II was never in this version |
| CI | only builds. No packages, nightlies or releases yet |
| Git | small commits straight onto `main`, `git fetch` before a push, never `--force`. Tags and releases only after a decision for exactly that version |
| Toolkit | patches are sent to its project by the owner alone. New ones are numbered from 0023 on; 0021 is kept for Android |

The repository is public: every push can be seen at once. Look through `git status` before each commit, nothing of the game
may be in it ([CONTRIBUTING.md](../CONTRIBUTING.md)).
