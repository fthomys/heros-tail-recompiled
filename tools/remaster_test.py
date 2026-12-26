"""Go through the launcher's remaster without showing a window, with a stand-in for the net.

    python tools/remaster_test.py                    everything, a few minutes
    python tools/remaster_test.py UltraSharp offline only these

Cases are the names of the models, `goes-on` after Cancel, `offline` and `damaged`. What the launcher
downloads is fetched once into build/upscaler-files/, from the addresses in runtime/launcher/remaster.c.
Each case has a scratch user folder in build/remaster-test/ with a picture of the last page. A disc has to
be translated in this checkout.
"""

import argparse
import functools
import http.server
import os
import re
import shutil
import subprocess
import sys
import threading
import urllib.request

from run import ROOT, read_bmp, version_here, write_png

OUT, FILES = ROOT / "build" / "remaster-test", ROOT / "build" / "upscaler-files"
PROGRAM = ROOT / "build" / "release" / "bin" / ("heros-tail-recompiled" + (".exe" if sys.platform == "win32" else ""))
MODELS = ["HDCube 3", "Nomos8kSC", "UltraSharp", "Remacri"]
CASES = [*MODELS, "goes-on", "offline", "damaged"]
TO_CHOICE = ["choose TEXTURES", "until textures", "wait 200", "choose REMASTER", "wait 200"]
LACKS = 12      # textures of the pack that are to be made; for the rest empty files are there


def fetch():
    FILES.mkdir(parents=True, exist_ok=True)
    source = (ROOT / "runtime" / "launcher" / "remaster.c").read_text(encoding="utf-8")
    names = dict(re.findall(r'#define (\w+) "(https://[^"]+)"', source))
    system = {"win32": "windows", "darwin": "macos"}.get(sys.platform, "ubuntu")
    urls = [f"{names['RELEASE']}{system}.zip", names["VENOMALIA"],
            *(names[name] + end for name in ("KIM", "UPSCAYL", "CUSTOM") for end in (".param", ".bin"))]
    for url in urls:
        path = FILES / url.rsplit("/", 1)[1]
        if not path.exists():
            print("fetching", url, flush=True)
            draft = path.with_name(path.name + ".new")
            urllib.request.urlretrieve(url, draft)
            draft.rename(path)


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


def serve(folder):
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=str(folder)))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return f"http://127.0.0.1:{server.server_port}"


def texture_names(version):
    """Of every texture of the disc, as the program writes them out."""
    folder = OUT / "names"
    if not folder.exists():
        subprocess.run([PROGRAM, "--game", ROOT / "work" / version, "--save-textures", "--user-dir", folder],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
    return sorted(path.name for path in (folder / "Textures of the game").glob("*.png"))


def go(case, version, url, steps, model=None):
    """The user folder, and what the launcher's log says of the remaster."""
    folder = OUT / case.replace(" ", "-")
    shutil.rmtree(folder, ignore_errors=True)
    user = folder / "user"
    user.mkdir(parents=True)
    (user / "settings.ini").write_text(f"language = 1\ndisc = {['europe', 'usa'].index(version) + 1}\n", encoding="utf-8")
    if model:
        pack = user / "Texture packs" / f"Remaster {model}"
        pack.mkdir(parents=True)
        for name in texture_names(version)[LACKS:]:
            (pack / name).touch()
    shot, script = folder / "page.bmp", folder / "script.txt"
    script.write_text("\n".join([*steps, f"shot {shot.as_posix()}", "wait 200", "quit", ""]), encoding="utf-8")
    environment = {**os.environ, "HT_HIDE_WINDOW": "1", "HT_UPSCALER_URL": url, "HT_LAUNCHER_SCRIPT": str(script)}
    subprocess.run([PROGRAM, "--user-dir", user, "--home", ROOT], env=environment, timeout=300,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    write_png(shot.with_suffix(".png"), *read_bmp(shot))
    shot.unlink()
    log = (user / "heros-tail-recompiled.log").read_text(encoding="utf-8", errors="replace")
    return user, [line for line in log.splitlines() if "[remaster]" in line]


def try_case(case, version, good, bad):
    load = ["choose LOAD_AND_TEST", "wait 300", "until rested", "wait 300"]
    if case in ("offline", "damaged"):
        url, number = ("http://127.0.0.1:9", 1) if case == "offline" else (bad, 2)
        user, log = go(case, version, url, TO_CHOICE + load)
        return any(f"failed ({number})" in line for line in log) and not list(user.glob("Upscaler/*.*")), log
    model = MODELS[0] if case == "goes-on" else case
    work = ["choose BEGIN", "wait 300", "until rested", "wait 300"]
    steps = [*TO_CHOICE, *["choose MODEL", "wait 100"] * MODELS.index(model), *load]
    if case == "goes-on":
        steps += ["choose BEGIN", "wait 5000", "choose CANCEL", "until rested", "wait 300", "choose TEST", "wait 300", "until rested", "wait 300"]
    user, log = go(case, version, good, steps + work, model)
    pack = user / "Texture packs" / f"Remaster {model}"
    made = [f for f in pack.glob("*.png") if f.stat().st_size]
    whole = len(made) == LACKS and all(f.read_bytes().endswith(b"IEND\xaeB`\x82") for f in made)
    cancelled = any(line.endswith("cancelled") for line in log)
    switched_on = "texture-packs = 0" not in (user / "settings.ini").read_text(encoding="utf-8")
    return (whole and switched_on and any("is complete" in line for line in log) and cancelled == (case == "goes-on")
            and not (user / "Upscaler" / "work").exists()), log


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("cases", nargs="*", metavar="CASE")
    args = parser.parse_args()
    if unknown := set(args.cases) - set(CASES):
        parser.error(f"no case {', '.join(sorted(unknown))}")

    version = version_here()
    fetch()
    wrong = OUT / "wrong-files"
    shutil.rmtree(wrong, ignore_errors=True)
    wrong.mkdir(parents=True)
    for file in FILES.iterdir():
        (wrong / file.name).write_text("not it\n", encoding="utf-8")
    good, bad = serve(FILES), serve(wrong)
    failed = 0
    for case in args.cases or CASES:
        fine, log = try_case(case, version, good, bad)
        print(f"{case}: {'as it should be' if fine else 'WRONG'}", flush=True)
        if not fine:
            failed += 1
            print("   " + "\n   ".join(log), flush=True)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
