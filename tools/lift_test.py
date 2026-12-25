"""Run instructions translated by recomp lift against the real processor.

    python tools/lift_test.py              needs a computer with an x86-64 processor
    python tools/lift_test.py --keep       leaves the files in build/lift-test/

tools/compare_stages.py shows that our translator writes what the toolkit does, this one
that the C code means what the instruction does: scalar SSE, its comparisons with every
condition, also with values that are no numbers, and whole numbers compared, each read by
jcc, setcc, cmovcc and lahf. The same source is assembled for this computer and as a small
program for recomp, and every function has to give the same answer. Nothing of the game is
in it. pushfd, popfd and operands in memory are left out: there is no guest memory here.
"""

import argparse
import ctypes
import itertools
import json
import mmap
import os
import platform
import shutil
import struct
import subprocess
import sys
from pathlib import Path

from toolkit import translator_program

ROOT = Path(__file__).resolve().parent.parent
FOLDER = ROOT / "build" / "lift-test"
BASE = 0x11000
CONDITIONS = "a ae b be e ne g ge l le s ns o no p np".split()
# How each value gets into a register without memory: the quotient of two whole numbers, times a third.
FLOATS = {"0": (0, 1, 1), "-0": (0, 1, -1), "1": (1, 1, 1), "-1.5": (3, 2, -1), "1/3": (1, 3, 1),
          "2^31": (-2147483648, 1, -1), "16777217": (16777217, 1, 1), "inf": (1, 0, 1), "-inf": (1, 0, -1),
          "nan": (0, 0, 1)}
NUMBERS = (0, 1, -1, 5, 0x7FFFFFFF, -0x80000000)


def load(register, value):
    top, bottom, factor = FLOATS[value]
    return [f"mov eax, {top}", f"cvtsi2ss {register}, eax", f"mov eax, {bottom}", "cvtsi2ss xmm5, eax",
            f"divss {register}, xmm5", f"mov eax, {factor}", "cvtsi2ss xmm5, eax", f"mulss {register}, xmm5"]


def consumers(compare):
    """Every way to ask for the flags `compare` leaves, one bit of ecx after the other. Only
    instructions that change no flag stand between the questions."""
    lines, label = ["mov ecx, 0", compare], itertools.count()
    for condition in CONDITIONS:
        lines += [f"set{condition} dl", "movzx edx, dl", "lea ecx, [edx + ecx*2]"]
    lines += ["mov esi, ecx", "mov ecx, 0", compare]
    for condition in CONDITIONS:
        lines += ["mov edx, 0", "mov eax, 1", f"cmov{condition} edx, eax", "lea ecx, [edx + ecx*2]"]
    lines += ["xor esi, ecx", "imul esi, esi, 31", "mov ecx, 0", compare]
    for condition in CONDITIONS:
        name = f"1{next(label)}"
        lines += ["mov edx, 1", f"j{condition} {name}f", "mov edx, 0", f"{name}:", "lea ecx, [edx + ecx*2]"]
    # The auxiliary carry, bit 4, is not modelled.
    lines += ["xor esi, ecx", "imul esi, esi, 31", compare, "lahf", "movzx eax, ah", "and eax, 0xEF", "add esi, eax",
              "mov ecx, 0", compare, "lahf", "test ah, 0x44", "setp cl", "imul esi, esi, 31", "add esi, ecx"]
    return lines


def joined(value, other):
    """Two ways into one place, each with the operands the other way round."""
    return [*load("xmm0", value), *load("xmm1", other), "mov edx, 0", "mov ecx, 3", "20:", "test ecx, 1", "je 21f",
            "comiss xmm0, xmm1", "jmp 22f", "21:", "ucomiss xmm1, xmm0", "22:", "jbe 23f", "add edx, 5", "23:",
            "lea edx, [edx*2 + 1]", "dec ecx", "jne 20b", "mov esi, edx"]


def result(operation, value, other):
    """The sum and so on, as a whole number in two sizes, and how it compares."""
    return [*load("xmm0", value), *load("xmm1", other), f"{operation} xmm0, xmm1", "cvttss2si esi, xmm0",
            "mov eax, 4096", "cvtsi2ss xmm2, eax", "movaps xmm3, xmm0", "mulss xmm3, xmm2", "cvttss2si eax, xmm3",
            "imul esi, esi, 31", "add esi, eax", "comiss xmm0, xmm1", "lahf", "movzx eax, ah", "imul esi, esi, 31",
            "add esi, eax"]


