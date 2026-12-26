"""Compare the objects of every level on both discs and write runtime/save_layout.h.

    python tools/save_layout.py                       show the differences
    python tools/save_layout.py --write               and write the table for runtime/save_convert.c

A saved game has some bits for each object of a level, in their order (docs/game-notes/saved-games.md#objects), so one
that is there on one disc only moves all that follow. How many bits a kind of object takes, only the running game knows:
one run of each disc with HT_OBJECT_KINDS=1 writes that down, up to a new game. This tool makes these two runs.
"""

import argparse
import concurrent.futures
import difflib
import re
import shutil
import struct
import threading

from program import VERSIONS
from run import ROOT, start
from textures import archive

FOLDER = ROOT / "build" / "runs" / "kinds"
HEADER = ROOT / "runtime" / "save_layout.h"
# What a level's data says when it means any object of that kind
ANY = (0xFFFFFFFF, 0x42000001, 0x41000001)


def run(version):
    """The maps in the order of the game's list, and the bits of each kind of object."""
    folder = FOLDER / version
    shutil.rmtree(folder, ignore_errors=True)
    (folder / "user").mkdir(parents=True)
    presses = ",".join(["4000:start", "5000:start"] + [f"{t}000:a" for t in range(7, 20)])
    process = start(version, folder, ["--skip-intro", "1"], shots=False, env={
        "HT_START_MAP": "0x01FFFFFF", "HT_OBJECT_KINDS": 1, "RECOMP_PAD_SCRIPT": presses})
    timer = threading.Timer(24, process.kill)
    timer.start()
    log = process.stdout.read()
    timer.cancel()
    maps = {int(n): (int(a, 16), int(b, 16)) for n, a, b in
            re.findall(r"^\[MAP\] +(\d+) (0x\w+), second hash (0x\w+)", log, re.M)}
    kinds = {(int(a, 16), int(b, 16)): int(n) for a, b, n in re.findall(r"^\[KIND\] (\w+) (\w+) (\d+)", log, re.M)}
    if not maps or not kinds:
        raise SystemExit(f"{version}: the game did not get as far as a new game, see {folder}")
    return maps, kinds


def follow(data, at):
    distance, = struct.unpack_from("<i", data, at)
    return at + distance if distance else None


def objects(version, name, second):
    """The kinds of a map's objects, in their order. Several maps can be in one archive."""
    data = archive(version, name)
    found = {}
    first = follow(data, 0x88)
    for i in range(struct.unpack_from("<h", data, 0x84)[0]):
        key, _, at, _ = struct.unpack_from("<4I", data, first + 16 * i)
        table = follow(data, at + 0x58)
        kinds = []
        if table is not None:
            rows, names = follow(data, table + 4), follow(data, table + 0xC)
            for k in range(struct.unpack_from("<i", data, table)[0]):
                kind, = struct.unpack_from("<H", data, follow(data, rows + 8 * k))
                kinds.append(struct.unpack_from("<II", data, names + 16 * kind))
        found[key] = kinds
    return {second: found[second]} if second in found else found


def bits(kinds, kind):
    count = kinds.get(kind)
    if count is None and kind[1] in ANY:
        count = next((n for (a, _), n in kinds.items() if a == kind[0]), 0)
    return count + 1 if count else 0


def fresh(kinds, row):
    """What the bits of these objects are in a new game: 1 for each."""
    value = at = 0
    for kind in row:
        if size := bits(kinds, kind):
            value |= 1 << at
            at += size
    return value


def compare(kinds, usa, europe):
    def size(row):
        return sum(bits(kinds, kind) for kind in row)
    for what, a, b, c, d in difflib.SequenceMatcher(None, usa, europe, autojunk=False).get_opcodes():
        if what != "equal":
            yield (a, b - a, size(usa[:a]), size(usa[a:b]), fresh(kinds, usa[a:b]),
                   c, d - c, size(europe[:c]), size(europe[c:d]), fresh(kinds, europe[c:d]))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        found = dict(zip(VERSIONS, pool.map(run, VERSIONS)))
    if found["usa"][1] != found["europe"][1] or found["usa"][0] != found["europe"][0]:
        raise SystemExit("the discs differ in their maps or kinds of objects, which this tool does not expect")
    maps, kinds = found["usa"]
    changes, levels, sizes = [], [], []
    for number, (name, second) in sorted(maps.items()):
        try:
            usa, europe = objects("usa", name, second), objects("europe", name, second)
        except KeyError:
            continue        # a level of the developers, whose archive is not on the disc
        sizes += [(number, sum(bits(kinds, kind) for kind in row)) for row in europe.values()]
        for key in usa:
            rows = list(compare(kinds, usa[key], europe[key]))
            if rows:
                total = [sum(bits(kinds, kind) for kind in side[key]) for side in (usa, europe)]
                levels.append((number, *total, len(changes), len(rows)))
                changes += rows
                print(f"map {number}, {name:#010x} {key:#010x}: {total[0]} and {total[1]} bits, {len(rows)} differences")
    if not args.write:
        return
    lines = ["/* Made by tools/save_layout.py from both discs: which objects of a level only one of them has. */", "",
             "/* The map by its place in the list, how many bits its objects take, and its rows in the table below. */",
             "static const struct { int map, bits[2], first, count; } layout_levels[] = {"]
    lines += ["    { %d, { %d, %d }, %d, %d }," % level for level in levels]
    lines += ["};", "", "/* USA, then Europe: the first object, how many, the first of their bits, how many, and those of a new game. */",
              "static const struct { struct { int object, objects, bit, bits; uint32_t fresh; } disc[2]; } layout_changes[] = {"]
    lines += ["    { { { %d, %d, %d, %d, 0x%X }, { %d, %d, %d, %d, 0x%X } } }," % row for row in changes]
    lines += ["};", "", "/* How many bits every map takes on the European disc, by its place in the list. */",
              "static const struct { int map, bits; } layout_sizes[] = {"]
    lines += ["    " + " ".join("{ %d, %d }," % size for size in sizes[i:i + 8]) for i in range(0, len(sizes), 8)]
    HEADER.write_text("\n".join(lines + ["};", ""]), encoding="utf-8", newline="\n")
    print(f"{HEADER.relative_to(ROOT)}: {len(levels)} levels, {len(changes)} differences")


if __name__ == "__main__":
    main()
