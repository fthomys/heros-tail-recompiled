# Testing

`tools/launcher_test.py europe` tries the launcher without its window, with the disc in `work/`: wrong files, setting up,
being killed on the way, playing, a library that does not fit any more. `tools/remaster_test.py` tries the
[remaster](remaster.md#testing).

The window follows a script, hidden and with a user folder of its own:

```
HT_HIDE_WINDOW=1 HT_LAUNCHER_SCRIPT=script.txt build/release/bin/heros-tail-recompiled --home . --user-dir build/runs/launcher
```

Nothing moves by itself then, so that two pictures of the same page are the same.

| Step | Does |
|---|---|
| `until main` | waits for a page: `main`, `discs`, `saves`, `settings`, `textures`, `tools`; for `fault`, `ready` (a disc is, and nothing is being translated), `rested` (the remaster has nothing left to do) or `game` while it runs |
| `wait 300` | waits for so many milliseconds |
| `choose DISCS` | chooses an entry, by the name of its text in `texts.h` or by what it says |
| `point 960 540`, `click 960 540` | the pointer, in design pixels |
| `key Down` | a key, by SDL's name |
| `pad a` | a button of a controller that only SDL knows, by SDL's name; `pad none` only connects it |
| `answer FILE` | what the file dialog answers from now on, without opening |
| `shot FILE.bmp` | saves the next picture |
| `motion` | lets everything move from now on |
| `quit` | ends the launcher |