def cases():
    pairs = list(itertools.product(FLOATS, repeat=2))
    for value, other in pairs:
        for compare in ("comiss", "ucomiss"):
            yield (f"{compare} {value}, {other}",
                   [*load("xmm0", value), *load("xmm1", other), *consumers(f"{compare} xmm0, xmm1")])
        for operation in ("addss", "subss", "mulss", "divss"):
            yield f"{operation} {value}, {other}", result(operation, value, other)
        yield f"joined {value}, {other}", joined(value, other)
    for value, other in itertools.product(NUMBERS, repeat=2):
        for compare in ("cmp", "test"):
            yield (f"{compare} {value}, {other}",
                   [f"mov edi, {value}", f"mov ebx, {other}", *consumers(f"{compare} edi, ebx")])


def source(all_cases, native):
    """Every function starts on 16 bytes; here it keeps the registers that belong to its caller."""
    keep, give = (["push rbx", "push rsi", "push rdi"], ["pop rdi", "pop rsi", "pop rbx"]) if native else ([], [])
    lines = [".intel_syntax noprefix", ".text"]
    for number, (_, body) in enumerate(all_cases):
        lines += [".balign 16, 0xCC", f"case{number}:", *keep, *body, "mov eax, esi", *give, "ret"]
    return "\n".join([*lines, ""])


def find_clang():
    end = ".exe" if sys.platform == "win32" else ""
    if os.environ.get("HT_CLANG"):
        return Path(os.environ["HT_CLANG"]) / f"clang{end}"
    if found := shutil.which("clang"):
        return found
    if sys.platform == "win32":
        vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio" / "Installer" / "vswhere.exe"
        found = subprocess.run([vswhere, "-latest", "-products", "*", "-find", r"VC\Tools\Llvm\x64\bin\clang.exe"],
                               capture_output=True, text=True).stdout.strip()
    if not found:
        raise SystemExit("No clang found.")
    return found


def assemble(clang, name, text, target):
    """The machine code, and where each case starts in it."""
    path = FOLDER / name
    path.write_text(text, encoding="utf-8")
    subprocess.run([clang, f"--target={target}", "-c", path, "-o", path.with_suffix(".o")], check=True)
    data = path.with_suffix(".o").read_bytes()
    wide = data[4] == 2
    table, = struct.unpack_from("<Q" if wide else "<I", data, 0x28 if wide else 0x20)
    size, count, names = struct.unpack_from("<3H", data, 0x3A if wide else 0x2E)
    sections = [struct.unpack_from("<IIQQQQIIQQ" if wide else "<10I", data, table + size * i) for i in range(count)]
    text_of = lambda section, at: data[section[4] + at:data.index(b"\0", section[4] + at)].decode()
    code = next(s for s in sections if text_of(sections[names], s[0]) == ".text")
    symbols = next(s for s in sections if s[1] == 2)
    starts = {}
    for at in range(symbols[4], symbols[4] + symbols[5], symbols[9]):
        if wide:
            label, _, _, _, value, _ = struct.unpack_from("<IBBHQQ", data, at)
        else:
            label, value, _, _, _, _ = struct.unpack_from("<IIIBBH", data, at)
        starts[text_of(sections[symbols[6]], label)] = value
    return data[code[4]:code[4] + code[5]], [starts[f"case{i}"] for i in range(sum(n.startswith("case") for n in starts))]


def run_here(code, starts):
    """What the processor answers."""
    if sys.platform == "win32":
        kernel = ctypes.windll.kernel32
        kernel.VirtualAlloc.restype = ctypes.c_void_p
        kernel.VirtualAlloc.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint32, ctypes.c_uint32]
        address = kernel.VirtualAlloc(None, len(code), 0x3000, 0x40)
        ctypes.memmove(address, code, len(code))
    else:
        room = mmap.mmap(-1, len(code), prot=mmap.PROT_READ | mmap.PROT_WRITE | mmap.PROT_EXEC)
        room.write(code)
        run_here.room = room
        address = ctypes.addressof(ctypes.c_char.from_buffer(room))
    return [ctypes.CFUNCTYPE(ctypes.c_uint32)(address + start)() for start in starts]


