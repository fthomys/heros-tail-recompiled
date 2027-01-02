# Testing

`tools/launcher_test.py europe` tries the launcher without its window, with the disc in `work/`: wrong files, setting up,
being killed on the way, playing, a library that does not fit any more. `tools/remaster_test.py` tries the
[remaster](remaster.md#testing), `tools/update_test.py` the [updates](updates.md),
`tools/portable_test.py` the switch [Portable](window.md#portable), between two drives as well. The CI runs the last two on every system.

The window follows a script, hidden and with a user folder of its own:

```
HT_HIDE_WINDOW=1 HT_LAUNCHER_SCRIPT=script.txt build/release/bin/heros-tail-recompiled --home . --user-dir build/runs/launcher
```

`SDL_AUDIO_DRIVER=disk` with `SDL_AUDIO_DISK_OUTPUT_FILE=FILE` writes what it sounds like into a file, 16 bits, stereo; without
them it is silent while hidden. A game started from there would write into the same file.

Nothing moves by itself then, so that two pictures of the same page are the same.

| Step | Does |
|---|---|
| `until main` | waits for a page: `main`, `discs`, `saves`, `settings`, `textures`, `tools`; for `fault`, `ready` (a disc is, and nothing is being translated), `rested` (the remaster has nothing left to do), `measuring` and `measured` (the computer is, or is not), `looked` (GitHub has answered), `update` (the box about a newer version), `portable` (the one about the user folder), `stopped` (an update failed) or `game` while it runs |
| `wait 300` | waits for so many milliseconds |
| `choose DISCS` | chooses an entry, by the name of its text in `texts.h` or by what it says |
| `point 960 540`, `click 960 540` | the pointer, in design pixels |
| `hold 1640 59` | the button goes down there, or stays down as the pointer moves there; `click` lets it go |
| `key Down` | a key, by SDL's name |
| `pad a` | a button of a controller that only SDL knows, by SDL's name; `pad none` only connects it |
| `hold-pad dpdown` | one that stays down, until `pad` presses it |
| `stick 0.5 0` | its left stick stays tilted like this, 1 is all the way to the right or down; `stick 0 0` lets it go |
| `answer FILE` | what the file dialog answers from now on, without opening |
| `shot FILE.bmp` | saves the next picture |
| `valley 12.5 0` | from now on only the valley without anything in front, with the life this far from the gate: 0 is withered, 40 awake. With 1 as the second number it is dark and out of focus, as behind a page |
| `motion` | lets everything move from now on |
| `measures` | a new player's computer is measured from now on, as without a script |
| `quit` | ends the launcher |
