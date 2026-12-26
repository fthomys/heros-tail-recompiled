# Renderer

`runtime/gpu/` draws with the GPU interface of SDL3, a thin layer over
Vulkan, Direct3D 12 and Metal, so one renderer serves all three systems.
Vulkan comes first on Windows and Linux, because Microsoft's shader compiler, which
Direct3D 12 needs, is slow enough to be seen as a stutter.

The toolkit's executor hands over each batch as the game sent it, with the
registers of the graphics chip (patch 0005). Everything runs on the
executor's thread:

| File | Does |
|---|---|
| `renderer.c` | a batch, a clear, a copy or a finished frame: reads the registers, picks shaders, textures and targets, records the draw |
| `vertex_shader.c` | a vertex program of the chip as GLSL |
| `pixel_shader.c` | the register combiners and texture stages as GLSL |
| `shader_compiler.c` | GLSL to SPIR-V with glslang, while the game runs |
| `shader_cross.c` | SPIR-V to HLSL for Direct3D 12 and to Metal's language, with SPIRV-Cross |
| `vertices.c` | the game's vertex formats and primitives as one stream and a list |
| `textures.c` | swizzled, palette, compressed and 3D textures; uploads them again when a hash says the game changed them |
| `disc_textures.c`, `texture_packs.c` | the pictures in the game's archives, and [packs](texture-packs.md) in their place |
| `surfaces.c` | what the game draws into; lives on the card and can be larger than the game's picture |
| `pipelines.c` | blending, depth, stencil and culling as pipelines |
| `known_shaders.c` | keeps every shader and pipeline, and makes them [ahead of the game](#shaders-ahead-of-the-game) |
| `timing.c` | what a slow frame spent its time on, for `HT_SLOW_FRAMES`, and when each frame came, for `HT_FRAME_TIMES` |
| `commands.c` | records uploads and draws and sends both to the card |

Not there: the fixed vertex pipeline, logic operations, two-sided lighting, visibility
tests, window clips that draw outside. Whatever the renderer cannot do is said once in the
log as `[GPU] ... is not supported`. `--software` uses the toolkit's renderer on the CPU
instead, which is slow and good for comparing pictures.

## Positions

The chip cuts positions to 1/16 of a pixel, and Direct3D counts on that: it moves everything by 17/32, which
is the middle of a pixel only once it is cut. `vertex_shader.c` cuts the same way, or a picture as large as the
screen would leave the first row and column free.

With `--render-scale` the middle of the first pixel is elsewhere, and what was moved goes with it. That is every
program with Direct3D's transform to the screen (constant -37) and every position the game moved by 17/32 itself.
With `--anti-aliasing` it goes on to the edge between two pixels. Through the middle, two rectangles side by side would
each cover half of the samples there, and the one that ends reads its texture behind its end, where the other side
of it begins: a thin line along every tile of a menu's ground. Between the pixels each covers the same ones as a whole.

The rectangles of the glow are not moved. Their edges lie between two pixels and stay there: otherwise the draw that
replaces the last picture would miss the last row, and the draws that add to it would make it brighter with every
frame.

## Depth

The depth buffer holds floats and is upside down: 1 is nearest, 0 farthest, and `less` becomes `greater`. For a W
buffer, which this game uses ([graphics.md](../game-notes/graphics.md#depth)), a vertex shader hands over 1 / w. That
is what a card can draw evenly across a triangle, for every sample and without the pixel shader, and it orders things
as w does. Floats are finest near 0, where 1 / w has everything that is far away. z and w in the same buffer cannot be
compared this way; that would be said in the log.

## Surfaces

With `--anti-aliasing` a surface has two textures: one with several samples a
pixel, which is drawn into, and the finished picture. `surfaces.c` brings the
picture up to date when something reads it. Pixel shaders with an alpha test run once per
sample then, as the holes in a texture would keep hard edges otherwise.

A clear value has the format of its surface, so 0xFFFF is white on one of 16 bits. The picture a flip
shows is the largest one drawn into since the last flip; swizzled surfaces are textures and never count
(patch 0022).

The game's memory does not see what was drawn, except through a copy with the 2D blitter out
of a surface, which goes back if the target is ordinary memory.

## Shaders ahead of the game

A new shader takes a while on a computer that has never seen it. `shaders.bin` in the user
folder therefore remembers every shader and pipeline the game has needed. From the second
start on they are made on threads of low priority while the game starts. What the game needs
before its turn the renderer makes itself, as it does with what is new.

The file holds the states of the graphics chip, not finished shaders, so it stays good when
the driver changes. One from another layout of those states is started again. It comes from
the player's disc and is never published.
