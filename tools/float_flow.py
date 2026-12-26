"""Follow the floats of a function and find values that are made from their own last one. For frame_steps.py.

It goes through the instructions in their order and keeps for the stack of the x87, the registers and the memory what is in
them as a formula. When a field gets a formula with its own old value in it, that says what happens to it: x + c, x + v,
x + (y - x) * c or x * c. Of the ways through a function it sees the straight one, and the ends of the forward jumps.
"""

import re
import struct


class Value:
    """An operation with its operands; `at` is the instruction that read the constant or did the operation."""

    __slots__ = ("kind", "a", "b", "at", "on_top", "read")

    def __init__(self, kind, a=None, b=None, at=0, on_top=None, read=None):
        self.kind, self.a, self.b, self.at = kind, a, b, at
        # Which of the operands was on top of the stack, and which was read from memory
        self.on_top, self.read = on_top, read

    def key(self):
        return (self.kind, self.a.key() if isinstance(self.a, Value) else self.a, self.b.key() if isinstance(self.b, Value) else self.b)

    def depth(self):
        return 1 + max((v.depth() for v in (self.a, self.b) if isinstance(v, Value)), default=0)

    def __contains__(self, key):
        return self.key() == key or any(key in v for v in (self.a, self.b) if isinstance(v, Value))

    def has(self, kind):
        return self.kind == kind or any(v.has(kind) for v in (self.a, self.b) if isinstance(v, Value))


