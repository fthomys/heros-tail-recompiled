"""List the classes of the game, found through the records its engine keeps of them.

    python tools/classes.py europe                 all of them, each below the one it comes from
    python tools/classes.py usa Menu               those with this in their name
    python tools/classes.py europe GUI_Menu --functions    the functions of one, and which are its own

What a record holds is in docs/game-notes/levels.md.
"""

import argparse
import re
import struct

from program import VERSIONS
from run import ROOT


class Image:
    def __init__(self, version):
        self.raw = (ROOT / "work" / version / "default.xbe").read_bytes()
        base, = struct.unpack_from("<I", self.raw, 0x104)
        count, table = struct.unpack_from("<II", self.raw, 0x11C)
        self.sections = [struct.unpack_from("<5I", self.raw, table - base + 0x38 * i) for i in range(count)]

    def offset(self, address):
        for _, start, _, raw, size in self.sections:
            if start <= address < start + size:
                return raw + address - start
        return None

    def word(self, address):
        at = self.offset(address)
        return struct.unpack_from("<I", self.raw, at)[0] if at is not None else 0

    def text(self, address):
        at = self.offset(address)
        found = re.match(rb"[\x20-\x7e]{3,80}(?=\0)", self.raw[at:at + 81]) if at is not None else None
        return found[0].decode() if found else None

    def executable(self, address):
        return any(flags & 4 and start <= address < start + size for flags, start, _, _, size in self.sections)


def returning(image):
    """The functions that only return a record, which every table of functions begins with."""
    returns = {}
    for _, start, _, raw, size in image.sections:
        for match in re.finditer(rb"\xB8(....)\xC3", image.raw[raw:raw + size], re.DOTALL):
            record, = struct.unpack("<I", match[1])
            if image.offset(record) is not None and image.text(image.word(record + 4)):
                returns[start + match.start()] = record
    return returns


def classes(image, returns):
    """By record: name, parent, size, and the tables of functions."""
    found = {}
    for record in returns.values():
        found[record] = (image.text(image.word(record + 4)), image.word(record), image.word(record + 8), [])
    for _, start, _, raw, size in image.sections:
        for at in range(raw, raw + size - 3, 4):
            record = returns.get(struct.unpack_from("<I", image.raw, at)[0])
            if record:
                found[record][3].append(start + at - raw)
    return found


def functions(image, returns, table):
    """Up to the next table, or to something that is no function: those begin at multiples of 16."""
    out = [image.word(table)]
    while (word := image.word(table + 4 * len(out))) not in returns and image.executable(word) and word % 16 == 0:
        out.append(word)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", choices=VERSIONS)
    parser.add_argument("name", nargs="?", default="")
    parser.add_argument("--functions", action="store_true")
    args = parser.parse_args()
    image = Image(args.version)
    returns = returning(image)
    found = classes(image, returns)

    if args.functions:
        by_name = {name: (parent, tables) for name, parent, _, tables in found.values()}
        if args.name not in by_name:
            raise SystemExit(f"no class is called {args.name}")
        parent, tables = by_name[args.name]
        above = next((functions(image, returns, t[0]) for r, (_, _, _, t) in found.items() if r == parent and t), [])
        for i, function in enumerate(functions(image, returns, tables[0])):
            own = "" if i < len(above) and above[i] == function else "  own"
            print(f"+0x{4 * i:03X}  {function:08X}{own}")
        return

    below = {}
    for record, (name, parent, _, _) in found.items():
        below.setdefault(parent if parent in found else 0, []).append((name, record))

    def show(parent, depth):
        for name, record in sorted(below.get(parent, [])):
            if args.name in name:
                _, _, size, tables = found[record]
                print(f"{'  ' * depth}{name:{44 - 2 * depth}} record {record:08X}, 0x{size:X} bytes, "
                      f"functions {' '.join(f'{t:08X}' for t in tables)}")
            show(record, depth + 1)
    show(0, 0)


if __name__ == "__main__":
    main()
