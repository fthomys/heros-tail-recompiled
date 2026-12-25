"""Look at the pictures in the game's archives.

    python tools/textures.py usa                          the archives, by hash and name
    python tools/textures.py europe 0x01000028            the pictures of one of them
    python tools/textures.py europe 0x01000028 --sheet    all of them in build/runs/textures.png, with their numbers

The pictures belong to the game: never commit them. What is known of the format is in
docs/game-notes/archives.md. --sheet needs Pillow.
"""

import argparse
import struct
import zlib
from pathlib import Path

from program import VERSIONS
from run import ROOT

DATA = "Spyro/Binary/_bin_xb/BuildData"


def index(version):
    """Archive hash: its length, where it starts and in which Filelist."""
    raw = (ROOT / "work" / version / DATA / "Filelist.bin").read_bytes()
    count, at, found = struct.unpack_from("<I", raw, 8)[0], 20, {}
    for _ in range(count):
        length, name, _, _, places = struct.unpack_from("<5I", raw, at)
        found.setdefault(name, (length, *struct.unpack_from("<II", raw, at + 20)))
        at += 20 + 8 * places
    return found


def names(version="usa"):
    """What each archive was called when the game was made, from Filelist.cfi."""
    raw = (ROOT / "work" / version / DATA / "Filelist.cfi").read_bytes()
    at, found = 14, {}
    for _ in range(struct.unpack_from("<I", raw, 10)[0]):
        path = raw[at + 1:at + 1 + raw[at]].decode("latin-1")
        found[struct.unpack_from("<9I", raw, at + 1 + raw[at])[6]] = path.rsplit("\\", 1)[-1]
        at += 37 + raw[at]
    return found


def archive(version, name):
    length, start, number = index(version)[name]
    with open(ROOT / "work" / version / DATA / f"Filelist.{number:03}", "rb") as file:
        file.seek(start)
        return file.read(length)


def textures(data):
    """Hash, width, height, format, size and place of each picture that is in this archive itself."""
    count, _, offset = struct.unpack_from("<hhi", data, 0xC4)
    for i in range(count):
        entry = 0xC8 + offset + 28 * i
        name, _, at = struct.unpack_from("<III", data, entry)
        if not 0x100 <= at <= len(data) - 0x2C:
            continue
        width, height = struct.unpack_from("<HH", data, at)
        size, pointer = struct.unpack_from("<Ii", data, at + 0x24)
        yield name, width, height, data[at + 0x13], size, at + 0x28 + pointer


def pack_number(data, texture):
    """The number a texture pack knows the picture by (docs/architecture/texture-packs.md)."""
    _, width, height, _, size, at = texture
    return f"{zlib.crc32(data[at:at + size], zlib.crc32(struct.pack('<HH', width, height))):08X}"


def picture(data, texture):
    from PIL import Image
    _, width, height, kind, size, at = texture
    if kind in (2, 3, 4):
        return Image.frombytes("RGBA", (width, height), data[at:at + size], "bcn", 2 if kind == 4 else 1)
    texel = 4 if kind == 6 else 2
    out = bytearray()
    for y in range(height):
        for x in range(width):
            place = at + texel * (swizzled(x, y, width, height) if kind in (5, 6) else y * width + x)
            value = int.from_bytes(data[place:place + texel], "little")
            if kind == 6:
                out += bytes((value >> 16 & 255, value >> 8 & 255, value & 255, value >> 24))
            elif kind == 5:
                out += bytes((value >> shift & 15) * 17 for shift in (8, 4, 0, 12))
            else:
                red, green = (value >> 11, (value >> 5 & 63) / 63) if kind == 0 else (value >> 10 & 31, (value >> 5 & 31) / 31)
                out += bytes((red * 255 // 31, int(green * 255), (value & 31) * 255 // 31, 255))
    return Image.frombytes("RGBA", (width, height), bytes(out))


def swizzled(x, y, width, height):
    """The bits of x and y in turn, as long as each has some left."""
    out = bit = step = 0
    while 1 << step < max(width, height):
        for value, size in ((x, width), (y, height)):
            if 1 << step < size:
                out |= (value >> step & 1) << bit
                bit += 1
        step += 1
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", choices=VERSIONS)
    parser.add_argument("archive", nargs="?", type=lambda n: int(n, 16))
    parser.add_argument("--sheet", action="store_true")
    args = parser.parse_args()

    if args.archive is None:
        known = names(args.version)
        for name, (length, start, number) in sorted(index(args.version).items()):
            print(f"0x{name:08X} {length:9} in Filelist.{number:03} at 0x{start:08X}  {known.get(name, '')}")
        return
    data = archive(args.version, args.archive)
    found = list(textures(data))
    if not args.sheet:
        for name, width, height, kind, size, at in found:
            print(f"0x{name:08X} {width:4} x {height:<4} format {kind}, {size:7} bytes at 0x{at:X}, "
                  f"in packs {pack_number(data, (name, width, height, kind, size, at))}")
        return
    from PIL import Image, ImageDraw
    cell, columns = 84, 16
    sheet = Image.new("RGB", (cell * columns, cell * (-(-len(found) // columns))), (60, 60, 90))
    for i, texture in enumerate(found):
        x, y = i % columns * cell, i // columns * cell
        if image := picture(data, texture):
            times = (cell - 4) / max(image.size)
            image = image.resize([max(1, int(n * times)) for n in image.size])
            sheet.paste(image, (x, y), image)
        ImageDraw.Draw(sheet).text((x, y + 70), f"{texture[0] & 0xFFFFFF:X}", fill=(255, 255, 0))
    path = ROOT / "build" / "runs" / "textures.png"
    path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(path)
    print(f"{len(found)} pictures in {path.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