class Flow:
    def __init__(self, game, same_value=()):
        self.game, self.same_value = game, same_value       # functions that give back their argument, only made an angle
        self.found, self.mixed = {}, {}

    def fresh(self):
        self.count += 1
        return Value("?", self.count)

    def run(self, code):
        self.count, self.stack, self.registers, self.memory, self.esp = 0, [], {}, {}, 0
        text = [line for _, line in code]
        place = {at: i for i, (at, _) in enumerate(code)}
        for i, (at, line) in enumerate(code):
            self.step(at, line, text, i)
            # Two ways that meet: what this one brings along is seen in the instructions behind the jump.
            m = re.fullmatch(r"jmp 0x(\w+)", line)
            target = place.get(int(m[1], 16), 0) if m else 0
            if target > i:
                kept = list(self.stack), dict(self.registers), dict(self.memory), self.esp
                for k in range(target, min(target + 40, len(code))):
                    if text[k].startswith(("jmp", "ret")):
                        break
                    self.step(code[k][0], text[k], text, k)
                self.stack, self.registers, self.memory, self.esp = kept
        return self.found

    def place(self, line):
        """Where an operand is: a constant, a slot of the stack or a field of what a register holds."""
        m = re.search(r"\[(.+?)\]", line)
        if not m:
            return None
        inside = m[1]
        if re.fullmatch(r"0x[0-9a-f]+", inside):
            return ("at", int(inside, 16))
        m = re.fullmatch(r"(e\w\w)(?: ([+-]) (0x[0-9a-f]+|\d+))?", inside)
        if not m:
            return None
        offset = int(m[3], 0) * (-1 if m[2] == "-" else 1) if m[3] else 0
        if m[1] == "esp":
            return ("stack", self.esp + offset)
        base = self.registers.setdefault(m[1], self.fresh())
        if base.kind == "&":        # lea of a slot or a field
            return (base.a[0], base.a[1] + offset) if base.a[0] == "stack" else (*base.a[:-1], base.a[-1] + offset)
        return ("field", base.key(), offset)

    def load(self, place, at):
        if place is None:
            return self.fresh()
        if place[0] == "at":
            if place[1] in self.game.length:
                return Value("length")
            value = self.game.constant(place[1])
            if value is not None:
                return Value("const", value, None, at)
        if place not in self.memory:
            self.memory[place] = Value("old", place)
        return self.memory[place]

    def top(self, i=0):
        while len(self.stack) <= i:
            self.stack.append(self.fresh())
        return self.stack[-1 - i]

    def pop(self):
        self.top()
        return self.stack.pop()

    def store(self, place, value, at):
        if place is None:
            return
        if place[0] != "stack":
            self.judge(place, value, at)
        self.memory[place] = value

    def judge(self, place, value, at):
        old = ("old", place, None)
        if value.depth() > 14 or old not in value or value.has("length"):
            return
        for kind, where in self.shapes(value, old):
            self.found.setdefault(where, kind)

    def shapes(self, v, old):
        def const(x):
            return x.kind == "const"
        if v.kind == "+":
            for own, other in ((v.a, v.b), (v.b, v.a)):
                if own.key() == old and old not in other:
                    yield self.speed(v, other)
                elif own.key() == old and other.kind == "*":
                    for c, way in ((other.a, other.b), (other.b, other.a)):
                        if const(c) and way.kind == "-" and way.b.key() == old and 0 < c.a < 1:
                            yield "part", c.at
                elif own.kind == "*" and other.kind == "*":
                    # x * (1 - c) + y * c
                    for a, x in ((own.a, own.b), (own.b, own.a)):
                        for b, y in ((other.a, other.b), (other.b, other.a)):
                            if const(a) and const(b) and x.key() == old and abs(a.a + b.a - 1) < 1e-4 and old not in y:
                                yield "decay", a.at
                                yield "part", b.at
        elif v.kind == "-":
            if v.a.key() == old and old not in v.b:
                yield self.speed(v, v.b)
            elif v.a.key() == old and v.b.kind == "*":
                for c, way in ((v.b.a, v.b.b), (v.b.b, v.b.a)):
                    if const(c) and way.kind == "-" and way.a.key() == old and 0 < c.a < 1:
                        yield "part", c.at
        elif v.kind == "*":
            for c, x in ((v.a, v.b), (v.b, v.a)):
                if const(c) and x.key() == old and 0.5 <= c.a < 1:
                    yield "decay", c.at

    def speed(self, v, other):
        """x + c or x + v: a constant, or a speed that is on top of the stack or read by the instruction."""
        if other.kind == "const":
            return "step", other.at
        return "onto" if other is v.on_top else "step" if other is v.read else "hidden", v.at

    def mix(self, v):
        """Every x + (y - x) * c that is made, also when nobody can tell where it goes."""
        for own, other in ((v.a, v.b), (v.b, v.a)):
            if own.kind in ("old", "?") and other.kind == "*":
                for c, way in ((other.a, other.b), (other.b, other.a)):
                    if c.kind == "const" and way.kind == "-" and way.b.key() == own.key() and 0 < c.a < 1:
                        self.mixed.setdefault(c.at, (c.a, *self.speed(v, other)))

    def step(self, at, line, text, i):
        name, _, rest = line.partition(" ")
        operands = [o.strip() for o in rest.split(", ")] if rest else []
        memory = "[" in rest
        if name == "fld":
            self.stack.append(self.load(self.place(rest), at) if "dword" in rest else
                              self.top(int(rest[3])) if rest.startswith("st") else self.fresh())
        elif name in ("fld1", "fldz", "fldpi", "fild"):
            self.stack.append(Value("const", {"fld1": 1.0, "fldz": 0.0}[name], None, at) if name in ("fld1", "fldz") else self.fresh())
        elif name in ("fst", "fstp"):
            value = self.top()
            if memory:
                self.store(self.place(rest) if "dword" in rest else None, value, at)
            elif rest.startswith("st"):
                n = int(rest[3])
                self.top(n)
                self.stack[-1 - n] = value
            if name == "fstp":
                self.pop()
        elif m := re.fullmatch(r"f(add|sub|mul|div)(r?)(p?)", name):
            sign = {"add": "+", "sub": "-", "mul": "*", "div": "/"}[m[1]]
            if memory:
                a, b = self.top(), self.load(self.place(rest), at) if "dword" in rest else self.fresh()
                self.stack[-1] = Value(sign, *((b, a) if m[2] else (a, b)), at, on_top=a, read=b)
                self.mix(self.stack[-1])
            else:
                places = [int(n) for n in re.findall(r"st\((\d)\)", rest)]
                n = places[0] if places else 1
                into = n if m[3] or len(places) == 2 and places[1] == 0 else 0
                a, b = (self.top(n), self.top()) if into else (self.top(), self.top(n))
                self.top(max(n, into))
                # `into` a deeper place the top is what the instruction reads
                self.stack[-1 - into] = Value(sign, *((b, a) if m[2] else (a, b)), at, on_top=None if into else a, read=b)
                self.mix(self.stack[-1 - into])
                if m[3]:
                    self.pop()
        elif name == "fxch":
            n = int((re.search(r"\((\d)\)", rest) or [0, "1"])[1])
            self.top(n)
            self.stack[-1], self.stack[-1 - n] = self.stack[-1 - n], self.stack[-1]
        elif name == "fchs":
            self.stack[-1:] = [Value("neg", self.top(), None, at)]
        elif name == "fabs":
            self.limited(text, i, at)
            self.stack[-1:] = [Value("abs", self.top(), None, at)]
        elif name in ("fcomp", "fucomp", "fcompi", "fucompi"):
            self.pop()
        elif name in ("fcompp", "fucompp"):
            self.pop(), self.pop()
        elif name in ("fcom", "fnstsw", "test", "cmp", "nop", "wait", "fcomi", "fucomi", "lahf"):
            pass
        elif name.startswith("f"):
            self.stack[-1:] = [self.fresh()]
        elif name == "mov":
            to, source = operands[0], operands[-1]
            if "byte" in line or "word ptr" in line and "dword" not in line:
                return
            if re.fullmatch(r"e\w\w", source):
                value = self.registers.setdefault(source, self.fresh()) if source != "esp" else Value("&", ("stack", self.esp))
            elif "[" in source:
                value = self.load(self.place(source), at)
            else:
                number = int(source, 0) & 0xFFFFFFFF if re.fullmatch(r"-?(0x[0-9a-f]+|\d+)", source) else 0
                value = Value("const", struct.unpack("<f", struct.pack("<I", number))[0], None, at)
            if "[" in to:
                self.store(self.place(to), value, at)
            else:
                self.registers[to] = value
        elif name == "lea" and re.fullmatch(r"e\w\w", operands[0]):
            place = self.place(operands[1])
            self.registers[operands[0]] = Value("&", place) if place else self.fresh()
        elif name == "push":
            value = self.load(self.place(rest), at) if memory else self.registers.setdefault(rest, self.fresh()) \
                if re.fullmatch(r"e\w\w", rest) else self.fresh()
            self.esp -= 4
            self.memory[("stack", self.esp)] = value
        elif name == "pop":
            self.registers[rest] = self.load(("stack", self.esp), at)
            self.esp += 4
        elif name in ("add", "sub") and operands[0] == "esp":
            if re.fullmatch(r"0x[0-9a-f]+|\d+", operands[1]):
                self.esp += int(operands[1], 0) * (1 if name == "add" else -1)
        elif name == "call":
            argument = self.memory.get(("stack", self.esp))
            kept = {p: v for p, v in self.memory.items() if p[0] == "stack"}
            self.memory = kept if operands[0] in self.same_value else {p: v for p, v in kept.items()}
            for register in ("eax", "ecx", "edx"):
                self.registers[register] = self.fresh()
            if operands[0] in self.same_value and argument:
                self.stack.append(argument)
        elif operands and re.fullmatch(r"e\w\w", operands[0]):
            self.registers[operands[0]] = self.fresh()

    def limited(self, text, i, at):
        """A part of the way that is not more than a step: fmul c, fld st(0), fabs, fcomp step, then fld step or -step."""
        way = self.top()
        if way.kind != "*":
            return
        c = next((x for x in (way.a, way.b) if x.kind == "const" and 0 < x.a < 1), None)
        other = way.b if c is way.a else way.a
        if not c or other.kind != "-":
            return
        compare = next((k for k in range(i + 1, min(i + 4, len(text))) if text[k].startswith("fcomp dword ptr [0x")), None)
        if compare is None:
            self.found.setdefault(c.at, "limited")
            return
        limit = self.game.constant(int(re.search(r"0x(\w+)", text[compare])[1], 16))
        self.found.setdefault(c.at, "part")
        self.found.setdefault(self.address[compare], "step")
        for k in range(compare + 1, min(compare + 16, len(text))):
            m = re.fullmatch(r"(?:fld|fsub|fadd) dword ptr \[0x(\w+)\]", text[k])
            value = self.game.constant(int(m[1], 16)) if m else None
            if value is not None and limit and abs(abs(value) - limit) < 1e-9:
                self.found.setdefault(self.address[k], "step")


def flow(game, same_value=()):
    """address: step, onto, part, decay, limited (a part whose largest step is no constant), hidden (cannot be named) or mixed
    (a part of the way whose end is not seen), for all functions of a game (frame_steps.Game). And of the mixed ones the
    share, and how the instruction that adds it up is named."""
    found, sums = {}, {}
    for code in game.functions.values():
        one = Flow(game, same_value)
        one.address = [at for at, _ in code]
        for at, kind in one.run(code).items():
            found.setdefault(at, kind)
        for at, share in one.mixed.items():
            # One of a position's parts is enough to know the others by
            beside = any(kind == "part" and abs(other - at) < 0x80 and one.mixed.get(other, (0,))[0] == share[0]
                         for other, kind in one.found.items())
            if found.setdefault(at, "part" if beside else "mixed") == "mixed":
                sums[at] = share
    return found, sums
