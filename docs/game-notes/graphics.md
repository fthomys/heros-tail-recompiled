# Graphics

Direct3D 8 with vertex programs of the game's own; the fixed vertex pipeline has not been seen yet.

## A frame

As on the title screen, in this order:

| Step | Target | What |
|---|---|---|
| 1 | the picture, 640x480 | colour cleared, then a rectangle that only writes alpha, then depth and stencil cleared |
| 2 | shadow texture, 1024x1024, 16 bits (R5G6B5), swizzled, no depth buffer | cleared to white, 0xFFFF; the characters drawn dark |
| 3 | the picture | the world with fog. Where a shadow can fall, the shadow texture is the second texture |
| 4 | 160x120, 160x120, 80x60, 40x30, 20x15, 10x7 | the glow: bright parts of the picture, then nine draws for each smaller size |
| 5 | 320x240, then the picture | the five sizes added up, then added to the picture |
| 6 | the picture | display, menus and text, with the depth test on at a depth of 17.8 of 16777215 |
| 7 | the picture | when the screen fades: one rectangle in the fade's colour over everything |

In the frames looked at, everything in the world took the shadow texture on the European disc, and only a
tenth of it on the US one. Whether the discs differ or the moment did is not known.

Colours and alpha count to 0x80, not 0xFF: vertices have 0x80 for full brightness, and the register combiners
double the product with the texture. The alpha test for things with holes is "greater than 0x96".

## Depth

Everything that is tested against depth uses the W buffer (`SET_CONTROL0`, bit 16), 24 bits deep: it holds the
distance itself. The matrix multiplies it by 16777.2, so that 1000 units fill the buffer. The near plane is 0.001
units away, which as ordinary z would leave steps of 2 cm at a distance of 20 units, if a unit is a metre. Shadows
and moss lie on other surfaces without a depth offset and would flicker.

## Vertex programs

Known by the name `HT_GPU_BATCHES` gives them ([testing.md](../development/testing.md#environment)).

| Program | Draws |
|---|---|
| `6C207AB0` | the world and characters: constants 0 to 3 are the columns of the matrix from the model to the screen, 13 the fog |
| `B9F392BB` | everything flat: positions are pixels, and the depth is the third number |
| `EC13D694` | characters into the shadow texture |
