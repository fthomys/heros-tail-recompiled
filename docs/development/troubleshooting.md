# When it stops

Read the log from the start to the first oddity. Later ones are often its consequences.

| The log says | Meaning | What to do |
|---|---|---|
| `[ICALL] Failed to resolve VA` | a call to code the analysis did not find | `tools/run.py <version> --seeds` adds it to `config/<version>.seeds.json`, then `make` |
| `start routine ... not found in dispatch` | the same for a thread | the same |
| `[ICALL] target ... is not code` | a null or broken function pointer | find who should have set it: `RECOMP_WATCH=<address>` |
| `[UNIMPL]` | an instruction without translation was reached | check that it is code at all |
| `[CRASH]` | a bad memory access, with guest function and call chain | look the function up in `gen/<version>/analysis/disasm/asm/` |
| `[GPU] ... is not supported` | the renderer does not know something | build it, compare with `--software` |
| `the game library has no hook at` | `runtime/manual_<version>.c` has a hook the library was made without | `make` |
| nothing more | the game waits for something | `tools/run.py <version> --threads 10` shows where every thread stands |

An address belongs into a seed file only if a run called it or the
disassembly shows a function there. Data seeded as code cuts real
functions apart.

A stub that only ends a wait hides the fault: find out what the game waits for. The Xbox has
one processor, here the threads really run at the same time, so what the game or
DirectSound protects only by raising the IRQL is not protected.

## On a Mac

| What you see | What it is |
|---|---|
| `Creating MTLLibrary failed` in the log, something is not drawn | Metal refused a shader; the lines below say where. A name in it can be a word of Metal's language, and SPIRV-Cross keeps the names of functions |
| `SIGBUS` in `lldb` | normal, this is how accesses to the console's registers arrive: `process handle SIGBUS SIGSEGV --stop false --notify false --pass true` |
| the game waits, and `--threads` does not work | that is for Windows. `sample PID`, or `bt all` in `lldb` |
| memory cannot be mapped at the start | `RECOMP_EXT_VMA=1` reserves all 4 GB of the guest at once, as on Linux |
| a fault that comes and goes, sound that hangs | perhaps the order of memory accesses: an ARM processor may show another thread's writes in another order, an x86 one does not. The toolkit has no explicit fences |

`HT_GPU_DEBUG=1` turns on SDL's checks for Metal. `tools/lift_test.py` needs an x86-64 processor.
