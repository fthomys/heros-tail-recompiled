# Building

```
make                      # translate every disc in work/ and build
python tools/build.py --program      # only the program and the translator, no game needed
```

| Command | Does |
|---|---|
| `make`, `make GAME=usa` | every disc in `work/`, or one version |
| `make run`, `make run GAME=usa` | builds and starts one version: the first in `work/`, Europe before USA, or the one named |
| `make JOBS=6` | fewer compilers at once, when memory runs short |
| `make PRESET=abi-check` | checks stack and registers at every guest call, slow |
| `make translate` | the translator, then only the C code, in `gen/` |
| `make report` | the numbers for [coverage.md](../coverage.md) |
| `make check` | dashes, dead links, files of the game |
| `make clean`, `make clean-gen` | removes `build/`, `gen/` |

`make` calls `tools/recompile.py` and `tools/build.py`, which work without it as well;
`recompile.py` needs `recomp`, which `build.py --program` builds. `build.py` finds Visual
Studio by itself, so any shell will do. It makes the program,
`build/<preset>/bin/heros-tail-recompiled`, with the system's compiler, and with
`recomp compile` a library with the code of each disc, `gen/<version>/game.dll` (`.so`,
`.dylib`), with clang. Three quarters of the cores are used unless `JOBS` says otherwise.

| `tools/build.py` | |
|---|---|
| `--fresh` | CMake looks at the compiler anew. Builds everything again, SDL and the rest included |
| `--verbose` | every call of the compiler |
| `--no-test` | without the test that needs no disc (`ctest --preset release`): `sound-check` |

The first build downloads SDL3, glslang, SPIRV-Cross and Capstone
(`cmake/Dependencies.cmake`). The log of a translation is `gen/<version>/recompile.log`.
