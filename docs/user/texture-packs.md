# Texture packs

A texture pack is a folder of pictures that the game draws in place of its own textures, at any size up to 4096
pixels. None comes with the program. The launcher makes one from your disc on the page Textures, under
[Remaster](../launcher/remaster.md), or you make your own from the game's textures.

## Where they go

Packs live in the user folder:

| System | User folder |
|---|---|
| Windows | `%LOCALAPPDATA%\Heros Tail Recompiled` |
| Linux | `~/.local/share/heros-tail-recompiled` |
| macOS | `~/Library/Application Support/Heros Tail Recompiled` |

Each pack is a folder in `Texture packs`, with a PNG file for each texture it changes:

```
Texture packs/
    My pack/
        panel-0EE31E2C.png
        characters/
            Spyro in blue-64FB3A00.png
```

Only the eight letters and digits at the end of a file name say which texture it is. What stands before them is yours
to change, as long as something other than a letter or digit separates the two.

## Choosing one

The page Textures of the launcher lists the packs. F9 switches while you play: each pack by itself, with several also all of them together, and off. The title bar of the
window says which one it is. The program remembers the choice.

F9 reads the folder again, so a new pack or a changed picture needs no restart.

## Making a pack

1. Write out every texture of your disc, in the launcher under Textures or with `--save-textures`. They land in the folder `Textures of the game` in the
   user folder, more than 2000 files. Or play with "Write out while playing" on (`--write-textures 1`): then only what the game shows lands there.
   Files that are there already stay.
2. Change the pictures in any image editor, or make them larger with an upscaler. Keep the shape: a picture of 128 by
   64 can become 512 by 256, not 512 by 512.
3. Put the changed pictures into a folder of your own in `Texture packs`. Folders inside it are fine, four levels deep.
4. Press F9 in the game.

Transparent parts of a PNG stay transparent. Many of the game's textures are black where they are transparent, which
an upscaler can turn into dark edges: give those parts the colour of their neighbours first.

A pack works with both discs. All but about ten pictures are the same on the American and the European one.

The keys and buttons that the program draws itself ([running.md](../development/running.md#settings)) cannot be
changed by a pack.

## When two packs have the same picture

Loose files directly in `Texture packs` come first, then the packs in the order of their folder names. To put a pack
first, give its folder a name that sorts before the others, such as `1 My pack`.

## Graphics memory

A pack's pictures sit on the graphics card without compression. A picture of 2048 by 2048 takes about 22 MB there with
its smaller levels, one of 4096 by 4096 about 90 MB. A picture the game has not drawn for 1200 frames, 20 to 24 seconds,
leaves the card again.

## Sharing

The pictures in `Textures of the game` are the game's own, and so is a pack made from them, also when it is made larger.
Keep them on your computer and do not pass them on.
