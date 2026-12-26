"""Find what the game does by a fixed amount in every frame, and write it into config/<version>.frames.json.

    python tools/frame_steps.py                 count the places in the code that could
    python tools/frame_steps.py --watch         see in the running game which of them do, about fourteen minutes
    python tools/frame_steps.py --write         write the lists of both discs from that

Above 60 frames a second these places go too fast. recomp translates the ones in the list so that they go by the length of
the frame (docs/architecture/runtime.md#frame-rates). A place is a step that is added to a value, a part of the way to
another one, the divisor or the part that a helper gets, a factor that makes a value smaller, or a counter. float_flow.py
finds them. A part of the way goes into the list when the code shows that the value starts from its own last one. The
others do when the value was seen to go on from one frame to the next where it had stopped, and when the step is as large
at 120 frames a second as at 60: else the game goes by the length of the frame itself there.

--watch translates the European disc with every place watched. --write puts the lists in place; translate both discs again
after it. Nothing else may use gen/europe in the meantime.
"""

import argparse
import concurrent.futures
import json
import re
import shutil
import struct
import subprocess
import sys
import threading
from collections import Counter, defaultdict

from float_flow import flow
from levels import levels
from program import VERSIONS
from run import ROOT, start

FOLDER = ROOT / "build" / "runs" / "frames"
SEEN = FOLDER / "seen.json"
# The game's own code ends here, the engine and the XDK follow. The engine's particles go in steps of a fixed time.
END = {"europe": 0x001D0000, "usa": 0x001CF000}
LENGTH = {"europe": range(0x0034FBD4, 0x0034FC04), "usa": range(0x0034EC4C, 0x0034EC7C)}
CONSTANTS = {"europe": (0x002EF020, 0x002DE000, 365008), "usa": (0x002EE180, 0x002DD000, 364880)}
# Functions of the European disc that bring a value closer to another one, and their arguments that are for one frame
HELPERS = {0x0007E1D0: {2: "divisor", 3: "step"}, 0x0009C2F0: {2: "part", 3: "step"}, 0x00200E80: {2: "part"}}
# Brings an angle between -pi and pi
SAME_ANGLE = {"0x35fe0"}
READ = {
    # Parts of the way that these functions get from their callers as 0.03 or 0.1
    0x0007AA58: "part", 0x0007A718: "part", 0x001814A5: "part",
    # The cameras: the way to an angle or a place, which is limited or turned into another one before it is kept
    0x0013A60C: "part", 0x0013A658: "part", 0x0013F3AB: "part", 0x0013F3CF: "part", 0x0014590C: "part", 0x001466D2: "part",
    0x001477EA: "part", 0x00147800: "part", 0x00147816: "part", 0x0014782C: "part", 0x00149C12: "part", 0x00149C28: "part",
    0x00149C3E: "part", 0x00149C54: "part", 0x0014A009: "part", 0x0014A01F: "part", 0x0014A035: "part", 0x0014A04B: "part",
    # What Spyro gathers for a jump while the button is down, and the time of the legal text
    0x000F10AA: "step", 0x0001305D: "count",
    # Ways that belong to a speed whose change is in the list: a push that gets weaker, and falls
    0x000C7BAC: "onto", 0x000C7BC4: "onto", 0x000C7BDC: "onto", 0x000C7BF8: "onto",
    0x000F1BB3: "onto", 0x0010420C: "step", 0x00126BFC: "step",
    0x00066D24: "onto", 0x00066E11: "step", 0x00066FB4: "step", 0x00067263: "step", 0x0006727A: "onto",
}
# Asked for 0 by 0x0002E1D0, as if it had not begun yet
NOT = {0x0002DC98}
# Nobody adds so little only once
SMALL = 0.02
# A step of nothing goes on wherever it stops
NOTHING = 1e-6
FIELD = r"dword ptr \[(e(?!sp|bp)\w\w(?: \+ 0x[0-9a-f]+)?)\]"
ACTS = ["lup:1500", "a:300", "a:900", "x:400", "ldown:1200", "ldown+b:1200", "rright:900", "y:400", "lleft:900", "rt:600",
        "a:250", "lt:1200", "rleft:700", "lright+b:1200"]


