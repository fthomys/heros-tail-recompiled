# Coverage

From `tools/coverage.py`. Claimed are bytes inside a function, padding is `int3` and `nop`
between them, the rest is switch tables, constants and code no pass has found.

### Europe

| Section | Code | Functions | Claimed | Padding | Rest | Coverage |
|---|---|---|---|---|---|---|
| `.text` | 2507 KiB | 12598 | 2396 KiB | 84 KiB | 26.8 KiB | 98.9% |
| `D3D` | 62 KiB | 267 | 55 KiB | 2 KiB | 5.5 KiB | 90.9% |
| `D3DX` | 115 KiB | 439 | 104 KiB | 0 KiB | 10.9 KiB | 90.5% |
| `XGRPH` | 8 KiB | 33 | 8 KiB | 0 KiB | 0.1 KiB | 99.2% |
| `DSOUND` | 39 KiB | 381 | 37 KiB | 0 KiB | 2.6 KiB | 93.4% |
| `XMV` | 159 KiB | 70 | 132 KiB | 0 KiB | 27.5 KiB | 82.8% |
| `XPP` | 30 KiB | 228 | 29 KiB | 0 KiB | 0.7 KiB | 97.5% |
| **all** | 2921 KiB | 14016 | 2761 KiB | 86 KiB | 74.1 KiB | 97.4% |

943,260 instructions.

### USA

| Section | Code | Functions | Claimed | Padding | Rest | Coverage |
|---|---|---|---|---|---|---|
| `.text` | 2504 KiB | 12585 | 2392 KiB | 84 KiB | 27.1 KiB | 98.9% |
| `D3D` | 62 KiB | 267 | 55 KiB | 2 KiB | 5.5 KiB | 90.9% |
| `D3DX` | 115 KiB | 439 | 104 KiB | 0 KiB | 10.9 KiB | 90.5% |
| `XGRPH` | 8 KiB | 33 | 8 KiB | 0 KiB | 0.1 KiB | 99.2% |
| `DSOUND` | 39 KiB | 381 | 37 KiB | 0 KiB | 2.6 KiB | 93.4% |
| `XMV` | 159 KiB | 70 | 132 KiB | 0 KiB | 27.5 KiB | 82.8% |
| `XPP` | 30 KiB | 229 | 29 KiB | 0 KiB | 0.5 KiB | 98.4% |
| **all** | 2917 KiB | 14004 | 2757 KiB | 86 KiB | 74.1 KiB | 97.4% |

942,461 instructions.

No function had to be named to the analysis yet: both seed files are empty.
