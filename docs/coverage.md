# Coverage

From `tools/coverage.py`. Claimed are bytes inside a function, padding is `int3` and `nop`
between them, the rest is switch tables, constants and code no pass has found.

### Europe

| Section | Code | Functions | Claimed | Padding | Rest | Coverage |
|---|---|---|---|---|---|---|
| `.text` | 2507 KiB | 12602 | 2396 KiB | 84 KiB | 26.7 KiB | 98.9% |
| `D3D` | 62 KiB | 267 | 55 KiB | 2 KiB | 5.5 KiB | 90.9% |
| `D3DX` | 115 KiB | 439 | 104 KiB | 0 KiB | 10.9 KiB | 90.5% |
| `XGRPH` | 8 KiB | 33 | 8 KiB | 0 KiB | 0.1 KiB | 99.2% |
| `DSOUND` | 39 KiB | 381 | 37 KiB | 0 KiB | 2.6 KiB | 93.4% |
| `XMV` | 159 KiB | 70 | 132 KiB | 0 KiB | 27.5 KiB | 82.8% |
| `XPP` | 30 KiB | 228 | 29 KiB | 0 KiB | 0.7 KiB | 97.5% |
| **all** | 2921 KiB | 14020 | 2761 KiB | 86 KiB | 74.0 KiB | 97.4% |

943,260 instructions.

### USA

| Section | Code | Functions | Claimed | Padding | Rest | Coverage |
|---|---|---|---|---|---|---|
| `.text` | 2504 KiB | 12589 | 2392 KiB | 84 KiB | 27.1 KiB | 98.9% |
| `D3D` | 62 KiB | 267 | 55 KiB | 2 KiB | 5.5 KiB | 90.9% |
| `D3DX` | 115 KiB | 439 | 104 KiB | 0 KiB | 10.9 KiB | 90.5% |
| `XGRPH` | 8 KiB | 33 | 8 KiB | 0 KiB | 0.1 KiB | 99.2% |
| `DSOUND` | 39 KiB | 381 | 37 KiB | 0 KiB | 2.6 KiB | 93.4% |
| `XMV` | 159 KiB | 70 | 132 KiB | 0 KiB | 27.5 KiB | 82.8% |
| `XPP` | 30 KiB | 229 | 29 KiB | 0 KiB | 0.5 KiB | 98.4% |
| **all** | 2917 KiB | 14008 | 2757 KiB | 86 KiB | 74.1 KiB | 97.4% |

942,461 instructions.

## Functions the analysis cannot see

They are in `config/<version>.seeds.json`:

| Europe | USA | What |
|---|---|---|
| 0x00283820 | 0x00282970 | destroys the object at 0x0044DCC8 when the program ends; only its address is taken, for `atexit` |
| 0x001792A0 | 0x001788B0 | the destructor it jumps to |
| 0x00283D20 | 0x00282E70 | the same for the object at 0x0047B238 |
| 0x001F39C0 | 0x001F2B70 | the destructor it jumps to |

## Without a translation

The toolkit has none for these either. A place that is reached says so once in the log
(`[UNIMPL]`).

| Where (Europe, USA) | Instructions | What it is |
|---|---|---|
| 0x00271173, 0x00270313 | `cli`, `sti` | XAPI at the start: changes one instruction of four old kernels, if it finds it there |
| 0x0027465C, 0x002737FC | `sgdt`, `cli`, `sti`, `ljmp` | XAPI: changes the limit of the code segment. Only called when the kernel's image has a section `INIT` (0x0027110F), and at the end if it was |
| 0x002EDC79, 0x002ECDD9 | `cli`, `sti` | XPP: reads the frame number of the USB host twice without being interrupted |
| 0x000C213A, 0x000CB786, 0x000DE6B6, 0x001DD442, 0x002922F8; USA 0x000ED8ED, 0x001DC5D2, 0x00291458 | `aam`, `arpl`, `bound` and the like | no code: tables of a switch, taken for a function by the filler before them |