class Game:
    def __init__(self, version):
        self.version, self.functions, name = version, defaultdict(list), None
        self.program = (ROOT / "work" / version / "default.xbe").read_bytes()
        for line in open(ROOT / "gen" / version / "analysis" / "disasm" / "asm" / "text.asm", encoding="utf-8"):
            if begin := re.match(r"^sub_(\w+):", line):
                name = int(begin[1], 16)
            elif name and line.startswith("  0x"):
                self.functions[name].append((int(line[2:12], 16), re.sub(r" +", " ", line[36:].split(";")[0].strip())))
        self.functions = {f: code for f, code in self.functions.items() if f < END[version]}
        self.length = LENGTH[version]
        self.flow, self.sums = flow(self, SAME_ANGLE)

    def constant(self, address):
        first, place, size = CONSTANTS[self.version]
        return struct.unpack_from("<f", self.program, place + address - first)[0] if first <= address < first + size else None

    def by_length(self, *lines):
        return any(int(a, 16) in LENGTH[self.version] for line in lines for a in re.findall(r"\[0x(\w+)\]", line))


def stores(lines, field):
    return any(re.match(r"fstp? " + re.escape(f"dword ptr [{field}]"), line) for line in lines)


def in_the_code(game):
    """address: step, onto, part, decay or count. The patterns see some values that float_flow.py loses at a jump."""
    found = {at: "part" if kind == "limited" else kind for at, kind in game.flow.items() if kind not in ("hidden", "mixed")}
    for code in game.functions.values():
        text = [line for _, line in code]
        for i, (at, line) in enumerate(code):
            before, after = text[max(0, i - 7):i], text[i + 1:i + 7]
            if (m := re.match(r"f(add|sub|mul) dword ptr \[0x(\w+)\]$", line)) and not game.by_length(line):
                value = game.constant(int(m[2], 16))
                if value is None:
                    continue
                if m[1] == "mul":
                    for k, other in enumerate(after[:5]):
                        field = re.match(r"fadd " + FIELD + "$", other)
                        if field and 0 < value < 1 and stores(after[k + 1:k + 5], field[1]) and any(
                                line.startswith(f"fsub dword ptr [{field[1]}]") for line in before) \
                                and not game.by_length(*before[-4:], *after[:k + 4]):
                            found.setdefault(at, "part")
                            break
                else:
                    field = next((s[1] for s in (re.match(r"fstp? " + FIELD + "$", a) for a in after[:4]) if s), None)
                    if field and f"fld dword ptr [{field}]" in text[max(0, i - 6):i] and not game.by_length(*before[-4:], *after[:4]):
                        found.setdefault(at, "step")
            elif (m := re.match(r"f(add|sub) " + FIELD + "$", line)) and not game.by_length(*before[-6:], *after[:4]):
                # by a speed of its own
                to = next((s[1] for s in (re.match(r"fstp? " + FIELD + "$", a) for a in after[:4]) if s), None)
                source = next((s[1] for s in (re.match(r"fld " + FIELD + "$", b) for b in reversed(before[-4:])) if s), None)
                if not to or not source or before[-1].startswith(("fmul", "fdiv")) or before[-2:-1] and before[-2].startswith(("fmul", "fdiv")):
                    continue
                if to == source and m[2] != to:
                    found.setdefault(at, "step")
                elif to == m[2] and source != to and m[1] == "add":
                    found.setdefault(at, "onto")
            elif re.match(r"(inc|dec) " + FIELD + "$", line):
                found[at] = "count"
            elif m := re.match(r"(?:inc|dec) (e\w\w)$", line):
                field = next((s[1] for s in (re.match(rf"mov {m[1]}, " + FIELD + "$", b) for b in reversed(before[-6:])) if s), None)
                if field and f"mov dword ptr [{field}], {m[1]}" in after:
                    found[at] = "count"
    return found


