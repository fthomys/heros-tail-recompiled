"""Check that the game keeps its speed at higher frame rates.

    python tools/pace.py europe                     at 60 frames a second, then at 120, 144 and without a limit
    python tools/pace.py usa --hz 0 60 240          0 is the disc's own rate

At each rate Spyro jumps, jumps and glides, walks and charges, then the camera is turned, each by the same presses. A
number that changes with the rate shows what goes by the frame and not by its length
(docs/game-notes/program.md#the-length-of-a-frame).
"""

import argparse
import concurrent.futures
import math
import re
import shutil
import threading

from program import VERSIONS
from run import ROOT, start

FOLDER = ROOT / "build" / "runs" / "pace"
# Seconds until he stands in the quiet cave of Dragon Shores
READY = 31
# A short press would tell how fast the game answers: he rises for as long as the button is down. Straight back he would
# turn to either side, so he walks at an angle. Charging he ends at a wall, somewhere else each time: it comes last.
ACTS = {"jump": [("a", 0, 900)], "glide": [("a", 3000, 300), ("a", 3450, 1800)], "walk": [("ldown+lright", 8000, 1600)],
        "camera": [("rright", 11500, 1200)], "charge": [("ldown", 15000, 700), ("ldown+b", 15700, 1500)]}
END = 20
# Presses that lead there from the title
STEPS_BEFORE = 20
PRESS = re.compile(r"PAD: t=\d+ ms step (\d+) ")
MOVE = re.compile(r"\[MOVE\] (\S+) figure (\S+) (\S+) (\S+) camera (\S+) (\S+) (\S+) played (\S+) length (\S+)")


def play(version, rate):
    folder = FOLDER / f"{version}-{rate}"
    shutil.rmtree(folder, ignore_errors=True)
    (folder / "user").mkdir(parents=True)
    presses = ["4000:start", "5000:start"] + [f"{t}000:a" for t in range(7, 5 + STEPS_BEFORE)]
    presses += [f"{READY * 1000 + at}:{button}:{hold}" for act in ACTS.values() for button, at, hold in act]
    process = start(version, folder, ["--skip-intro", "1", "--frame-rate", str(rate)], shots=False, env={
        "HT_START_MAP": "0x0100003A", "HT_MOVES": 1, "RECOMP_PAD_SCRIPT": ",".join(presses)})
    timer = threading.Timer(READY + END + 2, process.kill)
    timer.start()
    log = process.stdout.read()
    timer.cancel()
    (folder / "run.log").write_text(log, encoding="utf-8")
    return acts(log)


def acts(log):
    """The frames of each act, from its first press to the next one's, and all of them."""
    frames, begins = [], {}
    first = STEPS_BEFORE
    steps = {}
    for name, act in ACTS.items():
        steps[first] = name
        first += len(act)
    for line in log.splitlines():
        if move := MOVE.search(line):
            frames.append(tuple(map(float, move.groups())))
        elif (press := PRESS.search(line)) and int(press[1]) in steps:
            begins[steps[int(press[1])]] = len(frames)
    ends = [*begins.values()][1:] + [len(frames)]
    return {name: frames[begin:end] for (name, begin), end in zip(begins.items(), ends)}, frames


def way(frames):
    return sum(math.dist(a[1:4:2], b[1:4:2]) for a, b in zip(frames, frames[1:]))


def between(frames, begin, end):
    return [f for f in frames if begin <= (f[0] - frames[0][0]) / 1000 <= end]


def seconds(frames):
    return (frames[-1][0] - frames[0][0]) / 1000


def flight(frames):
    """How high, and how long off the ground."""
    ground = frames[0][2]
    air = [f for f in frames if f[2] > ground + 0.1]
    return max(f[2] for f in frames) - ground, seconds(air) if air else 0


def fastest(frames, span=0.4):
    """The highest speed over the ground that he kept for this many seconds."""
    best = 0
    for i, first in enumerate(frames):
        last = next((k for k in range(i, len(frames)) if frames[k][0] - first[0] >= span * 1000), None)
        if last is None:
            break
        best = max(best, way(frames[i:last + 1]) / seconds(frames[i:last + 1]))
    return best


def turned(frames):
    angles = [math.atan2(f[1] - f[4], f[3] - f[6]) for f in frames]
    return math.degrees(sum((b - a + math.pi) % (2 * math.pi) - math.pi for a, b in zip(angles, angles[1:])))


def describe(act, frames):
    """He can run into something that ends an act or keeps the camera from turning: a dash stands for what is missing."""
    def number(name, begin, end, form, of):
        part = between(act.get(name) or [], begin, end) if act.get(name) else []
        return f"{of(part):{form}}" if len(part) > 5 and seconds(part) > 0.5 * (end - begin) else "-".rjust(int(form.split(".")[0]))
    if not act.get("jump"):
        return f"did not get to the level, see {FOLDER.relative_to(ROOT)}"
    still = act["jump"]
    jump, glide = flight(act["jump"]), flight(act.get("glide") or act["jump"][:2])
    return (f"{len(still) / seconds(still):6.1f}  {sum(f[8] for f in still) / len(still):6.3f}  "
            f"{jump[0]:5.2f} {jump[1]:4.2f}s {glide[0]:5.2f} {glide[1]:4.2f}s  "
            f"{number('walk', 0.6, 1.8, '5.2f', fastest)}  {number('charge', 0.7, 2.2, '6.2f', fastest)}  "
            f"{number('camera', 0.1, 0.7, '6.1f', lambda part: turned(part) / seconds(part))}  "
            f"{(frames[-1][7] - frames[0][7]) / seconds(frames):.3f}")


def beside(frames, others):
    """How far the figure and the camera are on average from where they are at the same time at the first rate."""
    def at(of, ms):
        k = min(range(len(of)), key=lambda i: abs(of[i][0] - of[0][0] - ms))
        return of[k]
    end = int(min(of[-1][0] - of[0][0] for of in (frames, others)))
    pairs = [(at(frames, ms), at(others, ms)) for ms in range(0, end, 100)]
    return [sum(math.dist(a[i:i + 3], b[i:i + 3]) for a, b in pairs) / len(pairs) for i in (1, 4)]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", choices=VERSIONS)
    parser.add_argument("--hz", nargs="+", type=int, default=[60, 120, 144, 1000])
    parser.add_argument("--jobs", type=int, default=3, help="games at once, two cores each")
    args = parser.parse_args()
    print("  rate  frames  length  jump        glide         walk  charge  camera  clock")
    played = []
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for rate, (act, frames) in zip(args.hz, pool.map(lambda hz: play(args.version, hz), args.hz)):
            print(f"{rate:6}  {describe(act, frames)}")
            played.append((rate, act))
    first, acts_there = played[0]
    print(f"figure and camera, on average so far from where they are at {first} at the same time:")
    for rate, act in played[1:]:
        both = [(name, *beside(act[name], acts_there[name])) for name in ACTS if len(act.get(name) or []) > 5 < len(acts_there.get(name) or [])]
        print(f"{rate:6}  " + "  ".join(f"{name} {figure:.2f} {camera:.2f}" for name, figure, camera in both))


if __name__ == "__main__":
    main()
