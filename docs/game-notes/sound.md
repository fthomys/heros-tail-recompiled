# Sound

The game mixes its sound itself, on the processor. DirectSound only plays the result, and the films.

| Voice | What |
|---|---|
| five buffers, mono, 16 bits, 44100 Hz, 4096 samples each, played round and round | one for each speaker, made in 0x00260920. The first is the left side, the second the right |
| a stream, stereo, 44100 Hz | the sound of a film |
| four short ones that are silent | not looked into |

The game's mixer (0x0026AAD0) adds up its voices as floats, runs them through a reverb (0x0026A700) and writes
whole numbers into the five buffers. They lie in the data of the program itself, from 0x490BB0 on, not in
memory made for sound. So the physical addresses of the program's own pages have to be its own, as they are on
the console (`RECOMP_CONTIG_AVOID_IMAGE` in `runtime/options.c`).

Memory the game manages itself is filled with the byte 0x51 when it is set up (0x001D8E50): a value of 0x5151 in a
sound, a texture or a pointer comes from memory nobody has written to.
