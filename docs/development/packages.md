# Packages and releases

The program is the same with and without a disc, and nothing of the game goes into a package. The CI
(`.github/workflows/build.yml`) builds it with every push, tests what needs no game, and packs it with `tools/package.py`:

| System | Packages |
|---|---|
| Windows x86_64 | installer from Inno Setup (`packaging/windows/installer.iss`) and a zip |
| Linux x86_64 | an AppImage and a tar.gz, built on Ubuntu 22.04 for an old glibc |
| macOS arm64 | the app in a DMG and in a zip, for macOS 11 or newer, signed only ad hoc. `dmgbuild` makes the DMG |

Beside them lies the source of the build in one file, `-source.tar.xz`, with the toolkit, which GitHub's own source
archives leave out, and `checksums.txt` with the SHA-256 of every file, for whoever downloads by hand. The
[launcher](../launcher/updates.md) takes the one GitHub names for each file.

## Nightly

Every push to `main` replaces the pre-release
[nightly](https://github.com/fthomys/heros-tail-recompiled/releases/tag/nightly), once every system is built and its packages
are tried. A push that is overtaken by a later one leaves the later one's in place. The packages of each run are kept with it
for 30 days as well.

## Release

Only a tag `v*` makes one, and only the owner sets it. Its notes are the version's section of
[CHANGELOG.md](../../CHANGELOG.md), `## v0.1.0 (2026-12-31)`, and then `packaging/release-notes.md`. A tag whose version has
no section stops the CI before it builds; only a pre-release, with a hyphen such as `v0.1.0-rc1`, needs none.
`python tools/release_notes.py v0.1.0` prints them before the tag.

The CI then posts the release with its section of the changelog in `#releases` on the project's Discord server, through the webhook in the secret `DISCORD_RELEASES`. A
pre-release is not posted.

The style [Awakened](../architecture/runtime.md#the-style) is not finished and stays out of releases: a tag builds with `-D HT_AWAKENED=OFF`. Then nothing leads to it,
neither its pages, F10 nor RecompLauncher, and the picture is that of the disc whatever `settings.ini` says. A nightly has it. Starting the workflow by hand with `as-release` builds, tests
and packs the same on every system without releasing anything.

## What is in a package

- The program, with OpenSSL (`-D HT_STATIC_OPENSSL=ON`) and on Windows Visual C++'s runtime inside. `package.py` stops when
  it needs a library that a player may not have.
- The folder `translator` with everything that prepares a disc, so that nothing has to be installed. `tools/translator.py`
  puts it together: `recomp`, the toolkit's headers, `config/`, `runtime/library/`, the hooks in `runtime/manual_*.c`, and
  clang with lld from llvm-mingw, by address and checksum in that file. Nothing is written into it later.
- `version.txt`, by which the launcher knows that it can look for [updates](../launcher/updates.md).
- `recomplauncher.json`, for [RecompLauncher](../launcher/recomplauncher.md), but not in the DMG.
- `README.txt`, and `licenses/` with the text of everything built in. `package.py` stops when `packaging/licenses.txt` and
  the texts it copies differ.
- For Linux the desktop entry and the description in `packaging/linux/`. Their name, the id in them and the one
  `runtime/main.c` gives the window have to be the same.

## Pictures

The icon is the logo on a shield, laid out like the title picture that the Xbox showed for the game, with shapes and letters of
our own. Below 48 pixels, as in a taskbar, no word can be read, so those sizes show the dragon's tail as a ring round a gem.
`python tools/icon_art.py` renders both and writes every size into `assets/icon/`. On Windows and Linux it is a plain square.
Current versions of macOS put any other shape than their own on a grey tile, so the Mac gets the same pictures in that shape.
On Linux the window has the shield alone, and the AppImage every size.

The installer and the disk image look like the launcher. The launcher itself shows its valley for them, hidden, and
`tools/package_art.py` puts boxes, letters and parts on it as `ui.c` does and writes the result into `assets/package/`.
Both tools need Pillow and numpy, the icon Blender too; the build only reads the files.

- In the installer the valley is withered at first, wakes up from the gate on as the installation goes on, and the gate is
  open at the end. The words are in `installer.iss`, in English and German.
- In the disk image the app is dragged into the gate, where the Applications folder is. `package.py` has the places.

`tools/installer_test.py` tries the installer on Windows. It builds harmless copies, goes through every page in English and
German on a desktop nobody sees, takes pictures of them in `build/installer-test`, and measures the installation with and
without the window. A message box or a missing file is an error. The CI keeps the pictures as "installer pages".

## Trying one

`tools/package_test.py` installs, mounts or unpacks each package of a folder as a player would, starts the program, has the
packed translator make a small library and the program run it, and removes everything again. The CI does so with every
package. With a disc it goes the whole way:

```
python tools/build.py --program -D HT_STATIC_OPENSSL=ON
python tools/package.py test --out build/package
python tools/package_test.py build/package --disc IMAGE
```
