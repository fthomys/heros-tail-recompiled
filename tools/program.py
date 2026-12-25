"""The game's program, default.xbe, for the other tools: its sections, and what lies at an address.

    from program import VERSIONS, Program
    program = Program(ROOT / "work" / "europe" / "default.xbe")
    program.data[program.offset(0x26E189)]
"""

import struct

VERSIONS = ("europe", "usa")


class Program:
    def __init__(self, path):
        self.data = path.read_bytes()
        base, = struct.unpack_from("<I", self.data, 0x104)
        count, headers = struct.unpack_from("<II", self.data, 0x11C)
        self.sections = []
        for index in range(count):
            flags, address, size, raw, raw_size, name = struct.unpack_from(
                "<6I", self.data, headers - base + 56 * index)
            name = self.data[name - base:self.data.index(b"\0", name - base)].decode()
            self.sections.append((name, address, raw, raw_size))

    def offset(self, address):
        for _, start, raw, size in self.sections:
            if start <= address < start + size:
                return raw + address - start
        return None

    def text(self, address, pattern):
        offset = self.offset(address)
        match = pattern.match(self.data, offset) if offset is not None else None
        return match.group()[:-1].decode() if match else None
