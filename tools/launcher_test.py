"""Try what the launcher does without its window: setting a disc up and playing it.

    python tools/launcher_test.py                 every case, on the first disc in work/
    python tools/launcher_test.py usa prepare play  only these, on this disc

`wrong` offers files that are no disc, another game, and a version of the game nobody knows. `prepare` sets the disc up from its image, is killed on
the way, which has to end the translator too, goes on, and is asked again. `play` starts the
game without a window and ends it. `old` gives the game a library that is not its own: it has to
be made again without asking, and the game started after that. Everything is written into
build/launcher-test/<version>, which goes away when all is fine.
"""

import argparse
import re
import shutil
import struct
import subprocess
import sys
import time

from run import ROOT, take_version

SUFFIX = ".exe" if sys.platform == "win32" else ""
PROGRAMS = ROOT / "build" / "release" / "bin"
LIBRARY = {"win32": "game.dll", "darwin": "game.dylib"}.get(sys.platform, "game.so")
CASES = ["wrong", "prepare", "play", "old"]


def need(condition, what):
    if not condition:
        raise SystemExit(f"launcher_test: {what}")


def folders(place):
    return ["--home", place / "home", "--user-dir", place / "user"]


def start(place, *arguments):
    return subprocess.Popen([PROGRAMS / f"heros-tail-recompiled{SUFFIX}", *arguments, *folders(place)], text=True, cwd=ROOT,
                            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, encoding="utf-8", errors="replace")


def finish(place, *arguments):
    process = start(place, *arguments)
    lines = process.communicate(timeout=900)[0].splitlines()
    return process.returncode, lines


def log(place):
    path = place / "user" / "heros-tail-recompiled.log"
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def until(place, pattern, seconds, process):
    end = time.monotonic() + seconds
    while time.monotonic() < end and process.poll() is None:
        if re.search(pattern, log(place)):
            return True
        time.sleep(0.2)
    return False


def translators(place):
    """Those that work in this folder. Not asked for on Windows."""
    if sys.platform == "win32":
        return []
    return subprocess.run(["pgrep", "-f", f"recomp prepare.*{place}"], capture_output=True, text=True).stdout.split()


def image_of(version):
    for image in sorted((ROOT / "work").glob("*.iso")):
        found = subprocess.run([PROGRAMS / f"recomp{SUFFIX}", "disc", "version", image], capture_output=True, text=True)
        if found.stdout.strip() == version:
            return image
    raise SystemExit(f"launcher_test: no image of the disc {version} in work/")


def changed_disc(place, version, field):
    """The beginning of the image, up to its default.xbe, with another number at this place of the certificate."""
    with open(image_of(version), "rb") as image:
        data = bytearray(image.read(8 << 20))
    xbe = data.index(b"XBEH")
    base, = struct.unpack_from("<I", data, xbe + 0x104)
    certificate, = struct.unpack_from("<I", data, xbe + 0x118)
    data[xbe + certificate - base + field] ^= 0x10
    path = place / f"changed-{field:x}.iso"
    path.write_bytes(data)
    return path


def case_wrong(place, version):
    title, number = 0x8, 0xAC
    for wrong, says in ((ROOT / "README.md", ""), (ROOT / "no-such-file.iso", ""), (ROOT / "docs", ""),
                        (changed_disc(place, version, title), "This disc is not"), (changed_disc(place, version, number), "This is Spyro")):
        code, lines = finish(place, "--prepare", f"--game={wrong}")
        need(code and lines[-1].startswith(f"wrong-input game {says}"), f"{wrong.name}: code {code}, {lines[-1:]}")
        print(f"  {wrong.name}: {lines[-1][17:]}")
    need(finish(place, "--prepare")[0] == 1, "prepared without a disc")
    need(finish(place, "--play")[0] == 4, "played without a disc")


def case_prepare(place, version):
    image, seen = image_of(version), 0.0
    process = start(place, "--prepare", f"--game={image}")
    for line in process.stdout:
        now = float(line.split()[1])
        need(now >= seen, f"goes back from {seen} to {now}")
        seen = now
        if seen > 0.4:
            break
    need(seen > 0.4, "ended before it could be killed")
    process.kill()
    process.communicate()
    end = time.monotonic() + 10
    while translators(place) and time.monotonic() < end:
        time.sleep(0.2)
    need(not translators(place), "the translator goes on without the launcher")
    need(not (place / "user" / "prepared.txt").exists(), "killed, and counts as ready")
    for what, arguments in (("goes on", [f"--game={image}"]), ("again without the image", []), ("again with it", [f"--game={image}"])):
        begin = time.monotonic()
        code, lines = finish(place, "--prepare", *arguments)
        need(code == 0 and lines[-1].startswith("progress 1.000 "), f"{what}: code {code}, {lines[-2:]}")
        print(f"  {what}: {time.monotonic() - begin:.1f} s, {lines[-1][15:]}")


def end_all(place, process):
    """The launcher and whatever it started in this folder."""
    if sys.platform == "win32":
        subprocess.run(["taskkill", "/T", "/F", "/PID", str(process.pid)], capture_output=True)
    else:
        subprocess.run(["pkill", "-9", "-f", "--", f"--(play|game) .*{place}/"], capture_output=True)
    process.communicate(timeout=20)


def play(place, version, seconds):
    # That of the run before would answer at once.
    (place / "user" / "heros-tail-recompiled.log").unlink(missing_ok=True)
    process = start(place, "--play", "--headless", "--mute", "--anti-aliasing", "2")
    try:
        return watch_game(place, version, seconds, process)
    finally:
        end_all(place, process)


def watch_game(place, version, seconds, process):
    running = until(place, r"\[BOOT\] settings: .* anti-aliasing 2 ", seconds, process) and until(place, "SetDisplayMode", 20, process)
    text = log(place)
    # Every start of the game, also the one after its library was made again.
    starts = re.findall(r'start (".*"--game".*)', text)
    need(starts and all('"--headless"' in line and '"--mute"' in line for line in starts), "the game lost what it was given")
    need(running, f"the game did not get to its picture:\n{text[-1500:]}")
    need(f"[BOOT] {version} version" in text, "another disc was played")
    need(" error [" not in text, "the log has an error")
    return text


def case_play(place, version):
    play(place, version, 20)


def case_old(place, version):
    library = place / "home" / "gen" / version / LIBRARY
    need(library.is_file(), "the case old needs prepare before it")
    # As after an update: a library the program refuses, and nothing compiled that still fits.
    library.write_bytes(b"not a library")
    (library.parent / "objects" / "state.json").unlink()
    begin = time.monotonic()
    text = play(place, version, 300)
    need("game ended with 3" in text and f"@done {version}" in text, "the library was not made again")
    print(f"  made again and started after {time.monotonic() - begin:.0f} s")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("cases", nargs="*", metavar="[VERSION] CASE", help=", ".join(CASES))
    version, cases = take_version(parser.parse_args().cases)
    need(set(cases) <= set(CASES), f"the cases are {', '.join(CASES)}")
    place = ROOT / "build" / "launcher-test" / version
    if not cases or "prepare" in cases:
        shutil.rmtree(place, ignore_errors=True)
    place.mkdir(parents=True, exist_ok=True)
    for case in cases or CASES:
        begin = time.monotonic()
        print(case, flush=True)
        globals()[f"case_{case}"](place, version)
        print(f"  fine, {time.monotonic() - begin:.0f} s", flush=True)
    if not cases:
        shutil.rmtree(place)


if __name__ == "__main__":
    main()
