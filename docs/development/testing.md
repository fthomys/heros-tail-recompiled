# Testing

`make test` runs every built version without a window and prints how it
ended, the warnings by frequency and the crash if there was one. Log,
saves and a picture a second are in `build/runs/<version>/`. The pictures show the game's
artwork: look at them, never commit them.

Every tool says at its top how it is called. Never test while a build runs: the result says
nothing then.

## Tools

| To | Tool |
|---|---|
| run the game without a window | `run.py`: `--seconds`, `--until TEXT` to stop at a line of the log, `--threads 10` for every thread's calls, `--seeds` to add functions a run discovered |
| press buttons in a run | `run.py` with `--env "RECOMP_PAD_SCRIPT=6000:start,10000:down"`, milliseconds from the start |
| put pictures of several runs into one file | `compare_pictures.py 60 70`: those seconds of every version |
| judge the sound without a speaker | `sound.py`: loudness, holes, spectrogram of a recording |

| To check | Tool |
|---|---|
| a commit | `check.py`: dashes, links, files of the game |
| `recomp/` | `compare_stages.py`: our translator and the toolkit's stages have to write the same files for both discs, and unpack each image alike. It belongs to every change in `recomp/` and every update of the toolkit |
| what the translated instructions do | `lift_test.py`: scalar SSE, comparisons and every condition after them, run by the real processor and by translated code. The code is assembled by the tool, so it needs no disc. It belongs to every change in `recomp/lift.c` |
| the mixes of the sound stage | `build/release/bin/sound-check` (`tools/sound_check.c`), which every build runs |
| what the buttons of a controller do | `build/release/bin/pads-check` (`tools/pads_check.c`), which every build runs: presses each button of a controller that only SDL knows |
| the [launcher](../launcher/README.md) without its window | `launcher_test.py usa`: wrong files, setting up, being killed on the way, playing, a library that does not fit any more |
| the program and the translator without a disc | `translator.py FOLDER`, then `translator.py FOLDER --check PROGRAM`: compiles and loads a library of a few lines |

| To find something in the game | Tool |
|---|---|
| read machine code | `show_code.py europe 283EC0`, with `--refs` who uses an address |
| find a function in the other version | `find_same.py europe 0x283EC0` |
| find functions the analysis missed | `find_seeds.py` |
| list the classes, or the functions of one | `classes.py europe GUI_Menu --functions` |
| see what is translated | `coverage.py` |
| play every level for a moment | `levels.py usa`, with `--window` to watch |
| compare keys and controller, figure by figure | `compare_controls.py usa` |
| measure the game's speed at several frame rates | `pace.py europe` |
| find what the game does by a fixed amount in every frame | `frame_steps.py` |
| see what is in a saved game, ours, the Xbox's or the PlayStation 2's | `saves.py FILE` |
| compare the objects of every level on both discs, for saved games | `save_layout.py` |
| look at the pictures in the archives | `textures.py europe 0x01000028 --sheet` |
| find flicker | `run.py usa --env HT_GPU_FRAMES=25:120`, then `flicker.py build/runs/usa` |
| compare the draws of two frames | `frame_diff.py`, and `vertex_program.py` for a vertex program one of them names |

## Runs with a script

Seconds until the game is that far on an M4. A computer with 16 threads took as long:

| | Europe | USA |
|---|---|---|
| the title's menu is there; START does not skip the films | 33 | 23 |
| the same with `--skip-intro 1`, as `levels.py` and `compare_controls.py` do it | 4 | 4 |
| from there to a level, with A every second or two | about 25 | about 21 |
| from there to a minigame, after its page of explanations | about 35 | about 27 |

- `HT_START_MAP` saves the way: 0x0100003A begins in a quiet cave with one enemy, 0x01000039 near an abyss, 0x01000037
  with two minutes of film.
- `HT_KEYS` counts from the start of the program, `RECOMP_PAD_SCRIPT` from the first time the game asks a controller,
  about a second later.
