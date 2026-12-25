# Addresses

Functions and variables of the program, for both versions.

## Start

| Europe | USA | What |
|---|---|---|
| 0x0026E189 | 0x0026D329 | entry point |
| 0x0027062C | 0x0026F7CC | XAPI starts the main thread here |
| 0x002EF020 | 0x002EE180 | table of the kernel imports |
| 0x004B82AC | 0x004B72D4 | TLS index |

## Direct3D

| Europe | USA | What |
|---|---|---|
| 0x00283EC0 | 0x00283020 | makes the pushbuffer, right after the GPU's semaphore; `this` (ecx) is the device, whose word at +0x30 is the semaphore's address |
| 0x0028ADE0 | 0x00289F40 | calls it while it makes the device |
| 0x00287C30 | 0x00286D90 | `GetDisplayFieldStatus`, with the count of vertical blanks; only 0x002C0420 in the film decoder calls it |

## Sound

| Europe | USA | What |
|---|---|---|
| 0x0027073F | 0x0026F8DF | XAPI asks the kernel for the console's sound setting (setting 9); called by the game (0x002366C0) and by DirectSound |
| 0x002B9161 | 0x002B82C1 | DirectSound's interrupt routine, connected in 0x002B916D |
| 0x002B5BD0 | 0x002B4D30 | DirectSound's lock: raises the IRQL to 2 unless it is there already, and remembers the old one |

## Values

| Europe | USA | What |
|---|---|---|
| 0x0031FC88 | 0x0031EDC0 | the only float 4/3 ([program.md](program.md#traces-of-the-developers)) |
