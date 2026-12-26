# Launcher

Started without `--game`, the program opens its launcher. It takes the image of the player's disc, has it translated on
their computer and starts the game. `make launcher` builds and opens it in a checkout, with the discs that are translated
there.

| In the program | Made on the player's computer |
|---|---|
| the launcher with its pictures and its font, the runtime | `work/<version>/`, the unpacked disc |
| nothing of the game | `gen/<version>/`, the translated code and the game library |

Both are in the user folder ([running.md](../development/running.md)), unless `--home DIR`
names another place. The disc image is not needed any more afterwards.

| Page | What |
|---|---|
| [window.md](window.md) | what the window shows, and which file draws it |
| [valley.md](valley.md) | the valley behind the menus: its light, how it comes back to life, how its pictures are made |
| [remaster.md](remaster.md) | the texture pack made from the player's disc |
| [testing.md](testing.md) | driving the window from a script |

Everything works without the window too:

| Step | Command |
|---|---|
| Set up | `heros-tail-recompiled --prepare --game=IMAGE` |
| Play | `heros-tail-recompiled --play` |

`runtime/launcher/work.c` does the work for both: which discs are ready, `recomp prepare` and the game as programs of
their own, their output, how they ended. `commands.c` has the two commands.

## Any number of discs

The launcher never expects a certain disc. It shows those somebody has, and nothing hints at others. What it knows of
each version is a row in `discs.c`: a name, a line about it and the colours of the gate. A version of the game that is
not in `config/` is told apart from another game by the title ID in its `default.xbe`; the launcher then shows when it was
built, its region and its hash, and leads to a report with that on GitHub.

## Setting up

`recomp prepare` runs with `--watch` ([translating.md](../architecture/translating.md#lines-of-recomp-prepare)), and the
launcher follows its lines. `--prepare` prints a line `progress 0.412 Translating the game` whenever something changes.

- The translator lies in `translator/bin` beside the program, in a Mac app's `Resources`, or
  beside the program in the checkout it was built in.
- When the launcher ends or cancels, the translator ends with everything it started. What was
  finished is kept, so that the next time goes on from there.
- `prepared.txt` in the user folder says that `--prepare` made a disc ready. It names our commit and the disc,
  goes away before the work starts and comes back when all of it is done.
- Without `--game`, `--prepare` takes the disc that is unpacked. When `prepared.txt` is of this commit, that
  is over at once.
- A file that is no disc of ours ends `--prepare` with `wrong-input game` and the reason.

## Playing

The game is started in a process of its own, so that a crash cannot take the launcher along. The window goes away
meanwhile, gives the graphics card's memory back, and comes back afterwards. With several discs it is the one played last
(`disc` in `settings.ini`). `--play` hands options of the game on and ends with its exit code.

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

