"""Turn the camera with the mouse beside rocks and walls, and measure how much of the turn it makes.

    python tools/mouse_turns.py europe               once round to each side at six places of Dragon Village, at 60 frames a second
    python tools/mouse_turns.py usa --hz 60 144      at other rates
    python tools/mouse_turns.py europe --stick       with the right stick instead: what the original does
    python tools/mouse_turns.py europe --touch       with a thumb on a touchpad instead, and the mouse switched off
    python tools/mouse_turns.py europe --active --slow     with the option "Camera" at active, and at a third of the speed
    python tools/mouse_turns.py europe --places 2    only the first two places, in 80 seconds

With the mouse the camera has to get all the way round and stand still when the mouse does. The original stops it where something is
in the way (docs/game-notes/controls.md#what-is-in-the-cameras-way), so with the stick it gets less far there than in the open.
"""

import argparse
import math
import re
import shutil
import threading

from program import VERSIONS
from run import ROOT, start

FOLDER = ROOT / "build" / "runs" / "mouse-turns"
MOVE = re.compile(r"\[MOVE\] (\S+) figure (\S+) \S+ (\S+) camera (\S+) (\S+) (\S+) .* turned (\S+)")
PLACES = {
    "in the open": (89.09, 3, -106.78), "beside a rock": (97.75, 1, -97.57), "beside a figure": (86.69, 2, -116.3),
    "before a cliff": (69.92, 2, -49.1), "in a corner": (112.65, -2, -6.9), "between chests": (109, -2, -13.16),
}
# Milliseconds until he can move in Dragon Village, for each place, until the first turn there, and from one turn to the next
READY, EACH, FALLS, NEXT = 52000, 12500, 2500, 5000
# So many counts of the mouse so often are 377 degrees. So many thousandths of the touchpad are the same
COUNTS, EVERY, TIMES = 14, 16, 188
LONG = EVERY * TIMES
ENOUGH, SHAKES = 0.95, 0.1


def play(version, rate, stick, touch, preset, active, counts, count):
    """The runs' frames: time, the figure's x and z, the camera's place, how far the mouse turned it."""
    folder = FOLDER / f"{version}-{rate}{'-stick' if stick else '-touch' if touch else ''}{'-active' if active else ''}"
    shutil.rmtree(folder, ignore_errors=True)
    (folder / "user").mkdir(parents=True)
    places, mouse, sticks = [], [], []
    for number, place in enumerate(list(PLACES.values())[:count]):
        there = READY + number * EACH
        # Far away the land comes only with him
        places += [":".join(map(str, (at, *place, 0.434))) for at in (there, there + 1000)]
        for turn, way in enumerate((1, -1)):
            begin = there + FALLS + turn * NEXT
            mouse += [f"{begin + EVERY * i}:{'touch' if touch else 'mouse'}:{way * counts}:0" for i in range(TIMES)]
            sticks += [f"{begin}:0:0", f"{begin + 20}:{way}:0", f"{begin + LONG}:{way}:0", f"{begin + LONG + 20}:0:0"]
    pad = ["4000:start", "5000:start"] + [f"{t}000:a" for t in range(7, 27)] + ["44000:b", "46000:b", "48000:b"]
    env = {"HT_START_MAP": "0x01000037", "HT_SKIP": 1, "HT_MOVES": 1, "HT_PLACE": ",".join(places), "RECOMP_PAD_SCRIPT": ",".join(pad)}
    env |= {"HT_STICK": ",".join(sticks), "HT_STICK_RIGHT": 1} if stick else {"HT_KEYS": ",".join(mouse)}
    process = start(version, folder, ["--skip-intro", "1", "--frame-rate", str(rate), "--active-camera", str(int(active)), "--mouse-camera", str(int(not touch))], env, preset, shots=False)
    timer = threading.Timer((READY + count * EACH) / 1000, process.kill)
    timer.start()
    log = process.stdout.read()
    timer.cancel()
    (folder / "run.log").write_text(log, encoding="utf-8")
    return [tuple(map(float, m.groups())) for m in MOVE.finditer(log)]


def angle(frame):
    _, x, z, camera_x, _, camera_z, _ = frame
    return math.atan2(x - camera_x, z - camera_z)


def turn(frames, begin):
    """Degrees the mouse asked for and the camera made, and how far the camera went to and fro in the second after it."""
    seen = [f for f in frames if begin <= f[0] < begin + LONG + 1000]
    made = [(b[6], (angle(a) - angle(b) + math.pi) % (2 * math.pi) - math.pi) for a, b in zip(seen, seen[1:])]
    rest = [f[3:6] for f in frames if begin + LONG + 700 <= f[0] < begin + LONG + 1700]
    to_and_fro = sum(math.dist(a, b) for a, b in zip(rest, rest[1:])) - math.dist(rest[0], rest[-1]) if rest else 0
    return math.degrees(abs(sum(asked for asked, _ in made))), math.degrees(abs(sum(got for _, got in made))), to_and_fro


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", choices=VERSIONS)
    parser.add_argument("--hz", nargs="+", type=int, default=[60])
    parser.add_argument("--stick", action="store_true", help="the right stick of a controller in place of the mouse")
    parser.add_argument("--touch", action="store_true", help="a thumb on a touchpad in place of the mouse")
    parser.add_argument("--active", action="store_true", help='the option "Camera" at active')
    parser.add_argument("--slow", action="store_true", help="a third of the speed")
    parser.add_argument("--places", type=int, default=len(PLACES), help="only the first so many")
    parser.add_argument("--preset", default="release", help="which build of the program")
    args = parser.parse_args()
    bad = 0
    for rate in args.hz:
        frames = play(args.version, rate, args.stick, args.touch, args.preset, args.active, COUNTS // 3 if args.slow else COUNTS, args.places)
        if not frames:
            raise SystemExit("he could not be moved: the title came too late for the script, try again")
        for number, name in enumerate(list(PLACES)[:args.places]):
            for side, way in enumerate(("right", "left")):
                asked, made, to_and_fro = turn(frames, READY + number * EACH + FALLS + side * NEXT)
                wrong = not args.stick and (made < ENOUGH * asked or to_and_fro > SHAKES)
                bad += wrong
                print(f"{rate:4} Hz, {name:15} {way:5}: " + ("" if args.stick else f"asked {asked:4.0f} degrees, ")
                      + f"made {made:4.0f}, then to and fro by {to_and_fro:.2f}{', WRONG' if wrong else ''}", flush=True)
    return bool(bad)


if __name__ == "__main__":
    raise SystemExit(main())
