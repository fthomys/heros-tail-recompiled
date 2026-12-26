"""Show what is in files of saved games, of the Xbox and of the PlayStation 2.

    python tools/saves.py "build/runs/usa/user/Console/UDATA/56550034/4D5C8B0D6357/Saved Games"
    python tools/saves.py work/ps2-saves/*/BESLES-52569/DATA0

It only reads them. The format is in docs/game-notes/saved-games.md.
"""

import argparse
import struct
from pathlib import Path

from levels import levels

# Where the first place begins, how far it is to the next, and where the game's state begins in one
XBOX = (0x13C, 0xB250, 0x8)
PLAYSTATION = (0x140, 0xB280, 0x10)


def text(data, at):
    return data[at:at + 32].split(b"\0")[0].decode("ascii", "replace")


def places(data):
    """For each place None, or the checksum of its game's maps, the map, the start and the seconds played."""
    first, stride, inside = PLAYSTATION if struct.unpack_from("<I", data, 0x50)[0] == 0xB270 else XBOX
    numbers = struct.unpack_from("<3I", data, 0x44)
    for i in range(3):
        at = first + i * stride
        number, used = struct.unpack_from("<IB", data, at)
        if not used:
            yield None
            continue
        state = at + inside
        maps, _, place = struct.unpack_from("<3I", data, state)
        year, month, day, hour, minute = struct.unpack_from("<h4b", data, state + 0x2018)
        played, = struct.unpack_from("<f", data, state + 0x2020)
        yield {"maps": maps, "map": place, "played": int(played), "matches": number == numbers[i],
               "started": f"{year}-{month:02}-{day:02} {hour}:{minute:02}"}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", nargs="+", type=Path)
    names = {number: name for number, _, name in levels()}
    for path in parser.parse_args().files:
        data = path.read_bytes()
        playstation = struct.unpack_from("<I", data, 0x50)[0] == 0xB270
        print(f"{path}: {'PlayStation 2' if playstation else 'Xbox'}, program of {text(data, 0x20)} {text(data, 0)}")
        for i, place in enumerate(places(data), 1):
            if not place:
                print(f"  {i}  empty")
                continue
            # The PlayStation 2 counts its maps in another order.
            where = "" if playstation else names.get(place["map"], "")
            hours, rest = divmod(place["played"], 3600)
            print(f"  {i}  map {place['map']} {where}, started {place['started']}, played {hours}:{rest // 60:02}:{rest % 60:02}, "
                  f"maps {place['maps']:08X}{'' if place['matches'] else ', number does not match'}")


if __name__ == "__main__":
    main()
