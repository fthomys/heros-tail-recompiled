# The discs

| | Europe | USA |
|---|---|---|
| Languages, after the names the images go by | English, French, German, Spanish, Italian, Dutch | none named, probably English |
| `default.xbe` sha256 | `f30c0e8c...` | `cfd42092...` |
| Built (UTC) | 2004-09-24 16:20:47 | 2004-09-10 16:21:10 |
| Certificate version | 2 | 1 |
| Region | Rest of World | North America, Japan, Rest of World |
| Size of the image | 1,640,038,400 bytes | 915,537,920 bytes |

The full hashes are in `config/<version>.json`. Both have the title ID 0x56550034, the
XDK 1.0.5849, and the same 114 kernel imports in the same order. The SHA-1 of every
section matches the one in the header, so nobody changed these two copies.

## Files

Everything but `default.xbe` and `BadDisk_512x512.bmp` is in `Spyro/Binary/_bin_xb/`.

| File | Europe | USA |
|---|---|---|
| `BuildData/Filelist.000` and on, the archives | 7 parts | 3 parts |
| `BuildData/Filelist.bin`, the index | yes | yes |
| `BuildData/Filelist.cfi`, purpose unknown | yes | yes |
| `BuildData/Filelist.txt`, the index as text | no | yes, 432 entries |
| films (`.xmv`): `NVUGlogo`, `eurocom`, `pspyro`, `nspyro`, `pcrash`, `ncrash` | yes | yes |
| film `psierra` | yes | no |

`Filelist.txt` gives the name, length, version, hash and place of each file in the
archives: 323 `.edb` (models, maps, textures), 106 `.sfx` (music and sound), and
`panel.bin`, `titles.bin` and `publisherlevellist.txt`. The European disc needs
`Filelist.bin` read; the hashes of the US disc probably give the names.

`p` and `n` at the start of the films' names probably stand for PAL and NTSC.

The program asks for `d:\Spyro\Binary\_bin_XB\...`, with upper case letters the disc does
not have.
