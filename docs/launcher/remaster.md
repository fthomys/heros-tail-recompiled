# The remaster

"Remaster" on the page Textures makes a [texture pack](../user/texture-packs.md) from the chosen disc, four times as
large, with an upscaler on the graphics card. While it works, the page shows textures as they were and as they are now.
Nothing of it comes with the program; the player downloads it here:

| What | From | License |
|---|---|---|
| Real-ESRGAN's program `realesrgan-ncnn-vulkan` | its release v0.2.5.0 on GitHub, for Windows, Linux on x86-64 and macOS | MIT |
| HDCube 3 by Venomalia, the one that is suggested | the author's repository on GitHub | CC BY-NC-SA 4.0 |
| Nomos8kSC by Philip Hofmann | Upscayl's repository of further models on GitHub | CC BY 4.0 |
| UltraSharp by Kim2091 | the author's page on Hugging Face | CC BY-NC-SA 4.0 |
| Remacri by FoolhardyVEVO | Upscayl's repository on GitHub | CC BY-NC-SA 4.0 |

Each address names one fixed version, and each file is checked against a sha256 in
`runtime/launcher/remaster.c`. HDCube 3 exists only for PyTorch: `checkpoint.c` copies its
numbers into the form the program reads, and does not look at the instructions in that file. Of the four it does best with
this game: its edges are smooth where the others keep the steps between the pixels.

| Step | What |
|---|---|
| Test | six pictures of our own go through the card. It has to answer within three minutes, and its pictures made small again must look like what went in, which a driver that computes wrong does not manage. The speed gives the time the work will take and the size of the tiles |
| Tiles | the card computes a picture in tiles. Windows and AMD's driver on Linux stop a card that is busy with one for two seconds. So the test uses tiles of 64 pixels, and of 32 when that fails. The work takes 200 or 100 where two of them need less than half a second, as larger ones are faster |
| Before the upscaler (`upscale.c`) | a texture gets a margin, from its other side when its edges fit each other, else mirrored, so that no seam comes in. Where only black or white lies under what is transparent, the colour beside it grows three pixels into it, or it would come in as a dark edge |
| After it | the margin goes, and the transparency comes back, made larger apart from the colours. Cut out stays cut out. The game's letters are white with transparency only, so they become smooth and keep their shapes |
| Without the upscaler | textures of 16 pixels and less, in which it only invents, and those of one colour; they are made larger smoothly |

The pack is `Texture packs/Remaster <model>`. A texture goes there when it is done, so after Cancel, or when the launcher
is closed, the next time goes on from there. At the end the pack is switched on. An upscaler that ends early is started
again for what is left, as long as that brings something. On an M4 the test puts the 2392 textures of the European
disc. `pack_list.c` counts what is in each pack, and what the disc has
that a pack of the remaster lacks.

`Upscaler/` in the user folder has what was downloaded and can be deleted at any time.

## Testing

`tools/remaster_test.py` goes through all of it without showing a window: every model, no net, a wrong file and going on
after Cancel. `HT_UPSCALER_URL` names a stand-in for the net.
