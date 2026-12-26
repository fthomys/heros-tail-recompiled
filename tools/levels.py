"""Start the game on every level and report which ones load, draw and keep running.

    python tools/levels.py usa                       every level of the list, five at a time
    python tools/levels.py europe usa                both discs
    python tools/levels.py usa --only Realm2 Boss    the ones with one of these words in their name
    python tools/levels.py usa --window              in windows side by side, --at 2560,0 on another screen
    python tools/levels.py --names                   print the levels

The levels are those of docs/game-notes/levels.md. Each game gets a user folder of its own and is steered by a
script: through the menus, then forward, jump, turn. What happens in build/runs/levels/<version>/<number>/ is a
log and a picture a second; levels.png there has the last pictures of all of them.
"""

import argparse
import concurrent.futures
import queue
import re
import shutil
import sys
import threading
from pathlib import Path

from program import VERSIONS
from run import ROOT, convert_pictures, read_bmp, start, write_png

NOTES = ROOT / "docs" / "game-notes" / "levels.md"
FOLDER = ROOT / "build" / "runs" / "levels"
# When the title's menu is there, without the intro and with a second to spare
MENU = {"europe": 5, "usa": 5}
# From there to the level: the menu, two saves, loading
TO_LEVEL = 22
# The USB driver's, which does nothing here
KNOWN = re.compile(r"untranslated `(cli|sti)`")
FAULT = re.compile(r"\[(CRASH|ICALL|STUB|WATCHDOG|UNIMPL)\]|not supported|not found in dispatch|arena exhausted")


def levels():
    """Hash and name of each level in the table of the notes."""
    row = re.compile(r"\| (\d+) \| `(0x[0-9A-F]{8}(?::0x[0-9A-F]{8})?)` \| (.+?) \|")
    return [(int(n), code, name) for n, code, name in row.findall(NOTES.read_text(encoding="utf-8"))]


def presses(version, seconds):
    menu = MENU[version]
    # START does nothing in the menu, and with several games at once the title can come late
    script = [f"{t}000:start" for t in range(menu - 3, menu + 12)]
    script += [f"{menu * 1000 + 2500 + 1000 * i}:a" for i in range(18)]
    for t in range(menu + TO_LEVEL, seconds, 6):
        script += [f"{t}000:lup:2500", f"{t + 1}500:a", f"{t + 3}000:lright:700", f"{t + 4}000:b", f"{t + 5}000:lup:900"]
    return ",".join(script)


def play(version, number, code, args, place):
    folder = FOLDER / version / f"{number:02}"
    if folder.exists():
        shutil.rmtree(folder)
    (folder / "user").mkdir(parents=True)
    seconds = MENU[version] + TO_LEVEL + args.seconds
    env = {"HT_START_MAP": code, "RECOMP_PAD_SCRIPT": presses(version, seconds)}
    options = ["--mute", "--skip-intro", "1"]
    if args.window:
        x, y = (int(n) for n in args.at.split(","))
        env |= {"HT_WINDOW_AT": f"{x + place % 3 * 800},{y + place // 3 * 640}", "SDL_WINDOW_ACTIVATE_WHEN_SHOWN": "0"}
        options += ["--window-size", "1"]
    process = start(version, folder, options, env, hidden=not args.window)
    timer = threading.Timer(seconds, process.kill)
    timer.start()
    log = process.stdout.read()
    code = process.wait()
    ended = not timer.is_alive()
    timer.cancel()
    (folder / "run.log").write_text(log, encoding="utf-8")
    faults = sorted({line.strip()[:110] for line in log.splitlines() if FAULT.search(line) and not KNOWN.search(line)})
    pictures = sorted(folder.glob("shot-*.bmp"))[:-1]
    late = [read_bmp(p) for p in pictures[-args.seconds:]]
    seen = [len({row[i:i + 3] for row in rows[::8] for i in range(0, len(row), 24)}) for _, rows in late]
    said = []
    if "[MAP] a new game begins" not in log:
        said.append("the menu was not passed")
    if not ended:
        said.append(f"ended by itself, {code & 0xffffffff:#x}")
    if not seen or max(seen) < 200:
        said.append("nothing to see")
    elif max(seen[-8:]) < 200:     # a little black is Spyro dying and starting over
        said.append("empty at the end")
    if len({b"".join(rows) for _, rows in late[-5:]}) == 1:
        said.append("the picture stands still")
    convert_pictures(folder)
    return said + faults, late[len(late) // 2::max(1, len(late) // 4)][:2]


def overview(path, rows_of):
    """Two pictures of each level at a third of their size, four levels in a line."""
    lines = []
    for at in range(0, len(rows_of), 4):
        cells = [p for level in rows_of[at:at + 4] for p in level]
        small = [[b"".join(row[x:x + 3] for x in range(0, 3 * width, 9)) for row in rows[::3]] for width, rows in cells]
        height = max((len(s) for s in small), default=0)
        lines += [b"".join(s[y] if y < len(s) else b"" for s in small) for y in range(height)]
    wide = max(map(len, lines), default=0)
    if wide:
        write_png(path, wide // 3, [line.ljust(wide, b"\0") for line in lines])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("versions", nargs="*", choices=[*VERSIONS, []])
    parser.add_argument("--only", nargs="+", default=[], metavar="WORD")
    parser.add_argument("--seconds", type=int, default=20, help="how long to play each level")
    parser.add_argument("--jobs", type=int, default=5, help="games at once, two cores each")
    parser.add_argument("--window", action="store_true")
    parser.add_argument("--at", default="0,30", help="the upper left corner of the first window")
    parser.add_argument("--names", action="store_true")
    args = parser.parse_args()

    chosen = [l for l in levels() if not args.only or any(w.lower() in l[2].lower() for w in args.only)]
    if args.names or not args.versions:
        print("\n".join(f"{n:3} {code:21} {name}" for n, code, name in chosen))
        return 0
    places = queue.Queue()
    for place in range(args.jobs):
        places.put(place)

    def one(job):
        version, (number, code, name) = job
        place = places.get()
        try:
            said, pictures = play(version, number, code, args, place)
        finally:
            places.put(place)
        print(f"{version:6} {number:3} {name:38} {'good' if not said else '; '.join(said)}", flush=True)
        return version, pictures, bool(said)

    jobs = [(v, level) for v in args.versions for level in chosen]
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        done = list(pool.map(one, jobs))
    for version in args.versions:
        overview(FOLDER / version / "levels.png", [p for v, p, _ in done if v == version])
    bad = sum(b for _, _, b in done)
    print(f"{len(done) - bad} of {len(done)} good, pictures in {FOLDER.relative_to(ROOT)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
