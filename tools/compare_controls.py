"""Play the same acts by keys and by the controller, and say what the figure was told in one run and not in the other.

    python tools/compare_controls.py usa             Spyro, Blink, Sgt. Byrd, Sparx, the ball and the gun
    python tools/compare_controls.py europe byrd     only that one

Two games run for each. HT_ACTIONS writes down the actions a figure asks for by number
(docs/game-notes/controls.md); the ball and the look through a figure's eyes have none, so controls.png in
build/runs/controls/<version>/ has the pictures of each pair below one another.
"""

import argparse
import concurrent.futures
import re
import shutil
import sys
import threading
from collections import Counter

from program import VERSIONS
from run import ROOT, read_bmp, start, write_png

FOLDER = ROOT / "build" / "runs" / "controls"
# When the title's menu is there, without the intro and with a second to spare
MENU = {"europe": 5, "usa": 5}
# From there into the level, with the page that explains a minigame
TO_LEVEL = {"europe": 35, "usa": 27}
SECONDS = 15
MAPS = {"spyro": "0x0100003A", "blink": "0x010000D3", "byrd": "0x01000093", "sparx": "0x01000094",
        "ball": "0x0100005B:0x0500000B", "gun": "0x01000092"}
ACTS = [("walk", 0, 1200), ("jump", 2000, 1500), ("fire", 2600, 700), ("fire", 4500, 900), ("walk", 6000, 900),
        ("charge", 6000, 900), ("aim", 8000, 1500), ("special", 10200, 900), ("use", 11700, 900), ("jump", 13000, 1200)]
KEYS = {"walk": "W", "jump": "Space", "fire": "mouse-left", "charge": "Left_Shift", "aim": "mouse-right",
        "special": "F", "use": "E", "start": "Return", "a": "Return"}
PAD = {"walk": "lup", "jump": "a", "fire": "x", "charge": "b", "aim": "lt", "special": "rt", "use": "y",
       "start": "start", "a": "a"}
OTHER = {"byrd": {"fire": "rt", "charge": "x", "special": "lt"}, "sparx": {"fire": "a", "aim": "x", "charge": "rt", "special": "y"}}


def script(version, who, names):
    menu = MENU[version]
    steps = [("start", (menu + 1) * 1000, 120)] + [("a", t * 1000, 120) for t in range(menu + 5, menu + TO_LEVEL[version] - 3, 2)]
    steps += [(act, (menu + TO_LEVEL[version]) * 1000 + at, hold) for act, at, hold in ACTS]
    return ",".join(f"{at}:{names[act]}:{hold}" for act, at, hold in steps)


def play(version, who, by):
    folder = FOLDER / version / f"{who}-{by}"
    if folder.exists():
        shutil.rmtree(folder)
    (folder / "user").mkdir(parents=True)
    env = {"HT_START_MAP": MAPS[who], "HT_ACTIONS": 1}
    if by == "keys":
        env["HT_KEYS"] = script(version, who, KEYS)
    else:
        env["RECOMP_PAD_SCRIPT"] = script(version, who, PAD | OTHER.get(who, {}))
    process = start(version, folder, ["--skip-intro", "1"], env)
    timer = threading.Timer(MENU[version] + TO_LEVEL[version] + SECONDS, process.kill)
    timer.start()
    log = process.stdout.read()
    timer.cancel()
    (folder / "run.log").write_text(log, encoding="utf-8")
    told = Counter(re.findall(r"^\[ACT\] (\w+: action \d \w+)", log, re.M))
    return told, [read_bmp(p)[1] for p in sorted(folder.glob("shot-*.bmp"))[-SECONDS - 1:-1]]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", choices=VERSIONS)
    parser.add_argument("figures", nargs="*", metavar="figure", help=", ".join(MAPS))
    parser.add_argument("--jobs", type=int, default=6, help="games at once, two cores each")
    args = parser.parse_args()
    if set(args.figures) - set(MAPS):
        parser.error("figures: " + ", ".join(MAPS))

    figures = args.figures or list(MAPS)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        runs = {(who, by): pool.submit(play, args.version, who, by) for who in figures for by in ("keys", "pad")}
    lines, differ = [], 0
    for who in figures:
        (keys, first), (pad, second) = (runs[who, by].result() for by in ("keys", "pad"))
        only = [f"{what} only by {by}" for by, a, b in (("keys", keys, pad), ("controller", pad, keys)) for what in a if what not in b]
        differ += bool(only)
        print(f"{who:6} {len(keys | pad)} kinds of answers, {'; '.join(only) or 'the same'}")
        for row in (first, second):
            small = [[b"".join(line[x:x + 3] for x in range(0, len(line) - 2, 9)) for line in picture[::3]] for picture in row]
            lines += [b"".join(s[y] for s in small) for y in range(min(map(len, small), default=0))]
    wide = max(map(len, lines), default=0)
    if wide:
        path = FOLDER / args.version / "controls.png"
        write_png(path, wide // 3, [line.ljust(wide, b"\0") for line in lines])
        print(path.relative_to(ROOT))
    return 1 if differ else 0


if __name__ == "__main__":
    sys.exit(main())