def for_helpers(game):
    """The pushes of fixed numbers, and of what is in a register, for the arguments of the helpers."""
    fixed, handed = {}, {}
    for code in game.functions.values():
        for i, (at, line) in enumerate(code):
            m = re.match(r"call 0x(\w+)", line)
            wanted = HELPERS.get(int(m[1], 16)) if m else None
            if not wanted:
                continue
            depth, j = 0, i - 1
            while j >= 0 and depth <= max(wanted) and not re.match(r"call|ret|(add|sub) esp", code[j][1]):
                if code[j][1].startswith("push"):
                    if depth in wanted:
                        (fixed if " 0x" in code[j][1] else handed)[code[j][0]] = wanted[depth]
                    depth += 1
                j -= 1
    return fixed, handed


def candidates(game):
    fixed, handed = for_helpers(game)
    sums = {at: kind for _, kind, at in game.sums.values() if kind != "hidden"}
    return {**sums, **in_the_code(game), **handed, **fixed}


def write_list(version, places, watch=False):
    lines = [f'  {{ "at": "0x{at:08X}", "as": "{places[at]}"{", " + chr(34) + "watch" + chr(34) + ": true" if watch else ""} }}'
             for at in sorted(places)]
    (ROOT / "config" / f"{version}.frames.json").write_text("[\n" + ",\n".join(lines) + "\n]\n", encoding="utf-8", newline="\n")


def play(run):
    """What went on in one level at one rate: how often it did and did not, and by how much."""
    number, place, rate = run
    folder = FOLDER / f"{number:02}-{rate}"
    shutil.rmtree(folder, ignore_errors=True)
    (folder / "user").mkdir(parents=True)
    at, presses = 28000, ["4000:start", "5000:start"] + [f"{t}000:a" for t in range(7, 28)]
    for act in ACTS * 2:
        button, hold = act.split(":")
        presses.append(f"{at}:{button}:{hold}")
        at += int(hold) + 250
    process = start("europe", folder, ["--skip-intro", "1", "--frame-rate", str(rate)], shots=False,
                    env={"HT_START_MAP": place, "RECOMP_PAD_SCRIPT": ",".join(presses)})
    timer = threading.Timer(52, process.kill)
    timer.start()
    log = process.stdout.read()
    timer.cancel()
    shutil.rmtree(folder)
    seen = {}
    for m in re.finditer(r"\[WATCH\] (\w{8}) goes on (\d+), not (\d+), twice (\d+), by (\S+)$", log, re.M):
        seen[m[1]] = [int(m[2]), int(m[3]) + int(m[4]), float(m[5])]
    return seen


def watch():
    write_list("europe", candidates(Game("europe")), watch=True)
    for tool in (["recompile.py", "europe"], ["build.py", "--no-test"]):
        subprocess.run([sys.executable, ROOT / "tools" / tool[0], *tool[1:]], check=True, stdout=subprocess.DEVNULL)
    places = [(number, place) for number, place, _ in levels()]
    # Every level at 60, and at 120 the first of them and one of each figure
    runs = [(*level, 60) for level in places] + [(*level, 120) for level in places[:12] + places[-12:]]
    seen = {60: defaultdict(lambda: [0, 0, 0.0]), 120: defaultdict(lambda: [0, 0, 0.0])}
    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        for run, found in zip(runs, pool.map(play, runs)):
            print(f"level {run[0]} at {run[2]}: {len(found)} places", flush=True)
            for at, (on, off, size) in found.items():
                total = seen[run[2]][at]
                total[2] = (total[2] * (total[0] + total[1]) + size * (on + off)) / max(total[0] + total[1] + on + off, 1)
                total[0] += on
                total[1] += off
    SEEN.write_text(json.dumps(seen), encoding="utf-8")


