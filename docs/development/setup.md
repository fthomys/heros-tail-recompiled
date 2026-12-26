# Setup

You need your own disc of the Xbox game as an image, the European or the US one. Put the
`.iso` files into `work/`, where both can lie side by side.

```
git clone --recurse-submodules https://github.com/fthomys/heros-tail-recompiled.git
cd heros-tail-recompiled
make deps
```

`make deps` (`tools/deps.py`) recognises the system and installs the rest;
`python tools/deps.py --list` only shows what it would do.

| System | Needed before | What it installs |
|---|---|---|
| Windows | Python 3.10 or newer, CMake 3.28 or newer, GNU Make, Visual Studio 2022 or newer with "Desktop development with C++" and "C++ Clang tools for Windows" | the Python package `capstone`; says so if a part of Visual Studio is missing |
| Linux | Python 3.10 or newer, GNU Make, Git | the compilers, CMake, Ninja and the headers for the toolkit and SDL3, as far as they are missing, with the package manager of Debian, Ubuntu, Fedora or Arch; `capstone` in `.venv`, and a newer CMake there if the system's is older than 3.28 |
| Read-only Linux: Aurora, Bazzite, Silverblue, SteamOS and others | Distrobox | only `capstone` in `.venv` if every package is there already; otherwise a container `heros-tail-recompiled` with the packages of Fedora, and `make` and `make run` then work in it by themselves |
| macOS with an Apple chip | Xcode's command line tools, Python 3.10 or newer, Homebrew | CMake, Ninja and OpenSSL; `capstone` in `.venv` |

Tried on Windows and on a Mac with an M4; on Linux only the CI builds so far. Without GNU Make on the system,
`python3 tools/deps.py` does the same as `make deps`.

The graphics card needs a driver for Vulkan, Direct3D 12 or Metal.