- Count two cores for each game and leave a quarter of the cores free: three at once on an M4, five or six with 16
  threads. With more the title comes late, and the script presses into the void.
- `compare_controls.py` belongs to every change of the controls, `levels.py` to changes of the renderer or the
  translation.

## Continuous integration

| Workflow | When | What |
|---|---|---|
| `build.yml` | code changes, pull requests | builds the program and `recomp` on Windows, Linux and macOS, starts the program with `--help` and runs `sound-check` and `pads-check`. A warning in our own code is an error there (`HT_WARNINGS_AS_ERRORS`); the toolkit's headers do not count |
| `check.yml` | every push, pull requests | `check.py` |

Neither sees the game, and nothing they make is kept or published.

## Environment

| Variable | What it does |
|---|---|
| `HT_HIDE_WINDOW=1` | goes through everything a window does without showing it |
| `HT_GPU_NO_BLOCKS=1` | decodes DXT textures before the upload, as on a card that cannot read them |
| `HT_GPU_RESOLVE_IN_PASS=1` | the pass that draws makes the picture of its samples |
| `HT_GPU_DEBUG=1` | SDL's checks and, where they are installed, Vulkan's validation layers; prints how long each shader took |
| `HT_GPU_FRESH=WORD` | changes every shader with Vulkan and on a Mac, so that a run meets them as on the very first start; take another word each time |
| `HT_GPU_SURFACES=DIR` | saves everything the game draws into, with each picture of `--shots` |
| `HT_GPU_BATCHES=FILE` | lists what the frame after such a picture draws and clears, with its textures and their first bytes, vertices, combiners, constants, blending, alpha test and stencil |
| `HT_GPU_FRAMES=25:120` | with `--shots`, saves 120 frames in a row from second 25 on, more such pairs after commas; with `HT_GPU_BATCHES` also the list of each |
| `HT_GPU_FULL_SHOTS=1` | pictures as large as they were drawn, not in the game's size |
| `HT_START_MAP=0x01000039` | a new game begins on that map ([levels.md](../game-notes/levels.md#the-maps)); one the game does not have prints the list |
| `HT_KEYS=60000:W+Space:1500,62000:mouse:200:-50` | holds keys for so many milliseconds, by SDL's names with `_` for a space or as `mouse-left` and `wheel-up`, and moves the mouse; `62000:point:320:240` puts it on that place of the game's 640 by 480 |
| `HT_OBJECT_KINDS=1` | writes the kinds of objects and their bits in saved games into the log when a new game begins, for `save_layout.py` |
| `HT_TEXTS=1` | writes each text the game asks for into the log, with its number |
| `HT_MOVES=1` | writes where the figure and the camera are in every frame into the log, for `pace.py` |
| `HT_MENUS=1` | writes every menu of the game into the log, with the class, the number and the place of each row, and the parts of the atlas |
| `HT_ACTIONS=1` | writes each action a figure asked for and got into the log, with its [number](../game-notes/controls.md#the-controller) |
| `HT_WINDOW_AT=2560,0` | where the window appears, for several games side by side |
| `HT_SLOW_FRAMES=25` | lists the frames above 25 ms and what they did |
| `HT_FRAME_TIMES=FILE` | when each frame came: `d` the renderer hands it over, `s` the window shows it, `f` new contents of a surface the game wrote itself, each with beginning, end and the number of vertical blanks |
| `HT_SOUND_WAV=FILE` | records the sound in the channels of the sound mode, before any muting; the toolkit's `RECOMP_AUDIO_WAV` records the stereo |
| `HT_HOME`, `HT_CLANG`, `HT_TRANSLATOR` | for `recomp` ([translating.md](../architecture/translating.md#when-a-stage-runs-again)) |

The toolkit has [its own](../../xboxrecomp/docs/runtime/environment-variables.md).