def by_frame(game):
    """The places that belong into the list, and why others that went on do not."""
    seen = json.loads(SEEN.read_text(encoding="utf-8"))
    at_60, at_120 = ({int(at, 16): v for at, v in seen[rate].items()} for rate in ("60", "120"))
    code, (fixed, handed) = in_the_code(game), for_helpers(game)
    lines = {at: line for function in game.functions.values() for at, line in function}
    chosen, left = {**fixed, **READ}, {}

    def constant(at):
        m = re.search(r"\[0x(\w+)\]", lines[at])
        return game.constant(int(m[1], 16)) if m else None

    def goes_on(at, share=0.85):
        on, off, _ = at_60.get(at, (0, 0, 0))
        return on >= 20 and on / (on + off) >= share

    def by_length(at):
        """True as well when nobody saw it at 120: then nothing is known."""
        return at not in at_120 or at_120[at][2] / max(at_60[at][2], 1e-30) < 0.75

    def proven(at, kind):
        if kind in ("count", "decay"):
            return goes_on(at)
        if constant(at):
            # A short one begins anew all the time.
            return goes_on(at, 0.2)
        return goes_on(at) and at_60[at][2] > NOTHING and not by_length(at)

    ends = {at: (kind, end) for at, (_, kind, end) in game.sums.items() if kind != "hidden"}
    for at, kind in {**code, **handed}.items():
        limit = game.flow.get(at) == "step" and lines[at].startswith(("fld", "fcomp"))
        if at in handed:
            if at in at_60 and not by_length(at):
                chosen[at] = kind
        elif kind == "part" or limit or kind == "step" and constant(at) and abs(constant(at)) <= SMALL or proven(at, kind):
            chosen[at] = kind
        elif at_60.get(at, (0,))[0]:
            on, off, _ = at_60[at]
            left[at] = f"{kind}, went on {on} times of {on + off}"
    chosen.update({at: "part" for at, (kind, end) in ends.items() if proven(end, kind)})
    # Of a place in space one coordinate can stand still while the others show what happens.
    for at, kind in [*code.items(), *((at, "part") for at in ends)]:
        end = ends.get(at, (0, at))[1]
        if at not in chosen and goes_on(end) and at_60[end][2] <= NOTHING and any(
                abs(other - at) < 0x40 and chosen[other] == kind and other not in READ for other in list(chosen)):
            chosen[at] = kind
    for at in NOT:
        chosen.pop(at, None)
    return chosen, left


def same_on(game, other, places):
    """The same instructions of the other disc, by those around them with the addresses left out."""
    def listing(of):
        code = sorted(pair for function in of.functions.values() for pair in function)
        return [at for at, _ in code], [re.sub(r"0x[0-9a-f]{5,8}", "*", line) for _, line in code]
    (at_here, here), (at_there, there) = listing(game), listing(other)
    index = {at: i for i, at in enumerate(at_here)}
    starts = {}
    found, missing = {}, []
    for around in (24, 12, 7):
        if around not in starts:
            starts[around] = defaultdict(list)
            for i in range(around, len(there) - around):
                starts[around][tuple(there[i - around:i + around])].append(i)
        for at in places:
            if at in found:
                continue
            i = index[at]
            near = starts[around].get(tuple(here[i - around:i + around]), [])
            if len(near) == 1:
                found[at] = near[0]
    # Near one that is certain the code is in the same order on both discs
    own = in_the_code(other)
    certain = sorted((index[at], i) for at, i in found.items())
    for at in places:
        if at not in found:
            i = index[at]
            close = min(certain, key=lambda pair: abs(pair[0] - i))
            options = next((o for n in (3, 1) if (o := [
                k for k in range(close[1] + i - close[0] - 60, close[1] + i - close[0] + 60)
                if n < k < len(there) - n and there[k - n:k + n + 1] == here[i - n:i + n + 1]])), [])
            if not options:
                options = [k for k in range(close[1] + i - close[0] - 60, close[1] + i - close[0] + 60)
                           if there[k] == here[i] and own.get(at_there[k]) == places[at]]
            if options:
                found[at] = min(options, key=lambda k: abs(k - (close[1] + i - close[0])))
            else:
                missing.append(at)
    return {at_there[i]: places[at] for at, i in found.items()}, missing


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--watch", action="store_true")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    if args.watch:
        FOLDER.mkdir(parents=True, exist_ok=True)
        watch()
        return
    game = Game("europe")
    print("could:", dict(Counter(candidates(game).values())))
    if not args.write:
        return
    places, left = by_frame(game)
    there, missing = same_on(game, Game("usa"), places)
    for at, why in sorted(left.items()):
        print(f"  {at:08X} left out: {why}")
    for at in sorted(missing):
        print(f"  {at:08X} is not in a function that the US disc has too")
    write_list("europe", places)
    write_list("usa", there)
    print("written:", dict(Counter(places.values())), "and for the US disc", len(there))


if __name__ == "__main__":
    main()
