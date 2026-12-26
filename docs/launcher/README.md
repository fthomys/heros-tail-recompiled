# Launcher

It takes the image of the player's disc, has it prepared on their computer and
starts the game. So far it works without a window, from a terminal or a script.
What the window is going to be is in the [roadmap](../roadmap.md#5-launcher-and-packages).

| Step | Command |
|---|---|
| Set up | `heros-tail-recompiled --prepare --game=IMAGE` |
| Play | `heros-tail-recompiled --play` |

| In the program | Made on the player's computer |
|---|---|
| the runtime, nothing of the game | `work/<version>/`, the unpacked disc |
| | `gen/<version>/`, the translated code and the game library |

Both are in the user folder ([running.md](../development/running.md)), unless `--home DIR`
names another place. The disc image is not needed any more afterwards.

| File in `runtime/launcher/` | Does |
|---|---|
| `work.c` | what the launcher does, without how it looks: which discs are ready, `recomp prepare` and the game as programs of their own, their output, how they ended |
| `launcher.c` | the two commands |

## Setting up

`--prepare` runs `recomp prepare` with `--watch`
([translating.md](../architecture/translating.md#lines-of-recomp-prepare)) and prints a line
`progress 0.412 Translating the game` whenever something changes.

- The translator lies in `translator/bin` beside the program, in a Mac app's `Resources`, or
  beside the program in the checkout it was built in.
- When the launcher ends or cancels, the translator ends with everything it started. What was
  finished is kept, so that the next time goes on from there.
- `prepared.txt` in the user folder says that a disc is ready. It names our commit and the disc,
  goes away before the work starts and comes back when all of it is done.
- Without `--game` the disc that is unpacked is used. When `prepared.txt` is of this commit, that
  is over at once.
- A file that is no disc of ours ends it with `wrong-input game` and the reason.

## Playing

`--play` starts the game in a process of its own, so that a crash cannot take the launcher along,
and ends with its exit code. Options of the game are handed on. With several discs it is the
one played last (`disc` in `settings.ini`).

| Exit code | Means |
|---|---|
| 3 | the library does not fit this version. The launcher makes it again by itself and then starts the game; if it still does not fit, this is the end |
| 4 | no disc is ready |

## The log

`heros-tail-recompiled.log` in the user folder, and the one of the start before as
`heros-tail-recompiled-previous.log`. Every line has the time, its level and who wrote it:

| Who | What |
|---|---|
| `launcher` | the build, the system, the folders, which discs are ready, what it started and how that ended |
| `prepare` | which translator and compiler, the free space, each step and how long it took, errors |
| `game` | what the game prints |

`--log-level N` says what is kept. A change counts at once, also while the game runs:

| Level | What it adds |
|---|---|
| 5 Error | crashes, missing code. The version and the system are always there |
| 4 Warn | what did not work while the game went on |
| 3 Info, the default | the folders and discs, what was started, the settings, and Debug until the game turns its picture on |
| 2 Debug | how the console is set up, the files the game opens, the GPU's summary |
| 1 Trace | every call of the kernel and every draw list |

The toolkit prints without levels. `runtime/log.c` has a table of texts that decides, and a line
nobody knows counts as Info. After a crash everything is kept.

`tools/launcher_test.py` tries all of this with a disc.
