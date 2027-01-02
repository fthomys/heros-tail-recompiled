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
| a commit | `check.py`: dashes, links, files of the game, the settings in `recomplauncher.json` |
| the runtime's C, on a Mac or Linux | `windows_check.py`: whether it still compiles for Windows, whose headers take names such as `near` and `far` |
| `recomp/` | `compare_stages.py`: our translator and the toolkit's stages have to write the same files for both discs, and unpack each image alike. It belongs to every change in `recomp/` and every update of the toolkit |
| what the translated instructions do | `lift_test.py`: scalar SSE, comparisons and every condition after them, run by the real processor and by translated code. The code is assembled by the tool, so it needs no disc. It belongs to every change in `recomp/lift.c` |
| the mixes of the sound stage | `build/release/bin/sound-check` (`tools/sound_check.c`), which every build runs |
| what the buttons of a controller do | `build/release/bin/pads-check` (`tools/pads_check.c`), which every build runs: presses each button of a controller that only SDL knows, moves thumbs on its touchpads, and asks which keys count meanwhile |
| what [Discord](discord.md) is told | `discord_test.py`: stands in for the Discord app, so nobody's profile changes |
| the [launcher](../launcher/testing.md) | `launcher_test.py usa` without its window; the window by a script; `remaster_test.py` its remaster; `portable_test.py` the folder [beside the program](../user/portable.md) |
| `recomplauncher.json` | `recomplauncher_test.py usa`: sets a disc up and plays it as [RecompLauncher](../launcher/recomplauncher.md#testing) does |
| the program and the translator without a disc | `translator.py FOLDER`, then `translator.py FOLDER --check PROGRAM`: compiles and loads a library of a few lines |

| To find something in the game | Tool |
|---|---|
| read machine code | `show_code.py europe 283EC0`, with `--refs` who uses an address |
| find a function in the other version | `find_same.py europe 0x283EC0` |
| find functions the analysis missed | `find_seeds.py` |
| list the classes, or the functions of one | `classes.py europe GUI_Menu --functions` |
| see what is translated | `coverage.py` |
| play every level for a moment | `levels.py usa`, with `--window` to watch, `--settings "--widescreen 1"` in 16:9 |
| play for an hour, in one level or through all of them in one run | `soak.py usa --tour 30 --minutes 55`: memory, late frames, silence, holes in the sound |
| compare keys and controller, figure by figure | `compare_controls.py usa` |
| measure the game's speed at several frame rates | `pace.py europe` |
| the same at a pole, in water, against a wall and at a water wheel | `compare_moves.py europe` |
| find objects that go too far or too fast above 60 | `compare_objects.py europe Swamp` |
| turn quickly with the keyboard, and count full circles | `key_turns.py europe` |
| turn the camera with the mouse beside rocks and walls, and see whether it gets round | `mouse_turns.py europe`, with `--touch` by a touchpad, with `--active --slow` for the option "Camera" at active |
| find where a level has something, such as poles | `places.py europe 0x01000039 Pole` |
| find what the game does by a fixed amount in every frame | `frame_steps.py` |
| see what is in a saved game, ours, the Xbox's or the PlayStation 2's | `saves.py FILE` |
| have a saved game with everything done, 100 % and all shop pads | `finished_save.py FROM.sav TO.sav`, from any other game of the same disc |
| compare the objects of every level on both discs, for saved games | `save_layout.py` |
| compare the [style](../architecture/runtime.md#the-style) Awakened with the original: picture, brightness, time a frame | `compare_styles.py europe 0x01000039`, with nothing else running |
| look at every level with a part of the style and without it | `compare_part.py light usa`: F10 takes it away in between, three levels in a line |
| look at the pictures in the archives | `textures.py europe 0x01000028 --sheet` |
| play every level with all four breaths, charging, jumping and gliding, for the [list of shaders](../architecture/renderer.md#the-list) | `shader_runs.py europe`, a quarter of an hour, then `shader_list.py build/runs/shaders` |
| see what the [list of shaders](../architecture/renderer.md#the-list) lacks after `levels.py`, and add it | `shader_list.py --check build/runs/levels`, then without `--check` |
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
| `build.yml` | code changes, pull requests | builds the program and `recomp` on Windows, Linux and macOS, starts the program with `--help` and runs `sound-check`, `pads-check` and `portable_test.py`, and on Windows and Linux `lift_test.py`. A warning in our own code is an error there (`HT_WARNINGS_AS_ERRORS`); the toolkit's headers do not count |
| `check.yml` | every push, pull requests | `check.py` |
| `defender.yml` | by hand | what Microsoft Defender says about the Windows files of a release ([more](packages.md#virus-scanners)) |

None of them sees the game.

## Environment

| Variable | What it does |
|---|---|
| `HT_HIDE_WINDOW=1` | goes through everything a window does without showing it |
| `HT_GPU_NO_BLOCKS=1` | decodes DXT textures before the upload, as on a card that cannot read them |
| `HT_GPU_PASSES=list` | writes the [passes](../architecture/renderer.md#passes) of every 60th frame into the log, with what is loaded and stored. `plain` sends everything as it came and keeps all of it, to compare pictures |
| `HT_GPU_DEBUG=1` | SDL's checks and, where they are installed, Vulkan's validation layers; prints how long each shader took. With `SDL_ASSERT=ignore` it goes on after each fault and says it: "Missing fragment sampler binding" is a picture that a shader has and nobody gave it, which a Mac draws all the same and AMD's driver on Linux crashes on |
| `HT_GPU_FRESH=WORD` | changes every shader with Vulkan and on a Mac, so that a run meets them as on the very first start; take another word each time |
| `HT_GPU_SURFACES=DIR` | saves everything the game draws into, with each picture of `--shots` |
| `HT_GPU_BATCHES=FILE` | lists what the frame after such a picture draws and clears, with its textures and their first bytes, vertices, combiners, constants, blending, alpha test and stencil |
| `HT_GPU_FRAMES=25:120` | with `--shots`, saves 120 frames in a row from second 25 on, more such pairs after commas; with `HT_GPU_BATCHES` also the list of each |
| `HT_GPU_FULL_SHOTS=1` | pictures as large as they were drawn, not in the game's size |
| `HT_SHAPE=32:9` | the shape of the picture without a window, with `--widescreen 1`. Pictures are in the game's 640x480 and look squeezed |
| `HT_START_MAP=0x01000039` | a new game begins on that map ([levels.md](../game-notes/levels.md#the-maps)); one the game does not have prints the list |
| `HT_GO=60000:0x01000039,90000:0x0100005B:0x0500000C` | goes [to those maps](../game-notes/levels.md#from-one-to-another) after so many milliseconds, out of a game that runs |
| `HT_KEYS=60000:W+Space:1500,62000:mouse:200:-50` | holds keys for so many milliseconds, by SDL's names with `_` for a space or as `mouse-left` and `wheel-up`, and moves the mouse; `62000:point:320:240` puts it on that place of the game's 640 by 480, and `62000:touch:100:-50` is a thumb on a [touchpad](running.md#controller) that turns the camera that goes so many thousandths of it, `touch-aim` on one that is a D-pad and only aims |
| `HT_OBJECT_KINDS=1` | writes the kinds of objects and their bits in saved games into the log when a new game begins, with their classes, for `save_layout.py` and `places.py` |
| `HT_TEXTS=1` | writes each text the game asks for into the log, with its number |
| `HT_STICK=31000:0:0,31025:0:1,32500:0:1,32540:0:0` | moves the left stick in place of a controller: where it is after so many milliseconds, right and up are 1, and on a straight way in between, as a real one springs back. With `HT_STICK_RIGHT=1` it is the right one |
| `HT_MOVES=1` | writes where the figure and the camera are in every frame into the log, for `pace.py`, with the figure's [state, its speed and the stick](../game-notes/controls.md#where-the-stick-was) and the turn the mouse asked for in radians, for `mouse_turns.py` |
| `HT_FIGURE=1` | writes the figure's place, [state](../game-notes/controls.md#states) and speed in every frame, whatever camera there is |
| `HT_LIGHTS=1` | writes each [light](../game-notes/graphics.md#lights) of the game into the log when it appears, and every 60 frames those of what [glows](../architecture/renderer.md#what-glows). Also how long the [corners](../architecture/renderer.md#corners-and-the-colour-around-them) of a level took |
| `HT_LIGHT_ALONE=1` | draws the land without its textures, so that only its light is seen; with `style-light` or `style-sun` on |
| `HT_GRASS=20000:0,21000:2` | changes how much [grass](../architecture/renderer.md#grass) there is after so many milliseconds, to compare and measure in one run; with `style-grass` on |
| `HT_WATER=20000:0,21000:2` | the same for the [water](../architecture/renderer.md#water): 0 is that of the game; with `style-water` on |
| `HT_SLOWER=4` | with `--measure`, also from the launcher: takes this computer for one that is four times slower, or faster below 1. `HT_SLOWER=2:7` is one whose processor needs 7 ms for each frame besides |
| `HT_OBJECTS=1` | writes the class, place and angles of each object near the figure into the log whenever they change, and each effect that starts with the place in the code, for `compare_objects.py` |
| `HT_PEEK=Dynamo:0x418:0x498>0x28` | with `HT_OBJECTS=1`, writes what is at those places of each object of a class into the log in every frame, as a float and as it is. `>` goes on at the pointer there |
| `HT_POKE=33000:Dynamo:0x43C:0.05:5000,40000:Vase:item+0xCC:+4` | with `HT_OBJECTS=1`, writes into every object of a class near the figure: for so many milliseconds in every frame, or once for each without them. `item+` is the thing it moves, `+4` adds, `0x` is no float |
| `HT_PLACE=33000:239.3:-18.1:482.1,...` | puts the figure there after so many milliseconds, with a fourth number facing that way. Far away the land comes only then, so do it twice, a second apart |
| `HT_SKIP=1` | every film and scene is [skipped](../architecture/runtime.md#skipping) by itself |
| `HT_LEARNED=0x1C0F1` | what the figure has [learned](../game-notes/controls.md#what-the-buttons-do), here everything |
| `HT_GEMS=9000` | so many gems, to buy something |
| `HT_EXTRAS=1` | everything under Extras is unlocked |
| `HT_PADS=1` | every shop pad counts as stepped on once the shop opens, for a teleport pass |
| `HT_MENUS=1` | writes every menu of the game into the log, with the class, the number and the place of each row, and the parts of the atlas, the shop and the extras |
| `HT_ACTIONS=1` | writes each action a figure asked for and got into the log, with its [number](../game-notes/controls.md#the-controller) |
| `HT_DISCORD=PIPE` | a stand-in for the Discord app. Without it and without a window the game never looks for Discord |
| `HT_WINDOW_AT=2560,0` | where the window appears, for several games side by side |
| `HT_SLOW_FRAMES=25` | lists the frames above 25 ms and what they did, and those that lack something whose shaders are not made yet |
| `HT_FRAME_TIMES=FILE` | when each frame came: `d` the renderer hands it over, `s` the window shows it, `f` new contents of a surface the game wrote itself, each with beginning, end and the number of vertical blanks |
| `HT_SOUND_WAV=FILE` | records the sound in the channels of the sound mode, before any muting; the toolkit's `RECOMP_AUDIO_WAV` records the stereo |
| `HT_HOME` | another folder with `work/` and `gen/`, for `recomp`, `run.py` and `pace.py`: tests of a translation while someone plays |
| `HT_CLANG`, `HT_TRANSLATOR` | for `recomp` ([translating.md](../architecture/translating.md#when-a-stage-runs-again)) |

The toolkit has [its own](../../xboxrecomp/docs/runtime/environment-variables.md).
