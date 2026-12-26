# Texture packs

How to make and use one is in [texture-packs.md](../user/texture-packs.md).

The game loads an archive to memory as it is on the disc ([archives.md](../game-notes/archives.md)). Once a pack is
chosen or textures are written out, `gpu/disc_textures.c` reads all archives on a thread of its own, and
`gpu/texture_packs.c` keeps a hash of the first level of each picture. The renderer hashes the first level it is given,
once per upload, and so knows everything it draws from the disc. Before that nothing is read.

A name is `<archive>-<number>`: the first archive by name that has the picture, and the CRC-32 of its width and height,
16 bits each, and its first level. The number of a picture inside its archive would not do, as it differs between the
discs. The frames of a moving picture are pictures of their own.

| In the user folder | What |
|---|---|
| `Texture packs/<pack>/<anything>-<number>.png` | drawn in place of that texture, with its mipmaps made on the card and always used, also where the game has one level only. Loose files in `Texture packs/` come first, then the packs by name, and folders in a pack are searched to four levels. The first picture of a number counts |
| `Textures of the game/<name>.png` | with `write-textures` what the game draws, with `--save-textures` or from the launcher every texture of the disc; files there stay |

The pictures are read and decoded on that thread; until one is ready, the game's own texture is drawn. One the game has
not drawn for 1200 frames goes off the card. `texture-packs` 1 draws all packs, and any value above it one of them:
`texture_pack_key()` of its folder's name, so that it stays the same pack when others come or go.

What `textures_show()` puts at an address, such as the picture of a key, comes before a pack.
