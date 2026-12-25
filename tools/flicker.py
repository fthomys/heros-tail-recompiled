"""Find pictures that differ from the one before and the one after, while those two are alike.

    python tools/run.py usa --env HT_GPU_FRAMES=25:120      saves 120 frames in a row from second 25 on
    python tools/flicker.py build/runs/usa                  lists the frames that flicker, and where
    python tools/flicker.py build/runs/usa --show 3         the 3 worst beside their neighbours, in flicker.png

What moves differs from both neighbours too, but then they differ from each other as well. The picture is
looked at in blocks of 16 pixels. Needs numpy.
"""

import argparse
import collections
from pathlib import Path

import numpy

from run import read_bmp, write_png

BLOCK = 16


def picture(path):
    width, rows = read_bmp(path)
    return numpy.frombuffer(b"".join(rows), numpy.uint8).reshape(len(rows), width, 3).astype(numpy.int16)


def blocks(difference):
    height, width = (n // BLOCK * BLOCK for n in difference.shape[:2])
    cut = numpy.abs(difference[:height, :width]).max(axis=2)
    return cut.reshape(height // BLOCK, BLOCK, width // BLOCK, BLOCK).mean(axis=(1, 3))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--limit", type=float, default=12, help="how far a block has to jump, of 255")
    parser.add_argument("--show", type=int, default=0, metavar="N")
    args = parser.parse_args()

    series = collections.defaultdict(list)
    for path in sorted(args.folder.glob("frame-*.bmp")):
        series[path.name.rsplit("-", 1)[0]].append(path)
    if not series:
        parser.error(f"no frame-*.bmp in {args.folder}: run the game with HT_GPU_FRAMES")
    worst = []
    for name, paths in series.items():
        found, before, here = 0, picture(paths[0]), picture(paths[1])
        for i in range(1, len(paths) - 1):
            after = picture(paths[i + 1])
            jump = numpy.minimum(blocks(here - before), blocks(after - here)) - blocks(after - before)
            bad = jump > args.limit
            if bad.any():
                found += 1
                y, x = numpy.unravel_index(jump.argmax(), jump.shape)
                worst.append((int(bad.sum()), float(jump.max()), int(x) * BLOCK, int(y) * BLOCK, paths[i - 1:i + 2]))
            before, here = here, after
        print(f"{name}: {found} of {len(paths) - 2} frames flicker")
    worst.sort(key=lambda w: w[:2], reverse=True)
    for count, jump, x, y, paths in worst[:12]:
        print(f"  {paths[1].name}: {count} blocks, most at {x},{y} by {jump:.0f}")
    if args.show and worst:
        lines = [numpy.concatenate([picture(p) for p in w[4]], axis=1) for w in worst[:args.show]]
        sheet = numpy.concatenate(lines, axis=0).astype(numpy.uint8)
        write_png(args.folder / "flicker.png", sheet.shape[1], [row.tobytes() for row in sheet])


if __name__ == "__main__":
    main()
