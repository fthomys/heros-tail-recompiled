# Controls

What the game asks its controllers for. The addresses for both discs are in [addresses.md](addresses.md#controls).

## The controller

0x001D2FA0 reads all controllers into the object at `[0x00470F68]`, once a frame. The byte at 0x0044DC60 says which one
plays. For each of them it has:

| Offset | What |
|---|---|
| +0x04, +0x24 | the buttons that are down, now and in the frame before; a word for each controller |
| +0x44, +0x64 | those just pressed, just let go |
| +0x84 | 16 floats for each controller: left stick x and y, right stick x and y, then the buttons that feel pressure. Forwards is negative |

| Bits | Button | Bits | Button |
|---|---|---|---|
| 0x1 to 0x8 | directional pad: up, down, left, right | 0x10000, 0x20000 | the sticks pressed, left and right |
| 0x10 to 0x80 | left stick past 0.4: up, down, left, right | 0x40000, 0x80000 | START, BACK |
| 0x100 to 0x800 | right stick | 0x100000, 0x400000 | L, R |
| 0x1000, 0x2000, 0x4000, 0x8000 | Y, A, X, B | 0x200000, 0x800000 | white, black |

A figure (`XSEItemHandler_Player`) has a table from +0x77C on with the buttons of its nine actions, and asks "is action
n held" (0x000C51C0) and "was it just pressed" (0x000C81D0): 0 and 2 A, 1, 5 and 6 B, 3 Y, 4 X, 7 L, 8 R. About a hundred
other places look at the bits themselves. 0x000C5240 takes the direction from the left stick; it runs in every frame in
which a figure can be moved, and the bits 0x90 at +0x54C hold it still.

## What the buttons do

From the hints of the game:

| | Spyro | Hunter | Blink | Sgt. Byrd | Sparx | in the ball |
|---|---|---|---|---|---|---|
| A | jump, twice for higher, hold to glide | the same without gliding | the same, let go of a ceiling | thrust | fire | jump |
| B | charge, after a double jump horn dive, dive | dash punch, stomp | claws, dig, stomp | | | boost |
| X | breath | bow | laser | booster | missile | brake |
| Y | talk and use, hold for the wing shield | the bow as a shield | crouch | | smart bomb | |
| L, held | through his eyes, to aim | the same | the same with goggles | bombs | brake | brake |
| R | the strong breath, farther the longer it is held | explosive arrow | bomb | missiles | boost | boost |
| directional pad | breath: left fire, up electric, right water, down ice | | | | | |
| black | counts | | | | | |
| BACK | atlas, then X for the tasks and A for help | | | | | |
| right stick | turns the camera and zooms, pressed: behind the figure | | | | | |

0x0043DCE0 has the breath: 1 fire, 2 water, 4 ice, 8 electric. 0x0043DD08 has what was learned: 0x80 water, 0x20 ice,
0x40 electric.

## Cameras

Every camera is a class of its own. These two follow the player:

| Camera | How it turns |
|---|---|
| `XItemHandler_Camera_Follow` | 0x001444E0 answers with two numbers for this frame: a zoom, and how far to turn in radians. +0x238 is the angle from straight above it wants, 1.414 by itself; it goes there by a tenth of the way and at most 1/64 radian a frame (0x0007E1D0). +0x23C is the distance |
| `XItemHandler_Camera_FirstPerson` | 0x0013EDA0. +0x3F0 is the direction and +0x3E8 the height, both in radians, the second between -1.03 and 1.03 |

Without any button or stick for 120 frames, counted at +0x38C, the follow camera goes behind the figure, unless the
option "Camera" says passive.

## Guns, cannons and Sparx

| What | How it is aimed |
|---|---|
| `XSEItemHandler_Turret`, the gun of Spyro's four minigames | 0x000F9570 is the figure's frame at it. 0x000A9AE0 says where a part of it points: 0 the one that turns, with the angle at +0x4 of the answer, 1 the one that tilts, at +0x0. The stick's speed is added, then the limits count. X fires |
| `XSEItemHandler_CannonOnPedestal` | 0x000F7490 and 0x0007E500, the same way. The height is the figure's number at +0x6D8, which the stick moves in steps of 0.05 between -0.1 and a limit of the cannon |
| Sparx in his own levels | 0x00115160. Each frame turns him by the stick times 0.025 and tilts him by the stick times 0.0225, both times the length of the frame at 0x0034FBE4, 1 at full speed. The stick has no limit there. [0x00348538] turns up and down around |

Each class of the game begins its table of functions with one that only returns the record of the class
([levels.md](levels.md#classes)), which has its name. That tells who is played.
