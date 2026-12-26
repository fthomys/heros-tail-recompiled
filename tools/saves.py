"""Show what is in files of saved games: ours, those of the Xbox and of the PlayStation 2.

    python tools/saves.py "build/runs/usa/user/Console/UDATA/56550034/4D5C8B0D6357/Saved Games"
    python tools/saves.py work/ps2-saves/*/BESLES-52569/DATA0
    python tools/saves.py "build/runs/usa/user/Saved games/"*.sav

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


def known(data, state):
    """What the state of a game at this place says."""
    maps, _, place = struct.unpack_from("<3I", data, state)
    year, month, day, hour, minute = struct.unpack_from("<h4b", data, state + 0x2018)
    played, = struct.unpack_from("<f", data, state + 0x2020)
    return {"maps": maps, "map": place, "played": int(played), "started": f"{year}-{month:02}-{day:02} {hour}:{minute:02}"}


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
        yield {**known(data, state), "matches": number == numbers[i]}


def line(game, names):
    hours, rest = divmod(game["played"], 3600)
    return (f"map {game['map']} {names.get(game['map'], '')}, started {game['started']}, "
            f"played {hours}:{rest // 60:02}:{rest % 60:02}, maps {game['maps']:08X}")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", nargs="+", type=Path)
    names = {number: name for number, _, name in levels()}
    for path in parser.parse_args().files:
        data = path.read_bytes()
        if data[:8] == b"HTSAVE01":
            game = known(data, 0x180)
            print(f"{path}: {data[0x20:0x80].split(bytes(1))[0].decode()}, {line(game, names)}")
            continue
        playstation = struct.unpack_from("<I", data, 0x50)[0] == 0xB270
        print(f"{path}: {'PlayStation 2' if playstation else 'Xbox'}, program of {text(data, 0x20)} {text(data, 0)}")
        for i, place in enumerate(places(data), 1):
            if not place:
                print(f"  {i}  empty")
                continue
            # The PlayStation 2 counts its maps in another order.
            print(f"  {i}  {line(place, {} if playstation else names)}{'' if place['matches'] else ', number does not match'}")


if __name__ == "__main__":
    main()