def translate(recomp, code, starts):
    """recomp makes a library of it; returns the names of the functions."""
    home = FOLDER / "home"
    lifted = home / "gen" / "check" / "src"
    lifted.mkdir(parents=True)
    (FOLDER / "check.xbe").write_bytes(b"XBEH".ljust(0x1000, b"\0") + code)
    (FOLDER / "check.json").write_text(json.dumps({
        "base_address": "0x00010000", "image_size": BASE - 0x10000 + len(code) + 0x1000, "entry_point": f"{BASE:#010x}",
        "kernel_imports": [], "sections": [{"name": ".text", "virtual_addr": f"{BASE:#010x}", "virtual_size": len(code),
                                            "raw_addr": "0x00001000", "raw_size": len(code), "executable": True}]}))
    (FOLDER / "seeds.json").write_text(json.dumps([{"start": f"0x{BASE + start:08X}", "note": "case"} for start in starts]))
    quiet = {"check": True, "stdout": subprocess.DEVNULL}
    subprocess.run([recomp, "disasm", FOLDER / "check.xbe", "--analysis-json", FOLDER / "check.json", "-o", home,
                    "--seed-functions", FOLDER / "seeds.json"], **quiet)
    subprocess.run([recomp, "lift", FOLDER / "check.xbe", "--analysis-json", FOLDER / "check.json", "--functions",
                    home / "functions.json", "--gen-dir", lifted, "--split", "100", "--game-name", "check"], **quiet)
    found = {int(f["start"], 16): f["name"] for f in json.loads((home / "functions.json").read_text(encoding="utf-8"))}
    return home, lifted, [found[BASE + start] for start in starts]


def write_entry(lifted, names, answers):
    """An entry point that answers 42, or 1000 and the number of the first case that is wrong."""
    (lifted / "library_info.h").write_text('#define LIBRARY_XBE_SHA256 "check"\n')
    (lifted / "library_hooks.c").write_text(
        '#include "game_library.h"\n\nconst GameLibraryHook library_hooks[] = { { 0 } };\n')
    for path in lifted.glob("recomp_dispatch*.c"):
        path.unlink()
    # The first case lies at the entry point and is called like it.
    for path in lifted.glob("recomp_*"):
        path.write_text(path.read_text(encoding="utf-8").replace("xbe_entry_point", "first_case"), encoding="utf-8")
    names = [name.replace("xbe_entry_point", "first_case") for name in names]
    rows = "".join(f"    {{ {name}, 0x{answer:08X}u }},\n" for name, answer in zip(names, answers))
    (lifted / "entry.c").write_text(f'''#include "recomp_types.h"
#include "recomp_funcs.h"

static const struct {{ void (*function)(void); uint32_t answer; }} cases[] = {{
{rows}}};

int recomp_dispatch_init(void) {{ return 1; }}
recomp_func_t recomp_lookup(uint32_t va) {{ return 0; }}
void xbe_entry_point(void)
{{
    for (uint32_t i = 0; i < sizeof cases / sizeof *cases; i++) {{
        cases[i].function();
        if (g_eax != cases[i].answer) {{
            g_eax = 1000 + i;
            return;
        }}
    }}
    g_eax = 42;
}}
''')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--keep", action="store_true")
    args = parser.parse_args()
    if platform.machine().lower() not in ("amd64", "x86_64"):
        sys.exit("This computer cannot run the instructions itself.")
    recomp = translator_program()
    program = recomp and recomp.with_name(recomp.name.replace("recomp", "heros-tail-recompiled"))
    if not recomp or not program.exists():
        sys.exit("Build the program first: python tools/build.py --program")
    shutil.rmtree(FOLDER, ignore_errors=True)
    FOLDER.mkdir(parents=True)
    all_cases, clang = list(cases()), find_clang()
    answers = run_here(*assemble(clang, "here.s", source(all_cases, True), "x86_64-unknown-linux-gnu"))
    home, lifted, names = translate(recomp, *assemble(clang, "guest.s", source(all_cases, False), "i386-unknown-linux-gnu"))
    write_entry(lifted, names, answers)
    subprocess.run([recomp, "compile", "check", "--home", home], check=True, stdout=subprocess.DEVNULL)
    library = next(path for path in lifted.parent.glob("game.*") if path.suffix in (".dll", ".so", ".dylib"))
    done = subprocess.run([program, "--test-library", library], capture_output=True, text=True)
    answer = int(done.stdout.split()[-1]) if done.stdout.split() else -1
    if answer != 42:
        case = all_cases[answer - 1000][0] if answer >= 1000 else done.stdout + done.stderr
        print(f"Wrong: {case} ({names[answer - 1000] if answer >= 1000 else 'no answer'}), see {FOLDER}")
        return 1
    print(f"{len(all_cases)} functions answer as the processor does")
    if not args.keep:
        shutil.rmtree(FOLDER)
    return 0


if __name__ == "__main__":
    sys.exit(main())
